---
name: create-release
description: "Use when creating a GitHub release for this repository, or when rewriting an existing release body. Covers tag naming, the emoji changelog format, and verification."
argument-hint: "Optionally provide the version, target commit, or release number"
---

# Create or Update a GitHub Release

## When to Use

- Publishing a release for the current `main` state.
- Rewriting the body of an existing release.
- Sanity-checking what the last release contained.

Never merge a pull request as part of a release. Merging is a human decision;
a release only tags commits that are already on the target branch.

## Naming

| Field | Convention | Example |
| --- | --- | --- |
| Tag name | bare semantic version, **no `v` prefix** | `0.0.11` |
| Release title | `v` + version | `v0.0.11` |
| Target | `main` at its current head | `1688951` |
| Draft / prerelease | `false` / `false` | — |
| `make_latest` | `"true"` | — |

The version must match `PANASONIC_HEATPUMP_VERSION` in
`components/panasonic_heatpump/panasonic_heatpump.h` **on `main`**. If `main`
declares a newer version than the last tag, that is the missing release; do not
invent a number.

Tags are created by the release API, not pushed by hand. Work on an unreleased
branch is never part of a release until it is merged.

The `v0.0.1` and `v0.0.2` tags are historical duplicates of `0.0.1`/`0.0.2`; do
not imitate them.

## Procedure

1. `git fetch --tags origin`, then confirm the state:
   `git tag --list --sort=-v:refname | head`, `git log --oneline -1 main`.
2. Determine the last release with `list_releases`, not only with local tags —
   the two can disagree.
3. Collect the merged pull requests since that release:
   `git log --oneline <last-tag>..main`, then open the PRs to get their real
   titles. The changelog lists **pull requests**, not commits.
4. Build the body with the format below.
5. Create the release for `main`; if the API client offers no release tool, use
   the REST call described below.
6. Verify: read the release back, confirm tag, title, `draft`, `prerelease`,
   `make_latest`, body, and that the tag points at the expected commit:
   `git ls-remote --tags origin <version>` and `git rev-list -n1 <version>`.
7. Report the release URL and what it contains; state explicitly which branch
   content is **not** included.

## Body format

Follow the existing releases instead of inventing a layout:

```md
## What's Changed
* 🆕 Heatpump: Add TOP144-169 telemetry support by @ElVit in https://github.com/ElVit/esphome_components/pull/42
* 🚀 Heatpump: Report unsupported fields as unknown by @ElVit in https://github.com/ElVit/esphome_components/pull/46
* 🐛 Heatpump: Skip UNDEFINED options on select entities by @ElVit in https://github.com/ElVit/esphome_components/pull/47
* 🧰 Docs: Update Panasonic wiring diagrams and schematics by @ElVit in https://github.com/ElVit/esphome_components/pull/48

**Full Changelog**: https://github.com/ElVit/esphome_components/compare/0.0.10...0.0.11
```

Rules:

- Start with `## What's Changed`, end with the `**Full Changelog**` compare link
  `<previous>...<new>`.
- One bullet per user-visible change, `* ` (asterisk, not dash), then
  `<emoji> <Area>: <imperative title> by @ElVit in <PR URL>`.
- `Area` is `Heatpump`, `Desk` or `Docs`; add a scope only if it helps.
- Order chronologically by merge, not grouped by emoji.
- Repeat a PR across several bullets when it bundles several user-visible
  changes — `0.0.9` listed `#33` three times, `0.0.11` listed `#43` and `#46`
  twice each. This is intentional, not a copy/paste error.
- Only add `### 💥 Breaking Change 💥` (see `0.0.8`) when users must act, e.g. a
  dropped framework. Omit headings that merely regroup bullets.
- Do not add an "AI generated" note, credits, or a version section that the
  earlier releases do not have.

## Emoji vocabulary

| Emoji | Use for |
| --- | --- |
| `🆕` | New entity, topic, SET, model, or telemetry block |
| `🚀` | Behavior or feature improvement of something that already existed |
| `🐛` | Bug fix |
| `🧰` | Tooling, CI, workflows, documentation, maintenance |

Do not introduce new emoji without a reason; consistency is the point.

## Creating and editing

There is no release tool in the GitHub MCP server used here, so call the REST
API from a **script file** under `/tmp/opencode/` (heredocs that expand the
token are blocked by the permission rules):

- Create: `POST /repos/ElVit/esphome_components/releases`
- Rewrite the body: `PATCH /repos/ElVit/esphome_components/releases/{id}`
- Payload: `tag_name`, `name`, `body`, `target_commitish: "main"`,
  `draft: false`, `prerelease: false`, `make_latest: "true"`
- Header: `Authorization: Bearer $GITHUB_PERSONAL_ACCESS_TOKEN`,
  `Accept: application/vnd.github+json`

Read the token from the environment inside the script; never print it, never
write it to a file, never put it in a command line.

## Verification

`get_release_by_tag` and `get_latest_release` must both report the new version
as latest. Then check the tag commit with Git. Only after that, report the URL.
