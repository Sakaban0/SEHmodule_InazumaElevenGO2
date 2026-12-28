"""Create the module ZIP and manifest locally, with no network access."""
import json
import tempfile
from pathlib import Path
from pack_modules import ROOT, package
from release import release

def build():
    config = json.loads((ROOT / "release.json").read_text("utf-8-sig"))
    dist = ROOT / "dist"
    dist.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=ROOT) as temp:
        stage = Path(temp)
        package(stage)
        manifest = release(stage / "IEGO2.zip", stage, config["info_url"],
                           config["zip_url"], config.get("notes", ""))
        (stage / "IEGO2.zip").replace(dist / "IEGO2.zip")
        print("dist/IEGO2.zip")
        (stage / "module.json").replace(ROOT / "module.json")
        print("module.json")
        print("Version", manifest["version"], "CRC32", manifest["crc32"])

if __name__ == "__main__":
    try:
        build()
    except (OSError, ValueError, KeyError, TypeError, RuntimeError) as exc:
        raise SystemExit(f"Build failed: {exc}") from None
