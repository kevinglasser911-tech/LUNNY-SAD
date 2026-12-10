"""Check package import and HA platform compatibility in the actual Core image."""
import importlib
import json
import pathlib
import sys
import struct
sys.path.insert(0, str(pathlib.Path(__file__).parents[1]))
root = pathlib.Path(__file__).parents[1] / "custom_components/lunny_sad"
from custom_components.lunny_sad.api import validate_status, BOOL_FIELDS, NUMBER_FIELDS
from custom_components.lunny_sad.config_flow import LunnyFlow
from homeassistant.helpers.selector import TextSelector, TextSelectorConfig, TextSelectorType
assert TextSelector(TextSelectorConfig(type=TextSelectorType.PASSWORD))("test") == "test"
assert hasattr(LunnyFlow, "async_step_reconfigure")
for platform in ("sensor", "switch", "button", "binary_sensor"):
    assert callable(importlib.import_module("custom_components.lunny_sad." + platform).async_setup_entry)
assert len(importlib.import_module("custom_components.lunny_sad.sensor").SPECS) == 10
assert validate_status({"api": 1, "id": "abcdef", **dict.fromkeys(BOOL_FIELDS, False), **dict.fromkeys(NUMBER_FIELDS, 0)})["id"] == "abcdef"
for file, size in (("icon.png", 256), ("icon@2x.png", 512), ("dark_icon.png", 256), ("dark_icon@2x.png", 512)):
    data = (root / "brand" / file).read_bytes()
    assert data[:8] == b"\x89PNG\r\n\x1a\n"
    assert struct.unpack(">II", data[16:24]) == (size, size)
assert json.loads((root / "manifest.json").read_text())["domain"] == "lunny_sad"
print("Actual HA Core imports, password selector, all platforms, API and brand image headers OK")
