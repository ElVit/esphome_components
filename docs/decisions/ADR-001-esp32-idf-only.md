# ADR-001: ESP32 + ESP-IDF only for `panasonic_heatpump`

## Status
Accepted

## Context

The CN-CNT handshake is time-sensitive: the heat pump expects a request roughly
every 250 ms and answers with a 203-byte frame. The component therefore needs a
dedicated FreeRTOS thread and a mutex to protect shared UART access, especially
when `uart_client_id` forwards frames to a CZ-TAW1.

ESPHome's ESP8266 toolchain and the Arduino framework do not provide the same
threading primitives, and the Arduino loop cannot guarantee the timing.

## Decision

`panasonic_heatpump` requires ESP32 and the ESP-IDF framework. `__init__.py`
validates this in `require_esp32_idf` and fails configuration with an
explanatory error that points to the `heatpump/arduino` branch.

The ESP8266/Arduino variant remains available on the `heatpump/arduino` branch
as a legacy target and is not developed on `main`.

## Consequences

- Timing and thread safety can rely on ESP-IDF APIs (`xSemaphoreTake`,
  `xTaskCreate`).
- Users on ESP8266 or Arduino must pin the legacy branch and forgo current fixes.
- New code must not introduce Arduino-only APIs; CI builds only ESP-IDF targets.
- The guard must stay in the config schema so the failure appears at validation
  time, not as a compiler error.
