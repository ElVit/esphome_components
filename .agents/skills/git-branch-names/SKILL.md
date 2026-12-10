---
name: git-branch-names
description: 'Use when choosing, creating, or reviewing Git branch names in this repository.'
---

# Git Branch Names

Use this skill when naming a new branch. Existing branch names are historical and should not be renamed just to match this convention.

## Base branch

`main` is the default base for a new branch, but it is not mandatory. Valid
exceptions are stacked work, a follow-up commit on an unreleased branch, or a
fix that must not wait for `main`.

**Whatever the base is, it must be up to date before you branch from it.**

1. `git fetch origin`
2. Fast-forward the base branch to its upstream:
   `git switch <base> && git merge --ff-only @{u}` (in a multi-worktree setup:
   `git -C <base worktree> merge --ff-only @{u}`).
   If the base has no upstream, fetch it explicitly and confirm it is current
   before continuing.
3. `git switch -c <type>/<scope>-<topic> <base>`

Additional rules:

- If the base is **not** `main`, name it when creating the branch and in the
  pull request, so the reviewer knows what it stacks on.
- Never base on a branch that is behind its upstream, diverged, stale, or
  already merged.
- If the fast-forward fails, stop and ask instead of branching from a diverged
  base.
- Do not force or reset the base branch to make it current.

## Convention

For new branches, use:

```text
<type>/<scope>-<short-topic>
```

Use a lowercase type prefix from this set:

- `feature` for new behavior or entities
- `fix` for bug fixes
- `docs` for documentation or skill changes
- `test` for test-only work
- `refactor` for behavior-preserving code changes
- `bump` for version bumps, maintenance, and tooling

Do not use `chore` as a type prefix.

Use a concise scope such as `panasonic`, `maidesite`, or `ci`, followed by a short description of the outcome. Write the scope and topic in lowercase kebab-case, using ASCII characters.

Examples:

- `feature/panasonic-top144-169`
- `fix/panasonic-pressure-units`
- `docs/panasonic-entity-skill`
- `test/panasonic-full-config`
- `refactor/maidesite-uart-parser`

Keep names short but specific. Avoid spaces, underscores, personal names, dates, vague labels such as `work` or `temp`, and ticket numbers without a descriptive topic. A ticket ID may be included when it helps locate the work, for example `fix/panasonic-issue-123-pressure-units`.
