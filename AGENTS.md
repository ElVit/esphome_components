# Repository Instructions

ESPHome external components by ElVit, consumed by users through
`external_components: source: type: git`. Two components:

| Component | Directory | Purpose |
| --- | --- | --- |
| `panasonic_heatpump` | `components/panasonic_heatpump/` | Aquarea heat pump control via the CN-CNT UART protocol (HeishaMon compatible) |
| `maidesite_desk` | `components/maidesite_desk/` | Maidesite standing desk control over UART |

`PROJECT.md` and `STATE.md` are loaded automatically at session start.

## Session start

1. Read `STATE.md` for the current focus, open tasks, and last changes.
2. Consult `PROJECT.md` before planning; open `docs/architecture/overview.md`
   when the task touches data flow, threading, or more than one component.
3. Check `git status` and `git log --oneline -5` before editing, so user work in
   progress is not overwritten.
4. Only then start the task. Do not open with a broad repository sweep; the map
   below is enough for most tasks.

## Repository map

```text
components/<name>/          Python config schema + C++ runtime
  __init__.py               ESPHome config schema, validation, code generation
  <name>.h / <name>.cpp     component core (UART, state machine, publication)
  <platform>/               sensor, binary_sensor, text_sensor, number, select,
                            switch, climate, water_heater, button entities
tests/<name>/               per-component pytest suites + ESPHome test YAML
examples                    example_*.yaml at repository root
prototypes/                 exploratory protocol notes and scratch code (read-only)
docs/                       architecture, decisions, development guides
.agents/skills/             project skills (HeishaMon sync, entity workflow, ...)
.opencode/                  agents and commands for this repository
```

## Commands

```bash
# Python dependencies for tests
pip install -r tests/requirements.txt

# Fast unit tests
pytest tests/<component>/test_<component>_unit.py -v

# Full component suite (compiles firmware for integration tests)
pytest tests/<component>/ -v

# Validate one ESPHome configuration without a build
esphome config tests/<component>/test_<component>_mini.yaml

# C++ formatting (CI gate)
find components/<component> -name '*.cpp' -o -name '*.h' | \
  xargs clang-format -style=file --dry-run --Werror

# Python formatting and fatal lint (CI gate)
black --check components/<component>/
flake8 components/<component>/ --count --select=E9,F63,F7,F82 --show-source
```

Run the narrowest command that covers the change. State clearly in the final
report which commands ran and which were skipped.

## Working rules

- Follow `.agents/skills/git-commit-messages/SKILL.md`: never commit, amend,
  push, or tag unless the user explicitly asks in the current conversation.
- Do not edit `prototypes/` or generated analysis output unless the task is
  explicitly about them. They are reference material, not product code.
- Do not modify `example_panasonic_heatpump.yaml` or
  `example_maidesite_desk.yaml` casually; they are user-facing documentation.
  Add or change entities there only when the API changes.
- Keep component versions in sync with user-visible changes:
  `PANASONIC_HEATPUMP_VERSION` in `components/panasonic_heatpump/panasonic_heatpump.h`.
- Use the existing project skills instead of re-deriving domain knowledge:
  - `panasonic-heatpump-entities` for adding or changing heat pump entities
  - `panasonic-heishamon-sync` for upstream HeishaMon comparisons
  - `panasonic-heatpump-issue-analysis` for issue triage
  - `create-pull-request`, `git-branch-names` for Git workflow
- Keep changes consistent with surrounding code: `clang-format` style, 2-space
  C++ indentation, `snake_case` Python, English comments and log messages.

## Definition of done

A task is complete only when all of the following are true:

1. The change is implemented and the narrowest relevant checks pass.
2. `STATE.md` reflects the new state: what changed, what remains open, next step.
3. Architecture or behavior decisions are recorded as a new
   `docs/decisions/ADR-XXX-*.md` (see `docs/decisions/README.md`).
4. `git status` is reported to the user; nothing is committed without an
   explicit request.

Use `/wrap-up` at the end of a larger task to run this checklist. Use `/start`
in a new session to get a short briefing from the project memory.

## Memory files

| File | Holds | Update when |
| --- | --- | --- |
| `AGENTS.md` | Working rules for this repository | The workflow itself changes |
| `PROJECT.md` | Stable knowledge: goals, components, architecture, dependencies | The project structure or scope changes |
| `STATE.md` | Volatile knowledge: focus, open tasks, recent changes | At the end of every larger task |
| `docs/architecture/*` | Detailed design of components and data flow | A design change alters the described flow |
| `docs/decisions/*` | Architecture Decision Records | A decision is made that future work must respect |
| `docs/development/*` | Testing and debugging procedures | The tooling or test setup changes |

Keep these files short and factual. Prefer links and tables over prose. Never
store secrets, tokens, or personal data in them.
