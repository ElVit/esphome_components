# ADR-005: Report unavailable model fields as unknown

## Status
Accepted

## Context

The protocol frame has a fixed layout, but not every heat pump series provides
every field. A field the model does not implement reads `0` (or `0x32` for
optional zone/buffer/solar/pool water sensors) and is still passed through the
normal formula. The result is an implausible but plausible-looking value such as
`-128 °C`, `-78 °C`, `-4.0 K` or `-5 min`.

Users reported these as bugs (issues #31, #40), and the entity list cannot vary
per model at runtime without detecting the model and generating a different
schema, which would destabilize existing entity IDs.

## Decision

Keep the entity set model-independent and make unavailable values explicit:

- Numeric sensors detect out-of-range values that cannot be real measurements
  and publish an unknown state by default.
- `report_unsupported_values: true` opts into publishing the raw values for
  diagnostics.
- Text sensors publish `unknown` instead of `UNDEFINED`.
- Binary sensors cannot distinguish an unset field from `false` and keep
  reporting `false`.
- The model-support matrix lives in `components/panasonic_heatpump/README.md`
  and the Heishamon Decode spreadsheet; the code does not hide entities per
  model.

## Consequences

- Entity IDs, configuration and automations stay stable across models.
- Users see `unknown` instead of a wrong number, which is honest but can look
  like a defect; the README and `docs/development/debugging.md` must explain it.
- Detection logic is per sensor kind and needs tests; new sensors with unusual
  ranges must be added to the detection rules.
- Hiding entities per model remains possible later, but would be a new decision
  and must not renumber existing entities.
