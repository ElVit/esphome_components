#include "panasonic_heatpump_text_sensor.h"

namespace esphome {
namespace panasonic_heatpump {
static const char* const TAG = "panasonic_heatpump.text_sensor";

void PanasonicHeatpumpTextSensor::dump_config() {
  LOG_TEXT_SENSOR("", "Panasonic Heatpump Text Sensor", this);
  delay(10);
}

void PanasonicHeatpumpTextSensor::publish_new_state(const std::vector<uint8_t>& data) {
  if (data.empty())
    return;

  std::string new_state;
  switch (this->id_) {
  case TextSensorIds::CONF_TOP4:
    new_state =
        PanasonicDecode::getTextState(PanasonicDecode::OperationMode, PanasonicDecode::getOperationMode(data[6]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP17:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::PowerfulMode, PanasonicDecode::getBit2and1and0(data[7]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP18:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::QuietMode, PanasonicDecode::getBit5and4and3(data[7]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP19:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::HolidayState, PanasonicDecode::getBit5and4(data[5]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP20:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::ThreeWayValve, PanasonicDecode::getBit1and0(data[111]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP44:
    new_state = PanasonicDecode::getErrorInfo(data[113], data[114]);
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP58:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::BlockedFree, PanasonicDecode::getBit3and2(data[9]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP59:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::BlockedFree, PanasonicDecode::getBit1and0(data[9]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP76:
    new_state =
        PanasonicDecode::getTextState(PanasonicDecode::WaterTempControl, PanasonicDecode::getBit1and0(data[28]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP81:
    new_state =
        PanasonicDecode::getTextState(PanasonicDecode::WaterTempControl, PanasonicDecode::getBit3and2(data[28]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP92:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::ModelNames, PanasonicDecode::getModel(data, 129));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP94:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::ZoneState, PanasonicDecode::getBit7and6(data[6]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP101:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::SolarMode, PanasonicDecode::getBit5and4(data[24]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP106:
    new_state =
        PanasonicDecode::getTextState(PanasonicDecode::PumpFlowRateMode, PanasonicDecode::getBit5and4(data[29]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP107:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::LiquidType, PanasonicDecode::getBit7(data[20]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP111:
    new_state =
        PanasonicDecode::getTextState(PanasonicDecode::ZoneSensorType, PanasonicDecode::getLowNibbleMinus1(data[22]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP112:
    new_state =
        PanasonicDecode::getTextState(PanasonicDecode::ZoneSensorType, PanasonicDecode::getHighNibbleMinus1(data[22]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP114:
    new_state =
        PanasonicDecode::getTextState(PanasonicDecode::ExtPadHeaterType, PanasonicDecode::getBit5and4(data[25]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP125:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::TwoWayValve, PanasonicDecode::getBit3and2(data[116]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP126:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::ThreeWayValve, PanasonicDecode::getBit1and0(data[116]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP130:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::BivalentMode, PanasonicDecode::getBit3and2(data[26]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP139:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::HeatingControl, PanasonicDecode::getBit3and2(data[30]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP140:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::SmartDHW, PanasonicDecode::getBit7and6(data[24]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP141:
    new_state =
        PanasonicDecode::getTextState(PanasonicDecode::QuietModePriority, PanasonicDecode::getBit5and4(data[11]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP143:
    new_state =
        PanasonicDecode::getTextState(PanasonicDecode::DHWSensorSelection, PanasonicDecode::getBit1and0(data[11]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP145:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::DHWCapacityMode, PanasonicDecode::getBit5and4(data[9]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP148:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::DHWHeaterType, PanasonicDecode::getBit1and0(data[25]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP162:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::HeatCoolSwitch, PanasonicDecode::getBit3and2(data[110]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP180:
    new_state =
        PanasonicDecode::getTextState(PanasonicDecode::BivalentOperatingMode, PanasonicDecode::getBit5and4(data[27]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP182:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::ExtraPumpUse, PanasonicDecode::getBit1and0(data[31]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP183:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::ExtraPumpMode, PanasonicDecode::getBit3and2(data[31]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  case TextSensorIds::CONF_TOP198:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::HeatPumpType, PanasonicDecode::getByteMinus1(data[192]));
    if (this->has_state() && this->get_state() == new_state)
      return;
    break;
  default:
    return;
  };

  if (new_state == "UNDEFINED") {
    if (this->has_state() && this->get_state() == "unknown")
      return;
    this->publish_state("unknown");
    return;
  }

  this->publish_state(new_state);
}
}  // namespace panasonic_heatpump
}  // namespace esphome
