# Testing

**This file is the single source of truth for test commands and the CI matrix.**
`tests/README.md` holds only the directory layout, and the per-component
READMEs describe their fixtures; both link here instead of repeating commands.

## Setup

```bash
pip install -r tests/requirements.txt
```

Requires Python >= 3.12 for current ESPHome releases. Integration tests compile
firmware and therefore need network access on first run.

## Tooling

| Tool | Purpose | Version policy |
| --- | --- | --- |
| pytest + pytest-cov + pytest-timeout | unit and integration tests | `tests/requirements.txt` |
| ESPHome | config validation, firmware builds | latest in CI (`pip install --upgrade esphome`) |
| clang-format | C++ formatting gate | distro package in CI, style from `.clang-format` |
| black, flake8 | Python formatting and fatal lint | latest in CI; config in `.flake8` |

Local setup: `pip install -r tests/requirements.txt`. CI additionally installs
`black`, `flake8`, `pylint` and the latest ESPHome.

## Suites

| Path | Type | Speed | Purpose |
| --- | --- | --- | --- |
| `tests/<component>/test_<component>_unit.py` | unit | fast | Schema shape, metadata, platform imports, code generation |
| `tests/<component>/test_<component>_source_guards.py` | source | fast | Guards and policies that must not be dropped from the C++ sources |
| `tests/<component>/test_<component>_entity_ids.py` | source | fast | Positional identity: `TYPES` order vs. the C++ `*Ids` enums |
| `tests/<component>/test_<component>_integration.py` | integration | slow | `esphome config` validation and compile checks |
| `tests/<component>/test_<component>_*.yaml` | fixtures | — | Board-specific configurations |

The two `source` suites import nothing from ESPHome; they only read the
component sources, so they run on a bare interpreter.

## Commands

```bash
# One component, everything
pytest tests/panasonic_heatpump/ -v

# Fast feedback while editing Python
pytest tests/panasonic_heatpump/test_panasonic_heatpump_unit.py -v

# Single test
pytest tests/panasonic_heatpump/test_panasonic_heatpump_unit.py::TestPanasonicHeatpumpConfig::test_component_metadata -v

# Validate a configuration without building firmware
esphome config tests/panasonic_heatpump/test_panasonic_heatpump_mini.yaml

# Compile one board locally
esphome compile tests/panasonic_heatpump/test_panasonic_heatpump_esp32s2.yaml
```

## CI matrix

`.github/workflows/test_panasonic_heatpump.yml` runs:

1. `test-build`: firmware builds for `esp32s2`, `esp32c3`, and `full`, plus the
   CZ-TAW1 proxy configuration.
2. `lint-code`: `clang-format --dry-run --Werror` over `.cpp`/`.h`.
3. `lint-python`: `black --check` and fatal `flake8` rules (`E9,F63,F7,F82`).
4. `test-python`: unit tests with coverage; uploads to Codecov.
5. `test-minimal-config`: `esphome config` on the minimal configuration.

`test_maidesite_desk.yml` follows the same structure for the desk component.

## Adding tests for a new component

1. Create `tests/<component>/`.
2. Add `test_<component>_unit.py`, `test_<component>_integration.py`, and at
   least one board YAML.
3. Add `.github/workflows/test_<component>.yml` following the existing pattern.
4. Add a `README.md` describing fixtures and local commands.

## When tests cannot run

Integration tests need ESPHome plus a toolchain that CI provides. If the local
environment cannot build firmware, run the unit suite and `esphome config`, and
state explicitly what was skipped and why. Do not claim a green build without
running it.
