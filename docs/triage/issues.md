# Issue watch

Living summary of GitHub issues (`ElVit/esphome_components`) and the recurring
symptoms behind them. `STATE.md` links here instead of copying; update this
file when an issue changes the project's understanding, not on every comment.

Last reviewed: 2026-12-08 — 1 open, 14 closed.

## Open

| # | Topic | Status |
| --- | --- | --- |
| 40 | `TOP139` (Heating Control) / `TOP141` (Quiet Mode Priority) report `UNDEFINED` on `WH-MXC12J9E8` | Both topics exist on K/L series only (`TOP141` additionally All-In-One only), so the J-series model does not provide them. Decide: extend the README model table or hide entities per model. Raw analysis in the issue thread. |

## Recurring themes

Check these before diagnosing anything new.

| Symptom | Usual cause | Where documented | Issues |
| --- | --- | --- | --- |
| Select stays empty / `UNDEFINED` text | Model does not implement the topic (K/L-only `TOP139`/`SET39`, `TOP141`/`SET41`); upstream shows a SET can apply without the state topic ever changing | `components/panasonic_heatpump/README.md` model table, `docs/development/debugging.md` | #40, HeishaMon #1138 |
| Automations only apply some settings | Slow pumps drop commands sent faster than ~1500 ms; raise `request_send_interval` (default 250 ms) | `docs/development/debugging.md` | #41 |
| Power sensors zero/implausible on newer pumps | Power values moved to XTOP on K/L/M series | README model table, XTOP entities | #16 |
| Missing kWh / energy totals | Protocol exposes instantaneous power only, and it is an estimate without an internal meter; use an external meter | `PROJECT.md` non-goals | #32 |
| Entities freeze, CZ-TAW1 LED blinks | Lost sync with the client UART → `uart_client_timed_out` watchdog resumes polling | `docs/development/debugging.md` | #5, #13, #21 |
| Heat pump stops answering entirely | Service port can lock after unexpected bytes (for example UART noise while the ESP boots); only a full power cycle of the pump restores it | `docs/development/debugging.md` | #13, #21 |
| Board wiring questions | Out of scope: this repository is the software component, not HeishaMon board YAML or schematics | `PROJECT.md` non-goals | #5, #21 |
| ESPHome upgrade breaks the build | CI pins the Python/ESPHome pairing; heat pump needs ESP32 + ESP-IDF (ADR-001), Arduino users belong to `heatpump/arduino` | `docs/architecture/dependencies.md` | #14 |

## Triage checklist

1. Read the issue with the `panasonic-heatpump-issue-analysis` skill.
2. Before blaming the decoder: model matrix (`components/panasonic_heatpump/
   README.md`) → raw frame (`log_uart_msg: true`) → protocol rule
   (`docs/architecture/protocol.md`).
3. Search this file for the symptom; add a row when a new recurring cause is
   confirmed.
4. Turn confirmed knowledge into `docs/development/debugging.md` (symptom →
   cause), not into the issue thread alone.
5. A behavior decision gets an ADR; a code fix gets a test.

## Closed, still instructive

| # | Title | Take-away |
| --- | --- | --- |
| 41 | Timing issues with rapid command bursts | `request_send_interval` was added; default stayed 250 ms for compatibility |
| 32 | Total energy reading | No kWh over UART; external meter recommended |
| 31 | Heat power extra lost | Field is model-dependent → unknown-value policy (ADR-005) |
| 28 | `TOP139` on Panasonic K split | Model matrix needed in the README |
| 25 | Negative values wrong on K series | Out-of-range detection (`report_unsupported_values`) |
| 21 | Lost communication adapter ↔ pump | `uart_client_timed_out` + service-port lockout knowledge |
| 19 | Climate card stops responding | Entity/feedback timing, see theme table |
| 16 | Power sensors wrong | XTOP move on newer models |
| 14 | ESPHome 2025.11.0 | Version pairing in CI |
| 13 | Invalid request message | Boot-noise lockout; binary sensor for client state |
| 11 | Extra sensors needed | Custom-entity path (`get_response_byte`) |
| 5 | Entities disappear | Mostly a Home Assistant/availability issue, closed |
