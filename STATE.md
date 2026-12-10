# State

Snapshot: 2026-12-10. Update this file at the end of every larger task.

## Current focus

Review fix B1 landed on `fix/panasonic-setter-guard` (off `main` `1688951`):
the four `set_command_*` setters now also reject `index >= DATA_MESSAGE_SIZE - 1`
so a SET index can no longer write past the 111-byte command frame. Not
committed yet.

## Open tasks

- [ ] Apply the remaining review fixes (`docs/analysis/2026-12-repo-review.md`
      §7), next up: the missing `TYPES`-enum invariant test, then the shared
      unsupported-value policy for `number`/`climate`/`water_heater` (B15).
- [ ] Issue #40: `TOP139`/`TOP141` are `UNDEFINED` on `WH-MXC12J9E8` because the
      model does not provide them (K/L only). Decide: README model table or
      per-model hiding. See `docs/triage/issues.md`.
- [ ] Sync new HeishaMon TOP/XTOP/SET definitions and models with upstream
      (`panasonic-heishamon-sync`). Last sync: models 73-90, TOP170-198,
      SET47-55 (commit `1f4896d`).
- [ ] CI/pytest cleanup (B32, B33): Python 3.12 for the desk workflow, coverage
      source per suite, ignore coverage artifacts, validate `example_*.yaml`.
- [ ] Decide whether B1 warrants a `bump:` commit (`PANASONIC_HEATPUMP_VERSION`
      is `0.0.11`; past fixes were followed by a separate bump commit).
- [ ] Keep `docs/architecture/*` honest when the next structural change lands.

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

- 2026-12-06 `d3c4a51` skip UNDEFINED select options; 2026-12-07 `891c2f6`
  merge PR #47 (HeishaMon sync skill), `c5155f2` align bit helper names.
- 2026-12-08 project memory added (`AGENTS.md`, `PROJECT.md`, `STATE.md`,
  `docs/`, `.opencode/`); all GitHub issues reviewed → `ADR-005`.
- 2026-12-09 read-only repository review:
  `docs/analysis/2026-12-repo-review.md` (34 confirmed findings, 9 hypotheses).
- 2026-12-09 documentation structure + branch base rule, merged as PR #49
  (`main` = `1688951`).
- 2026-12-10 B1 fixed: command-frame index guard in all four
  `set_command_*` setters plus the new source guard test
  `test_setter_guards_command_frame_index`; `conventions.md` §4 updated.

## Next step

Continue the review backlog: add the `TYPES`-enum invariant test
(`CONF_*` schema order must match the C++ `PanasonicCommand`/`SensorIds`
enums), then the unsupported-value policy for `number`/`climate`/
`water_heater`. Protocol changes start at `docs/architecture/protocol.md`.
