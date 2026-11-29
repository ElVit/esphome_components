import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import sensor

from .. import (
    CONF_WINDHAGER_BIOWIN2_ID,
    WindhagerBiowin2,
    windhager_biowin2_ns,
)

CONF_NV_INDEX = "nv_index"
CONF_NV_SELECTOR = "nv_selector"
CONF_SOURCE_NODE = "source_node"
CONF_VALUE_TYPE = "value_type"

WindhagerBiowin2Sensor = windhager_biowin2_ns.class_(
    "WindhagerBiowin2Sensor", sensor.Sensor
)

NvValueType = windhager_biowin2_ns.enum("NvValueType")

VALUE_TYPES = {
    "temp": NvValueType.TEMP,
    "temp_p": NvValueType.TEMP_P,
    "count": NvValueType.COUNT,
    "rpm": NvValueType.RPM,
    "time_hour": NvValueType.TIME_HOUR,
    "mass_kilo": NvValueType.MASS_KILO,
    "lev_percent": NvValueType.LEV_PERCENT,
    "lev_cont": NvValueType.LEV_CONT,
    "display": NvValueType.DISPLAY,
}


def _validate_nv_source(config):
    if (CONF_NV_INDEX in config) == (CONF_NV_SELECTOR in config):
        raise cv.Invalid(
            "Set exactly one of 'nv_index' (NV fetch response) or "
            "'nv_selector' (broadcast selector)."
        )
    return config


CONFIG_SCHEMA = cv.All(
    sensor.sensor_schema(WindhagerBiowin2Sensor).extend(
        {
            cv.GenerateID(CONF_WINDHAGER_BIOWIN2_ID): cv.use_id(WindhagerBiowin2),
            cv.Optional(CONF_NV_INDEX): cv.int_range(min=0, max=255),
            cv.Optional(CONF_NV_SELECTOR): cv.int_range(min=0, max=0x3FFF),
            cv.Optional(CONF_SOURCE_NODE, default=0): cv.int_range(min=0, max=127),
            cv.Optional(CONF_VALUE_TYPE, default="count"): cv.enum(
                VALUE_TYPES, lower=True
            ),
        }
    ),
    _validate_nv_source,
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_WINDHAGER_BIOWIN2_ID])
    var = await sensor.new_sensor(config)

    if CONF_NV_INDEX in config:
        cg.add(var.set_nv_index(config[CONF_NV_INDEX]))
    if CONF_NV_SELECTOR in config:
        cg.add(var.set_nv_selector(config[CONF_NV_SELECTOR]))

    cg.add(var.set_source_node(config[CONF_SOURCE_NODE]))
    cg.add(var.set_value_type(config[CONF_VALUE_TYPE]))
    cg.add(parent.register_sensor(var))
