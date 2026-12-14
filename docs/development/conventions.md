# Conventions

Invariants and style rules that are not obvious from the code. If you break one
of the numbered rules, say so explicitly in the pull request — most of them
exist because a silent failure already happened once.

## 1. Entity identity is positional

Wherever a schema key list is consumed by position — schema list, C++ enum and
`switch (this->id_)` cases — the order is load-bearing. **Reordering one list
without the others silently routes entities to the wrong decode case** — no
compiler error, no test failure today.

- Adding a key: append at the end of all coupled lists (see the matching
  component skill).
- Applies to the desk's `CONF_NUMBERS`.
- For `panasonic_heatpump` the full rule, the eight-platform test and the
  `CONF_SELECTS` coupling are in `docs/panasonic/conventions.md` §1.

## 2. Unknown and unsupported values

Every component needs an explicit policy for fields the device does not
provide: publish unknown where ESPHome has such a state, keep the last value
where it does not — never a plausible-looking sentinel. The heat pump policy
(ADR-005, ADR-006) and its detection helpers are in
`docs/panasonic/conventions.md` §2.

## 3. The main loop must not block

- No `delay()` outside `setup()`/`dump_config()`, and none that runs when
  logging is off. Confirmed violations: `helpers.cpp:31-32` (runs per frame
  regardless of `log_uart_msg`) and ten `delay(10)` calls in
  `maidesite_desk.cpp`.
- One publish step per `loop()` call (heat pump state machine) instead of
  publishing everything in one go.
- Long actions queue a command and return; the desk's `delay(100)` per command
  is the anti-pattern (review B23).

## 4. Frame safety

- Every read of a frame byte must be covered by a length guarantee. For the
  heat pump that is `check_response_length()` (exactly 203 bytes); for the desk
  there is **no** guarantee today (review B21) — check `message.size()` before
  indexing in `decode_response`.
- Protocol rules, offsets and magic bytes live with the component: for the
  heat pump in `docs/panasonic/protocol.md`; update that file when one changes.

## 5. Logging

- English messages, `ESP_LOGD` for per-frame chatter, `ESP_LOGW` only for
  something the user can act on. No rate-unlimited warnings on a per-byte path
  (review B4).
- Raw frame dumps only behind `log_uart_msg`.

## 6. Naming and style

- Python: `snake_case`, `CONF_*` constants for every schema key, `cv.Optional`
  with an explicit default at component level.
- C++: `clang-format` with the repository `.clang-format`, 2-space indent,
  `snake_case` members with trailing underscore. Existing violations
  (`lowNibble`, `msgDir`) are legacy; do not add more.
- Comments and log messages in English.

## 7. Schema rules

- All entity keys are optional; there is no "at least one entity" check.
- Number ranges/steps come from `number_options`; note the asymmetry that
  numbers force `step >= 1.0` while climate allows `0.5` (review B18) — pick
  the platform's existing behavior rather than "correcting" it in passing.
- The parent reference key is `panasonic_heatpump` / `maidesite_desk`, i.e.
  **without** the usual `_id` suffix, because `MULTICONF` is enabled. Document
  it when you touch the schema (undocumented today).
- Every user-visible config or entity change updates
  `components/<name>/README.md`.

## 8. Tests

- New schema keys need a line in a test YAML — a key that no fixture uses is
  never compiled by CI (five such paths exist today, review section 6).
- New decode/encode behavior gets a source guard or a unit test; see
  `tests/panasonic_heatpump/test_panasonic_heatpump_source_guards.py` for the
  pattern.
- Test commands are documented **only** in `docs/development/testing.md`.
  `tests/README.md` and the per-component READMEs link there instead of
  repeating them.

## 9. Documentation

One source of truth per fact:

| Fact | Lives in |
| --- | --- |
| Test commands, CI matrix | `docs/development/testing.md` |
| Heat pump detail (data flow, wiring, invariants, debugging) | `docs/panasonic/` |
| Frame format, offsets, checksum | `docs/panasonic/protocol.md` |
| Model/field availability | `components/panasonic_heatpump/README.md` + Decode spreadsheet |
| Open issues and recurring symptoms | `docs/panasonic/issues.md` |
| Why the architecture is like this | `docs/decisions/ADR-*.md` |
| Point-in-time reviews | `docs/analysis/*.md` |
| Current focus and open tasks | `STATE.md` (links, no copies) |
| Tag naming and release body format | `.agents/skills/create-release/SKILL.md` |

`prototypes/` is frozen exploratory material: it may name helpers and files
that no longer exist. Never treat it as current documentation.

## 10. Git

Per `.agents/skills/git-commit-messages/SKILL.md`: no commits without an
explicit request in the conversation, no `chore` type, no AI attribution, run
the applicable lint checks before committing.
