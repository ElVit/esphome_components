# Maidesite Desk — Data Flow

How the `maidesite_desk` component moves bytes between the UART and the
ESPHome entities. The general component architecture is in
`docs/architecture/README.md`; per-file responsibilities are in
`docs/maidesite/components.md`.

## Data flow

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
`stop()`, `goto_*()`, `save_mem_position()`. The component is a plain
`Component` (no threads, no polling state machine) and is safe on
ESP8266/Arduino.

Known gaps of this parser (review findings B21-B28 in
`docs/analysis/2026-12-repo-review.md`): `param_count` and the checksum are not
verified, `decode_response` never checks the frame length, and the loop blocks
with `delay()`. The `unit` sensor/button are declared but never publish.

## Related documents

- `docs/maidesite/components.md` — configuration, entities, code map
- `docs/development/conventions.md` — repository-wide invariants
- `docs/development/debugging.md` — first steps and desk symptoms
