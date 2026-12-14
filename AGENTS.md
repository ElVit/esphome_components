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
2. Consult `PROJECT.md` before planning; open the matching component
   architecture under `docs/panasonic/` or `docs/maidesite/` when the task
   touches data flow, threading, or more than one platform.
3. Check `git status` and `git log --oneline -5` before editing, so user work in
   progress is not overwritten.
4. Only then start the task. Do not open with a broad repository sweep; the map
   below is enough for most tasks.

## Documentation map

Three layers, loaded differently:

| Layer | Files | When |
| --- | --- | --- |
| Context (always loaded) | `AGENTS.md`, `PROJECT.md`, `STATE.md` | every session |
| Procedure (on demand) | `.agents/skills/*`, `.opencode/commands/*` | when the task matches |
| Reference (look up) | `docs/` — see table below | when the task touches the topic |

| Question | Read |
| --- | --- |
| How does data flow, which thread publishes? | `docs/panasonic/overview.md`; desk: `docs/maidesite/overview.md` |
| Which file owns what, how are entities wired? | `docs/panasonic/components.md`; desk: `docs/maidesite/components.md` |
| Frame layout, byte offset, checksum, SET index? | `docs/panasonic/protocol.md` |
| Test commands, CI matrix? | `docs/development/testing.md` |
| Symptom → known cause? | `docs/development/debugging.md`; heat pump: `docs/panasonic/debugging.md` |
| Invariants (positional IDs, unknown values, no `delay()`)? | `docs/development/conventions.md`; heat pump: `docs/panasonic/conventions.md` |
| Why is it built this way? | `docs/decisions/ADR-*.md` |
| What do the GitHub issues teach us? | `docs/panasonic/issues.md` |
| What did a past review find? | `docs/analysis/*.md` |
| Which TOP/SET exists on my model? | `components/panasonic_heatpump/README.md` + Decode spreadsheet |

One source of truth per fact — the full table is
`docs/development/conventions.md` §9. Do not copy content between layers;
link instead. `STATE.md` holds pointers, `PROJECT.md` holds stable facts,
`docs/` holds detail.

## Repository map

```text
components/<name>/          Python config schema + C++ runtime
  __init__.py               ESPHome config schema, validation, code generation
  <name>.h / <name>.cpp     component core (UART, state machine, publication)
  <platform>/               sensor, binary_sensor, text_sensor, number, select,
                            switch, climate, water_heater, button entities
tests/<name>/               per-component pytest suites + ESPHome test YAML
example_<name>.yaml         user-facing examples at repository root
prototypes/                 exploratory protocol notes, frozen reference (read-only)
docs/
  architecture/             general component primer (README)
  panasonic/                heat pump: overview, components, conventions,
                            debugging, protocol, issues
  maidesite/                desk: overview, components
  decisions/                ADR-*
  development/              testing, debugging, conventions
  analysis/                 point-in-time repository reviews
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
- **Never merge a pull request** — not with the GitHub API/MCP, not with
  `gh pr merge`, not by enabling auto-merge. Merging is a human decision: after
  creating or updating a PR, stop and report the URL and the open state.
- Prefer creating new branches from `main`; another branch is allowed with a
  stated reason (stacked work, follow-up on an unreleased branch). **Whichever
  base you use must be up to date first:** `git fetch origin`, fast-forward the
  base to its upstream (`merge --ff-only`), then
  `git switch -c <type>/<scope>-<topic> <base>`. Never branch from a stale
  base, and name the base explicitly when it is not `main`. Details:
  `.agents/skills/git-branch-names/SKILL.md`.
- Do not edit `prototypes/` or generated analysis output unless the task is
  explicitly about them. They are reference material, not product code.
- Do not modify `example_panasonic_heatpump.yaml` or
  `example_maidsite_desk.yaml` casually; they are user-facing documentation.
  Add or change entities there only when the API changes.
- Keep component versions in sync with user-visible changes:
  `PANASONIC_HEATPUMP_VERSION` in `components/panasonic_heatpump/panasonic_heatpump.h`.
- Use the existing project skills instead of re-deriving domain knowledge:
  - `panasonic-heatpump-entities` for adding or changing heat pump entities
  - `panasonic-heishamon-sync` for upstream HeishaMon comparisons
  - `panasonic-heatpump-issue-analysis` for issue triage
  - `create-pull-request`, `create-release`, `git-branch-names` for Git workflow
    and releases
- Before diagnosing a missing, zero, or implausible heat pump value, check the
  model-support table in `components/panasonic_heatpump/README.md`: not every
  TOP/SET exists on every series, and some values moved to XTOP on newer models.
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
| `docs/architecture/README.md` | General component primer (ESPHome external components) | The external-components pattern changes |
| `docs/panasonic/*` | Heat pump detail: data flow, wiring, invariants, protocol, issue watch | A heat-pump design or protocol change alters the described flow |
| `docs/maidesite/*` | Desk detail: data flow, wiring | A desk design change alters the described flow |
| `docs/decisions/*` | Architecture Decision Records | A decision is made that future work must respect |
| `docs/development/*` | Testing, debugging, conventions | The tooling, test setup, or invariants change |
| `docs/analysis/*` | Point-in-time repository reviews | A new review is written; never edited retroactively |

Keep these files short and factual. Prefer links and tables over prose. Never
store secrets, tokens, or personal data in them.
