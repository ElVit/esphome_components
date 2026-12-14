# ElVit's ESPHome Components

A collection of custom ESPHome components that talk to real hardware over UART.
Use them from your own ESPHome YAML via `external_components`:

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/ElVit/esphome_components
    components: [ panasonic_heatpump, maidesite_desk ]
```

## Components

### Panasonic Aquarea Heat Pump (`panasonic_heatpump`)

Controls Panasonic Aquarea heat pumps over the CN-CNT service port
(9600 baud 8E1, 203-byte frames), compatible with the HeishaMon protocol.
Exposes the TOP telemetry topics as sensors, binary sensors and text sensors,
writable SET commands as numbers, selects and switches, plus climate and water
heater entities and an optional CZ-TAW1 UART proxy. Requires ESP32 with the
ESP-IDF framework; Arduino/ESP8266 users can use the `heatpump/arduino` branch.

* [Component README](components/panasonic_heatpump/README.md) — entities, options, per-model support
* [Example configuration](example_panasonic_heatpump.yaml)
* [Documentation overview](docs/panasonic/README.md) — byte protocol, issue watch, decode spreadsheet

### Maidesite Standing Desk (`maidesite_desk`)

Controls Maidesite standing desks over UART (9600 baud 8N1): height sensors,
movement and memory-position buttons, and height numbers. Works on ESP32 and
ESP8266 with the ESP-IDF or Arduino framework.

* [Component README](components/maidesite_desk/README.md)
* [Example configuration](example_maidsite_desk.yaml)

## Documentation

### Repository-wide

* [Project overview](PROJECT.md) — goals, components, architecture summary
* [Architecture overview](docs/architecture/overview.md) — data flow, threads, publication
* [Component details](docs/architecture/components.md) — file ownership, entity wiring, defaults
* [Dependencies](docs/architecture/dependencies.md) — runtime and development dependencies
* [Testing](docs/development/testing.md) — test commands and CI matrix
* [Debugging](docs/development/debugging.md) — symptom → cause for both components
* [Conventions and invariants](docs/development/conventions.md)
* [Architecture decisions](docs/decisions/README.md) — ADR-001 ff.
* [Repository review (2026-12)](docs/analysis/2026-12-repo-review.md) — point-in-time findings, covers both components
* [Current development state](STATE.md)
