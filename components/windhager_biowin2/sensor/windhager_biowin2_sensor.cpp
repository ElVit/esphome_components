#include "windhager_biowin2_sensor.h"

#include "esphome/core/log.h"

namespace esphome {
namespace windhager_biowin2 {

static const char* const TAG = "windhager_biowin2.sensor";

bool WindhagerBiowin2Sensor::matches(const LonNvValue& value) const {
  if (this->has_nv_selector_) {
    return value.is_selector && value.selector == this->nv_selector_;
  }

  if (this->has_nv_index_ == false || value.is_selector || value.nv_index != this->nv_index_) {
    return false;
  }

  // source_node_ == 0 matches every node.
  return this->source_node_ == 0 || value.source_node == this->source_node_;
}

void WindhagerBiowin2Sensor::handle_nv_value(const LonNvValue& value) {
  if (value.payload == nullptr || value.payload_len == 0) {
    ESP_LOGW(TAG, "NV payload is empty for '%s'", this->get_name().c_str());
    return;
  }

  // SNVT_lev_cont is 2 bytes, but MESWiFi reads only one byte. Accept both.
  if (value.payload_len < 2 && this->value_type_ != NvValueType::LEV_CONT) {
    ESP_LOGW(TAG, "NV payload too short for '%s' (%u bytes)", this->get_name().c_str(),
             static_cast<unsigned>(value.payload_len));
    return;
  }

  const uint16_t raw = (static_cast<uint16_t>(value.payload[0]) << 8) | (value.payload_len >= 2 ? value.payload[1] : 0);
  const int16_t raw_signed = static_cast<int16_t>(raw);

  switch (this->value_type_) {
  case NvValueType::TEMP:
    // SNVT_temp: unsigned, (raw - 2740) / 10 °C.
    this->publish_state((static_cast<float>(raw) - 2740.0f) / 10.0f);
    break;

  case NvValueType::TEMP_P:
    // SNVT_temp_p: signed, raw / 100 °C, 32767 = invalid.
    if (raw == 0x7FFF) {
      ESP_LOGW(TAG, "Invalid SNVT_temp_p for '%s'", this->get_name().c_str());
      return;
    }
    this->publish_state(static_cast<float>(raw_signed) / 100.0f);
    break;

  case NvValueType::COUNT:
    this->publish_state(static_cast<float>(raw));
    break;

  case NvValueType::RPM:
    // SNVT_rpm: 65535 = invalid.
    if (raw == 0xFFFF) {
      ESP_LOGW(TAG, "Invalid SNVT_rpm for '%s'", this->get_name().c_str());
      return;
    }
    this->publish_state(static_cast<float>(raw));
    break;

  case NvValueType::TIME_HOUR:
    this->publish_state(static_cast<float>(raw));
    break;

  case NvValueType::MASS_KILO:
    this->publish_state(static_cast<float>(raw) / 10.0f);
    break;

  case NvValueType::LEV_PERCENT:
    // SNVT_lev_percent: signed, raw / 200 %, 32767 = invalid.
    if (raw == 0x7FFF) {
      ESP_LOGW(TAG, "Invalid SNVT_lev_percent for '%s'", this->get_name().c_str());
      return;
    }
    this->publish_state(static_cast<float>(raw_signed) / 200.0f);
    break;

  case NvValueType::LEV_CONT:
    // SNVT_lev_cont: raw / 2 % (0..200 -> 0..100 %).
    if (value.payload_len >= 2) {
      this->publish_state(static_cast<float>(raw) / 2.0f);
    } else {
      this->publish_state(static_cast<float>(value.payload[0]) / 2.0f);
    }
    break;

  case NvValueType::DISPLAY:
    ESP_LOGW(TAG, "DISPLAY is not a numeric sensor ('%s')", this->get_name().c_str());
    break;
  }
}

}  // namespace windhager_biowin2
}  // namespace esphome
