#!/usr/bin/env python3
"""Publish a versioned copy of the exact current BIN, preserving the legacy OTA URL."""
import json
import pathlib
import re
import sys

root = pathlib.Path(sys.argv[1])
manifest = json.loads((root / "manifest.json").read_text(encoding="utf-8"))
version = re.fullmatch(r"(\d+\.\d+(?:\.\d+)?)(?:[ -](beta))?", manifest["version"], re.I)
assert version, "Invalid manifest version"
name = "lunny-sad-esp8266-v" + version[1] + ("-beta" if version[2] else "") + ".bin"
source = root / "firmware" / "lunny-sad-esp8266.bin"
data = source.read_bytes()
assert 4096 <= len(data) < 4 * 1024 * 1024 and data[0] == 0xE9
target = root / "firmware" / name
target.write_bytes(data)
assert target.read_bytes() == source.read_bytes()
index = root / "index.html"
html = index.read_text(encoding="utf-8")
assert html.count("__FIRMWARE_FILENAME__") == 3, "Missing filename template"
html = html.replace("__FIRMWARE_FILENAME__", name)
assert f'href="./firmware/{name}" download="{name}"' in html
index.write_text(html, encoding="utf-8")
print("Versioned firmware download:", name, len(data), "bytes")
