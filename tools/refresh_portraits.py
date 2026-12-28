"""Rebuild the optional SD pictures from the user's original files on Windows."""
from pathlib import Path
import json
import os
import subprocess
import sys
import tempfile
import zipfile

root = Path(__file__).resolve().parents[1]
images = root.parent / "開発/images/characters"
desktop = root.parent / "開発/InazumaElevenSaveEditor"
dest = root / "assets"
compiler = Path(os.environ['WINDIR']) / 'Microsoft.NET/Framework64/v4.0.30319/csc.exe'

with tempfile.TemporaryDirectory(dir=dest) as folder:
    tmp = Path(folder)
    # Reuse the desktop mapping, including variants, without modifying its build.
    subprocess.run([sys.executable, "-B", "-X", "utf8", desktop/"Tools/pack_characters.py",
                    tmp/"desktop.zip"], check=True)
    names = {}
    rows = {}
    with zipfile.ZipFile(tmp/"desktop.zip") as z:
        for line in z.read("index.tsv").decode().splitlines():
            key, _, name, file = line.split("\t")
            if name:
                names[key] = name
            if file:
                rows[0, int(key, 16)] = images/file
    cache = dest/"neppuu-names.json"
    labels = json.loads(cache.read_text("utf8"))[1] if cache.exists() else {}
    (tmp/"list.tsv").write_text("".join(f"{kind}\t{key}\t{rows[kind,key]}\n"
                                        for kind,key in sorted(rows)), "utf-8-sig")
    subprocess.run([compiler, "/nologo", "/optimize+", "/r:System.Drawing.dll",
                    f"/out:{tmp/'convert.exe'}", root/"tools/Thumbnails.cs"], check=True)
    subprocess.run([tmp/"convert.exe", tmp/"list.tsv", tmp/"neppuu.shp"], check=True)
    (tmp/"neppuu-names.json").write_text(json.dumps([names, labels],
        ensure_ascii=False, indent=1), "utf-8")
    # Merge updated translations without replacing hand-edited JA entries.
    from pack_modules import read_labels
    dictionary = root/"source/neppuu/lang"
    ja = dictionary/"ja.ini"
    en = read_labels((dictionary/"en.ini").read_bytes())
    cache = dest/"neppuu-names.json"
    def flattened(file):
        if not file.exists():
            return {}
        return {f"{kind}.{k.upper()}":v for kind,group in
                zip(("player","item"),json.loads(file.read_text("utf8"))) for k,v in group.items()}
    old = flattened(cache)
    new = flattened(tmp/"neppuu-names.json")
    lines = ja.read_text("utf-8-sig").splitlines()
    for i,line in enumerate(lines):
        key,_,value = line.partition("=")
        if key in new and value in (en.get(key),old.get(key)):
            lines[i] = key+"="+new[key]
    updated = ("\n".join(lines)+"\n").encode("utf8")
    if read_labels(updated).keys()!=en.keys():
        raise ValueError("Inconsistent name keys")
    (tmp/"ja.ini").write_bytes(updated)
    (tmp/"ja.ini").replace(ja)
    for name in ["neppuu.shp","neppuu-names.json"]:
        (tmp/name).replace(dest/name)

