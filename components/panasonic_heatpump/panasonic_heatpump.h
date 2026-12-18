#pragma once
#include <array>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <vector>
#include <tuple>
#include <string>
#include <map>
#include "esphome/core/component.h"
#include "esphome/core/defines.h"
#include "esphome/core/log.h"
#include "esphome/components/uart/uart.h"
#include "helpers.h"
#include "decode.h"
#include "commands.h"

#ifndef PANASONIC_HEATPUMP_VERSION
#define PANASONIC_HEATPUMP_VERSION "0.0.12"
#endif

#ifndef KEEP_STATE
#define KEEP_STATE 1
#endif

namespace esphome {
namespace panasonic_heatpump {
enum LoopState : uint8_t {
  READ_RESPONSE,
  PUBLISH_SENSOR,
  PUBLISH_BINARY_SENSOR,
  PUBLISH_TEXT_SENSOR,
  PUBLISH_NUMBER,
  PUBLISH_SELECT,
  PUBLISH_SWITCH,
  PUBLISH_CLIMATE,
  PUBLISH_WATER_HEATER,
  PUBLISH_EXTRA_SENSOR,
  SEND_REQUEST,
  RESTART_LOOP,
};

enum RequestType : uint8_t {
  NONE,
  COMMAND,
  INITIAL,
  POLLING,
  POLLING_EXTRA,
};

enum ResponseType : uint8_t {
  UNKNOWN,
  STANDARD,
  EXTRA,
  OPTIONAL_PCB,
};

class PanasonicHeatpumpEntity {
 public:
  virtual void set_id(const int id) {
    id_ = id;
  }
  virtual void publish_new_state(const std::vector<uint8_t>& data) = 0;

 protected:
  int id_{-1};
  int keep_state_{0};
};

class PanasonicHeatpumpComponent : public PollingComponent, public uart::UARTDevice {
 public:
  PanasonicHeatpumpComponent() = default;
  // base class functions
  float get_setup_priority() const override {
    return setup_priority::DATA;
  }
  void dump_config() override;
  void setup() override;
  void update() override;
  void loop() override;
  // option functions
  void set_uart_client(uart::UARTComponent* uart) {
    this->uart_client_ = uart;
  }
  void set_uart_client_timeout(uint32_t timeout_ms) {
    this->uart_client_timeout_ = timeout_ms;
  }
  void set_request_send_interval(uint32_t interval_ms) {
    this->request_send_interval_ = interval_ms;
  }
  void set_log_uart_msg(bool active) {
    this->log_uart_msg_ = active;
  }
  void set_report_unsupported_values(bool active) {
    this->report_unsupported_values_ = active;
  }
  bool get_report_unsupported_values() const {
    return this->report_unsupported_values_;
  }
  void set_emulate_optional_pcb(bool active) {
    this->emulate_optional_pcb_ = active;
  }
  bool get_emulate_optional_pcb() const {
    return this->emulate_optional_pcb_;
  }
  void set_optional_pcb_send_interval(uint32_t interval_ms) {
    this->optional_pcb_send_interval_ = interval_ms;
  }
  // functions to use in esphome lambda
  int get_response_byte(const int index);
  int get_extra_response_byte(const int index);
  // command functions
  void set_command_high_nibble(const uint8_t value, const uint8_t index);
  void set_command_low_nibble(const uint8_t value, const uint8_t index);
  void set_command_byte(const uint8_t value, const uint8_t index);
  void set_command_curve(const uint8_t value, const uint8_t index);
  // optional pcb command functions
  void set_demand_control(uint8_t percent);
  void set_demand_control_step(uint8_t step);
  void set_sg_ready_mode(uint8_t mode);
  void set_buffer_temp(float temp);
  void set_z1_room_temp(float temp);
  // entity functions
  void add_binary_sensor(PanasonicHeatpumpEntity* binary_sensor) {
    binary_sensors_.push_back(binary_sensor);
  }
  void add_climate(PanasonicHeatpumpEntity* climate) {
    climates_.push_back(climate);
  }
  void add_water_heater(PanasonicHeatpumpEntity* water_heater) {
    water_heaters_.push_back(water_heater);
  }
  void add_number(PanasonicHeatpumpEntity* number) {
    numbers_.push_back(number);
  }
  void add_select(PanasonicHeatpumpEntity* select) {
    selects_.push_back(select);
  }
  void add_sensor(PanasonicHeatpumpEntity* sensor) {
    sensors_.push_back(sensor);
  }
  void add_switch(PanasonicHeatpumpEntity* switch_) {
    switches_.push_back(switch_);
  }
  void add_text_sensor(PanasonicHeatpumpEntity* text_sensor) {
    text_sensors_.push_back(text_sensor);
  }
  void add_extra_sensor(PanasonicHeatpumpEntity* sensor) {
    extra_sensors_.push_back(sensor);
  }
  bool get_uart_client_timeout_exceeded() const {
    return this->uart_client_ != nullptr && this->uart_client_timeout_ >= 100 &&
           millis() - this->last_client_request_time_.load(std::memory_order_relaxed) > this->uart_client_timeout_;
  }

 protected:
  // options variables
  bool log_uart_msg_{false};
  bool report_unsupported_values_{false};
  bool emulate_optional_pcb_{false};
  std::atomic<uint32_t> last_client_request_time_{0};
  std::atomic<bool> heatpump_uart_receiving_{false};
  uint32_t uart_client_timeout_{10000};                      // 10 sec
  static const uint32_t DEFAULT_REQUEST_SEND_INTERVAL{250};  // 250 ms
  uint32_t request_send_interval_{DEFAULT_REQUEST_SEND_INTERVAL};
  uint32_t request_send_time_{5000};  // 5 sec --> default is 5 sec so first request is not sent too fast after startup
  static const size_t HEADER_SIZE = 4;

  // uart message variables, process in main loop
  TaskHandle_t uart_task_handle_{nullptr};
  TaskHandle_t uart_client_task_handle_{nullptr};
  QueueHandle_t response_queue_handle_{nullptr};
  QueueHandle_t request_queue_handle_{nullptr};
  SemaphoreHandle_t uart_client_access_mutex_{nullptr};
  uart::UARTComponent* uart_client_{nullptr};
  std::vector<uint8_t> heatpump_default_message_;
  std::vector<uint8_t> heatpump_extra_message_;
  std::vector<uint8_t> command_message_;
  static const uint32_t DEFAULT_OPTIONAL_PCB_SEND_INTERVAL{1000};  // 1000 ms
  uint32_t optional_pcb_send_interval_{DEFAULT_OPTIONAL_PCB_SEND_INTERVAL};
  uint32_t last_optional_pcb_ms_{0};
  std::array<uint8_t, OPTIONAL_MESSAGE_SIZE - 1> optional_pcb_data_{{
      0xF1,  // Byte 0: Header
      0x11,  // Byte 1: Length (17 + 3 = 20 bytes total)
      0x01,  // Byte 2: Header
      0x50,  // Byte 3: Optional PCB command ID
      0x00,  // Byte 4: Pump / mixing valve ack
      0x00,  // Byte 5: Alarm ack
      0x40,  // Byte 6: Status/Control bits (0x40 = normal operation; bits 4-5 control SG Ready)
      0xFF,  // Byte 7: Pool temp (0xFF = not connected)
      0xFF,  // Byte 8: Buffer temp (0xFF = not connected)
      0xE5,  // Byte 9: Fixed byte
      0xFF,  // Byte 10: Z1 Room temp (0xFF = not connected)
      0xFF,  // Byte 11: Z2 Room temp (0xFF = not connected)
      0x00,  // Byte 12: Fixed 0 byte
      0xFF,  // Byte 13: Solar temp (0xFF = not connected)
      0xEB,  // Byte 14: Demand Control (0xEB = 100%; 0x2B = minimum)
      0xFF,  // Byte 15: Z2 Water temp (0xFF = not connected)
      0xFF,  // Byte 16: Z1 Water temp (0xFF = not connected)
      0x00,  // Byte 17: Fixed 0 byte
      0x00,  // Byte 18: Fixed 0 byte
  }};
  LoopState loop_state_{LoopState::RESTART_LOOP};

  // entity vectors
  std::vector<PanasonicHeatpumpEntity*> binary_sensors_;
  std::vector<PanasonicHeatpumpEntity*> climates_;
  std::vector<PanasonicHeatpumpEntity*> water_heaters_;
  std::vector<PanasonicHeatpumpEntity*> numbers_;
  std::vector<PanasonicHeatpumpEntity*> selects_;
  std::vector<PanasonicHeatpumpEntity*> sensors_;
  std::vector<PanasonicHeatpumpEntity*> switches_;
  std::vector<PanasonicHeatpumpEntity*> text_sensors_;
  std::vector<PanasonicHeatpumpEntity*> extra_sensors_;

  // uart message functions
  static void uart_task(void* pvParameters);
  static void uart_client_task(void* pvParameters);
  bool receive_from_uart(uart::UARTComponent* src, std::vector<uint8_t>& buffer);

  void send_request();
  void send_optional_pcb_request();
  void queue_request(const std::vector<uint8_t>& message);
  ResponseType read_response();
  static bool check_response_length(const std::vector<uint8_t>& message);
  static bool verify_message_header(const std::vector<uint8_t>& message, bool reading_succeeded);
  static bool verify_message_checksum(const std::vector<uint8_t>& message);

  template <size_t N>
  static std::vector<uint8_t> build_message(const uint8_t (&msg)[N]) {
    return std::vector<uint8_t>(msg, msg + N);
  }
};
}  // namespace panasonic_heatpump
}  // namespace esphome
