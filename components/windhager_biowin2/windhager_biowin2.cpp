#include "windhager_biowin2.h"

#include <cstdio>
#include <string>

#include "sensor/windhager_biowin2_sensor.h"

namespace esphome {
namespace windhager_biowin2 {

static const char* const TAG = "windhager_biowin2";

namespace {

std::string format_frame(const LonFrame& frame) {
  std::string out;
  out.reserve(static_cast<size_t>(frame.length) * 3);
  char byte[4];
  for (uint8_t i = 0; i < frame.length; i++) {
    snprintf(byte, sizeof(byte), "%02X", frame.data[i]);
    if (!out.empty()) {
      out += ' ';
    }
    out += byte;
  }
  return out;
}

}  // namespace

void WindhagerBiowin2::setup() {
  ESP_LOGCONFIG(TAG, "Setting up Windhager BIOWIN 2 LON sniffer...");

  if (this->rx_pin_ == nullptr) {
    ESP_LOGE(TAG, "No RX pin configured");
    this->mark_failed();
    return;
  }

  this->rx_pin_->setup();
  this->rx_pin_->pin_mode(gpio::FLAG_INPUT);

  // Prepare TX first and force the driver off before touching the bus.
  if (this->tx_pin_ != nullptr && this->dir_pin_ != nullptr) {
    if (!this->transmitter_.begin(this->tx_pin_, this->dir_pin_)) {
      ESP_LOGE(TAG, "Could not prepare the LON transmitter");
    }
  } else if (this->allow_tx_) {
    ESP_LOGE(TAG, "allow_tx is true, but tx_pin/dir_pin are missing");
  }

  if (!this->receiver_.begin(this->rx_pin_->get_pin(), [this](const LonFrame& frame) { this->publish_frame(frame); })) {
    ESP_LOGE(TAG, "Could not start the LON receiver");
    this->mark_failed();
    return;
  }
}

void WindhagerBiowin2::loop() {
  this->receiver_.loop();
}

void WindhagerBiowin2::dump_config() {
  ESP_LOGCONFIG(TAG, "Windhager BIOWIN 2 LON sniffer:");
  LOG_PIN("  RX pin: ", this->rx_pin_);
  ESP_LOGCONFIG(TAG, "  Raw frame logging: %s", YESNO(this->log_raw_frames_));
  ESP_LOGCONFIG(TAG, "  Receiver running: %s", YESNO(this->receiver_.is_running()));
  ESP_LOGCONFIG(TAG, "  RX edges: %u, dropped frames: %u, RX errors: %u",
                static_cast<unsigned>(this->receiver_.get_edge_count()),
                static_cast<unsigned>(this->receiver_.get_dropped_frames()),
                static_cast<unsigned>(this->receiver_.get_rx_errors()));
  LOG_PIN("  TX pin: ", this->tx_pin_);
  LOG_PIN("  DIR pin: ", this->dir_pin_);
  ESP_LOGCONFIG(TAG, "  TX allowed: %s", YESNO(this->allow_tx_));
  ESP_LOGCONFIG(TAG, "  TX driver enabled: %s", YESNO(this->transmitter_.is_driver_enabled()));
  ESP_LOGCONFIG(TAG, "  Frames total: %u, valid: %u, invalid: %u, unsupported: %u",
                static_cast<unsigned>(this->frames_total_), static_cast<unsigned>(this->frames_valid_),
                static_cast<unsigned>(this->frames_invalid_), static_cast<unsigned>(this->frames_unsupported_));
}

void WindhagerBiowin2::publish_frame(const LonFrame& frame) {
  this->frames_total_++;

  if (this->log_raw_frames_) {
    ESP_LOGD(TAG, "RX frame (%u bytes, %u bits, err=%u): %s", static_cast<unsigned>(frame.length),
             static_cast<unsigned>(frame.bit_count), static_cast<unsigned>(frame.error_code),
             format_frame(frame).c_str());
  }

  if (frame.error_code != 0 || !lon_frame_crc_ok(frame)) {
    this->frames_invalid_++;
    ESP_LOGW(TAG, "Discarding invalid LON frame (error=%u, crc=%s)", static_cast<unsigned>(frame.error_code),
             lon_frame_crc_ok(frame) ? "ok" : "bad");
    return;
  }

  this->frames_valid_++;

  LonNvValue value;
  const LonParseResult result = lon_parse_frame(frame, &value);
  if (result == LON_PARSE_NONE) {
    this->frames_unsupported_++;
    return;
  }

  this->dispatch_nv_(value);
}

bool WindhagerBiowin2::can_transmit() const {
  return this->allow_tx_ && this->tx_pin_ != nullptr && this->dir_pin_ != nullptr && this->transmitter_.is_ready();
}

bool WindhagerBiowin2::transmit_frame(const LonFrame& frame) {
  if (!this->allow_tx_) {
    ESP_LOGW(TAG, "TX blocked: allow_tx is false");
    return false;
  }
  if (!this->transmitter_.is_ready()) {
    ESP_LOGE(TAG, "TX blocked: transmitter not ready");
    return false;
  }
  return this->transmitter_.send_frame(frame);
}

void WindhagerBiowin2::dispatch_nv_(const LonNvValue& value) {
  for (auto* sensor : this->sensors_) {
    if (sensor->matches(value)) {
      sensor->handle_nv_value(value);
    }
  }
}

}  // namespace windhager_biowin2
}  // namespace esphome
