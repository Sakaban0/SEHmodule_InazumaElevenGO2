"""Refresh cached SD icon data and import new translations, keeping local edits."""
from pathlib import Path
import json
import os
import struct
import subprocess
import tempfile
from pack_modules import ROOT, SOURCE, read_labels, rows

def refresh():
    assets = ROOT/"assets"
    source = ROOT.parent/"開発/images/items"
    sheets = ["item_icon.png", "item_icon02.png"]
    items = json.loads((source/"items.json").read_text("utf-8-sig"))
    catalog = (SOURCE/"neppuu/catalog.inc").read_text("utf8").split("static ")[2]
    defaults = {f"item.{k:08X}":n for k,n,c in rows(catalog,2906)}
    cache = assets/"neppuu-names.json"
    players, previous = json.loads(cache.read_text("utf8")) if cache.exists() else ({},{})
    ja = SOURCE/"neppuu/lang/ja.ini"
    lines = ja.read_text("utf-8-sig").splitlines()
    labels = {}
    icons = {}
    for row in items:
        key = row["id"].upper()
        if "item."+key not in defaults or key in labels:
            raise ValueError(key)
        labels[key] = row["nameJp"].strip() or row["nameEn"].strip()
        if row["sheet"] is None and row["iconIndex"] is None:
            continue
        page = sheets.index(row["sheet"])
        index = row["iconIndex"]
        if type(index)!=int or not 0<=index<(441,105)[page]:
            raise ValueError(key)
        icons[int(key,16)] = page*441+index
    if len(labels)!=len(defaults):
        raise ValueError("Incomplete item ID table")
    for i,line in enumerate(lines):
        key,_,text=line.partition("=")
        if key in defaults and text in (defaults[key],previous.get(key[5:])):
            lines[i]=key+"="+labels[key[5:]]
    updated=("\n".join(lines)+"\n").encode("utf8")
    if read_labels(updated).keys()!=read_labels(ja.read_bytes()).keys():
        raise ValueError("Label keys changed")
    compiler=Path(os.environ["WINDIR"])/"Microsoft.NET/Framework64/v4.0.30319/csc.exe"
    with tempfile.TemporaryDirectory(dir=assets) as folder:
        tmp=Path(folder)
        subprocess.run([compiler,"/nologo","/optimize+","/r:System.Drawing.dll",
                        f"/out:{tmp/'convert.exe'}",ROOT/"tools/ItemSheets.cs"],check=True)
        subprocess.run([tmp/"convert.exe",tmp/"pixels",*(source/s for s in sheets)],check=True)
        with (tmp/"icons.bin").open("wb") as f:
            f.write(struct.pack("<4sI",b"SHI1",len(icons)))
            for key,slot in sorted(icons.items()):
                f.write(struct.pack("<II",key,slot))
            f.write((tmp/"pixels").read_bytes())
        (tmp/"labels").write_text(json.dumps([players,labels],ensure_ascii=False,indent=1),"utf8")
        (tmp/"ja.ini").write_bytes(updated)
        (tmp/"icons.bin").replace(assets/"neppuu-icons.bin")
        (tmp/"labels").replace(cache)
        (tmp/"ja.ini").replace(ja)
    print(f"{len(icons)} items, {len(set(icons.values()))} distinct icons")

if __name__=="__main__":
    refresh()

