"""
Positional entity identity for the panasonic_heatpump component.

``to_code()`` calls ``var.set_id(index)`` with the index of the key in ``TYPES``,
and the C++ adapter switches on that index. The binding is positional: reordering
one list without the other silently routes entities to the wrong decode case, so
the Python order is compared with the C++ enum order here.

See ``docs/development/conventions.md`` section 1.
"""

import ast
import os
import re

import pytest

COMPONENT_PATH = os.path.join(
    os.path.dirname(__file__), "..", "..", "components", "panasonic_heatpump"
)

PLATFORMS = [
    "binary_sensor",
    "climate",
    "number",
    "select",
    "sensor",
    "switch",
    "text_sensor",
    "water_heater",
]

ENUM_PATTERN = re.compile(r"enum\s+(\w+)\s*:\s*uint8_t\s*\{(?P<body>[^}]*)\}")


def _read(*parts):
    with open(os.path.join(COMPONENT_PATH, *parts), encoding="utf-8") as file:
        return file.read()


def _module_source(platform):
    return _read(platform, "__init__.py")


def _assignment(source, name):
    """Return the value node of the top-level assignment ``name``."""
    for node in ast.parse(source).body:
        if not isinstance(node, ast.Assign):
            continue
        for target in node.targets:
            if isinstance(target, ast.Name) and target.id == name:
                return node.value
    raise AssertionError(f"{name} is not assigned at module level")


def _types(source):
    """Return the ``CONF_*`` names of ``TYPES`` in declaration order."""
    value = _assignment(source, "TYPES")
    assert isinstance(value, ast.List), "TYPES must be a list literal"
    for element in value.elts:
        assert isinstance(
            element, ast.Name
        ), f"TYPES may only contain CONF_* names, found {ast.dump(element)}"
    return [element.id for element in value.elts]


def _cpp_enum(platform):
    """Return the enum name and its members in declaration order."""
    header = _read(platform, f"panasonic_heatpump_{platform}.h")
    matches = ENUM_PATTERN.findall(header)
    assert len(matches) == 1, f"{platform} header must declare exactly one uint8_t enum"

    match = ENUM_PATTERN.search(header)
    members = [member.strip() for member in match.group("body").split(",")]
    return match.group(1), [member for member in members if member]


@pytest.mark.parametrize("platform", PLATFORMS)
def test_types_order_matches_cpp_enum(platform):
    """``TYPES`` order and the C++ ``*Ids`` enum order must be identical."""
    python_ids = _types(_module_source(platform))
    enum_name, cpp_ids = _cpp_enum(platform)

    assert enum_name.endswith("Ids"), f"{platform} enum is not named *Ids"
    assert python_ids, f"{platform} TYPES is empty"
    assert python_ids == cpp_ids, (
        f"{platform}: TYPES order differs from {enum_name}. "
        "Every entity would switch on the wrong decode case; append new keys "
        "at the end of both lists instead of reordering."
    )


@pytest.mark.parametrize("platform", PLATFORMS)
def test_entity_ids_are_unique(platform):
    """A duplicated key would share an enum value and decode case."""
    python_ids = _types(_module_source(platform))
    duplicates = sorted({key for key in python_ids if python_ids.count(key) > 1})

    assert not duplicates, f"{platform} TYPES contains duplicates: {duplicates}"


def test_select_options_match_types():
    """``CONF_SELECTS`` is indexed by the position in ``TYPES``."""
    source = _module_source("select")
    python_ids = _types(source)
    options = ast.literal_eval(_assignment(source, "CONF_SELECTS"))

    assert len(options) == len(python_ids), (
        "select: CONF_SELECTS has "
        f"{len(options)} option lists for {len(python_ids)} TYPES entries"
    )

    for key, option_list in zip(python_ids, options):
        assert option_list, f"select: {key} has an empty option list"
