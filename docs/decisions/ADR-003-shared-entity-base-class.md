# ADR-003: Shared entity base class with publish-by-ID

## Status
Accepted

## Context

The heat pump frame contains roughly 200 fields across many ESPHome platforms
(sensor, binary_sensor, text_sensor, number, select, switch, climate,
water_heater). Duplicating frame access in every adapter would spread offsets
and scaling across the codebase and make upstream sync error-prone.

## Decision

`PanasonicHeatpumpEntity` in `panasonic_heatpump.h` is the single interface
between protocol and entities:

```cpp
class PanasonicHeatpumpEntity {
 public:
  virtual void set_id(const int id) { id_ = id; }
  virtual void publish_new_state(const std::vector<uint8_t>& data) = 0;
 protected:
  int id_{-1};
  int keep_state_{0};
};
```

- Each adapter implements `publish_new_state`, extracts its field by `id_`, and
  forwards the typed value to its ESPHome entity.
- The component keeps a registry per platform and calls the matching
  `publish_*` method in the loop state machine.
- Decoding stays in `decode.cpp`; adapters do not compute protocol values.

## Consequences

- Adding an entity is a small, local change: ID constant, adapter, schema, test.
- Publication order and rate are controlled centrally (`KEEP_STATE`, loop states).
- Adapters must tolerate unknown/undefined values without publishing garbage.
- The base class is heat-pump specific; `maidesite_desk` intentionally does not
  use it, because its request/response protocol has different semantics.
