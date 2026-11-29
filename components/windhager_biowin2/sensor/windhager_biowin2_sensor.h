#pragma once

#include "esphome/components/sensor/sensor.h"

#include "../lon_frame.h"
#include "../windhager_biowin2.h"

namespace esphome {
namespace windhager_biowin2 {

/// Maps one decoded LON network variable to an ESPHome sensor.
///
/// A sensor is selected either by `nv_index` + `source_node` (NV fetch
/// response) or by `nv_selector` (broadcast/selector APDU). The YAML
/// validation enforces that exactly one of both variants is used.
class WindhagerBiowin2Sensor : public sensor::Sensor {
 public:
  void set_nv_index(uint8_t nv_index) {
    this->nv_index_ = nv_index;
    this->has_nv_index_ = true;
  }
  void set_nv_selector(uint16_t nv_selector) {
    this->nv_selector_ = nv_selector;
    this->has_nv_selector_ = true;
  }
  void set_source_node(uint8_t source_node) {
    this->source_node_ = source_node;
  }
  void set_value_type(NvValueType value_type) {
    this->value_type_ = value_type;
  }

  bool matches(const LonNvValue& value) const;
  void handle_nv_value(const LonNvValue& value);

 protected:
  bool has_nv_index_{false};
  bool has_nv_selector_{false};
  uint8_t nv_index_{0};
  uint16_t nv_selector_{0};
  uint8_t source_node_{0};
  NvValueType value_type_{NvValueType::COUNT};
};

}  // namespace windhager_biowin2
}  // namespace esphome
