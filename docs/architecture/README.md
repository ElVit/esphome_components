# Architecture

Repository-wide primer: how an ESPHome external component works in this
repository, and the layout every component follows. Each component has its own
architecture documentation — see the links at the end.

## How an ESPHome external component works

ESPHome loads the repository through `external_components` and resolves each
component name to `components/<name>/`:

- `__init__.py` runs at configuration time. It defines the YAML schema with
  `cv.Schema`, validates cross-component constraints in `FINAL_VALIDATE_SCHEMA`
  (for example baud rate and parity), and emits C++ in `to_code()` via
  `esphome.codegen`.
- The C++ files in the same directory are compiled into the firmware. They
  derive from `esphome::Component` (or `PollingComponent`) and, for serial
  devices, from `esphome::uart::UARTDevice`.
- Entity platforms live in subdirectories (`sensor/`, `number/`, ...). Each has
  its own `__init__.py` schema and a small C++ adapter class that forwards
  values to the matching ESPHome entity.

## Common structure

```text
components/<name>/
├── __init__.py            # schema, validation, code generation
├── <name>.h / .cpp        # component class, UART handling, state machine
├── <feature>.h / .cpp     # protocol tables and helpers
├── sensor/                # read-only measurements
├── binary_sensor/         # read-only flags
├── text_sensor/           # enums and error strings
├── number/ select/ switch/ climate/ water_heater/ button/
tests/<name>/
├── test_<name>_unit.py        # schema, metadata, code generation
├── test_<name>_integration.py # esphome config validation, compile checks
└── test_<name>_<board>.yaml   # board-specific configurations
```

## Cross-cutting concerns

- **Units and scaling** are part of the protocol, not the entity layer. Decode
  functions return final values (`°C`, `bar`, `%`, `Hz`).
- **Unknown values** must not crash or publish garbage; components need an
  explicit policy for fields the device does not provide.
- **Thread safety**: shared UART access must be guarded; do not call entity
  publication from a second thread without a mutex.
- **Backwards compatibility**: entity IDs and keys are user-visible. Renames
  need a migration note and, where feasible, a compatible alias.

## Per-component architecture

- `docs/panasonic/` — heat pump: overview, components, conventions,
  debugging, protocol, issues
- `docs/maidesite/` — desk: overview, components
- `docs/development/` — repository-wide invariants, testing, debugging
- `docs/decisions/` — why the architecture looks like this
