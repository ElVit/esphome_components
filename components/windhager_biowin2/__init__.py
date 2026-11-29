import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import pins
from esphome.const import CONF_ID

CODEOWNERS = ["@elvit"]
DEPENDENCIES = []

CONF_RX_PIN = "rx_pin"
CONF_TX_PIN = "tx_pin"
CONF_DIR_PIN = "dir_pin"
CONF_ALLOW_TX = "allow_tx"
CONF_LOG_RAW_FRAMES = "log_raw_frames"
CONF_WINDHAGER_BIOWIN2_ID = "windhager_biowin2_id"

windhager_biowin2_ns = cg.esphome_ns.namespace("windhager_biowin2")
WindhagerBiowin2 = windhager_biowin2_ns.class_("WindhagerBiowin2", cg.Component)


def require_esp32_idf(config):
    """The RMT implementation needs the ESP-IDF driver API."""
    try:
        cv.only_on_esp32(config)
        cv.only_with_framework("esp-idf")(config)
    except cv.Invalid as err:
        raise cv.Invalid(
            f"{err}\n"
            "The windhager_biowin2 component requires ESP32 with ESP-IDF "
            "(new RMT RX driver)."
        ) from err
    return config


def _validate_tx(config):
    has_tx = CONF_TX_PIN in config
    has_dir = CONF_DIR_PIN in config

    if has_tx != has_dir:
        raise cv.Invalid("'tx_pin' and 'dir_pin' must be configured together")

    if config[CONF_ALLOW_TX] and not has_tx:
        raise cv.Invalid("'allow_tx: true' requires 'tx_pin' and 'dir_pin'")

    return config


CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(WindhagerBiowin2),
            cv.Required(CONF_RX_PIN): pins.internal_gpio_input_pin_schema,
            cv.Optional(CONF_TX_PIN): pins.internal_gpio_output_pin_schema,
            cv.Optional(CONF_DIR_PIN): pins.internal_gpio_output_pin_schema,
            cv.Optional(CONF_ALLOW_TX, default=False): cv.boolean,
            cv.Optional(CONF_LOG_RAW_FRAMES, default=True): cv.boolean,
        }
    ),
    require_esp32_idf,
    _validate_tx,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    rx_pin = await cg.gpio_pin_expression(config[CONF_RX_PIN])
    cg.add(var.set_rx_pin(rx_pin))

    if CONF_TX_PIN in config:
        tx_pin = await cg.gpio_pin_expression(config[CONF_TX_PIN])
        dir_pin = await cg.gpio_pin_expression(config[CONF_DIR_PIN])
        cg.add(var.set_tx_pin(tx_pin))
        cg.add(var.set_dir_pin(dir_pin))

    cg.add(var.set_allow_tx(config[CONF_ALLOW_TX]))
    cg.add(var.set_log_raw_frames(config[CONF_LOG_RAW_FRAMES]))
