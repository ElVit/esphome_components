# The 203-byte contract

Single source of truth for the wire format of `panasonic_heatpump`. Read this
before touching a byte offset, a decode helper, or a SET encoder. HeishaMon
numbering is authoritative (ADR-002); this file describes how the component
implements it.

Locations refer to the files in `components/panasonic_heatpump/`.

## Frame sizes

| Frame | Size | Definition |
| --- | --- | --- |
| Response (TOP/XTOP) | 203 bytes | `RESPONSE_MSG_SIZE`, `decode.h:8` |
| Polling request | 111 bytes | `DATA_MESSAGE_SIZE`, `commands.h:12` |
| Extra polling request | 111 bytes | `commands.cpp:17` |
| SET command | 111 bytes | `commands.cpp:24` |
| Optional PCB telegram | 20 bytes | `OPTIONAL_MESSAGE_SIZE`, `commands.h:15` |
| Header | 4 bytes | `HEADER_SIZE`, `panasonic_heatpump.h:148` |

## Response frame

Documented in the comment at `panasonic_heatpump.cpp:386-389`:

```text
0x71 [payload_length] 0x01 [0x10 || 0x21] [[TOP0 … TOP114 …] …] 0x00 [checksum]
│     │               │     │                                      │      │
│     │               │     │                                      │      └─ byte 202
│     │               │     └─ byte 3: message type                └─ byte 201
│     │               └─ byte 2: 0x01 (response)                   TOP fields: bytes 4…
│     └─ byte 1: payload_length; payload_length + 3 = packet length
└─ byte 0: start byte (0x71 in responses, 0x31/0xF1 also accepted by the reader)
```

Validation happens in two stages:

1. **Task** (`receive_from_uart`, `panasonic_heatpump.cpp:229-358`)
   - start byte ∈ {`0x31`, `0x71`, `0xF1`} (`:256`)
   - `message[2]` ∈ {`0x01`, `0x10`}, `message[3]` ∈ {`0x01`, `0x10`, `0x21`, `0x50`}
     (`:319-321`)
   - `total_expected = message[1] + 3` must be in `[6, 203]` — this is what
     prevents an underflow while reading the body (`:330-335`), and for `0x50`
     frames `total_expected` must equal `OPTIONAL_MESSAGE_SIZE` (`20`, `:337`)
   - checksum: the sum of **all** bytes as `uint8_t` must be `0` (`:346-358`)
2. **Loop** (`check_response_length`, `panasonic_heatpump.cpp:399-419`): `0x50`
   frames must be **exactly** 20 bytes (`OPTIONAL_MESSAGE_SIZE`); all other
   responses must be **exactly** 203 bytes (`RESPONSE_MSG_SIZE`). This is the
   only length guarantee the entity adapters rely on — they check
   `data.empty()` and nothing else.

### Message type (byte 3)

| Value | Stored in | Published to |
| --- | --- | --- |
| `0x10` STANDARD | `heatpump_default_message_` | all eight platform categories (`:118-171`) |
| `0x21` EXTRA | `heatpump_extra_message_` | `extra_sensors_` only, the `xtop*` sensors (`:166-171`) |
| `0x50` OPTIONAL_PCB | — (acknowledged at `ESP_LOGD`, no entity publishing) | — |
| anything else | discarded with `ESP_LOGW` (`:391`) | — |

`verify_message_header` accepts `0x01` at byte 3, `read_response` does not:
such a frame passes the header check and is then dropped as unknown (`:316` vs.
`:364-377`).

### The byte-199 rule

```cpp
// panasonic_heatpump.cpp:369
if (heatpump_default_message_.size() > 199 && heatpump_default_message_[199] > 0x02)
  queue_request(PollingExtraMessage);
```

A STANDARD frame asks for the EXTRA frame only when byte 199 is greater than
`0x02`. There is no log line when the condition is false, so a pump or firmware
that reports differently silently disables every `xtop*` entity. Treat byte 199
as an undocumented magic value: verify it with a raw capture before "fixing"
missing XTOP values.

## Request and command frames

| Frame | Byte 0 | Byte 3 | Checksum (last byte) |
| --- | --- | --- | --- |
| `PollingMessage` | `0x71` | `0x10` | `0x12` |
| `PollingExtraMessage` | `0x71` | `0x21` | `0x01` |
| `CommandMessage` | `0xF1` | `0x10` | `0x92` |
| Optional PCB (`optional_pcb_data_`) | `0xF1` | `0x50` | dynamic (20th byte) |

Optional PCB emulation sends a 20-byte frame (`0xF1 0x11 0x01 0x50 ...` + checksum)
every `optional_pcb_send_interval` (default `1000ms`) via `queue_request()` (and
immediately on `set_demand_control()` / `set_demand_control_step()` /
`set_sg_ready_mode()` / `set_buffer_temp()` / `set_z1_room_temp()`): byte 6 bits
4–5 carry SG Ready mode (`0..3`), byte 14 carries Demand Control (`0xEB` = 100%
down to `0x2B` = minimum), byte 8 carries the buffer temperature and byte 10 the
Z1 room temperature (both as NTC 6.5 kΩ values via `temp2hex`, `0xFF` = not
connected), and unused sensor bytes default to `0xFF`.

The checksum of an outgoing frame is computed as the two's complement of the
sum of all preceding bytes: `(sum ^ 0xFF) + 1` (`commands.cpp:32-39`), stored
via `command_message_.back() = calcChecksum(command_message_, size() - 1)`
(`panasonic_heatpump.cpp:434` and three more call sites). The verifier checks
the inverse property `sum(all bytes) == 0`. Two implementations, one protocol —
change them together.

## SET encoding

Three setters in `panasonic_heatpump.cpp`, all following the same pattern
(guard → copy `CommandMessage` template → write byte → checksum → queue):

| Setter | Line | Behavior |
| --- | --- | --- |
| `set_command_high_nibble` | `:419` | keeps the low nibble from the last response byte |
| `set_command_low_nibble` | `:442` | keeps the high nibble from the last response byte |
| `set_command_byte` | `:463` | overwrites the whole byte |
| `set_command_curve` | `:480` | read-modify-write of a whole 8-byte curve block |

Rules that are easy to break:

- **The SET index equals the TOP index** of the response frame. The comments
  `// set5` … `// set11` in `climate/panasonic_heatpump_climate.cpp:47-79` and
  `water_heater/panasonic_heatpump_water_heater.cpp:38` are the only in-code
  hint. Renumbering one side without the other writes to the wrong field.
- **Guard checks the wrong length (known issue, review B1).** The guard tests
  `index` against the **203-byte response** but writes into the **111-byte
  command frame** (`:421-431` and the three siblings). Valid indices are
  `0 … 110`; index 110 is the checksum byte and would be overwritten silently.
- **Curve blocks are copied from the last response** because a zeroed command
  frame would reset the curve: zone 1 = bytes `75-78` + `86-89`, zone 2 =
  bytes `79-82` + `90-93` (`:490-511`). The same offsets appear a second time
  in `number/panasonic_heatpump_number.cpp:34-79` — they must stay in sync.
- Nibble setters underlay the neighbouring nibble from the **last received**
  frame, so two quick commands to the same byte can lose one update.

## Where offsets live

| Consumer | Highest index used | Notes |
| --- | --- | --- |
| `sensor/panasonic_heatpump_sensor.cpp` | 198 | also the 165-line `is_unsupported_` catalog (`:22-187`) |
| `text_sensor/panasonic_heatpump_text_sensor.cpp` | 192 | |
| `binary_sensor/panasonic_heatpump_binary_sensor.cpp` | 120 | |
| `climate/`, `water_heater/` | 141 | |
| `switch/panasonic_heatpump_switch.cpp` | 117 | |
| `number/panasonic_heatpump_number.cpp` | 106 | |
| `select/panasonic_heatpump_select.cpp` | 30 | |
| `panasonic_heatpump.cpp:369` | 199 | byte-199 rule |

Decode helpers take the frame plus an index (`getByteMinus128(data, 129)`);
some helpers read `data[index + 1]` without their own bounds check
(`getWordMinus1`, `decode.cpp:232`; `getPumpFlow`, `decode.cpp:286`) — the
203-byte guarantee is what makes them safe today.

Offsets are additionally mirrored as comments in `decode.cpp`
(`// TOP1 // input1 = data[169]`, `:283-285`). Those comments are the bridge to
HeishaMon and must move with an upstream sync.

## Model table

`KnownModels[91][10]` (`decode.cpp:37-129`) holds the model signature bytes;
`getTextState` reads the table length from `ModelNames[0] = "91"`
(`decode.h:93`, used as `atoi` input at `decode.cpp:335`). The constant
`NUMBER_OF_MODELS` (`decode.h:11`) is a third copy of the same number.
An unknown model returns `-1` → `"UNDEFINED"` → `unknown`, which looks like a
missing value rather than an unmatched signature.

## Checklist for protocol changes

1. Locate the topic in HeishaMon (`MQTT-Topics.md`, `ProtocolByteDecrypt.md`)
   and the Decode spreadsheet — ADR-002.
2. Confirm the offset against a raw capture (`log_uart_msg: true`), not only
   against the table.
3. Change decoder and encoder together; keep SET index == TOP index.
4. Add or extend a source guard in
   `tests/panasonic_heatpump/test_panasonic_heatpump_source_guards.py`.
5. Add the entity to a test YAML so the codegen path is compiled (section 6 of
   `docs/analysis/2026-12-repo-review.md` lists the paths that never were).
6. Update this file if a frame rule, size, or magic byte changed.
