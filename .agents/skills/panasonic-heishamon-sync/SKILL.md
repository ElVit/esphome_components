---
name: panasonic-heishamon-sync
description: 'Use when syncing this repository with the upstream HeishaMon project: finding new, changed, or removed TOP/XTOP/OPT/SET definitions, comparing MQTT-Topics.md and the HeishaMon decoder/command tables with the implemented ESPHome entities, aligning component IDs and keys with HeishaMon numbering, or mirroring new topics and heat pump models into the Heishamon Decode Google Sheet.'
---

# Panasonic HeishaMon Sync

This repository reimplements the Panasonic heat pump protocol for ESPHome. HeishaMon is the upstream reference for that protocol: topic IDs, byte offsets, bit fields, scaling, and command encodings. This skill keeps the component aligned with upstream and produces a reviewable delta before any code changes.

## Scope

In scope, because they map to ESPHome entities:

- `TOP...` read topics (sensors, binary sensors, text sensors)
- `XTOP...` extra data block topics
- `OPT...` optional PCB topics
- `SET...` command topics (numbers, selects, switches, climate, water heater)
- Byte, bit, scaling, unit, range, and unset-encoding changes
- ID numbering and public config keys (`top169`, `set51`, ...)
- The `Heishamon Decode` Google Sheet mirror: new TOP/XTOP/OPT/SET rows and heat pump models

Out of scope, because they are HeishaMon firmware features with no UART protocol counterpart:

- `LWT` availability, `log`, `stats`
- `rules/state`, `rules/executed`, the rules engine
- `gpio/relay/...`, `gpio/extra/N/...`, relay restore behavior
- "Topic groups" settings (`topics_installer` etc.)
- Web UI, Modbus, REST endpoints

Report these as "not applicable" instead of silently dropping them.

## Step 1: Pin the upstream state

Never diff against a floating `main`. Record the commit you used.

```bash
# what changed in the upstream docs, newest first
# GET https://api.github.com/repos/heishamon/HeishaMon/commits?path=MQTT-Topics.md&per_page=30

# last sync in this repo
git log --oneline -20 -- components/panasonic_heatpump
```

Find the commit that last added TOP/SET support (for example `feat: add Panasonic TOP144-169 support`). The upstream commit that was current at that date is the baseline; everything newer is "new since the last sync". Keep "new since the last sync" separate from "known gap that was never implemented" in the report.

Fetch with a pinned ref (raw GitHub URLs):

| File | Use |
|---|---|
| `MQTT-Topics.md` | Topic IDs, names, ranges, semantics, unset notes |
| `ProtocolByteDecrypt.md` | Byte/bit layout, alternative encodings, model notes |
| `Manage-Topics.md` | Command topic behavior |
| `HeishaMon/decode.h` | Authoritative byte index, decoder function per TOP, topic groups, names |
| `HeishaMon/decode.cpp` | Decoder implementations (scaling, offsets, bit order) |
| `HeishaMon/commands.h` | Authoritative command byte/bit, range, step, and scaling per SET |
| `HeishaMon/commands.cpp` | Command encoders and validation |

`decode.h` is the source of truth for byte indices and scaling; `MQTT-Topics.md` describes meaning and ranges. When they disagree, say so in the report instead of picking one silently. Note that `getBit7and6` means bits 7-6, `getBit5and4` bits 5-4, `getBit3and2` bits 3-2, `getBit1and0` bits 1-0.

## Step 2: Extract the local state

Run the helper from the repository root:

```bash
python3 .agents/skills/panasonic-heishamon-sync/scripts/compare_topics.py
```

It reads every `CONF_(TOP|XTOP|OPT|SET)\d+` definition under `components/panasonic_heatpump`, fetches the upstream doc and `decode.h`, and prints:

- IDs that exist upstream but not in the component
- IDs that exist in the component but not upstream
- shared IDs whose name looks like a different meaning (similarity check)
- byte index and decoder function for every missing TOP

Useful options: `--ref <sha>` to pin, `--upstream-doc <file>` / `--upstream-decode-h <file>` for offline runs, `--fail-on-drift` for CI.

The script only reports IDs. It cannot decide whether a value belongs in `sensor`, `binary_sensor`, `text_sensor`, `number`, `select`, or `switch`; that judgement stays manual. Heat pump models are not covered by the script either - compare `HeatPumpType.md` with the `Models` sheet when you reach Step 6.

## Step 3: Classify every finding

For each missing or changed item, determine:

1. **Protocol relevance** - ESPHome entity or firmware-only (see Scope).
2. **Entity type** - `sensor` for measurements and configuration values, `binary_sensor` only for genuine two-state values, `text_sensor` for enumerations, `number`/`select`/`switch` only when a documented SET exists.
3. **Decoding** - byte index, bit field or nibble, scaling, offset, unit, and unset encoding.
4. **Availability** - model series (some topics are M-series only), optional PCB, extra data block, or firmware option.
5. **Conflicts** - an ID that upstream already uses for something else. This is the dangerous case, see below.

## Step 4: Write the report before implementing

Write the analysis to `analysis/panasonic_heatpump/heishamon-sync-<YYYY-MM-DD>.md` - one file per sync, never overwrite an older report. Match the language and header style of the existing files in `analysis/panasonic_heatpump` (German by default) and include:

```markdown
# HeishaMon-Sync: ...

**Datum:** YYYY-MM-DD
**Branch:** ...
**Upstream-Baseline:** <sha> (<date>)
**Upstream-Stand:** <sha> (<date>)
**Status:** ...
```

Structure the content as:

1. Baseline and sources: local state, upstream commit and date, upstream commits since the baseline, which upstream file is authoritative for what
2. New since the last sync, with a table:

```markdown
| ID | Topic | Byte / Bits | Decoding | Suggested platform | Notes |
|---|---|---|---|---|---|
| TOP171 | Heating_On_Outdoor_Temp | 108 | byte-128 -> degC | sensor | M-series tested only |
```

3. Pre-checks: byte collisions with existing entities, payload length, missing decode helpers, unset-encoding behavior
4. Known gaps that were never implemented (for example OPT topics or missing SETs), kept separate from "new since the last sync"
5. Conflicts and numbering changes, including the decision and its breaking-change impact
6. Not applicable to ESPHome
7. Google Sheet: which rows would be appended to `TOP`, `SET`, `XTOP`, `OTOP`, `OSET`, or `Models` (including IDs already present and conflicts)
8. Next steps

Show the same content in the chat (or a compact summary plus the file path) and wait for approval before touching code.

## Step 5: Implement

Hand the mechanics to the `panasonic-heatpump-entities` skill. That skill covers platform schemas, positional ID ordering, C++ enums, `PanasonicDecode` helpers, command encoders, README, examples, and tests.

Additional rules for a sync:

- **Keep positional IDs stable.** `TYPES` order and the C++ enum order must stay identical, and renaming an ID in place is safe; reordering is not.
- **Never silently renumber public keys.** Renaming a key breaks existing YAML. Do it only with an explicit decision, and add a note to `components/panasonic_heatpump/README.md`.
- **Keep the wire encoding when only the ID changes.** If a key moves from `set47` to `set51`, the command byte stays the same.
- **Put new conversions in `PanasonicDecode`**, not inside entity `switch` blocks.
- **Respect unset encodings.** Two-bit fields return `-1` for `00`; existing binary sensors compare `== 1`, so "unknown" becomes `false`. Decide deliberately and document it.
- **No writes without a documented SET.** A read topic is not a command.
- **Do not invent a SET range** from the TOP description; use `commands.h` validation.

### Worked conflict example: SET47/SET48

This repository originally used `set47`/`set48` for `SetHeatToCoolTemp`/`SetCoolToHeatTemp` (command bytes 95/96). Upstream later assigned:

- `SET47` = `SetForceHeater` (byte 5, bit 2)
- `SET48` = `SetReset` (byte 8)
- `SET51` = `SetHeatToCoolTemp` (byte 95)
- `SET52` = `SetCoolToHeatTemp` (byte 96)

The resolution was to rename the local keys to `set51`/`set52`, keep the bytes, and document the breaking change. `SET47`/`SET48` stay unimplemented until `SetForceHeater` and `SetReset` are added as new features. Use this pattern whenever a local ID collides with a newer upstream meaning: follow upstream numbering, keep the encoding, announce the break.

## Step 6: Update the Google Sheet

The `Heishamon Decode` spreadsheet mirrors the protocol tables for humans. Whenever a sync finds new topics or models, add them there too - the sheet must not lag behind the component. Full sheet mapping, column maps, and write rules: [`reference/google-sheet.md`](reference/google-sheet.md).

- **Spreadsheet ID:** `1IpGPg_Z_M5kcAj3TD48ABNItpEJu0iUv2wz5jdXhKX8` (`Heishamon Decode`)
- New `TOP` goes to `TOP`, `XTOP` to `XTOP`, `OPT` to `OTOP`, `SET` to `SET`, optional-PCB commands to `OSET`, and a new model from `HeatPumpType.md` to `Models`.
- **Read before writing.** Skip IDs that already exist. An existing ID with a different meaning is a conflict: report it, do not overwrite the row.
- **Append only.** Never sort, renumber, or move existing rows.
- **Fill data columns only.** Leave `CodeGen*`, `PyCode*`, `CppCode*`, and `YamlCode*` empty; they are generated from the entity definition.
- **Re-authorize when the token expires.** If `opencode mcp list` shows `google-sheets` as `requires user authorization`, run `opencode mcp auth google-sheets`, open the printed URL, sign in with an account that can edit the sheet, and allow the callback on `127.0.0.1:19876`. OpenCode currently stores no refresh token, so this is needed after the access token expires (about one hour). If the browser shows the callback URL but nothing happens, ask the user to copy the full callback URL from the address bar, then send that URL from inside the container to the waiting process; if the Sheets MCP tools are not exposed in the client, use the Sheets REST API with the stored access token. Details: [`reference/google-sheet.md`](reference/google-sheet.md#authorization).
- **Keep `Only Supported On` current.** `TOP` and `SET` have an `Only Supported On` column (`TOP!L`, `SET!H`). An empty cell means the topic/command is available on all models and configurations; a non-empty value means it is only supported on the listed model(s) or with the listed hardware option, for example `Optional PCB`. Fill it only when the protocol documentation or a model report gives an explicit restriction, and do not repeat that restriction in `Description`. Keep byte/bit information in `BytePos1`/`BytePos2`/`BitPos` (or `BytePos`/`BitPos` in `SET`), not in `Description`. Use the sheet's descending bit-range notation (`5-4`, `7-6`, `1-0`). Do not repeat the linked TOP ID in `SET` `Description`; column C already holds it. Fill the `Icon` columns (`TOP!N`, `SET!J`, `XTOP!H`) with valid MDI names; prefer the entity's explicit icon, otherwise a category default. Only fill rows that have an ID. When inserting a column at the end, use `insertDimension` with `inheritFromBefore: true`.
- Use the same upstream source as the code (`decode.h`, `commands.h`, `MQTT-Topics.md`, `HeatPumpType.md`), so sheet and component cannot drift apart.
- Set `Date!B1` to the sync date and re-read the appended rows to verify.
- Show the planned rows to the user before writing, exactly like code changes.

> **Elicitation limitation:** Google's hosted Sheets MCP server requires interactive form elicitation for every write. OpenCode does not implement `elicitation/create` (checked on v2.3.0), so `update_values`/`append_values`/`update_spreadsheet` fail with "This action requires user confirmation, which this client does not support". Reads work. Workarounds: run the write from a client with elicitation support, use a bound Apps Script, or call the Sheets REST API directly with the OAuth token (`values:batchUpdate` and `values:append` are POST, which BusyBox `wget` supports).

## Step 7: Verify

```bash
pytest tests/panasonic_heatpump -v
git diff --check
```

Also validate the full test YAML with ESPHome when available, and re-run `compare_topics.py` to confirm the implemented IDs no longer appear as missing. Check that `example_panasonic_heatpump.yaml` and `components/panasonic_heatpump/README.md` list the new keys, and update the status and next steps in the sync report under `analysis/panasonic_heatpump/`. Finally confirm the Google Sheet contains the new rows (`TOP`, `SET`, `XTOP`, `OTOP`, `OSET`, `Models`) and that `Date!B1` carries the sync date.

## Baseline

Update this table in the same change that completes a sync.

| Component state | Upstream baseline | Date | Notes |
|---|---|---|---|
| TOP0-TOP198, XTOP0-5, SET1-SET55 | `6f1ce61b` | 2026-11-12 | TOP170-198 and SET47-55 added on 2026-12-05; SET keys aligned to HeishaMon numbering on 2026-12-03 |

Known gaps against the current upstream state: OPT0-OPT6 (optional PCB emulation).

The `Heishamon Decode` Google Sheet is part of the same baseline: its current IDs and the per-sheet column layout live in [`reference/google-sheet.md`](reference/google-sheet.md). Update the "Current sheet state" section there after a sheet sync.
