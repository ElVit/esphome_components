# Tests

Test commands, setup and the CI matrix are documented in
**[docs/development/testing.md](../docs/development/testing.md)** — that file is
the single source of truth. Do not duplicate commands here or in the
per-component READMEs; link instead.

## Directory structure

```text
tests/
├── requirements.txt                                  # common Python dependencies
├── panasonic_heatpump/                               # heat pump suite
│   ├── README.md                                     # fixtures of this suite
│   ├── test_panasonic_heatpump_unit.py               # schema, metadata, codegen
│   ├── test_panasonic_heatpump_integration.py        # esphome config checks
│   ├── test_panasonic_heatpump_source_guards.py      # C++ source regressions
│   ├── test_panasonic_heatpump_esp32s2.yaml          # board configs
│   ├── test_panasonic_heatpump_esp32c3.yaml
│   ├── test_panasonic_heatpump_cztaw1.yaml           # CZ-TAW1 proxy config
│   ├── test_panasonic_heatpump_mini.yaml             # minimal config
│   └── test_panasonic_heatpump_full.yaml             # all entities
└── maidesite_desk/                                   # same pattern
```

## What belongs where

| File | Holds |
| --- | --- |
| `docs/development/testing.md` | commands, setup, CI matrix, how to add a suite |
| `tests/README.md` (this file) | directory layout of `tests/` |
| `tests/<component>/README.md` | fixture intent of one suite, links to the guide |
| `docs/development/conventions.md` §8 | which changes require which test |

Coverage configuration lives in `pytest.ini` at the repository root. Known
issue: `source` is fixed to `components/panasonic_heatpump`, so a desk run
measures the wrong component (review B33 in
`docs/analysis/2026-12-repo-review.md`).
