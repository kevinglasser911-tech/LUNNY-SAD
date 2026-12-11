#!/usr/bin/env python3
"""Check that the published firmware, installer and demo agree on one version."""
import json
import pathlib
import re
import sys
root = pathlib.Path(sys.argv[1]) if len(sys.argv)>1 else pathlib.Path(__file__).resolve().parents[1]
firmware = pathlib.Path(sys.argv[2]) if len(sys.argv)>2 else root / "Lunny_Sad_v15_Green"
v = json.loads((root/"web-installer/manifest.json").read_text())["version"]
assert re.fullmatch(r"\d+\.\d+\.\d+(?: beta)?",v), v
def check(path, expected):
    s=path.read_text(encoding="utf-8")
    assert expected in s, (str(path),expected)
    return s
check(firmware/"Lunny_Sad_v15_Green.ino", f"Lunny Sad v{v} /")
check(firmware/"setup_routes.h", r'\"version\":\"'+v.replace(" ","-")+r'\"')
check(firmware/"setup_page.h",f'id="version">{v}</strong>')
web=check(firmware/"web_page.h",f'<strong>{v}</strong>')
assert f"v{v}</span>" in web
assert f"Версия ядра: <b>{v}</b>" in web
check(root/"web-installer/index.html", f'id="version">v{v}</strong>')
check(root/"README.md", f'alt="v{v}"')
check(root/"docs/SETUP_RU.md", f"Версия исходников: **v{v}**")
check(root/"web-installer/demo/build_demo.py", f"актуальная версия · {v}")
check(root/"docs/images/update.svg", f">{v}</text>")
if "beta" not in v:
    for path in (firmware/"Lunny_Sad_v15_Green.ino",firmware/"web_page.h",firmware/"setup_page.h",firmware/"setup_routes.h",root/"web-installer/index.html",root/"web-installer/demo/build_demo.py"):
        assert not re.search(re.escape(v)+r"[-_ ]beta",path.read_text(encoding="utf-8")), path
print("Consistent firmware, docs, demo and installer version:",v)
