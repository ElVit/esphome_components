# State

Snapshot: 2026-12-08. Update this file at the end of every larger task.

## Current focus

No larger task in progress. The last merged work was documentation and skill
maintenance (PR #47).

## Open tasks

- [ ] Sync new HeishaMon TOP/XTOP/SET definitions and heat pump models with
      upstream (`panasonic-heishamon-sync` skill). Last recorded sync: models
      73-90, TOP170-198, SET47-55 (commit `1f4896d`).
- [ ] Keep `docs/architecture/*` honest when the next structural change lands.
- [ ] Optional: verify the project memory setup in a fresh session with `/start`.

## Known limitations

- `panasonic_heatpump` supports ESP32 with ESP-IDF only. ESP8266 and the Arduino
  framework live on the `heatpump/arduino` branch (ADR-001).
- Integration tests compile firmware and need ESPHome plus network access; they
  are slower than the unit suite.
- `prototypes/` contains exploratory code that is not built or tested.

## Recent changes

- 2026-12-07 `891c2f6` merge PR #47, HeishaMon sync skill documentation.
- 2026-12-07 `c5155f2` align bit helper names with bit positions.
- 2026-12-06 `d3c4a51` skip UNDEFINED select options; update sheet skill.
- 2026-12-08 project memory added: `AGENTS.md`, `PROJECT.md`, `STATE.md`,
  `docs/`, `.opencode/` agents and commands.

## Next step

Pick the first open task, run `/start` for context, and work from
`docs/architecture/overview.md` and the matching project skill.
