# Panasonic Heat Pump — Conventions

Heat-pump-specific invariants. The repository-wide rules (naming, schema,
tests, git) are in `docs/development/conventions.md`.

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
- The same positional coupling applies to `CONF_SELECTS` (select option lists).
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

## 3. Frame safety

- Every read of a frame byte must be covered by a length guarantee:
  `check_response_length()` (exactly 203 bytes).
- SET indices are bounded by the **command** frame (111 bytes), not by the
  response (203) — review B1. All four `set_command_*` setters enforce
  `index >= DATA_MESSAGE_SIZE - 1` and return early; the last command byte is
  the checksum. The source guard test
  `test_setter_guards_command_frame_index` keeps that guard in place.
- Hex logging goes through `PanasonicHelpers::write_uart_log`
  (`helpers.cpp`), not a private copy.
- Protocol rules, offsets and magic bytes live in
  `docs/panasonic/protocol.md`; update that file when one changes.

## 4. Version constant

Every user-visible heat-pump change bumps `PANASONIC_HEATPUMP_VERSION` in
`components/panasonic_heatpump/panasonic_heatpump.h` and updates
`components/panasonic_heatpump/README.md`.
