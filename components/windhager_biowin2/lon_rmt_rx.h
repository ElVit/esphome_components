#pragma once

#include <cstdint>
#include <functional>

#include "esphome/core/hal.h"
#include "esphome/core/log.h"

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#include "driver/gpio.h"
#include "driver/rmt_rx.h"
#include "driver/rmt_types.h"
#include "esp_idf_version.h"

#include "lon_frame.h"

namespace esphome {
namespace windhager_biowin2 {

/// RMT-based receiver for the Windhager LON bus.
///
/// The bus uses differential Manchester coding at roughly 39 kbit/s. A normal
/// UART cannot decode it. The RMT peripheral captures edge durations; the
/// decoder below reconstructs the bit stream and queues complete frames for
/// the main loop.
///
/// Timing constants are based on MESWiFi's LON_RMT_Rx.ino and the LONMark
/// TP-RS485-39 specification. They may need tuning on real hardware.
class LonRmtRx {
 public:
  using FrameCallback = std::function<void(const LonFrame&)>;

  bool begin(uint8_t gpio_num, FrameCallback callback);
  void stop();

  /// Drains completed frames and invokes the callback in the main loop.
  void loop();

  bool read_frame(LonFrame* frame);
  bool is_running() const {
    return this->running_;
  }
  uint32_t get_edge_count() const {
    return this->edge_count_;
  }
  uint32_t get_dropped_frames() const {
    return this->dropped_frames_;
  }
  uint32_t get_rx_errors() const {
    return this->rx_error_count_;
  }

 protected:
  static constexpr size_t RX_BUFFER_SYMBOLS = 128;
  static constexpr size_t RX_QUEUE_LEN = 4;
  static constexpr uint32_t RESOLUTION_HZ = 1000000;  // 1 tick = 1 us
  static constexpr uint32_t MIN_NS = 2000;            // ignore < 2 us glitches
  static constexpr uint32_t IDLE_NS = 150000;         // 150 us idle ends a frame
  static constexpr uint32_t IDLE_TIMEOUT_MS = 50;
  static constexpr uint16_t SHORT_MAX_US = 18;  // 0 pulses: ~3..18 us
  static constexpr uint16_t LONG_MAX_US = 40;   // 1 pulses: ~18..40 us
  static constexpr uint16_t IDLE_US = 100;
  static constexpr uint16_t MIN_US = 3;
  static constexpr uint8_t SYNC_BITS = 5;
  static constexpr uint16_t MAX_BITS = LON_MAX_FRAME_BYTES * 8;

  static bool IRAM_ATTR rmt_rx_done_callback_(rmt_channel_handle_t channel, const rmt_rx_done_event_data_t* edata,
                                              void* user_data);
  bool IRAM_ATTR handle_rx_done_(const rmt_rx_done_event_data_t* edata);
  bool IRAM_ATTR decode_duration_(uint32_t duration_us);
  bool IRAM_ATTR copy_and_reset_frame_locked_(LonFrame* out);
  void finalize_if_idle_();
  void cleanup_();

  FrameCallback callback_;
  bool running_{false};
  uint32_t edge_count_{0};
  uint32_t dropped_frames_{0};
  uint32_t rx_error_count_{0};
  volatile bool rx_stalled_{false};

  rmt_channel_handle_t rx_channel_{nullptr};
  rmt_receive_config_t receive_config_{};
  rmt_symbol_word_t rx_buffer_[RX_BUFFER_SYMBOLS];
  size_t rx_buffer_symbols_{RX_BUFFER_SYMBOLS};
  QueueHandle_t frame_queue_{nullptr};

  portMUX_TYPE decoder_mux_ = portMUX_INITIALIZER_UNLOCKED;
  uint8_t data_[LON_MAX_FRAME_BYTES]{};
  uint16_t bit_count_{0};
  uint16_t bit_duration_us_{0};
  uint8_t error_code_{0};
  bool last_zero_{false};
  bool synced_{false};
  uint8_t sync_bits_{0};
  TickType_t last_activity_tick_{0};
  LonFrame isr_frame_;
};

}  // namespace windhager_biowin2
}  // namespace esphome
