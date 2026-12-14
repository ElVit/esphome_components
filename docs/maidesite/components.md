# Maidesite Desk — Component Details

Path: `components/maidesite_desk/`

Controls a Maidesite standing desk over UART at 9600 baud.

## Configuration

| Option | Default | Meaning |
| --- | --- | --- |
| `log_uart_msg` | `false` | Hex dump of raw frames |

No platform restriction: works with ESP-IDF and Arduino, ESP32 and ESP8266.

## Entities

| Platform | Entities |
| --- | --- |
| `sensor` | `height_abs`, `height_pct`, `height_min`, `height_max`, and four memory positions (`unit` is in the schema but never publishes — review B25) |
| `button` | `step_up`, `step_down`, `stop`, `goto_max`, `goto_min`, four `goto_m*`, four `save_m*` |
| `number` | `height_abs`, `height_pct` |

## Code map

`maidesite_desk.h/.cpp` holds the request/response parser and the public
action methods usable from lambdas (`request_*`, `step_up`, `goto_height`, ...).
Platform adapters in `sensor/`, `button/`, `number/` are thin wrappers.

The entity README
([components/maidesite_desk/README.md](../../components/maidesite_desk/README.md))
documents configuration and usage for users.

## Related documents

- `docs/maidesite/overview.md` — data flow and parser gaps
- `docs/development/testing.md` — test suites and CI matrix
