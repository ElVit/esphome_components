# Components

## panasonic_heatpump

Path: `components/panasonic_heatpump/`

Controls a Panasonic Aquarea heat pump over the CN-CNT service port, the same
physical protocol HeishaMon uses. Frames are 203 bytes at 9600 baud, 8 data bits,
even parity, 1 stop bit.

### Configuration

| Option | Default | Meaning |
| --- | --- | --- |
| `uart_client_id` | — | Optional second UART used as a pass-through (CZ-TAW1 proxy) |
| `uart_client_timeout` | `10000ms` | Timeout for the pass-through UART |
| `request_send_interval` | `250ms` | Delay between queued SET commands |
| `log_uart_msg` | `false` | Hex dump of raw frames |
| `report_unsupported_values` | `false` | Publish fields with unknown/unsupported values instead of skipping them |
| `update_interval` | `3s` | Polling interval inherited from `PollingComponent` |

Validation rejects ESP8266 and the Arduino framework and points users to the
`heatpump/arduino` branch (ADR-001). UART settings are enforced by
`final_validate_device_schema`.

### Code map

| File | Responsibility |
| --- | --- |
| `__init__.py` | Schema, ESP32/IDF guard, UART validation, code generation |
| `panasonic_heatpump.h/.cpp` | Component class, loop state machine, threads, mutex, command queue |
| `decode.h/.cpp` | Byte/bit transform helpers, enum tables, model table (`NUMBER_OF_MODELS`, `KnownModels`) |
| `commands.h/.cpp` | SET command encoding |
| `helpers.h/.cpp` | Small shared utilities |
| `sensor/`, `binary_sensor/`, `text_sensor/`, `number/`, `select/`, `switch/`, `climate/`, `water_heater/` | Entity adapters |

### Entity model

Every entity registers with a protocol ID. On each poll the component decodes
one frame and calls `publish_new_state()` on all registered entities. Writable
entities also map a user value to SET bytes through `commands.cpp`. Adding an
entity touches schema + adapter + decode/command + tests + example YAML; use the
`panasonic-heatpump-entities` skill for the exact checklist.

### Protocol sources

HeishaMon is the reference for IDs, offsets and scaling (ADR-002). The component
IDs must stay aligned with HeishaMon numbering; `panasonic-heishamon-sync`
describes the comparison and the decode sheet workflow.

## maidesite_desk

Path: `components/maidesite_desk/`

Controls a Maidesite standing desk over UART at 9600 baud.

### Configuration

| Option | Default | Meaning |
| --- | --- | --- |
| `log_uart_msg` | `false` | Hex dump of raw frames |

No platform restriction: works with ESP-IDF and Arduino, ESP32 and ESP8266.

### Entities

| Platform | Entities |
| --- | --- |
| `sensor` | `unit`, `height_abs`, `height_pct`, `height_min`, `height_max`, and four memory positions |
| `button` | `unit`, `step_up`, `step_down`, `stop`, `goto_max`, `goto_min`, four `goto_m*`, four `save_m*` |
| `number` | `height_abs`, `height_pct` |

### Code map

`maidesite_desk.h/.cpp` holds the request/response parser and the public
action methods usable from lambdas (`request_*`, `step_up`, `goto_height`, ...).
Platform adapters in `sensor/`, `button/`, `number/` are thin wrappers.

## Shared conventions

- Public C++ methods used in lambdas are documented in the class header.
- Python schemas use constants for option names (`CONF_*`).
- Components are `MULTICONF = True` and declare `DEPENDENCIES = ["uart"]`.
- Code owners: `@elvit`.
