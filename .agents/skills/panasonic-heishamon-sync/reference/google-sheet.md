# Google Sheet: Heishamon Decode

Human-readable mirror of the protocol tables. It is not the source of truth - upstream HeishaMon is - but it must stay in step with every sync so that the sheet and the component describe the same protocol.

- **Spreadsheet:** `Heishamon Decode`
- **ID:** `1IpGPg_Z_M5kcAj3TD48ABNItpEJu0iUv2wz5jdXhKX8`
- **URL:** <https://docs.google.com/spreadsheets/d/1IpGPg_Z_M5kcAj3TD48ABNItpEJu0iUv2wz5jdXhKX8/edit>

Access through the `google-sheets` MCP server (`get_values`, `append_values`, `update_values`, `update_spreadsheet`). Read-only access is enough to inspect; writing needs the `https://www.googleapis.com/auth/spreadsheets` scope.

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
| B | TOP ID |
| C | linked SET ID (control that writes this value) |
| D | Menu |
| E | Byte1 |
| F | Byte2 |
| G | BitPos |
| H | Length |
| I | Conversion1 |
| J | Conversion2 |
| K | Name |
| L | Description |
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

### `SET`

| Col | Field |
|---|---|
| A | empty |
| B | SET ID (may be `16.01`) |
| C | linked TOP ID |
| D | Byte |
| E | Conversion (e.g. `setPlus1`) |
| F | Name |
| G | Description |
| H | Function (`set_...` snake_case) |
| I | States (human readable) |
| J | Text Options |
| K | Values (encoding, e.g. `0 -> 1\n1 -> 2`) |
| L | Min Value |
| M | Max Value |
| N | Step |
| O | Unit |
| P | ControlType |
| Q | SensorType |
| R | empty |
| S | CodeGen1 (generated) |
| T | empty |
| U-X | PyCode1-4 (generated) |
| Y | CppCode1 (generated) |
| Z | YamlCode1 (generated) |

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
