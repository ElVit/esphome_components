"""
Source-level regression tests for the panasonic_heatpump C++ component.

The ``set_command_*`` setters read from ``heatpump_default_message_``, which is
empty until the first response frame has been received. They also write into
``command_message_``, which is shorter than the response frame. These tests make
sure every setter checks both the vector and the index bound before accessing
it, so the guards cannot be dropped accidentally.
"""

import os
import re

import pytest

COMPONENT_PATH = os.path.join(
    os.path.dirname(__file__), "..", "..", "components", "panasonic_heatpump"
)
CPP_PATH = os.path.join(COMPONENT_PATH, "panasonic_heatpump.cpp")
SENSOR_HEADER_PATH = os.path.join(
    COMPONENT_PATH, "sensor", "panasonic_heatpump_sensor.h"
)
SENSOR_CPP_PATH = os.path.join(
    COMPONENT_PATH, "sensor", "panasonic_heatpump_sensor.cpp"
)
TEXT_SENSOR_CPP_PATH = os.path.join(
    COMPONENT_PATH, "text_sensor", "panasonic_heatpump_text_sensor.cpp"
)
SELECT_CPP_PATH = os.path.join(
    COMPONENT_PATH, "select", "panasonic_heatpump_select.cpp"
)
NUMBER_CPP_PATH = os.path.join(
    COMPONENT_PATH, "number", "panasonic_heatpump_number.cpp"
)
CLIMATE_CPP_PATH = os.path.join(
    COMPONENT_PATH, "climate", "panasonic_heatpump_climate.cpp"
)
WATER_HEATER_CPP_PATH = os.path.join(
    COMPONENT_PATH, "water_heater", "panasonic_heatpump_water_heater.cpp"
)
BASE_HEADER_PATH = os.path.join(COMPONENT_PATH, "panasonic_heatpump.h")

SETTERS = [
    "set_command_high_nibble",
    "set_command_low_nibble",
    "set_command_byte",
    "set_command_curve",
]

GUARD_PATTERN = re.compile(
    r"this->heatpump_default_message_\.empty\(\)\s*\|\|\s*"
    r"this->heatpump_default_message_\.size\(\)\s*<=\s*index"
)

COMMAND_GUARD_PATTERN = re.compile(r"index\s*>=\s*DATA_MESSAGE_SIZE\s*-\s*1")


def _read_source():
    with open(CPP_PATH, encoding="utf-8") as cpp_file:
        return cpp_file.read()


def _function_body(source, setter):
    """Return the body of ``PanasonicHeatpumpComponent::<setter>``."""
    signature = f"void PanasonicHeatpumpComponent::{setter}("
    start = source.index(signature)
    return _body_after(source, start)


def _body_after(source, start):
    """Return the brace-delimited body that starts at or after ``start``."""
    body_start = source.index("{", start)

    depth = 0
    for index in range(body_start, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                body_end = index + 1
                return source[body_start:body_end]

    raise AssertionError(f"Unterminated function body at offset {start}")


@pytest.mark.parametrize("setter", SETTERS)
def test_setter_guards_default_message(setter):
    """Each setter must reject missing/too short default messages."""
    body = _function_body(_read_source(), setter)

    guard = GUARD_PATTERN.search(body)
    assert guard is not None, f"{setter} is missing the heatpump_default_message_ guard"
    guard_end = guard.end()
    assert "return;" in body[guard_end:], f"{setter} guard does not return early"

    first_access = body.find("heatpump_default_message_[")
    assert (
        first_access == -1 or guard.start() < first_access
    ), f"{setter} accesses heatpump_default_message_ before the guard"


@pytest.mark.parametrize("setter", SETTERS)
def test_setter_guards_command_frame_index(setter):
    """Each setter must reject indices that fall outside the command frame.

    ``command_message_`` is ``DATA_MESSAGE_SIZE`` bytes long and its last byte is
    the checksum, so a valid index must stay below ``DATA_MESSAGE_SIZE - 1``.
    """
    body = _function_body(_read_source(), setter)

    guard = COMMAND_GUARD_PATTERN.search(body)
    assert guard is not None, f"{setter} is missing the command frame index guard"
    assert (
        "return;" in body[guard.end() :]
    ), f"{setter} command frame guard does not return early"

    first_write = body.find("command_message_[")
    assert (
        first_write == -1 or guard.start() < first_write
    ), f"{setter} writes command_message_ before the command frame guard"


def test_curve_reads_fixed_indices_only_after_guard():
    """set_command_curve reads fixed curve indices and must be guarded first."""
    body = _function_body(_read_source(), "set_command_curve")

    guard = GUARD_PATTERN.search(body)
    assert guard is not None

    for index in (75, 78, 86, 93):
        access = body.find(f"heatpump_default_message_[{index}]")
        assert access == -1 or guard.start() < access


SENSOR_ID_PATTERN = re.compile(r"CONF_(?:TOP|XTOP)\d+")


def _read_file(path):
    with open(path, encoding="utf-8") as file:
        return file.read()


def test_sensor_unsupported_detection_covers_every_sensor():
    """Every sensor ID must have an out-of-range mapping for unsupported fields."""
    header = _read_file(SENSOR_HEADER_PATH)
    enum_body = _body_after(header, header.index("enum SensorIds"))
    declared = set(SENSOR_ID_PATTERN.findall(enum_body))

    cpp = _read_file(SENSOR_CPP_PATH)
    body = _body_after(cpp, cpp.index("bool PanasonicHeatpumpSensor::is_unsupported_"))
    handled = set(SENSOR_ID_PATTERN.findall(body))

    assert declared == handled


def test_optional_water_sensors_detect_minus_78():
    """Optional zone/buffer/solar/pool sensors report 0x32 (-78 °C) when absent."""
    cpp = _read_file(SENSOR_CPP_PATH)
    body = _body_after(cpp, cpp.index("bool PanasonicHeatpumpSensor::is_unsupported_"))

    start = body.index("case SensorIds::CONF_TOP36:")
    end = body.index("return is_near(value, -128.0f) || is_near(value, -78.0f);", start)
    group = body[start:end]

    for sensor_id in (
        "CONF_TOP36",
        "CONF_TOP37",
        "CONF_TOP46",
        "CONF_TOP47",
        "CONF_TOP48",
    ):
        assert f"SensorIds::{sensor_id}" in group


def test_sensor_publish_uses_unsupported_detection():
    """Sensors must publish an unknown state for unsupported fields."""
    cpp = _read_file(SENSOR_CPP_PATH)
    body = _body_after(
        cpp, cpp.index("void PanasonicHeatpumpSensor::publish_new_state(")
    )

    assert "!this->parent_->get_report_unsupported_values()" in body
    assert "is_unsupported_(new_state)" in body
    assert "publish_state(NAN)" in body


def test_text_sensor_maps_undefined_to_unknown():
    """Text sensors must always publish ``unknown`` instead of ``UNDEFINED``."""
    cpp = _read_file(TEXT_SENSOR_CPP_PATH)
    body = _body_after(
        cpp, cpp.index("void PanasonicHeatpumpTextSensor::publish_new_state(")
    )

    assert "get_report_unsupported_values()" not in body
    assert 'new_state == "UNDEFINED"' in body
    assert 'publish_state("unknown")' in body


def test_select_skips_undefined_option():
    """Selects must not publish UNDEFINED as an option."""
    cpp = _read_file(SELECT_CPP_PATH)
    body = _body_after(
        cpp, cpp.index("void PanasonicHeatpumpSelect::publish_new_state(")
    )

    assert 'new_state == "UNDEFINED"' in body
    assert "publish_state(new_state)" in body


def test_unknown_helpers_are_shared():
    """ADR-006: the sentinel detection lives in one place and knows both values."""
    header = _read_file(BASE_HEADER_PATH)

    for signature in (
        "inline bool is_unsupported_temperature(",
        "inline float checked_temperature(",
        "inline bool same_temperature(",
    ):
        assert signature in header, f"missing shared helper {signature}"

    helpers = _body_after(
        header, header.index("inline bool is_unsupported_temperature(")
    )
    assert "std::fabs(value + 128.0f)" in helpers
    assert "std::fabs(value + 78.0f)" in helpers


def test_number_keeps_last_state_for_unsupported_values():
    """A number has no unknown state, so a sentinel must not reach publish_state."""
    cpp = _read_file(NUMBER_CPP_PATH)
    body = _body_after(
        cpp, cpp.index("void PanasonicHeatpumpNumber::publish_new_state(")
    )

    guard = body.index("is_unsupported_temperature(new_state)")
    assert "get_report_unsupported_values()" in body[:guard]
    assert "return;" in body[guard:]
    assert guard < body.index("this->publish_state(new_state);")


def test_climate_sanitizes_every_temperature():
    """Climate targets and current temperatures must pass the ADR-006 filter."""
    cpp = _read_file(CLIMATE_CPP_PATH)
    body = _body_after(
        cpp, cpp.index("void PanasonicHeatpumpClimate::publish_new_state(")
    )

    assert "get_report_unsupported_values()" in body
    # every decoded temperature must pass through the filter
    assert body.count("checked_temperature(") == body.count("getByteMinus128(")
    # two single-point comparisons plus three two-point comparisons
    assert body.count("same_temperature(") == 5


def test_water_heater_sanitizes_every_temperature():
    """Water heater target and current temperature must pass the ADR-006 filter."""
    cpp = _read_file(WATER_HEATER_CPP_PATH)
    body = _body_after(
        cpp, cpp.index("void PanasonicHeatpumpWaterHeater::publish_new_state(")
    )

    assert "get_report_unsupported_values()" in body
    assert body.count("checked_temperature(") == body.count("getByteMinus128(")
    assert body.count("same_temperature(") == 2
