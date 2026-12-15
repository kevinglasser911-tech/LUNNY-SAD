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

# State-dependent card metadata, old firmware, missing sensors and recovery.
from types import SimpleNamespace
from unittest.mock import patch
from custom_components.lunny_sad import LunnyCoordinator, persistent_notification
from custom_components.lunny_sad.sensor import LunnySensor, SPECS

coordinator = SimpleNamespace(
    hass=object(), device_id="12abcd", failures={}, data={"used1": 60},
    last_update_success=True,
)
sensor = LunnySensor(coordinator, *next(row for row in SPECS if row[0] == "used1"))
assert sensor.unique_id == "12abcd_used1"
attrs = {"lunny_device": "12abcd", "lunny_key": "used1"}
assert sensor.extra_state_attributes == attrs
for pct in [True, -1, 101, "70", None, 0, 70, 100]:
    coordinator.data["progress1"] = pct
    expected = {**attrs, "light_goal_percent": pct} if type(pct) is int and 0 <= pct <= 100 else attrs
    assert sensor.extra_state_attributes == expected

with patch.object(persistent_notification, "async_create") as create, patch.object(
    persistent_notification, "async_dismiss"
) as dismiss:
    def reading(valid):
        LunnyCoordinator._check_sensors(
            coordinator, {"luxValid": False, "bmpValid": False, "ahtValid": valid}
        )

    for valid in (False, False, True, False, True, False):
        reading(valid)
    assert not create.called
    reading(False)
    reading(False)
    assert create.call_count == 1
    reading(True)
    assert dismiss.call_count == 1
    assert dismiss.call_args.args[1] == create.call_args.kwargs["notification_id"]
print("Card attributes and notification lifecycle OK")
