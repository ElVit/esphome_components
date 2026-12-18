# State

Snapshot: 2026-12-13. Update this file at the end of every larger task.

## Current focus

Optional PCB emulation extended with `set_buffer_temp()` and `set_z1_room_temp()`
(Celsius → NTC 6,5 kΩ via `temp2hex`, bytes 8 and 10) in `panasonic_heatpump`
(version unchanged `0.0.12`). Not committed yet. Existing demand control / SG Ready emulation
(`0.0.12`) is committed (`cec3879`..`8557ad8`).

## Open tasks

- [ ] Apply review fixes, highest value first (`docs/analysis/2026-12-repo-review.md`
      §7): **B1** setter guard checks the wrong frame length → then the missing
      `TYPES`-enum invariant test and the shared unsupported-value policy for
      number/climate/water_heater.
- [ ] Issue #40: `TOP139`/`TOP141` are `UNDEFINED` on `WH-MXC12J9E8` because the
      model does not provide them (K/L only). Decide: README model table or
      per-model hiding. See `docs/triage/issues.md`.
- [ ] Sync new HeishaMon TOP/XTOP/SET definitions and models with upstream
      (`panasonic-heishamon-sync`). Last sync: models 73-90, TOP170-198,
      SET47-55 (commit `1f4896d`).
- [ ] CI/pytest cleanup (B32, B33): Python 3.12 for the desk workflow, coverage
      source per suite, ignore coverage artifacts, validate `example_*.yaml`.
- [ ] Keep `docs/architecture/*` honest when the next structural change lands.
- [ ] Optional: verify the project memory setup in a fresh session with `/start`.

## Issue watch

[`docs/triage/issues.md`](docs/triage/issues.md): 1 open, 14 closed
(2026-12-08), recurring symptoms and causes, triage checklist. Read it before
diagnosing a reported value or a lost connection.

## Known limitations

- `panasonic_heatpump` is ESP32 + ESP-IDF only; Arduino/ESP8266 lives on the
  `heatpump/arduino` branch (ADR-001).
- Unavailable model fields report unknown (ADR-005), but `number`, `climate`
  and `water_heater` are not covered by that policy yet (review B15).
- `maidesite_desk` has no frame-length check (B21) and blocks the loop with
  `delay()` (B23); read the review before touching it.
- Integration tests compile firmware and need ESPHome plus network access.
- `prototypes/` is frozen exploratory code, not built or tested.

## Recent changes

- 2026-12-18 `set_buffer_temp()` / `set_z1_room_temp()` added (Celsius → NTC via
  `temp2hex`, bytes 8/10), byte 12–16 comments corrected to the spec layout,
  version unchanged `0.0.12`. Not committed.
- 2026-12-13 `send_request()` now waits while `receive_from_uart()` is actively
  reading an incoming heat pump frame (`heatpump_uart_receiving_`), preventing
  queued Optional PCB and other requests from transmitting mid-response.
- 2026-12-13 `10e5146` UART parser updated to accept and cleanly handle 20-byte
  Optional PCB replies (`0x71 0x11 0x01 0x50 ...`) via `ResponseType::OPTIONAL_PCB`,
  `verify_message_header`, `check_response_length`, and `write_uart_log`.
- 2026-12-12 Optional PCB emulation (`emulate_optional_pcb`,
  `optional_pcb_send_interval`, 20-byte `0x50` telegram, `set_demand_control`
  1–100%, `set_demand_control_step` 0–4, `set_sg_ready_mode`) added to
  `panasonic_heatpump` (`v0.0.12`); ESPHome/pytest not available locally to run
  full firmware compile. Not committed.
- 2026-12-06 `d3c4a51` skip UNDEFINED select options; 2026-12-07 `891c2f6`
  merge PR #47 (HeishaMon sync skill), `c5155f2` align bit helper names.
- 2026-12-08 project memory added (`AGENTS.md`, `PROJECT.md`, `STATE.md`,
  `docs/`, `.opencode/`); all GitHub issues reviewed → `ADR-005`.
- 2026-12-09 read-only repository review:
  `docs/analysis/2026-12-repo-review.md` (34 confirmed findings, 9 hypotheses).
- 2026-12-09 documentation structure: `docs/architecture/protocol.md`,
  `docs/development/conventions.md`, `docs/triage/issues.md`, documentation
  map and one-source-of-truth rules in `AGENTS.md`. Not committed.

## Next step

Pick the first open task, run `/start` for context, and work from
`docs/architecture/overview.md` and the matching project skill. Protocol
changes start at `docs/architecture/protocol.md`.
