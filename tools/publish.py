"""Publish one verified Dashcam artifact, retaining Homebrew version history."""
import json
from pathlib import Path
import subprocess
import sys

repo = Path(__file__).resolve().parents[1]
store = Path(sys.argv[1]).resolve()
source = json.loads((store / "spappstore.json").read_text())
dest = json.loads((repo / "spappstore.json").read_text())
apps = source["apps"]
if len(apps) != 1 or apps[0]["id"] != "0x000000F7":
    sys.exit("Unexpected app in artifact")
new = apps[0]
if new.get("ihu") != ["3.2"]:
    sys.exit("Unexpected IHU compatibility")
old = next((a for a in dest["apps"] if a["id"] == new["id"]), None)
if old:
    if new["versionCode"] < old["versionCode"]:
        sys.exit("Refusing to publish an older build")
    if new["versionCode"] == old["versionCode"]:
        if new["version"] != old["version"]:
            sys.exit("VersionName changed without increasing Version")
        print("::notice::Version already published; bump Version and VersionName in app.conf for an update.")
        sys.exit(0)
    if new["version"] == old["version"] or new["url"] == old["url"] or any(new["url"] == v.get("url") or new["version"] == v.get("version") for v in old.get("versions", [])):
        sys.exit("Refusing to overwrite an existing version; increment VersionName")
url = Path(new["url"])
if url.is_absolute() or url.parent != Path("packages") or url.suffix != ".zip":
    sys.exit("Unexpected package location")
subprocess.check_call([sys.executable, str(repo / "repo-tool.py"), "add", str(repo), str(store / url), "--ihu", "3.2"])
subprocess.check_call([sys.executable, str(repo / "repo-tool.py"), "check", str(repo)])
