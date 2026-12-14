# Conventions

Invariants and style rules that are not obvious from the code. If you break one
of the numbered rules, say so explicitly in the pull request — most of them
exist because a silent failure already happened once.

## 1. Entity identity is positional

For `panasonic_heatpump` the order of keys is load-bearing in three places:

1. the `TYPES` list in `<platform>/__init__.py`,
2. the `enum …Ids` in `<platform>/panasonic_heatpump_<platform>.h`,
3. the `switch (this->id_)` cases in the adapter `.cpp`.

`to_code()` does `for index, key in enumerate(TYPES)` and calls
`var.set_id(index)`; the C++ switch interprets that index as the enum value.
**Reordering one list without the others silently routes entities to the wrong
decode case** — no compiler error, no test failure today.

- Adding a key: append at the end of all three lists (see the
  `panasonic-heatpump-entities` skill).
- The same positional coupling applies to `CONF_SELECTS` (select option lists)
  and to the desk's `CONF_NUMBERS`.
- `tests/panasonic_heatpump/test_panasonic_heatpump_entity_ids.py` compares
  `TYPES` with the C++ enums for all eight platforms, checks for duplicate keys,
  and checks the `CONF_SELECTS` length. If it fails, one side was reordered —
  fix the order, do not edit the test.

## 2. Unknown and unsupported values

ADR-005 defines the policy: entities stay model-independent, unavailable values
read `unknown` instead of a plausible-looking number. ADR-006 extends it to the
writable entities.

| Platform | Behavior | Source |
| --- | --- | --- |
| `sensor` | out-of-range → `publish_state(NAN)`, unless `report_unsupported_values: true` | `sensor/panasonic_heatpump_sensor.cpp:870` |
| `text_sensor` | `UNDEFINED` → `"unknown"`, ignores the flag by design | `text_sensor/panasonic_heatpump_text_sensor.cpp:192` |
| `select` | `UNDEFINED` → publish nothing (state stays) | `select/panasonic_heatpump_select.cpp:158` |
| `binary_sensor` | cannot distinguish unset from `false`, publishes raw | ADR-005 |
| `number` | `-128`/`-78` → publish nothing (state stays), like `select` | `number/panasonic_heatpump_number.cpp` |
| `climate`, `water_heater` | `-128`/`-78` → `NAN` for that temperature, mode still updates | `climate/*.cpp`, `water_heater/*.cpp` |

Rules:

- Never "fix" a missing value in the decoder before checking the model matrix
  in `components/panasonic_heatpump/README.md` and the raw frame.
- Do not add a fifth strategy. Use the shared helpers in `panasonic_heatpump.h`
  (`is_unsupported_temperature`, `checked_temperature`, `same_temperature`) and
  the platform's own unknown representation: `NAN` where ESPHome knows it,
  "keep the last state" where it does not.
- A missing temperature decodes to exactly `-128 °C` or `-78 °C`. If a model
  turns out to use another pattern, extend the helper and document it here —
  never inline a check in one adapter.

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
- SET indices are bounded by the **command** frame (111 bytes), not by the
  response (203) — review B1. All four `set_command_*` setters enforce
  `index >= DATA_MESSAGE_SIZE - 1` and return early; the last command byte is
  the checksum. The source guard test
  `test_setter_guards_command_frame_index` keeps that guard in place.
- Protocol rules, offsets and magic bytes live in
  `docs/panasonic/protocol.md`; update that file when one changes.

## 5. Logging

- English messages, `ESP_LOGD` for per-frame chatter, `ESP_LOGW` only for
  something the user can act on. No rate-unlimited warnings on a per-byte path
  (review B4).
- Raw frame dumps only behind `log_uart_msg`.
- Hex logging goes through `PanasonicHelpers::write_uart_log`
  (`helpers.cpp`), not a private copy per component.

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
  `components/<name>/README.md` and, if it changes behavior, the version
  constant `PANASONIC_HEATPUMP_VERSION`.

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
