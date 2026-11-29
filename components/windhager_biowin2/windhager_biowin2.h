#pragma once

#include <cstdint>
#include <vector>

#include "esphome/core/component.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

#include "lon_frame.h"
#include "lon_rmt_rx.h"
#include "lon_rmt_tx.h"

namespace esphome {
namespace windhager_biowin2 {

class WindhagerBiowin2Sensor;

/// LON sniffer for a Windhager BIOWIN 2 heating controller.
///
/// By default the component only receives. The TX path is prepared in
/// hardware and software, but `send_frame()` refuses to transmit until the
/// implementation is complete and `allow_tx` is enabled.
class WindhagerBiowin2 : public Component {
 public:
  void set_rx_pin(InternalGPIOPin* pin) {
    this->rx_pin_ = pin;
  }
  void set_tx_pin(InternalGPIOPin* pin) {
    this->tx_pin_ = pin;
  }
  void set_dir_pin(InternalGPIOPin* pin) {
    this->dir_pin_ = pin;
  }
  void set_allow_tx(bool allow_tx) {
    this->allow_tx_ = allow_tx;
  }
  void set_log_raw_frames(bool log_raw_frames) {
    this->log_raw_frames_ = log_raw_frames;
  }

  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override {
    return setup_priority::HARDWARE;
  }

  void register_sensor(WindhagerBiowin2Sensor* sensor) {
    this->sensors_.push_back(sensor);
  }

  /// Called by the receiver for every captured frame.
  void publish_frame(const LonFrame& frame);

  /// True only if TX pins are configured and `allow_tx` is enabled.
  bool can_transmit() const;

  /// Refuses to send until the TX implementation is complete.
  bool transmit_frame(const LonFrame& frame);

  uint32_t get_frames_total() const {
    return this->frames_total_;
  }
  uint32_t get_frames_valid() const {
    return this->frames_valid_;
  }
  uint32_t get_frames_invalid() const {
    return this->frames_invalid_;
  }
  uint32_t get_frames_unsupported() const {
    return this->frames_unsupported_;
  }

 protected:
  void dispatch_nv_(const LonNvValue& value);

  InternalGPIOPin* rx_pin_{nullptr};
  InternalGPIOPin* tx_pin_{nullptr};
  InternalGPIOPin* dir_pin_{nullptr};
  bool allow_tx_{false};
  bool log_raw_frames_{true};

  LonRmtRx receiver_;
  LonRmtTx transmitter_;
  std::vector<WindhagerBiowin2Sensor*> sensors_;

  uint32_t frames_total_{0};
  uint32_t frames_valid_{0};
  uint32_t frames_invalid_{0};
  uint32_t frames_unsupported_{0};
};

}  // namespace windhager_biowin2
}  // namespace esphome
