# Architecture Overview

## How an ESPHome external component works

ESPHome loads the repository through `external_components` and resolves each
component name to `components/<name>/`:

- `__init__.py` runs at configuration time. It defines the YAML schema with
  `cv.Schema`, validates cross-component constraints in `FINAL_VALIDATE_SCHEMA`
  (for example baud rate and parity), and emits C++ in `to_code()` via
  `esphome.codegen`.
- The C++ files in the same directory are compiled into the firmware. They
  derive from `esphome::Component` (or `PollingComponent`) and, for serial
  devices, from `esphome::uart::UARTDevice`.
- Entity platforms live in subdirectories (`sensor/`, `number/`, ...). Each has
  its own `__init__.py` schema and a small C++ adapter class that forwards
  values to the matching ESPHome entity.

## Common structure

```text
components/<name>/
├── __init__.py            # schema, validation, code generation
├── <name>.h / .cpp        # component class, UART handling, state machine
├── <feature>.h / .cpp     # protocol tables and helpers
├── sensor/                # read-only measurements
├── binary_sensor/         # read-only flags
├── text_sensor/           # enums and error strings
├── number/ select/ switch/ climate/ water_heater/ button/
tests/<name>/
├── test_<name>_unit.py        # schema, metadata, code generation
├── test_<name>_integration.py # esphome config validation, compile checks
└── test_<name>_<board>.yaml   # board-specific configurations
```

## panasonic_heatpump data flow

```text
UART RX (9600 8E1)
  → PanasonicHeatpumpComponent::loop()          panasonic_heatpump.cpp
      state machine: READ_RESPONSE → PUBLISH_* → SEND_REQUEST → RESTART_LOOP
  → decode.cpp                                  203-byte frame → typed values
  → PanasonicHeatpumpEntity::publish_new_state() per registered entity
  → ESPHome entity (sensor, number, ...)

ESPHome action / entity write
  → commands.cpp                                value → SET command bytes
  → queued command, sent between polling cycles
  → UART TX
```

Key points:

- `decode.h` holds bit/byte transforms (`getByteMinus1Div10`, ...), enum tables
  and the known-model table; `decode.cpp` holds the model byte signatures.
- `commands.h` / `commands.cpp` encode writable values. Command numbering must
  match HeishaMon SET IDs (ADR-002).
- Entities are identified by a numeric `id` that indexes the decoded frame.
  `PanasonicHeatpumpEntity` (in `panasonic_heatpump.h`) is the shared base:
  the component calls `publish_new_state(data)` and each adapter extracts its
  own value (ADR-003).
- Polling and command sending are serialized. The component runs a FreeRTOS
  thread and a mutex (`UARTClientAccessGuard`) because the handshake is
  time-sensitive and must not be blocked by other UART users.
- With `uart_client_id` set, the component forwards raw frames to another UART
  (CZ-TAW1 proxy mode) while keeping local decoding.
- Options: `request_send_interval` (default 250 ms), `uart_client_timeout`
  (default 10 s), `log_uart_msg` (hex dump), `report_unsupported_values`
  (publish unknown fields instead of dropping them).

## maidesite_desk data flow

```text
UART RX/TX (9600 8N1)
  → MaidesiteDeskComponent::loop()              maidesite_desk.cpp
  → byte scanner: 0xF2 0xF2 [command] [param_count] [params] [checksum] 0x7E
  → decode_response(): height, limits, memory positions
  → sensor/button/number adapters
```

The desk protocol is request/response: `request_physical_limits()`,
`request_limits()`, `request_settings()` and `request_move_to()` send commands;
the response is parsed and published. Buttons trigger `step_up()`, `step_down()`,
`stop()`, `goto_*()`, `save_mem_position()`. Unlike the heat pump component,
this one is a plain `Component` and is safe on ESP8266/Arduino.

Known gaps of this parser (review findings B21-B28 in
`docs/analysis/2026-12-repo-review.md`): `param_count` and the checksum are not
verified, `decode_response` never checks the frame length, and the loop blocks
with `delay()`. The `unit` sensor/button are declared but never publish.

## Cross-cutting concerns

- **Units and scaling** are part of the protocol, not the entity layer. Decode
  functions return final values (`°C`, `bar`, `%`, `Hz`).
- **Unknown values** must not crash or publish garbage; see the
  `report_unsupported_values` handling and the UNDEFINED select fix (`d3c4a51`).
- **Thread safety**: shared UART access, especially in proxy mode, must go
  through the mutex; do not call entity publication from a second thread.
- **Backwards compatibility**: entity IDs and keys are user-visible. Renames
  need a migration note and, where feasible, a compatible alias (see `rename_key`
  handling in `1f4896d`).

## Related documents

- `docs/architecture/components.md` — per-component detail
- `docs/architecture/protocol.md` — the 203-byte frame, offsets, checksum
- `docs/architecture/dependencies.md` — runtime and tooling dependencies
- `docs/development/conventions.md` — invariants that guard this design
- `docs/decisions/` — why the architecture looks like this
- `docs/development/testing.md`, `docs/development/debugging.md`
