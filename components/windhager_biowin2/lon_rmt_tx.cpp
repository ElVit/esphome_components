#include "lon_rmt_tx.h"

#include "esphome/core/log.h"

namespace esphome {
namespace windhager_biowin2 {

static const char* const TAG = "windhager_biowin2.tx";

bool LonRmtTx::begin(InternalGPIOPin* tx_pin, InternalGPIOPin* dir_pin) {
  if (tx_pin == nullptr || dir_pin == nullptr) {
    ESP_LOGE(TAG, "TX pins are missing");
    return false;
  }

  this->tx_pin_ = tx_pin;
  this->dir_pin_ = dir_pin;

  this->tx_pin_->setup();
  this->tx_pin_->pin_mode(gpio::FLAG_OUTPUT);
  this->dir_pin_->setup();
  this->dir_pin_->pin_mode(gpio::FLAG_OUTPUT);

  // Safe state: driver disabled. J1 (TX EN) is the physical interlock.
  this->set_driver_enabled(false);
  this->ready_ = true;

  ESP_LOGI(TAG, "TX hardware prepared (transmission not implemented)");
  return true;
}

void LonRmtTx::stop() {
  this->set_driver_enabled(false);
  this->ready_ = false;
}

bool LonRmtTx::send_frame(const LonFrame& frame) {
  if (!this->ready_) {
    ESP_LOGE(TAG, "TX not initialized");
    return false;
  }

  // TODO: Encode the frame as differential Manchester, wait for an idle bus,
  //       assert DE, transmit via RMT, release DE, handle collisions.
  ESP_LOGW(TAG, "TX not implemented; refusing to send %u bytes", static_cast<unsigned>(frame.length));
  return false;
}

void LonRmtTx::set_driver_enabled(bool enabled) {
  this->driver_enabled_ = enabled;
  if (this->dir_pin_ != nullptr) {
    this->dir_pin_->digital_write(enabled);
  }
}

}  // namespace windhager_biowin2
}  // namespace esphome
