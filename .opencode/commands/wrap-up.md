---
description: Close out a task, update project memory, and verify checks
---

Close out the current task. Do not commit, stage, amend, or push anything.

1. Review the work: `git status --short` and `git diff --stat`. Read the diff
   when unsure what changed.
2. Run the narrowest checks that cover the change (unit tests, `esphome config`,
   `clang-format`, `black`). Report exactly which commands ran and which failed
   or were skipped.
3. Update `STATE.md`:
   - current focus (or "no task in progress")
   - completed items removed, new open items added
   - recent changes with date and commit hash if available
   - next step
   Keep the file under roughly 60 lines.
4. If the task made a decision that future work must respect, add
   `docs/decisions/ADR-XXX-short-title.md` using the format in
   `docs/decisions/README.md` and add it to the index.
5. Update `PROJECT.md`, `docs/architecture/README.md`, `docs/development/*`,
   `docs/panasonic/*`, or `docs/maidesite/*` only if structure, dependencies,
   procedures, or the understanding of an issue actually changed. Do not
   duplicate knowledge
   between files; link instead.
6. Finish with a report: what changed, checks and their results, `git status`,
   remaining open items, and any follow-up the user may want.

Summary of the task (optional): $ARGUMENTS
