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
5. Component-specific symptoms: `docs/panasonic/debugging.md` for the heat
   pump.

## Maidesite desk

- The protocol is request/response with a payload length byte; incomplete
  responses are retried, not parsed.
- If height values are stale, check whether `request_settings()` is reached and
  whether the desk answers within the loop timing.
- Buttons without effect usually mean a missing `number`/`button` platform in the
  YAML, not a protocol problem.

## Logging and reporting

- Keep `log_uart_msg` off in normal operation; it produces a lot of output.
- When reporting an issue, include: component, board, ESPHome version, the
  relevant YAML snippet, and a short hex capture around a failed frame.
- Never paste secrets from `secrets.yaml` or Wi-Fi credentials.
