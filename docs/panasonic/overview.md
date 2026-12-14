# Panasonic Heat Pump — Data Flow

How the `panasonic_heatpump` component moves bytes between the UART and the
ESPHome entities. The general component architecture is in
`docs/architecture/README.md`; per-file responsibilities are in
`docs/panasonic/components.md`.

## Data flow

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

## Key points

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

## Related documents

- `docs/panasonic/protocol.md` — the 203-byte frame, offsets, checksum
- `docs/panasonic/components.md` — per-file responsibilities
- `docs/panasonic/conventions.md` — heat-pump invariants
- `docs/panasonic/debugging.md` — symptom → cause
