"""Build an SEH1 editor image independently of the hub."""
from datetime import date
import re
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import zlib

ROOT = Path(__file__).resolve().parents[1]
HEADER = struct.Struct("<8sIIIQ96s96s96s96s64s16s16s")


def find_windows_sdk():
    # MSYS2's /opt/devkitpro is a mount point, not a native Windows path.
    for key in ("DEVKITPRO", "DEVKITARM", None):
        value = os.environ.get(key, "") if key else "C:/devkitPro"
        value = value.strip().strip('"').replace("\\", "/")
        if re.match(r"^/[A-Za-z]/", value):
            value = value[1] + ":" + value[2:]
        root = Path(value)
        if not root.is_absolute():
            continue
        if key == "DEVKITARM":
            root = root.parent
        arm = root / "devkitARM/bin"
        if all((arm / ("arm-none-eabi-" + tool + ".exe")).is_file()
               for tool in ("gcc", "objcopy")):
            return root
    raise FileNotFoundError("devkitARM の gcc と objcopy が見つかりません。DEVKITPRO に Windows のインストール先を指定してください。")


def compile_editor(source, out, sdk=None, *, preinclude=None):
    out = Path(out).resolve()
    if sdk is None and os.name == "nt":
        sdk = find_windows_sdk()
    sdk = Path(sdk or os.environ.get("DEVKITPRO") or "/opt/devkitpro").resolve()
    print("devkitPro  " + str(sdk))
    arm = sdk / "devkitARM/bin"
    if not arm.is_dir():
        raise FileNotFoundError("devkitARM が見つかりません。DEVKITPRO を設定してください。")
    prefix = str(arm.resolve() / "arm-none-eabi-")
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        env = dict(os.environ, TMP=str(Path(tmp).resolve()), TEMP=str(Path(tmp).resolve()),
                   TMPDIR=str(Path(tmp).resolve()))
        env.update(DEVKITPRO=sdk.as_posix(), DEVKITARM=arm.parent.as_posix(),
                   PATH=str(arm)+os.pathsep+env.get("PATH",""))
        output = Path(tmp).relative_to(ROOT) if Path(tmp).is_relative_to(ROOT) else Path(tmp)
        elf, raw = (str(output / name) for name in ("editor.elf", "editor.bin"))
        flags = ("-march=armv6s-m -mthumb -mfloat-abi=soft -Os -std=gnu11 -Wall -Wextra "
                 "-ffunction-sections -fdata-sections -nostartfiles -T sdk/editor.ld "
                 "-Wl,--gc-sections").split()
        if preinclude is not None:
            (Path(tmp)/"generated.h").write_text(preinclude,encoding="ascii")
            flags.extend(["-include",str(output/"generated.h")])
        subprocess.run([prefix+"gcc", *flags, source, "sdk/runtime.c", "-lc", "-lgcc",
                        "-lnosys", "-o", elf], cwd=ROOT, env=env, check=True)
        subprocess.run([prefix+"objcopy", "-O", "binary", elf, raw], cwd=ROOT, env=env, check=True)
        return (ROOT / raw).read_bytes()


def bundle(image, title_id, ja, en, hint, *, version="0.1.0", built=None):
    if not re.fullmatch(r"[0-9]{1,4}\.[0-9]{1,4}\.[0-9]{1,4}",version) or len(hint.encode())>63:
        raise ValueError("Invalid module version or file hint")
    stamp=(built or date.today()).isoformat().encode("ascii")
    fields = [s.encode("utf8") for s in (*ja, *en, hint)]
    if not ja[0] or not en[0] or any(len(s)>95 or b"\0" in s for s in fields):
        raise ValueError("Invalid SEH1 label")
    if not 0 < len(image) <= 8*1024*1024-4096-262144:
        raise ValueError("Invalid SEH1 image size")
    return HEADER.pack(b"SEHMOD01", 3, len(image), zlib.crc32(image), title_id, *fields, version.encode("ascii"), stamp)+image
