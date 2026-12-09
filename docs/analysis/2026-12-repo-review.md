# Repository review,2026-12

Read-only analysis of the whole repository. No file was modified while it was
produced. Every finding carries a location (`file:line`) and is marked:

- **CONFIRMED** — visible in the code or in a checked-in file.
- **HYPOTHESIS** — reasoned from the code, needs verification with a built
  firmware, an installed ESPHome, or real hardware.

Not executed in this review (environment or scope): `pytest`, `esphome config`,
`clang-format`, `black`, `flake8`, firmware builds. All C++/Python findings are
from static reading. Sub-findings for the three main areas came from parallel
read-only code reviews of the heat pump core, the entity platforms/schemas, and
`maidesite_desk`.

Snapshot basis: branch `docs/project-memory`, commit `5c0c66b` plus the
uncommitted documentation changes listed at the end.

## 1. Project structure and purpose

| Path | Purpose | Assessment |
| --- | --- | --- |
| `components/panasonic_heatpump/` | Aquarea heat pump over CN-CNT (9600 8E1, fixed 203-byte frame), ESP32 + ESP-IDF only | Main component, actively maintained (~5 000 LOC C++ + ~4 000 lines of Python schema) |
| `components/maidesite_desk/` | Maidesite standing desk over UART | Working but clearly less mature |
| `tests/<component>/` | Unit tests (schema), integration (`esphome config`), board YAML fixtures | Present, coverage gaps (section 6) |
| `.github/workflows/` | Two workflows: firmware build matrix, `clang-format`, `black`/`flake8`, pytest + Codecov | Present, inconsistent between components |
| `.agents/skills/` | Six project skills (entities, HeishaMon sync, issue analysis, Git workflow) | Well kept |
| `.opencode/` | `agents/reviewer.md`, `commands/start.md`, `commands/wrap-up.md` | Working (verified) |
| `docs/` | Architecture, ADR-001…005, development guides | Extended in this session |
| `prototypes/` | Exploratory protocol notes, never built or tested | Drifted from the code (B34) |
| `AGENTS.md` / `PROJECT.md` / `STATE.md` | Project memory (ADR-004) | Partly uncommitted |

**CONFIRMED:** there is no release/tagging workflow. The component reports
`0.0.11` while the newest tags are `0.0.10` and an inconsistent mix of `0.0.x`
and `v0.0.x`.

## 2. Architecture

### 2.1 `panasonic_heatpump` (the robust half)

```text
update() [3s] → queue_request(PollingFrame[111B])
   │
   ├─ uart_task (FreeRTOS, priority idle+1, stack 4096)
   │    receive_from_uart(): start byte {0x31,0x71,0xF1} → header
   │    → length check (message[1]+3 in [6,203]) → body → checksum (sum == 0)
   │    → new vector → response_queue(8) ─► forwarded to CZ-TAW1 under mutex
   │
   └─ loop() as a 12-state machine (one publish step per call)
        READ_RESPONSE → type 0x10 STANDARD → PUBLISH_SENSOR → BINARY → TEXT
                      → NUMBER → SELECT → SWITCH → CLIMATE → WATER_HEATER
                      type 0x21 EXTRA      → PUBLISH_EXTRA_SENSOR (xtop*)
                      byte[199] > 0x02     → queue EXTRA polling request
                    → SEND_REQUEST (paced by request_send_interval) → …
```

CONFIRMED strengths:

- Only `loop()` publishes; the tasks never touch an entity — the rule in
  `docs/architecture/overview.md:93` is kept.
- Queue/pointer ownership is correct: every `new std::vector` has a matching
  `delete` (`panasonic_heatpump.cpp:192, 216, 357, 381, 415`), no leak in any
  path.
- Two-stage frame validation (task: start byte, header, length, checksum;
  loop: exact 203 bytes at `panasonic_heatpump.cpp:390`).
- All eight platform adapters guard `data.empty()`.
- Unsupported-value policy is documented and regression-tested for
  sensor/text/select (ADR-005).

CONFIRMED weaknesses: see section 5.1 (B1–B14).

### 2.2 `maidesite_desk` (the weak half)

Plain `Component`, everything synchronous in `loop()`: a byte scanner
(`0xF2 0xF2 … 0x7E`), three one-shot requests in `setup()`, no polling, no
timeout. Framing, decoding, logging and actions all live in a single
390-line file (`maidesite_desk.cpp`). There is no `decode.*`/`commands.*`
split as in the heat pump component, so nothing of it is unit-testable.

### 2.3 Entity model (ADR-003)

Positional coupling in two directions: Python `TYPES` order → C++ `enum` →
`switch (this->id_)`.

CONFIRMED by comparing all eight platforms: `TYPES`, the `cv.Optional` keys and
the C++ enum agree exactly today (sensor 134/134, binary_sensor 40/40,
text_sensor 32/32, number 40/40, select 14/14, switch 16/16, climate 3/3,
water_heater 1/1), and `CONF_SELECTS` has 14 sublists for 14 `TYPES`.

CONFIRMED gap: **no test asserts this invariant**, although
`.agents/skills/panasonic-heatpump-entities/SKILL.md:48` calls reordering the
most dangerous change in the project.

## 3. Dependencies and data flow

- Runtime: ESPHome core, `uart`, ESP-IDF (heat pump) or ESP-IDF/Arduino (desk;
  CI only builds esp-idf).
- No external protocol library: HeishaMon is the reference (ADR-002),
  implemented as hard-coded byte offsets.
- Hotspot: ~190 fixed byte offsets across ten files, guaranteed only by
  `check_response_length()` (`panasonic_heatpump.cpp:390`, exactly `== 203`).
  Adapters check only `data.empty()`, never the offset they read.
- CZ-TAW1 path: second UART, `UARTClientAccessGuard` mutex,
  `uart_client_timeout_` (default 10 s) with the `uart_client_timed_out`
  binary sensor.
- Undocumented magic value: `heatpump_default_message_[199] > 0x02`
  (`panasonic_heatpump.cpp:369`) switches the whole XTOP/EXTRA polling on and
  off, with only a `ESP_LOGD` when it triggers.

## 4. ESPHome API usage

| API / pattern | Where |
| --- | --- |
| `cg.PollingComponent` + `uart.UARTDevice` | heat pump (`panasonic_heatpump/__init__.py:36-38`); desk only `cg.Component` |
| `uart.final_validate_device_schema` | heat pump 9600 **8E1** (`:60-66`); desk only `baud_rate=9600` (`maidesite_desk/__init__.py:29-31`) |
| `MULTICONF = True` | both — but the parent key is `"panasonic_heatpump"` **without** an `_id` suffix, undocumented |
| Platform guards | `cv.only_on_esp32` + `cv.only_with_framework("esp-idf")` with a helpful message including the branch hint |
| `cv.rename_key` | `error_reset` → `set48` with a version bound (`switch/__init__.py:107-121`) |
| `SUB_*` macros | desk only; the heat pump uses its own vectors plus `add_*` methods |
| `cg.register_parented` | desk only; heat pump calls `set_parent` manually |
| Entity/state/device classes | unevenly distributed (B19) |

## 5. Findings

### 5.1 CONFIRMED bugs with location

#### `panasonic_heatpump`

| # | Finding | Location |
| --- | --- | --- |
| B1 | **Setters validate the wrong vector length.** `set_command_*` compares `index` against the **203-byte response** but writes into the **111-byte command frame** → out-of-bounds from index 111. Current callers use ≤ 93, so it does not trigger today; `index == 110` (the checksum byte) would be silently overwritten by `command_message_.back()`. The source-guard test pins exactly this incomplete check. | `panasonic_heatpump.cpp:421-431, 442, 463, 482`; `tests/panasonic_heatpump/test_panasonic_heatpump_source_guards.py:39-42` |
| B2 | **Unsigned underflow makes the 5 s startup guard ineffective.** `millis() - request_send_time_` with the initial value `5000` yields a large number for `millis() < 5000`, so the condition is false and sending starts immediately. The comment describes the opposite behavior. | `panasonic_heatpump.h:147`, `panasonic_heatpump.cpp:398` |
| B3 | **`delay(10)` runs for every frame regardless of `log_uart_msg`.** `write_uart_log` is called twice per poll from the main loop → ≥ 20 ms blocked per polling round; with the hex dump about 50 ms. The `delay` sits outside the log macro. | `helpers.cpp:31-32, 41-44`; callers `panasonic_heatpump.cpp:354, 408` |
| B4 | **No drain after a header failure.** Rejected bytes stay in the RX buffer, so the next call treats payload bytes as start bytes (`0x31/0x71/0xF1` occur in payloads), producing phantom frames and one `ESP_LOGW "Invalid start byte"` per byte with no rate limit. | `panasonic_heatpump.cpp:253-256, 274-275` |
| B5 | **TX errors are invisible.** `write_array()` returns `void`; the component still sets `request_send_time_ = millis()` and treats the frame as sent. Upstream marks the whole bus as failed on a partial write. | `panasonic_heatpump.cpp:413-416` |
| B6 | Return values of `xTaskCreatePinnedToCore` are ignored — on memory pressure there is no UART handling, no message, and the queues fill up. | `panasonic_heatpump.cpp:69-79` |
| B7 | `mark_failed()` aborts `setup()` (tasks never start) but `loop()`/`update()` are not guarded against `is_failed()` or null handles. | `panasonic_heatpump.cpp:50, 58, 64` vs. `:351` |
| B8 | Log format uses `%u` for `size_t` and for an `int` literal. | `panasonic_heatpump.cpp:393` |
| B9 | `&data[0]` / `data[0]` without a length check in the log helpers (formally undefined behavior). | `helpers.cpp:9, 17, 48` |
| B10 | `getErrorInfo` produces values such as `HFFFFFFEF` for `errorNumber < 17` (no overflow, implausible output). | `decode.cpp:312, 317` |
| B11 | The out-of-line `constexpr` definition list is redundant and already incomplete (`DHWSensorSelection` missing). | `decode.cpp:5-34`, `decode.h:84` |
| B12 | **The model count is synchronized by hand in three places:** `NUMBER_OF_MODELS 91`, `ModelNames[0] = "91"` (used as the table length), and the row count of `KnownModels`. | `decode.h:11, 93`, `decode.cpp:37-129` |
| B13 | Duplication: ~100 lines of near-identical setters, a duplicated zone block, eight identical publish loops in one `switch` (≈55 lines → array). | `panasonic_heatpump.cpp:419-522, 490-512, 118-171` |
| B14 | Dead code: `InitialRequest`/`InitialResponse`, `INIT_REQUEST_SIZE`, `INIT_RESPONSE_SIZE`, `OPTIONAL_MESSAGE_SIZE`, `enum RequestType`, `temp2hex`, `setByte6`, `setDemandControl`. | `commands.cpp:5-9, 106-147`, `commands.h:5-15, 39-40`, `panasonic_heatpump.h:42-48` |

#### Platforms and schemas

| # | Finding | Location |
| --- | --- | --- |
| B15 | **Three different UNDEFINED policies** (sensor → `NAN` + flag, text → `"unknown"`, select → freeze the state) **and no filter at all** in number/climate/water_heater — there a value such as `-128 °C` reaches the entity state directly, covered neither by code nor by documentation. | `sensor/panasonic_heatpump_sensor.cpp:870`, `text_sensor/panasonic_heatpump_text_sensor.cpp:192`, `select/panasonic_heatpump_select.cpp:158` vs. `number/panasonic_heatpump_number.cpp:343-357`, `climate/panasonic_heatpump_climate.cpp:104`, `water_heater/panasonic_heatpump_water_heater.cpp:61` |
| B16 | `control()` publishes the member `state` (old value) instead of the parameter `value`; the desk implementation does it correctly. | `number/panasonic_heatpump_number.cpp:139` vs. `maidesite_desk/number/maidesite_desk_number.cpp:15` |
| B17 | `water_heater` declares `cg.Component` in Python but does not inherit it, and is the only platform without `register_component`. | `water_heater/__init__.py:34-36, 50-60` |
| B18 | `number_options` forces `step >= 1.0` while climate allows `0.5` — inconsistent. | `number/__init__.py:110` vs. `climate/__init__.py:32` |
| B19 | Metadata gaps: 7 sensors without `state_class`; `top147` uses the literal `"kW"` instead of `UNIT_KILOWATT` and has no `DEVICE_CLASS_POWER`; 21 binary sensors without `device_class`; select/switch have no icons and no `entity_category` at all (`set48` should be CONFIG); 24 numbers without `entity_category`. | `sensor/__init__.py:384-390, 1000-1010, 1008`, `binary_sensor/__init__.py`, `select/__init__.py:118-167`, `switch/__init__.py:51-105` |
| B20 | Duplicated constants: `ICON_PUMP`, `ICON_GAUGE`, `ICON_COUNTER` defined twice; `CONF_COOL_MODE` in two files. | `sensor/__init__.py:36-41`, `text_sensor/__init__.py:22-23`, `select/__init__.py:10` + `climate/__init__.py:15` |

#### `maidesite_desk`

| # | Finding | Location |
| --- | --- | --- |
| B21 | **Out-of-bounds reads:** `decode_response` never checks `size()`; a 4-byte frame `F2 F2 01 7E` reaches `case 0x01` and reads `message[4..7]`. | `maidesite_desk.cpp:96, 122, 150-155` |
| B22 | **`goto_height` truncates the decimal part:** `(int)height * 10` turns `100.4 cm` into `100.0 cm`; the number step is 0.2 cm, so it happens almost every time. | `maidesite_desk.cpp:338-339` |
| B23 | Blocking code in the main loop: `delay(10)` per frame and per log chunk, `delay(100)` per command; `goto_height` blocks ≈300 ms. | `maidesite_desk.cpp:93, 83, 252, 264, 337-343` |
| B24 | No checksum check (self-documented `// ToDo`), `param_count` is never evaluated, `0x7E` in the payload ends the frame early (documented by the author). | `maidesite_desk.cpp:21-26, 88` |
| B25 | Dead entities/code: the `unit` sensor never publishes (code commented out), `SUB_BUTTON(unit)` has no Python counterpart, `set_id()` is never read (dispatch is by pointer comparison). | `maidesite_desk.cpp:228-232`, `maidesite_desk.h:39`, `number/maidesite_desk_number.h:13,18` |
| B26 | The `0x20` handler logs `message[5]` but tests `message[4]`, and only has an `if (… == 0)` branch — when a limit **is** set, `limit_max_`/`limit_min_` are never updated. | `maidesite_desk.cpp:122, 125-146` |
| B27 | The `new_height == current_height_` dedup returns before recomputing `height_pct`, so the percentage stays stale after a limit change (exact float comparison). | `maidesite_desk.cpp:97-98` |
| B28 | `goto_max`/`goto_min` use limits that are still `0` until the first `0x20` frame arrives → a move-to-0 command. | `maidesite_desk.h:109-113`, `maidesite_desk.cpp:329-343` |

#### Repository level

| # | Finding | Location |
| --- | --- | --- |
| B29 | The desk example YAML uses the wrong top-level key `maidesite_desk_controller:`; `esphome config` fails on it, and no CI workflow validates `example_*.yaml`. | `example_maidsite_desk.yaml:40` |
| B30 | Name conflict: the file is `example_maidsite_desk.yaml` ("maidsite"), while `AGENTS.md:73` names the correct, non-existent `example_maidesite_desk.yaml`. | `AGENTS.md:73` |
| B31 | Broken links: the desk README linked `example_basic.yaml` and `example_full.yaml`, which do not exist (fixed during the documentation pass to point at `example_maidsite_desk.yaml` and the full test fixture). The `components/common_includes.h` reference is intentional: the README tells the user to create that file themselves (line 195). | `components/maidesite_desk/README.md:93-94` |
| B32 | CI inconsistency: the desk workflow uses Python 3.11, the heat pump workflow 3.12 with the comment "ESPHome >= 2026.7 requires >= 3.12". | `.github/workflows/test_maidesite_desk.yml:73,100` vs. `test_panasonic_heatpump.yml:3-4` |
| B33 | `pytest.ini` always forces html/xml coverage reports and fixes `source = components/panasonic_heatpump`, so desk runs measure the wrong component; `htmlcov/` and `coverage.xml` are missing from `.gitignore`. | `pytest.ini`, `.gitignore` |
| B34 | Documentation drift: `prototypes/panasonic_heatpump/code-gen-result.md` uses helper names that no longer exist after the rename (`getIntMinus128`, `getBoolState`, `getWord`); `docs/architecture/components.md:86-87` lists the desk `unit` sensor/button as working; test commands are documented three times (`tests/README.md`, `tests/<component>/README.md`, `docs/development/testing.md`). | see the files |

### 5.2 HYPOTHESES — need verification

| # | Hypothesis |
| --- | --- |
| H1 | The heat pump UART is used without a mutex from the task (RX) and the loop (TX) while the client UART is protected — probably works because of ESP-IDF internal driver synchronization, but the asymmetry is not justified structurally (`panasonic_heatpump.cpp:188` vs. `:413`). |
| H2 | `read_array()` can hold the mutex for up to 100 ms (`check_read_timeout_`) — only relevant if `uart_client_id` points at the same `uart` ID as `uart_id`. |
| H3 | With a CZ-TAW1 configured the component does not poll by itself for the first ~10 s (`last_client_request_time_{0}` plus the gate in `update()`) — plausible intent, undocumented. |
| H4 | The EXTRA frame must also be exactly 203 bytes; a shorter XTOP frame would be dropped and `xtop*` would never publish (related to issue #40, different mechanism). |
| H5 | Read-modify-write race: nibble setters take the byte from the *last* response, so a concurrent command to the same byte can be lost. |
| H6 | Select values outside the configured option list (for example `COOL`/`AUTO` without `cool_mode`) are rejected by ESPHome as invalid options — the same symptom as `UNDEFINED`, just not caught. |
| H7 | The desk `unit` sensor may not even compile: `sensor.sensor_schema()` without a class plus `register_component`/`register_parented` on a plain `sensor::Sensor`. The path was never built. |
| H8 | An unguarded task start (B6) and `loop()` after `mark_failed()` (B7) can cause a silent outage; historically ESPHome calls `loop()` for failed components too. |
| H9 | The `delay()` load (B3/B23) risks watchdog resets or API latency when logging is enabled — depends on the framework stack. |

### 5.3 What is solid

- No memory leak in any queue path; explicit `delete` after `std::move`.
- Two-stage frame validation with a length floor that prevents underflow.
- Atomic timestamp for the client watchdog, RAII mutex guard.
- Source-guard regression tests for the setter guards, the sensor enum and the
  UNDEFINED policy of sensor/text/select.
- `rename_key` migration with a version bound.
- Skills document the dangerous invariants instead of leaving them tribal.

## 6. Missing tests and compatibility

CONFIRMED by comparing `TYPES` with the test YAMLs:

- Codegen paths that are never compiled: `text_sensor top143`,
  `select set43/set44/set45`, `climate tank`,
  `binary_sensor uart_client_timed_out` (also missing from
  `test_panasonic_heatpump_cztaw1.yaml` although `uart_client_id` is set there),
  desk `unit`.
- **No test executes `CONFIG_SCHEMA` for real** — `assert "id" in config` is
  tautological; there is no `to_code` test beyond `assert callable(to_code)`.
- **No test of the central invariant `TYPES` order == C++ enum**, nor of
  `CONF_SELECTS`/`CONF_NUMBERS` length against the decode tables.
- No negative validation tests (wrong baud rate, `step: 0.5` on a number,
  unknown key), no MULTICONF test, no `cv.rename_key` test.
- No source-guard equivalent for `maidesite_desk` (exactly the class of B21);
  its unit tests only assert dict keys.
- `example_*.yaml` files are not validated by any workflow → B29 stays
  invisible.
- C++ coverage is zero; only Python is measured.

Compatibility:

- Desk CI on Python 3.11 vs. current ESPHome requiring ≥ 3.12 (B32) — HYPOTHESIS
  that the desk job resolves an older ESPHome and tests a stale state.
- `PROJECT.md` promises "ESP32/ESP8266, ESP-IDF and Arduino" for the desk, the
  CI matrix builds only `esp32s2`, `esp32c3`, `full` with esp-idf.
- `cv.rename_key(..., removed_in="0.1.0")` against component version `0.0.11`
  — the migration window is never reached.
- Version/tag drift, no release workflow.

## 7. Improvement backlog (ranked by value/effort)

1. **Guard against the command frame length (B1)** — check `index` against
   `command_message_.size()`, adjust the source-guard test. Smallest change,
   highest safety win.
2. **Test the `TYPES` ↔ enum invariant** — a Python test that parses the C++
   headers; protects all eight platforms and the positional coupling.
3. **One unsupported-value policy** — wire number/climate/water_heater into
   `report_unsupported_values` instead of running three parallel strategies
   (finish ADR-005).
4. **Concentrate the `delay()` calls** — gate B3 behind the log flag; replace
   B23 with queueing/pacing as in the heat pump (the pattern from issue #41).
5. **Bring `maidesite_desk` up to the heat pump patterns** — bounds guard in
   `decode_response`, keep the float in `goto_height`, a timeout option, a
   separate decode module, an unknown-value concept.
6. **Reduce duplication** — setter builder, publish loops as an array, shared
   `to_code` helper.
7. **Remove dead code** (B14, B25) and derive the model count from one source
   (B12).
8. **Consolidate CI** — Python 3.12 everywhere, validate the example YAMLs,
   coverage source per suite, ignore coverage artifacts.
9. **Release process** — unify tags to `v0.0.x` and tie them to
   `PANASONIC_HEATPUMP_VERSION`.

## 8. Documentation structure for future sessions

Implemented together with this review (see `AGENTS.md` for the loading rules):

```text
Layer 1 – always loaded (AGENTS.md + opencode.jsonc instructions)
  AGENTS.md      working rules, session start, repository map
  PROJECT.md     purpose, components, architecture paragraph, ADR table
  STATE.md       focus, open tasks, known limitations, recent changes

Layer 2 – loaded on demand (project skills)
  .agents/skills/*  how to add entities, sync HeishaMon, triage issues, Git

Layer 3 – look up when needed (docs/)
  docs/architecture/overview.md    data flow, threads, loop state machine
  docs/architecture/components.md  byte layout, entity model, per platform
  docs/architecture/protocol.md    the 203-byte contract, offsets, checksum
  docs/architecture/dependencies.md runtime and tooling versions
  docs/development/testing.md      test setup, CI matrix (single source)
  docs/development/debugging.md    symptom → cause, issue-derived
  docs/development/conventions.md  invariants, policies, style rules
  docs/triage/issues.md            living issue watch
  docs/decisions/ADR-*.md          why it is like this
  docs/analysis/*.md               point-in-time reviews (this file)
  components/<name>/README.md      user documentation, model matrix
```

Hygiene rules adopted in `AGENTS.md`: one source of truth per fact (test
commands only in `testing.md`, model matrix only in the component README, issue
knowledge only in `docs/triage/issues.md`), `STATE.md` keeps pointers instead
of copies, and `prototypes/` is explicitly stale reference material.

## 9. Change log of this review

- Files created: `docs/analysis/2026-12-repo-review.md` (this file),
  `docs/architecture/protocol.md`, `docs/development/conventions.md`,
  `docs/triage/issues.md`.
- Files edited for consistency with this review: `AGENTS.md` (documentation
  map, hygiene rules, corrected example file name), `PROJECT.md`, `STATE.md`
  (issue watch moved to `docs/triage/issues.md`), `README.md`,
  `docs/architecture/overview.md`, `docs/architecture/components.md`,
  `docs/development/testing.md`, `tests/README.md`,
  `components/maidesite_desk/README.md` (broken example links),
  `.opencode/commands/start.md` and `wrap-up.md` (documentation map).
- Also uncommitted from the preceding issue review: `docs/decisions/README.md`,
  `docs/development/debugging.md`, `docs/decisions/ADR-005-report-unknown-fields.md`.
- Not changed: any C++ or Python source, `pytest.ini`, CI workflows,
  `example_*.yaml`, `prototypes/`. Those belong to the improvement backlog in
  section 7.
- Nothing was committed.
