# Panasonic Heat Pump — Documentation

Documentation for the `panasonic_heatpump` component. The component README
([components/panasonic_heatpump/README.md](../../components/panasonic_heatpump/README.md))
covers entities, options and configuration; this page indexes the
repository-internal references.

* [Data flow and threading](overview.md) — UART, state machine, entity publication
* [Component details](components.md) — configuration, code map, entity model, model availability
* [Conventions](conventions.md) — positional identity, unknown values, frame safety, version constant
* [Debugging](debugging.md) — symptom → cause, model-dependent fields, proxy mode
* [Byte protocol](protocol.md) — 203-byte frame, offsets, checksum, SET index rules
* [Issue watch](issues.md) — recurring GitHub issues and triage checklist
* [Model/field support](../../components/panasonic_heatpump/README.md) — which TOP/SET exists on which series
* [Heishamon Decode spreadsheet](https://docs.google.com/spreadsheets/d/1IpGPg_Z_M5kcAj3TD48ABNItpEJu0iUv2wz5jdXhKX8/edit) — per-model TOP/SET matrix maintained upstream

## External references

* [HeishaMon](https://github.com/heishamon/HeishaMon) — upstream protocol implementation: TOP/SET IDs, offsets, scaling, models
* [HeishaMon MQTT topics](https://github.com/heishamon/HeishaMon/blob/main/MQTT-Topics.md) — topic naming and numbering reference
* Panasonic CN-CNT service port — physical interface, 5 V UART, needs level shifting (ADUM1201)
* CZ-TAW1 — Panasonic cloud module; optional UART pass-through via `uart_client_id`
