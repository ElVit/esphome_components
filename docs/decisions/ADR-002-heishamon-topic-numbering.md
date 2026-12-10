# ADR-002: HeishaMon numbering is the protocol source of truth

## Status
Accepted

## Context

HeishaMon is the longest-running open implementation of the Panasonic Aquarea
protocol. It documents TOP telemetry IDs, XTOP/OPT extension topics, SET command
IDs, byte offsets, bit fields, scaling factors and known heat pump models. The
component reimplements the same protocol for ESPHome.

If ESPHome entity IDs drifted from HeishaMon numbering, every upstream change
would need a manual mapping, and debugging against HeishaMon logs or the
community decode sheet would become unreliable.

## Decision

- Component protocol IDs follow HeishaMon numbering, including gaps.
- New or changed fields are derived from HeishaMon's `MQTT-Topics.md` and its
  decoder/command tables before local code is changed.
- Comparisons are made with the `panasonic-heishamon-sync` skill, which produces
  a reviewable delta (new / changed / removed TOP, XTOP, OPT, SET, models).
- ESPHome entity names may be more descriptive, but never renumber the protocol ID.
- The known-model table mirrors HeishaMon's model list.

## Consequences

- Upstream sync is mechanical and auditable.
- Some HeishaMon IDs have no ESPHome entity yet; they can be added without
  renumbering existing ones.
- Breaking renames of user-visible entity keys require a compatibility alias
  (`rename_key`) and a migration note.
- Protocol behavior that HeishaMon does not cover is documented locally with
  captured frames.
