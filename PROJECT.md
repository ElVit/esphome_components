# Project

`ElVit/esphome_components` is a collection of custom ESPHome components that
talk to real hardware over UART. Users reference the repository from their own
ESPHome YAML:

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/ElVit/esphome_components
    components: [ panasonic_heatpump ]
```

## Goals

- Expose Panasonic Aquarea heat pumps and Maidesite desks as native ESPHome
  entities (sensors, numbers, selects, switches, climate, water heater, buttons).
- Stay compatible with the HeishaMon protocol, which is the upstream reference
  for Panasonic topic numbering, byte offsets, bit fields, scaling, and commands.
- Work on current ESPHome releases without local patches.
- Keep configuration and behavior documented in the ESPHome YAML itself.

## Non-goals

- A standalone firmware or a Home Assistant integration. All logic lives in the
  ESPHome component and its Python config schema.
- Supporting every microcontroller. See `docs/decisions/ADR-001`.
- Reimplementing HeishaMon's MQTT bridge. This project maps the same protocol to
  ESPHome entities instead.
- Cumulative energy (kWh) metering. The protocol only exposes instantaneous
  power, and those values are estimates without an internal power meter.
- Maintaining HeishaMon hardware or board YAML. This is a software component;
  board wiring and third-party board files are out of scope.

## Components

| Component | Protocol | Platforms | Notes |
| --- | --- | --- | --- |
| `panasonic_heatpump` | Panasonic CN-CNT, 9600 baud 8E1, 203-byte frames | ESP32 + ESP-IDF only | Threaded UART handling, ~200 TOP telemetry fields, writable SET commands, optional CZ-TAW1 UART proxy |
| `maidesite_desk` | Maidesite desk UART, 9600 baud | ESP32/ESP8266, ESP-IDF and Arduino | Height sensors, movement buttons, memory positions, height numbers |

Per-component structure and architecture: `docs/panasonic/` (heat pump) and
`docs/maidesite/` (desk); the general component primer is
`docs/architecture/README.md`.
Wire format and byte offsets: `docs/panasonic/protocol.md`.

Per-model field availability is documented in
`components/panasonic_heatpump/README.md` and the Heishamon Decode spreadsheet.
The component exposes entities for all documented topics; fields a model does
not provide report unknown rather than a plausible-looking value.

## Documentation structure

| Layer | Files | Purpose |
| --- | --- | --- |
| Context | `AGENTS.md`, `PROJECT.md`, `STATE.md` | working rules, stable facts, current focus |
| Procedure | `.agents/skills/`, `.opencode/commands/` | how to perform recurring tasks |
| Reference | `docs/` (`architecture/`, `panasonic/`, `maidesite/`, `development/`, `decisions/`, `analysis/`) | detail, looked up on demand |

Rules of thumb: one source of truth per fact, links instead of copies, `STATE.md`
holds pointers. See the documentation map in `AGENTS.md` and the full table in
`docs/development/conventions.md` §9. Past repository reviews live in
`docs/analysis/` and are never edited retroactively.

## Architecture in one paragraph

Each component is a Python package (`__init__.py`) that validates the user's
YAML and generates C++, plus a C++ runtime that owns the UART device. The heat
pump component decodes a fixed 203-byte response into typed values, publishes
them to ESPHome entities through a shared `PanasonicHeatpumpEntity` base class,
and sends queued commands in a state machine between polling cycles. Entity
platforms are thin adapters; protocol knowledge lives in `decode.*` and
`commands.*`. Read the matching component architecture under
`docs/panasonic/` or `docs/maidesite/` before changing data flow.

## Dependencies

Runtime: ESPHome core, `uart`, ESP-IDF (heat pump) or ESP-IDF/Arduino (desk).
Development: Python 3.12, pytest, ESPHome, clang-format, black, flake8.
Tooling versions: `docs/development/testing.md`.

## Key decisions

| ADR | Decision |
| --- | --- |
| `ADR-001` | ESP32 + ESP-IDF only for `panasonic_heatpump`; Arduino/ESP8266 lives on the `heatpump/arduino` branch |
| `ADR-002` | HeishaMon TOP/SET numbering is the protocol source of truth |
| `ADR-003` | One shared entity base class decodes per ID and publishes per platform |
| `ADR-004` | Project memory lives in Git-tracked Markdown, not in an external service |
| `ADR-005` | Fields a model does not provide are reported as unknown, entities stay stable |

## Quality gates

CI enforces, per component: ESPHome firmware builds for the documented board
matrix, `clang-format`, `black`, fatal `flake8` rules, and pytest unit plus
integration tests. See `docs/development/testing.md`.

## Upstream references

- ESPHome: <https://esphome.io>
- HeishaMon (Panasonic protocol): <https://github.com/heishamon/HeishaMon>
- HeishaMon docs/topics: <https://github.com/heishamon/HeishaMon/blob/main/MQTT-Topics.md>
