#pragma once

#include <cstddef>
#include <cstdint>

namespace esphome {
namespace windhager_biowin2 {

/// Maximum payload size of a LON frame. The LON stack in the BIOWIN 2 uses
/// short frames, but 255 bytes keeps the buffer future-proof.
static constexpr size_t LON_MAX_FRAME_BYTES = 255;

/// One raw LON frame as captured by the RMT receiver.
struct LonFrame {
  uint8_t data[LON_MAX_FRAME_BYTES]{};
  uint8_t length{0};
  uint16_t bit_count{0};
  uint16_t bit_duration_us{0};
  uint8_t error_code{0};
};

/// Decoded network-variable value from a LON frame.
///
/// `selector` is set for broadcast/selector APDUs (PDU format 3), while
/// `nv_index`/`source_node` are set for NV fetch responses (PDU format 1).
struct LonNvValue {
  uint8_t source_node{0};
  uint8_t nv_index{0};
  uint16_t selector{0};
  bool is_selector{false};
  const uint8_t* payload{nullptr};
  uint8_t payload_len{0};
};

enum LonParseResult : uint8_t {
  LON_PARSE_NONE = 0,
  LON_PARSE_NV = 1,
  LON_PARSE_SELECTOR = 2,
};

/// SNVT-style value types used by the Windhager network variables.
enum class NvValueType : uint8_t {
  TEMP = 0,
  TEMP_P,
  COUNT,
  RPM,
  TIME_HOUR,
  MASS_KILO,
  LEV_PERCENT,
  LEV_CONT,
  DISPLAY,
};

/// CRC16-CCITT (initial value 0xFFFF, final XOR 0xFFFF) used by the
/// Windhager LON frames.
uint16_t lon_crc16(const uint8_t* data, size_t length);

/// Returns true if the frame is long enough and its trailing CRC matches.
bool lon_frame_crc_ok(const LonFrame& frame);

/// Parses a LON frame and extracts a network-variable value.
///
/// TODO: Port the NPDU/APDU parsing from MESWiFi (`lon_parse`). The current
/// implementation is a stub that only validates the CRC and always returns
/// LON_PARSE_NONE.
LonParseResult lon_parse_frame(const LonFrame& frame, LonNvValue* out);

}  // namespace windhager_biowin2
}  // namespace esphome
