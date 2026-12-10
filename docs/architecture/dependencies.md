# Dependencies

## Runtime (compiled into firmware)

| Dependency | Source | Notes |
| --- | --- | --- |
| ESPHome core | user's ESPHome installation | Components use `esphome/core/component.h`, `log.h`, `defines.h` |
| `uart` component | ESPHome | Declared as `DEPENDENCIES = ["uart"]` |
| ESP-IDF | shipped with ESPHome | Required by `panasonic_heatpump` (FreeRTOS threads, semaphores) |
| `sensor`, `binary_sensor`, `text_sensor`, `number`, `select`, `switch`, `climate`, `water_heater`, `button` | ESPHome | Only included when the user configures `USE_*` features |

`maidesite_desk` also supports the Arduino framework and ESP8266.

## Development and CI

| Tool | Purpose | Version policy |
| --- | --- | --- |
| Python | test runner, schema tests | 3.12 in CI; ESPHome >= 2026.7 requires >= 3.12 |
| pytest + pytest-cov + pytest-timeout | unit and integration tests | `tests/requirements.txt` |
| ESPHome | config validation, firmware builds | latest in CI (`pip install --upgrade esphome`) |
| clang-format | C++ formatting gate | distro package in CI, style from `.clang-format` |
| black, flake8 | Python formatting and fatal lint | latest in CI; config in `.flake8` |

Local setup: `pip install -r tests/requirements.txt`. CI additionally installs
`black`, `flake8`, `pylint` and the latest ESPHome.

## Hardware and protocol references

| Reference | What it provides |
| --- | --- |
| [HeishaMon](https://github.com/heishamon/HeishaMon) | Upstream Panasonic protocol implementation: TOP/SET IDs, offsets, scaling, models |
| [HeishaMon MQTT topics](https://github.com/heishamon/HeishaMon/blob/main/MQTT-Topics.md) | Topic naming and numbering reference |
| Panasonic CN-CNT service port | Physical interface, 5 V UART, needs level shifting (ADUM1201) |
| CZ-TAW1 | Panasonic cloud module; optional UART pass-through via `uart_client_id` |

## Deliberately not used

- No external memory or vector database. Project knowledge lives in Git (ADR-004).
- No MQTT bridge: the target is native ESPHome entities, not HeishaMon parity in
  transport.
