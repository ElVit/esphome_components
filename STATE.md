# State

Snapshot: 2026-12-14. Update this file at the end of every larger task.

## Current focus

On `fix/panasonic-setter-guard` (off `main` `1688951`): review items 1–3 are
done and committed (`af4d6f0`), CI was green there (13/13). On top: the docs
restructure is committed as `58fa9d0` (multi-component `README.md`,
`docs/panasonic/` for protocol/issues, release procedure skill) and `a3b719c`
(per-component architecture: `docs/panasonic/` and `docs/maidesite/`,
`docs/architecture/` reduced to a general primer). The two commits are not
pushed yet; PR #50 will pick them up on push. A human merges. `main` itself is
released as `0.0.11`.

## Open tasks

- [ ] PR #50: push `58fa9d0` + `a3b719c`, let CI re-run, and have a human
      review and merge. CI was green at `af4d6f0`; the docs commits need a
      re-run (Python lint covers the one changed docstring).
- [ ] Issue #40: `TOP139`/`TOP141` are `UNDEFINED` on `WH-MXC12J9E8` because the
      model does not provide them (K/L only). Decide: README model table or
      per-model hiding. See `docs/panasonic/issues.md`.
- [ ] Sync new HeishaMon TOP/XTOP/SET definitions and models with upstream
      (`panasonic-heishamon-sync`). Last sync: models 73-90, TOP170-198,
      SET47-55 (commit `1f4896d`).
- [ ] CI/pytest cleanup (B32, B33): Python 3.12 for the desk workflow, coverage
      source per suite, ignore coverage artifacts, validate `example_*.yaml`.
- [ ] Remaining review gaps (B26): no test executes `CONFIG_SCHEMA` or `to_code`
      for real; no negative validation tests; desk has no source-guard suite.

## Issue watch

[`docs/panasonic/issues.md`](docs/panasonic/issues.md): 1 open, 14 closed
(2026-12-08), recurring symptoms and causes, triage checklist. Read it before
diagnosing a reported value or a lost connection.

## Known limitations

- `panasonic_heatpump` is ESP32 + ESP-IDF only; Arduino/ESP8266 lives on the
  `heatpump/arduino` branch (ADR-001).
- Unknown-value policy (ADR-005 + ADR-006) covers sensor, number, climate and
  water_heater. `text_sensor` maps `UNDEFINED` to `unknown`; `binary_sensor`
  cannot distinguish unset from `false`.
- Detection knows exactly two sentinels (`-128 °C`, `-78 °C`); another pattern
  needs a new rule in the shared helper.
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
- 2026-12-10 `a188833` B1 fixed (command-frame index guard in all four
  `set_command_*` setters); `c4aa346` forbid merging pull requests;
  `29e055b` record both in the docs.
- 2026-12-10 `bbaf2ff` entity-ID invariant suite (`TYPES` order vs. the eight
  C++ `*Ids` enums, duplicate keys, `CONF_SELECTS` length); `ef753da` docs.
- 2026-12-10 ADR-006: shared `is_unsupported_temperature`/`checked_temperature`/
  `same_temperature` helpers; number keeps its last value, climate and water
  heater publish `NAN` (`5d63587`), version `0.0.12` (`3581658`), docs
  (`af4d6f0`).
- 2026-12-10 release `0.0.11` published on `main` `1688951` (tag `0.0.11`,
  title `v0.0.11`, latest) and PR #50 opened for the three review items. The
  release procedure is now recorded in `.agents/skills/create-release/`.
- 2026-12-14 docs restructure, committed as `58fa9d0` + `a3b719c`:
  multi-component `README.md` (intro, per-component sections, grouped
  documentation links) and per-component architecture docs: `docs/panasonic/`
  (overview, components, conventions, debugging, protocol, issues, index) and
  `docs/maidesite/` (overview, components, index). `docs/architecture/` is
  reduced to a general component primer (`README.md`); the former
  overview/components/dependencies content moved to the component folders, the
  tooling table went to `docs/development/testing.md`. General docs contain the
  heat pump only as pointer or example; the analysis review keeps its old paths
  by convention. All references updated (`AGENTS.md`, `PROJECT.md`, `README.md`,
  `conventions.md`, `debugging.md`, `.opencode/commands/`, `issues.md`,
  ADR-005, the entity-id test docstring).

## Next step

Push the two docs commits to PR #50 (needs an explicit user instruction), let
CI re-run, and have a human merge. Then continue with the CI/pytest cleanup
(B32, B33) or the desk hardening items from the review.
