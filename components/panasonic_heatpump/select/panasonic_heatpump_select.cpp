#include "panasonic_heatpump_select.h"

namespace esphome {
namespace panasonic_heatpump {
static const char* const TAG = "panasonic_heatpump.select";

void PanasonicHeatpumpSelect::dump_config() {
  LOG_SELECT("", "Panasonic Heatpump Select", this);
  delay(10);
}

void PanasonicHeatpumpSelect::control(const std::string& value) {
  auto optIndex = this->index_of(value);
  if (!optIndex.has_value())
    return;
  size_t index = optIndex.value();

  switch (this->id_) {
  case SelectIds::CONF_SET2:
    this->parent_->set_command_byte(PanasonicCommand::setPlus1Multiply16(index), 5);
    break;
  case SelectIds::CONF_SET3:
    this->parent_->set_command_byte(PanasonicCommand::setPlus1Multiply8(index), 7);
    break;
  case SelectIds::CONF_SET4:
    this->parent_->set_command_byte(PanasonicCommand::setPlus1(index), 7);
    break;
  case SelectIds::CONF_SET9:
    this->parent_->set_command_byte(PanasonicCommand::setOperationMode(index), 6);
    break;
  case SelectIds::CONF_SET17:
    this->parent_->set_command_byte(PanasonicCommand::setPlus1Multiply64(index), 6);
    break;
  case SelectIds::CONF_SET26:
    this->parent_->set_command_byte(PanasonicCommand::setPlus1Multiply16(index), 25);
    break;
  case SelectIds::CONF_SET35:
    this->parent_->set_command_byte(PanasonicCommand::setPlus1Multiply4(index), 26);
    break;
  case SelectIds::CONF_SET39:
    this->parent_->set_command_byte(PanasonicCommand::setPlus1Multiply4(index), 30);
    break;
  case SelectIds::CONF_SET40:
    this->parent_->set_command_byte(PanasonicCommand::setPlus1Multiply64(index), 24);
    break;
  case SelectIds::CONF_SET41:
    this->parent_->set_command_byte(PanasonicCommand::setPlus1Multiply16(index), 11);
    break;
  case SelectIds::CONF_SET42:
    this->parent_->set_command_byte(PanasonicCommand::setPlus1Multiply16(index), 29);
    break;
  case SelectIds::CONF_SET43:
    this->parent_->set_command_byte(PanasonicCommand::setPlus1(index), 11);
    break;
  case SelectIds::CONF_SET44:
    this->parent_->set_command_byte(PanasonicCommand::setPlus1Multiply4(index), 9);
    break;
  case SelectIds::CONF_SET45:
    this->parent_->set_command_byte(PanasonicCommand::setPlus1(index), 9);
    break;
  default:
    return;
  };

  this->publish_state(value);
  this->keep_state_ = KEEP_STATE;
}

void PanasonicHeatpumpSelect::publish_new_state(const std::vector<uint8_t>& data) {
  if (this->keep_state_ > 0) {
    this->keep_state_--;
    return;
  }
  if (data.empty())
    return;

  std::string new_state;
  switch (this->id_) {
  case SelectIds::CONF_SET2:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::HolidayState, PanasonicDecode::getBit3and4(data[5]));
    if (this->has_state() && this->current_option() == new_state)
      return;
    break;
  case SelectIds::CONF_SET3:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::QuietMode, PanasonicDecode::getBit3and4and5(data[7]));
    if (this->has_state() && this->current_option() == new_state)
      return;
    break;
  case SelectIds::CONF_SET4:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::PowerfulMode, PanasonicDecode::getBit6and7and8(data[7]));
    if (this->has_state() && this->current_option() == new_state)
      return;
    break;
  case SelectIds::CONF_SET9:
    new_state =
        PanasonicDecode::getTextState(PanasonicDecode::OperationMode, PanasonicDecode::getOperationMode(data[6]));
    if (this->has_state() && this->current_option() == new_state)
      return;
    break;
  case SelectIds::CONF_SET17:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::ZoneState, PanasonicDecode::getBit1and2(data[6]));
    if (this->has_state() && this->current_option() == new_state)
      return;
    break;
  case SelectIds::CONF_SET26:
    new_state =
        PanasonicDecode::getTextState(PanasonicDecode::ExtPadHeaterType, PanasonicDecode::getBit3and4(data[25]));
    if (this->has_state() && this->current_option() == new_state)
      return;
    break;
  case SelectIds::CONF_SET35:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::BivalentMode, PanasonicDecode::getBit5and6(data[26]));
    if (this->has_state() && this->current_option() == new_state)
      return;
    break;
  case SelectIds::CONF_SET39:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::HeatingControl, PanasonicDecode::getBit5and6(data[30]));
    if (this->has_state() && this->current_option() == new_state)
      return;
    break;
  case SelectIds::CONF_SET40:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::SmartDHW, PanasonicDecode::getBit1and2(data[24]));
    if (this->has_state() && this->current_option() == new_state)
      return;
    break;
  case SelectIds::CONF_SET41:
    new_state =
        PanasonicDecode::getTextState(PanasonicDecode::QuietModePriority, PanasonicDecode::getBit3and4(data[11]));
    if (this->has_state() && this->current_option() == new_state)
      return;
    break;
  case SelectIds::CONF_SET42:
    new_state =
        PanasonicDecode::getTextState(PanasonicDecode::PumpFlowRateMode, PanasonicDecode::getBit3and4(data[29]));
    if (this->has_state() && this->current_option() == new_state)
      return;
    break;
  case SelectIds::CONF_SET43:
    new_state =
        PanasonicDecode::getTextState(PanasonicDecode::DHWSensorSelection, PanasonicDecode::getBit7and8(data[11]));
    if (this->has_state() && this->current_option() == new_state)
      return;
    break;
  case SelectIds::CONF_SET44:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::BlockedFree, PanasonicDecode::getBit5and6(data[9]));
    if (this->has_state() && this->current_option() == new_state)
      return;
    break;
  case SelectIds::CONF_SET45:
    new_state = PanasonicDecode::getTextState(PanasonicDecode::BlockedFree, PanasonicDecode::getBit7and8(data[9]));
    if (this->has_state() && this->current_option() == new_state)
      return;
    break;
  default:
    return;
  };

  // An unset field decodes to UNDEFINED, which is not a valid select option.
  // Publishing it would log "Invalid option UNDEFINED" and clear the UI state.
  if (new_state == "UNDEFINED")
    return;

  this->publish_state(new_state);
}
}  // namespace panasonic_heatpump
}  // namespace esphome
