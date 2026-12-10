# Architecture Decision Records

An ADR records a decision that future work must respect, together with the
reasoning and consequences. Add one when a change is hard to reverse, affects
users, or would otherwise be re-litigated later.

## Format

```md
# ADR-XXX: Short title

## Status
Proposed | Accepted | Superseded by ADR-YYY

## Context
What problem forced a decision.

## Decision
What we do.

## Consequences
What becomes easier, what becomes harder, what must follow.
```

## Index

| ADR | Title | Status |
| --- | --- | --- |
| [ADR-001](ADR-001-esp32-idf-only.md) | ESP32 + ESP-IDF only for `panasonic_heatpump` | Accepted |
| [ADR-002](ADR-002-heishamon-topic-numbering.md) | HeishaMon numbering is the protocol source of truth | Accepted |
| [ADR-003](ADR-003-shared-entity-base-class.md) | Shared entity base class with publish-by-ID | Accepted |
| [ADR-004](ADR-004-markdown-project-memory.md) | Project memory as Git-tracked Markdown | Accepted |
| [ADR-005](ADR-005-report-unknown-fields.md) | Report unavailable model fields as unknown | Accepted |
| [ADR-006](ADR-006-writable-entity-unknown-values.md) | Unknown values for writable entities | Accepted |

Number new files consecutively: `ADR-006-short-title.md`.
