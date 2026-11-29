#include "lon_rmt_rx.h"

#include <cstring>
#include <utility>

namespace esphome {
namespace windhager_biowin2 {

static const char* const TAG = "windhager_biowin2.rmt";

namespace {

enum LonRxError : uint8_t {
  LON_RX_ERROR_NONE = 0,
  LON_RX_ERROR_BIT_TOO_LONG = 1,
  LON_RX_ERROR_BIT_TOO_SHORT = 2,
  LON_RX_ERROR_PHASE = 3,
  LON_RX_ERROR_BUFFER = 4,
  LON_RX_ERROR_NO_SYNC = 5,
};

}  // namespace

bool LonRmtRx::begin(uint8_t gpio_num, FrameCallback callback) {
  if (this->running_) {
    this->stop();
  }

  this->callback_ = std::move(callback);

  this->frame_queue_ = xQueueCreate(RX_QUEUE_LEN, sizeof(LonFrame));
  if (this->frame_queue_ == nullptr) {
    ESP_LOGE(TAG, "Could not create the RX frame queue");
    return false;
  }

  rmt_rx_channel_config_t channel_config = {};
  channel_config.gpio_num = static_cast<gpio_num_t>(gpio_num);
  channel_config.clk_src = RMT_CLK_SRC_DEFAULT;
  channel_config.resolution_hz = RESOLUTION_HZ;
  channel_config.mem_block_symbols = RX_BUFFER_SYMBOLS;
  channel_config.intr_priority = 0;
  channel_config.flags.invert_in = 0;
  channel_config.flags.with_dma = 0;
  channel_config.flags.allow_pd = 0;

  this->rx_buffer_symbols_ = RX_BUFFER_SYMBOLS;
  esp_err_t err = rmt_new_rx_channel(&channel_config, &this->rx_channel_);

  if (err != ESP_OK) {
    // Fall back to one 64-symbol memory block on smaller targets.
    channel_config.mem_block_symbols = 64;
    err = rmt_new_rx_channel(&channel_config, &this->rx_channel_);
    if (err == ESP_OK) {
      this->rx_buffer_symbols_ = 64;
    }
  }

  if (err != ESP_OK) {
    ESP_LOGE(TAG, "Could not create the RMT RX channel (err=%d)", err);
    this->cleanup_();
    return false;
  }

  rmt_rx_event_callbacks_t callbacks = {};
  callbacks.on_recv_done = &LonRmtRx::rmt_rx_done_callback_;
  err = rmt_rx_register_event_callbacks(this->rx_channel_, &callbacks, this);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "Could not register the RMT RX callback (err=%d)", err);
    this->cleanup_();
    return false;
  }

  err = rmt_enable(this->rx_channel_);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "Could not enable the RMT RX channel (err=%d)", err);
    this->cleanup_();
    return false;
  }

  this->receive_config_ = {};
  this->receive_config_.signal_range_min_ns = MIN_NS;
  this->receive_config_.signal_range_max_ns = IDLE_NS;
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 3, 0)
  this->receive_config_.flags.en_partial_rx = 1;
#else
  ESP_LOGW(TAG, "ESP-IDF < 5.3: long LON frames may be truncated");
#endif

  this->running_ = true;
  this->rx_stalled_ = false;
  err = rmt_receive(this->rx_channel_, this->rx_buffer_, this->rx_buffer_symbols_ * sizeof(rmt_symbol_word_t),
                    &this->receive_config_);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "Could not start the RMT RX job (err=%d)", err);
    this->running_ = false;
    this->cleanup_();
    return false;
  }

  ESP_LOGI(TAG, "LON RMT RX started on GPIO%u (%u symbols, 1 MHz)", static_cast<unsigned>(gpio_num),
           static_cast<unsigned>(this->rx_buffer_symbols_));
  return true;
}

void LonRmtRx::stop() {
  this->running_ = false;
  this->rx_stalled_ = false;
  this->cleanup_();
  this->callback_ = nullptr;
}

void LonRmtRx::cleanup_() {
  if (this->rx_channel_ != nullptr) {
    rmt_disable(this->rx_channel_);
    rmt_del_channel(this->rx_channel_);
    this->rx_channel_ = nullptr;
  }
  if (this->frame_queue_ != nullptr) {
    vQueueDelete(this->frame_queue_);
    this->frame_queue_ = nullptr;
  }
}

bool IRAM_ATTR LonRmtRx::rmt_rx_done_callback_(rmt_channel_handle_t channel, const rmt_rx_done_event_data_t* edata,
                                               void* user_data) {
  (void)channel;
  auto* self = static_cast<LonRmtRx*>(user_data);
  return self->handle_rx_done_(edata);
}

bool IRAM_ATTR LonRmtRx::handle_rx_done_(const rmt_rx_done_event_data_t* edata) {
  if (!this->running_ || this->frame_queue_ == nullptr || edata == nullptr || edata->received_symbols == nullptr) {
    return false;
  }

  BaseType_t woken = pdFALSE;
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 3, 0)
  const bool is_last = edata->flags.is_last;
#else
  const bool is_last = edata->num_symbols >= this->rx_buffer_symbols_;
#endif
  this->edge_count_ += static_cast<uint32_t>(edata->num_symbols) * 2;

  portENTER_CRITICAL_ISR(&this->decoder_mux_);

  for (size_t i = 0; i < edata->num_symbols; i++) {
    const rmt_symbol_word_t& symbol = edata->received_symbols[i];

    if (this->decode_duration_(symbol.duration0)) {
      if (this->copy_and_reset_frame_locked_(&this->isr_frame_)) {
        if (xQueueSendFromISR(this->frame_queue_, &this->isr_frame_, &woken) != pdTRUE) {
          this->dropped_frames_++;
        }
      }
    }

    if (this->decode_duration_(symbol.duration1)) {
      if (this->copy_and_reset_frame_locked_(&this->isr_frame_)) {
        if (xQueueSendFromISR(this->frame_queue_, &this->isr_frame_, &woken) != pdTRUE) {
          this->dropped_frames_++;
        }
      }
    }
  }

  if (is_last) {
    if (this->copy_and_reset_frame_locked_(&this->isr_frame_)) {
      if (xQueueSendFromISR(this->frame_queue_, &this->isr_frame_, &woken) != pdTRUE) {
        this->dropped_frames_++;
      }
    }
  }

  this->last_activity_tick_ = xTaskGetTickCountFromISR();
  portEXIT_CRITICAL_ISR(&this->decoder_mux_);

  if (this->running_ && this->rx_channel_ != nullptr) {
    const esp_err_t err = rmt_receive(this->rx_channel_, this->rx_buffer_,
                                      this->rx_buffer_symbols_ * sizeof(rmt_symbol_word_t), &this->receive_config_);
    if (err != ESP_OK) {
      this->rx_error_count_++;
      this->rx_stalled_ = true;
    }
  }

  return woken == pdTRUE;
}

bool IRAM_ATTR LonRmtRx::decode_duration_(uint32_t duration_us) {
  if (duration_us == 0) {
    return false;
  }

  // A long idle period ends the current frame.
  if (duration_us > IDLE_US) {
    return true;
  }

  // Ignore very short glitches.
  if (duration_us < MIN_US) {
    return false;
  }

  if (duration_us > LONG_MAX_US) {
    this->error_code_ = LON_RX_ERROR_BIT_TOO_LONG;
    return true;
  }

  const bool is_long = duration_us > SHORT_MAX_US;

  if (!is_long) {
    // A zero consists of two short pulses. Wait for the second one.
    if (!this->last_zero_) {
      this->last_zero_ = true;
      return false;
    }
    this->last_zero_ = false;

    if (!this->synced_) {
      if (this->sync_bits_ < SYNC_BITS) {
        this->sync_bits_ = 0;
      } else {
        this->synced_ = true;
      }
      return false;
    }
  } else {
    // A long pulse while waiting for the second half of a zero is invalid.
    if (this->last_zero_) {
      this->error_code_ = LON_RX_ERROR_PHASE;
      return true;
    }

    if (!this->synced_) {
      if (this->sync_bits_ < 255) {
        this->sync_bits_++;
      }
      if (this->bit_duration_us_ == 0) {
        this->bit_duration_us_ = static_cast<uint16_t>(duration_us);
      } else {
        this->bit_duration_us_ = static_cast<uint16_t>((this->bit_duration_us_ + duration_us) / 2);
      }
      return false;
    }
  }

  if (this->bit_count_ >= MAX_BITS) {
    this->error_code_ = LON_RX_ERROR_BUFFER;
    return true;
  }

  const uint16_t byte_index = this->bit_count_ / 8;
  const uint8_t mask = static_cast<uint8_t>(1U << (7 - (this->bit_count_ % 8)));

  if (is_long) {
    this->data_[byte_index] |= mask;
  } else {
    this->data_[byte_index] &= static_cast<uint8_t>(~mask);
  }

  this->bit_count_++;
  return false;
}

bool IRAM_ATTR LonRmtRx::copy_and_reset_frame_locked_(LonFrame* out) {
  if (this->bit_count_ == 0) {
    this->bit_duration_us_ = 0;
    this->error_code_ = LON_RX_ERROR_NONE;
    this->last_zero_ = false;
    this->synced_ = false;
    this->sync_bits_ = 0;
    return false;
  }

  const uint16_t length = this->bit_count_ / 8;
  if (length == 0) {
    this->bit_count_ = 0;
    this->bit_duration_us_ = 0;
    this->error_code_ = LON_RX_ERROR_NONE;
    this->last_zero_ = false;
    this->synced_ = false;
    this->sync_bits_ = 0;
    return false;
  }

  out->length = static_cast<uint8_t>(length > LON_MAX_FRAME_BYTES ? LON_MAX_FRAME_BYTES : length);
  out->bit_count = this->bit_count_;
  out->bit_duration_us = this->bit_duration_us_;
  out->error_code = this->error_code_;
  memcpy(out->data, this->data_, out->length);

  this->bit_count_ = 0;
  this->bit_duration_us_ = 0;
  this->error_code_ = LON_RX_ERROR_NONE;
  this->last_zero_ = false;
  this->synced_ = false;
  this->sync_bits_ = 0;

  return true;
}

void LonRmtRx::finalize_if_idle_() {
  if (this->frame_queue_ == nullptr) {
    return;
  }

  LonFrame frame;
  bool have_frame = false;

  portENTER_CRITICAL(&this->decoder_mux_);
  const TickType_t now = xTaskGetTickCount();
  if (this->bit_count_ > 0 && (now - this->last_activity_tick_) > pdMS_TO_TICKS(IDLE_TIMEOUT_MS)) {
    have_frame = this->copy_and_reset_frame_locked_(&frame);
  }
  portEXIT_CRITICAL(&this->decoder_mux_);

  if (have_frame) {
    if (xQueueSend(this->frame_queue_, &frame, 0) != pdTRUE) {
      this->dropped_frames_++;
    }
  }
}

void LonRmtRx::loop() {
  if (this->rx_stalled_ && this->running_ && this->rx_channel_ != nullptr) {
    this->rx_stalled_ = false;
    const esp_err_t err = rmt_receive(this->rx_channel_, this->rx_buffer_,
                                      this->rx_buffer_symbols_ * sizeof(rmt_symbol_word_t), &this->receive_config_);
    if (err != ESP_OK) {
      this->rx_stalled_ = true;
      this->rx_error_count_++;
    }
  }

  this->finalize_if_idle_();

  if (this->callback_ == nullptr) {
    return;
  }

  LonFrame frame;
  while (this->read_frame(&frame)) {
    this->callback_(frame);
  }
}

bool LonRmtRx::read_frame(LonFrame* frame) {
  if (this->frame_queue_ == nullptr || frame == nullptr) {
    return false;
  }
  return xQueueReceive(this->frame_queue_, frame, 0) == pdTRUE;
}

}  // namespace windhager_biowin2
}  // namespace esphome
