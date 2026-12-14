# Panasonic Heat Pump — Component Details

Path: `components/panasonic_heatpump/`

Controls a Panasonic Aquarea heat pump over the CN-CNT service port, the same
physical protocol HeishaMon uses. Frames are 203 bytes at 9600 baud, 8 data bits,
even parity, 1 stop bit. The frame layout, checksum rules and SET index
conventions are documented in `docs/panasonic/protocol.md`.

### Configuration

| Option | Default | Meaning |
| --- | --- | --- |
| `uart_client_id` | — | Optional second UART used as a pass-through (CZ-TAW1 proxy) |
| `uart_client_timeout` | `10000ms` | Timeout for the pass-through UART |
| `request_send_interval` | `250ms` | Delay between queued SET commands |
| `log_uart_msg` | `false` | Hex dump of raw frames |
| `report_unsupported_values` | `false` | Publish raw sentinels instead of unknown for sensor, number, climate and water_heater (ADR-005, ADR-006) |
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

### Model-dependent availability

Not every TOP/SET exists on every heat pump series. The authoritative matrix is
the model-support section in `components/panasonic_heatpump/README.md` plus the
Heishamon Decode spreadsheet. Consequences:

- A field the model does not provide reads `0` and passes through the normal
  formula, producing impossible values. Numeric sensors publish unknown by
  default, text sensors show `unknown`, binary sensors report `false`.
- `TOP139`/`SET39` and `TOP141`/`SET41` exist on K/L series only (141/41 also
  All-In-One only). On other models the selects can be written but get no
  feedback, so they stay empty.
- Some K/L/M pumps report power values in XTOP instead of TOP.

Do not "fix" a missing value in the decoder before checking the model matrix and
the raw frame (see `docs/panasonic/debugging.md`).

### Protocol sources

HeishaMon is the reference for IDs, offsets and scaling (ADR-002). The component
IDs must stay aligned with HeishaMon numbering; `panasonic-heishamon-sync`
describes the comparison and the decode sheet workflow.

## Related documents

- `docs/panasonic/overview.md` — data flow and threading
- `docs/panasonic/conventions.md` — heat-pump invariants
- `docs/panasonic/debugging.md` — symptom → cause
