# ADR-006: Unknown values for writable entities

## Status

Accepted

## Context

ADR-005 made numeric sensors report a field the model does not provide as
unknown, but it deliberately covered only read-only entities. `number`,
`climate` and `water_heater` kept publishing the raw decoded value, so a model
without a field still showed `-128 °C` or `-78 °C` in a target temperature and
`-1` in a setpoint (review finding B15). Those are targets a user can write, so
a wrong value is worse than a missing one: it looks like a real setpoint and can
be sent back to the heat pump.

`select` already had a fourth behavior (ignore `UNDEFINED`, keep the state), and
none of the four was documented as a rule.

## Decision

Use one detection rule and the platform's own unknown representation:

- **Detection:** a temperature is unsupported when it is `-128 °C` or `-78 °C`.
  These are the only two values the `-128` offset formulas can produce from a
  field a model does not provide (`0x00`, or `0x32` for the optional
  zone/buffer/solar/pool sensors). Shared helpers in `panasonic_heatpump.h`:
  `is_unsupported_temperature`, `checked_temperature`, `same_temperature`.
- **`sensor`:** publish `NAN` (unchanged, ADR-005).
- **`number`:** skip the publication and keep the last known value, because
  ESPHome has no unknown state for a number; it behaves like `select`.
- **`climate` and `water_heater`:** publish `NAN` for the affected temperature,
  which is the ESPHome default and means "unknown"; the mode is still updated.
- **`report_unsupported_values: true`** passes the raw sentinels through for all
  of the above, as before.

Sentinel comparison treats `NAN` as equal to `NAN`, otherwise climate and water
heater would publish a new state on every frame.

## Consequences

- A user-visible change: entities that used to show `-128` now show unknown, or
  keep their last valid value. `panasonic_heatpump` version follows in a bump.
- The rule is per value, not per model, so entity IDs stay stable (ADR-005).
- New writable entities must use `checked_temperature` for temperature fields;
  `tests/panasonic_heatpump/test_panasonic_heatpump_source_guards.py` enforces
  that the helpers are wired in.
- Detection only knows the two documented sentinels. A model that reports a
  different "unsupported" pattern needs a new rule here, not an ad-hoc check.
