# Debugging

## First steps

1. Reproduce with the smallest configuration:
   `tests/<component>/test_<component>_mini.yaml`.
2. Enable raw logging (`log_uart_msg: true` in the component block) and read the
   hex dump in the ESPHome log.
3. Confirm the UART contract before touching code: 9600 baud; heat pump 8E1,
   desk 8N1.
4. Check `git status` / `git log` to see whether the failure appeared after a
   recent change.

## Panasonic heat pump

### Frame validation

- A valid response starts with `0x31`, `0x71`, or `0xF1`. Other start bytes are
  skipped until a plausible header is found.
- The header includes the message type and length; invalid headers are dropped
  with a warning.
- The checksum is a two's complement sum: all bytes including the checksum add
  up to `0x00` modulo 256. A mismatch logs the computed checksum and the last
  byte.
- Standard frames carry TOP values; `0x21`-type frames carry the extra (XTOP)
  block. Polling and extra polls alternate.

### Typical symptoms

| Symptom | Likely cause |
| --- | --- |
| No frames at all | Wiring or level shifting (ADUM1201), TX/RX swapped, heat pump not powered, wrong pins |
| Frames but checksum warnings | Baud/parity mismatch, noise, floating RX, missing ground |
| Values are off by a constant factor | Wrong decode helper (for example `Div10` vs `Div50`); compare with HeishaMon |
| Entity stays `unknown` | ID not decoded, value undefined, or `report_unsupported_values` disabled |
| Writes do nothing | SET ID/encoding mismatch, command not queued, or the pump rejects the value |
| Watchdog resets / dropped frames | Blocking work in `loop()`, missing mutex around UART client access |
| Pump stops answering completely | Service port may be locked after unexpected bytes (for example noise while the ESP boots); only a full power cycle of the heat pump reliably restores it (issue #13) |

### Model-dependent fields

Not every TOP/SET exists on every heat pump series. Check the model-support
table in `components/panasonic_heatpump/README.md` and the Heishamon Decode
spreadsheet before treating a missing value as a decode bug.

- `TOP139` / `SET39` (Heating Control) and `TOP141` / `SET41` (Quiet Mode
  Priority) are K/L series; `TOP141`/`SET41` additionally All-In-One only.
  On a J-series monoblock such as `WH-MXC12J9E8` the fields are not provided,
  decode to `UNDEFINED`, and the corresponding select never receives feedback.
- Upstream HeishaMon issue #1138 shows that even on models with the feature,
  SET39/SET41 can be applied without the state topic ever changing. A select
  that stays empty after setting it is therefore not automatically a component
  bug.
- Newer K/L/M pumps moved some power values to XTOP; check the XTOP entities
  before concluding that a power sensor is broken (issue #16).

### Command pacing

Queued commands are paced by `request_send_interval` (default `250ms`). Some
heat pumps apply only part of a burst; `1500ms` is a confirmed working value for
a `WH-MDC07J3E5` (issue #41). Symptom: an automation sends several settings,
only some take effect. Raise the interval before investigating the encoding.
A separate race in the UART client timeout handling was fixed together with that
option.

### Power versus energy

The protocol exposes instantaneous power (W), not cumulative energy (kWh). The
values are estimates because the heat pump has no built-in power meter; for
billing-grade consumption use an external meter (for example Shelly 3EM). This
is expected behavior, not a missing entity (issue #32).

### UART proxy mode

With `uart_client_id`, frames are forwarded to a second UART (CZ-TAW1). If the
proxy works but local entities do not, check the mutex and the timeout; if local
entities work but the proxy stalls, check `uart_client_timeout` and the wiring of
the second UART. The `uart_client_timed_out` binary sensor reports a stalled
client, and the component resumes polling after the timeout (disable with
`100ms` or lower). The HeishaMon-large board YAML is user-supplied; this project
maintains the component, not the board hardware (issues #5, #21).

## Maidesite desk

- The protocol is request/response with a payload length byte; incomplete
  responses are retried, not parsed.
- If height values are stale, check whether `request_settings()` is reached and
  whether the desk answers within the loop timing.
- Buttons without effect usually mean a missing `number`/`button` platform in the
  YAML, not a protocol problem.

## Logging and reporting

- Keep `log_uart_msg` off in normal operation; it produces a lot of output.
- When reporting an issue, include: component version (`PANASONIC_HEATPUMP_VERSION`),
  board, ESPHome version, heat pump model, relevant YAML snippet, and a short hex
  capture around a failed frame.
- Never paste secrets from `secrets.yaml` or Wi-Fi credentials.
