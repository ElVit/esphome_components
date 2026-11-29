#pragma once

#include <cstdint>

#include "esphome/core/hal.h"

#include "lon_frame.h"

namespace esphome {
namespace windhager_biowin2 {

/// RMT-based transmitter for the Windhager LON bus.
///
/// The hardware path (DI + DE) is prepared, but transmission is not
/// implemented yet. `begin()` configures the pins and forces the driver
/// off. `send_frame()` currently refuses to send.
///
/// TODO:
///   - differential Manchester encoding
///   - preamble / frame builder / CRC16
///   - CSMA (listen before talk, backoff, collision detection)
///   - DE timing: enable only on idle bus, release after the last bit
class LonRmtTx {
 public:
  bool begin(InternalGPIOPin* tx_pin, InternalGPIOPin* dir_pin);
  void stop();

  /// Returns false until the TX implementation is complete.
  bool send_frame(const LonFrame& frame);

  void set_driver_enabled(bool enabled);
  bool is_ready() const {
    return this->ready_;
  }
  bool is_driver_enabled() const {
    return this->driver_enabled_;
  }

 protected:
  InternalGPIOPin* tx_pin_{nullptr};
  InternalGPIOPin* dir_pin_{nullptr};
  bool ready_{false};
  bool driver_enabled_{false};
};

}  // namespace windhager_biowin2
}  // namespace esphome
