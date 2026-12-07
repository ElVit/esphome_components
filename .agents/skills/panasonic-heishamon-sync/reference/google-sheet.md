# Google Sheet: Heishamon Decode

Human-readable mirror of the protocol tables. It is not the source of truth - upstream HeishaMon is - but it must stay in step with every sync so that the sheet and the component describe the same protocol.

- **Spreadsheet:** `Heishamon Decode`
- **ID:** `1IpGPg_Z_M5kcAj3TD48ABNItpEJu0iUv2wz5jdXhKX8`
- **URL:** <https://docs.google.com/spreadsheets/d/1IpGPg_Z_M5kcAj3TD48ABNItpEJu0iUv2wz5jdXhKX8/edit>

Access through the `google-sheets` MCP server (`get_values`, `append_values`, `update_values`, `update_spreadsheet`). Read-only access is enough to inspect; writing needs the `https://www.googleapis.com/auth/spreadsheets` scope.

## Authorization

The `google-sheets` MCP server uses OAuth. OpenCode v2.3.0 stores only a short-lived access token and does not request `access_type=offline`, so Google returns no refresh token. The token expires after about one hour; the server then reports `requires user authorization`.

When that happens, re-authorize before reading or writing:

```bash
opencode mcp auth google-sheets
```

1. Run the command on the machine that runs OpenCode and has browser access.
2. Open the printed Google URL and sign in with an account that has edit access to the spreadsheet.
3. Approve the `https://www.googleapis.com/auth/spreadsheets` scope.
4. The OAuth callback uses `http://127.0.0.1:19876/callback`. If OpenCode runs in a container or on a remote host, the browser may show the callback URL but the page will not load.
5. **Ask the user to copy the full callback URL from the browser's address bar and send it to you.** It contains `state`, `iss`, `code`, and `scope`.
6. Deliver that URL from inside the container to the waiting process:

```bash
python3 - <<'PY'
import urllib.request
urllib.request.urlopen("http://127.0.0.1:19876/callback?state=...&code=...&scope=...")
PY
```

7. Verify the connection:

```bash
opencode mcp list
```

`google-sheets` must show `connected`. If it still shows `requires user authorization`, repeat the flow and check that the callback URL was delivered to the waiting process.

There is currently no stored refresh token, so re-authorization is expected after the access token expires. See [anomalyco/opencode#59820](https://github.com/anomalyco/opencode/issues/59820).

If the MCP write still fails with "This action requires user confirmation", use the Sheets REST API directly with the OAuth access token or a service account; see the elicitation note in [`SKILL.md`](../SKILL.md).

After authorization, the Sheets MCP tools may not appear in the current client/catalog. In that case, use the Sheets REST API directly with the OAuth access token from the OpenCode credential store. Send `Authorization: Bearer <access-token>` to `https://sheets.googleapis.com/v4/spreadsheets/{id}`.

When inserting a column at the end of a sheet with `insertDimension`, set `inheritFromBefore: true`; with `false`, a `startIndex` equal to the grid's column count is rejected with HTTP 400.

## Sheet mapping

| Finding | Sheet | Upstream source |
|---|---|---|
| `TOP...` read topic | `TOP` | `MQTT-Topics.md`, `HeishaMon/decode.h` (`topics`, `topicBytes`, `topicFunctions`) |
| `XTOP...` extra block | `XTOP` | `HeishaMon/decode.h` (`xtopics`, `xtopicBytes`) |
| `OPT...` optional PCB | `OTOP` | `HeishaMon/decode.h` (`optTopics`) |
| `SET...` command | `SET` | `HeishaMon/commands.h`, `commands.cpp` |
| Optional-PCB command | `OSET` | `HeishaMon/commands.*` (optional PCB commands) |
| Heat pump model | `Models` | `HeatPumpType.md` |

## Layout

- Row 1: group header (`TOP`, `SET`, ...) - do not touch.
- Row 2: column header - do not touch.
- Row 3 and below: data.
- Column A is intentionally empty in every sheet.
- `TOP!B` and `SET!B` hold the numeric ID. `SET` also uses sub-IDs such as `16.01`. Keep the number format as-is.
- Codegen columns (`CodeGen1/2`, `PyCode1-4`, `CppCode1/2`, `YamlCode1`) hold generated snippets. **Leave them empty** when adding a row; they are derived from the entity definition, not from the protocol.

## Column maps

### `TOP`

| Col | Field |
|---|---|
| A | empty |
| B | Sensor (TOP ID) |
| C | Control (linked SET ID) |
| D | BytePos1 |
| E | BytePos2 |
| F | BitPos |
| G | ByteLen |
| H | Conversion1 |
| I | Conversion2 |
| J | Name |
| K | Description |
| L | Only Supported On |
| M | Unit Long (enum name, e.g. `Celsius`, `LitersPerMin`) |
| N | Icon |
| O | Device Class |
| P | State Class |
| Q | Unit (`unit_of_measurement`) |
| R | Decimals |
| S | SensorType (`sensor`, `binary_sensor`, `text_sensor`) |
| T | ControlType (for the linked SET: `switch`, `select`, `number`, ...) |
| U | empty |
| V-W | CodeGen1-2 (generated) |
| X | empty |
| Y-AA | PyCode1-3 (generated) |
| AB-AC | CppCode1-2 (generated) |
| AD | YamlCode1 (generated) |
| AE | empty |

### `SET`

| Col | Field |
|---|---|
| A | empty |
| B | SET ID (may be `16.01`) |
| C | linked TOP ID |
| D | BytePos |
| E | BitPos |
| F | Conversion (e.g. `setPlus1`) |
| G | Name |
| H | Description |
| I | Only Supported On |
| J | Icon |
| K | Function (`set_...` snake_case) |
| L | States (human readable) |
| M | Text Options |
| N | Values (encoding, e.g. `0 -> 1\n1 -> 2`) |
| O | Min Value |
| P | Max Value |
| Q | Step |
| R | Unit |
| S | ControlType |
| T | SensorType |
| U | empty |
| V | CodeGen1 (generated) |
| W | empty |
| X-AA | PyCode1-4 (generated) |
| AB | CppCode1 (generated) |
| AC | YamlCode1 (generated) |
| AD | empty |

`Only Supported On` is a support-restriction note. An empty cell means the topic/command is available on all models and configurations. A non-empty value means it is only supported on the listed model(s) or with the listed hardware option, for example `Optional PCB`. Fill it only when the protocol documentation or a model report gives an explicit restriction. Known values include `J series`, `K/L series`, `K/L series, All-In-One only`, `L series`, `M series tested only`, `H/J/K/L series verified`, and `Optional PCB`.

Do not repeat support restrictions in `Description`; keep `Description` focused on meaning, value mapping, and units. The restriction belongs only in `Only Supported On`.

In `SET`, column C already holds the linked TOP ID. Do not repeat that TOP ID in `Description`.

Keep byte and bit information in `BytePos1`/`BytePos2`/`BitPos`, not in `Description`. In `SET`, use the `BytePos` and `BitPos` columns for the same purpose. Use the sheet's descending bit-range notation (`5-4`, `7-6`, `1-0`).

`Icon` columns: `TOP!N`, `SET!J`, `XTOP!H`. Use a valid MDI name; prefer the entity's explicit icon from the Python schema, otherwise a category default. Only fill rows that have a TOP/SET/XTOP ID; leave trailing empty rows untouched.

### `XTOP`

| Col | Field |
|---|---|
| A | empty |
| B | XTOP ID |
| C | Byte |
| D | Conversion |
| E | Name |
| F | Description |
| G | Unit Long |
| H | Icon |
| I | Device Class |
| J | State Class |
| K | Unit |
| L | Decimals |
| M | SensorType |

### `OTOP`

| Col | Field |
|---|---|
| A | empty |
| B | OTOP ID |
| C | Byte |
| D | Conversion |
| E | Name |
| F | Description |
| G | Unit |
| H | SensorType |

### `OSET`

| Col | Field |
|---|---|
| A | empty |
| B | OSET ID |
| C | Byte |
| D | Conversion |
| E | base |
| F | bit |
| G | Name |
| H | Description |
| I | Entity ID |
| J | States |
| K | Values |
| L | Entity Type |
| M | Text Options |
| N | Lower Range |
| O | Upper Range |

### `Models`

| Col | Field |
|---|---|
| A | empty |
| B | ID |
| C | Bytes 129-138, space separated uppercase hex |
| D | IDU |
| E | ODU |
| F | KIT |
| G | Power [kW] |
| H | 1ph/3ph |
| I | T-CAP/HP |
| J | empty |
| K-T | bytes 0-9 individually (`E2`, `CF`, ...) |
| U | empty |
| V-W | CodeGen1-2 (generated) |

## Write rules

1. **Read first.** Pull the ID column (`TOP!B3:B`, `SET!B3:B`, `XTOP!B3:B`, `OTOP!B3:B`, `OSET!B3:B`, `Models!B3:B`) and compare with the findings. Only append IDs that are absent.
2. **Append, never rewrite.** Determine the last data row, then write the new rows with `update_values` at `<Sheet>!A<last+1>` (or `append_values` with range `<Sheet>!A3`). Never sort, renumber, or move existing rows.
3. **A known ID with a different meaning is a conflict.** Do not overwrite it. Report it in the sync report and leave the sheet row untouched until the conflict is decided.
4. **Fill values only.** Leave the codegen columns empty; do not copy snippets from neighbouring rows.
5. **Keep the number format.** Write IDs as numbers (`0`, `171`) or as text when the sheet already uses text (`16.01`).
6. **Empty fields** go in as `""`, so the row has the same width as its neighbours.
7. **Models:** take the signature from `HeatPumpType.md`. Column C is the ten bytes joined by spaces; columns K-T repeat them individually. `Power [kW]` may be fractional (`3.2`).
8. **Date stamp:** after writing, set `Date!B1` to the sync date (`DD.MM.YYYY`).
9. **Verify:** re-read the appended range and confirm ID, byte, and name. Then update the sync report's status and next steps.

## Current sheet state (as of 2026-12-05)

- `TOP`: IDs 0-198 (complete)
- `SET`: IDs 1-55 plus sub-IDs `16.01`-`16.16` and `RESET`; SET47/48 are `Set Force Heater`/`Set Reset`, SET51/52 are `Set Heat To Cool Temp`/`Set Cool To Heat Temp`
- `XTOP`: 0-5 (complete)
- `OTOP`: 0-6 (complete)
- `OSET`: 0-13
- `Models`: 0-90 (complete)
- `Date!B1`: 05.12.2026

Update this section after each sheet sync.
