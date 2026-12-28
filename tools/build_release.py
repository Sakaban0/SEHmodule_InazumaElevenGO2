"""Create the three release artifacts locally, with no network access."""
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
        for name in ("IEGO2.zip", "IEGO2.png"):
            (stage / name).replace(dist / name)
            print("dist/" + name)
        (stage / "module.json").replace(ROOT / "module.json")
        print("module.json")
        print("QR ->", config["info_url"])
        print("Version", manifest["version"], "CRC32", manifest["crc32"])

if __name__ == "__main__":
    try:
        build()
    except (OSError, ValueError, KeyError, TypeError, RuntimeError) as exc:
        raise SystemExit(f"Build failed: {exc}") from None
