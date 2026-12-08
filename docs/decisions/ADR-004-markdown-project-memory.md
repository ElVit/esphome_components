# ADR-004: Project memory as Git-tracked Markdown

## Status
Accepted

## Context

Work on this repository happens in sessions with fresh context. Domain knowledge
is spread across skills, protocol references, issue discussions, and the history
of past changes. Without a durable, explicit memory, every session re-explores
the repository and repeats decisions.

Options considered:

1. External memory service or vector database (extra service, credentials,
   opaque, not versioned with the code).
2. Rely on chat history (lost between sessions, invisible to subagents).
3. Markdown files in the repository, loaded by OpenCode.

## Decision

Use option 3, with a small fixed set of files:

| File | Loaded |
| --- | --- |
| `AGENTS.md` | automatically, native OpenCode instruction file |
| `PROJECT.md` | automatically, via `instructions` in `opencode.jsonc` |
| `STATE.md` | automatically, via `instructions` in `opencode.jsonc` |
| `docs/architecture/*` | on demand, linked from `AGENTS.md` and `PROJECT.md` |
| `docs/decisions/*` | on demand; one ADR per decision |
| `docs/development/*` | on demand, for testing and debugging |

Rules:

- Auto-loaded files stay short (a few hundred lines at most). Everything else is
  read on demand.
- `STATE.md` is volatile and updated at the end of every larger task.
- Decisions that future work must respect become ADRs.
- `/start` produces a briefing, `/wrap-up` runs the end-of-task checklist.
- No secrets, tokens, or personal data in memory files.

## Consequences

- Knowledge is versioned, reviewable in pull requests, and available to
  subagents, which start with fresh context but receive the same instructions.
- Token cost per session is bounded and predictable.
- Files can go stale; the definition of done in `AGENTS.md` makes updating
  `STATE.md` part of finishing a task.
- True automation would need an OpenCode plugin hook. Until then, updating
  memory is a rule the agent follows and a command the user can invoke.
