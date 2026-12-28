"""Build optional SD packages. Requires Python 3.9+ and devkitARM."""
import json
from pathlib import Path
import re
import struct
import tempfile
import zipfile
import zlib

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "source"
PATCHES = [(0x2ab,6),(0x2b5,6),(0x2d2,1),(0x2df,9),(0x2e9,1),(0x242b4,768)]


def rows(section, count):
    result = []
    for line in section.splitlines():
        if not line.startswith("    {"):
            continue
        row = re.sub(r"(0x[\da-fA-F]+|\d+)u(?=,|})", lambda x: str(int(x[1],0)), line.strip().rstrip(","))
        result.append(json.loads(row.replace("{","[").replace("}","]")))
    if len(result) != count:
        raise ValueError(f"Expected {count} rows, got {len(result)}")
    return result


def field(value, width):
    raw = value.encode("utf-8")
    if not raw or len(raw)>=width or b"\0" in raw:
        raise ValueError(value)
    return raw


def neppuu():
    src = SOURCE / "neppuu"
    text = (src / "catalog.inc").read_text("utf-8-sig")
    names = rows((src/"names.h").read_text("utf-8-sig"),1578)
    sections = text.split("static ")[1:5]
    records,items,moves,defs = [rows(s,n) for s,n in zip(sections,(73,2906,302,1578))]
    labels = ROOT/"assets/neppuu-names.json"
    jp,inventory = json.loads(labels.read_text("utf-8")) if labels.exists() else ({},{})
    names = [(key,jp.get(f"{key:08X}",name)) for key,name in names]
    items = [(key,inventory.get(f"{key:08X}",name),cat) for key,name,cat in items]
    # The default catalog already has the Japanese names when read from SD.
    ja=read_labels((src/"lang/ja.ini").read_bytes())
    names=[(i,ja.get(f"player.{i:08X}",name)) for i,name in names]
    records=[(ja.get(f"record.{(pos<<8)|mask:08X}",name),pos,mask) for name,pos,mask in records]
    items=[(i,ja.get(f"item.{i:08X}",name),c) for i,name,c in items]
    moves=[(i,ja.get(f"move.{i:08X}",name),c) for i,name,c in moves]
    body = bytearray()
    for key,name in names:
        body += struct.pack("<I72s",key,field(name,72))
    for name,pos,mask in records:
        body += struct.pack("<40sII",field(name,40),pos,mask)
    for key,name,cat in items+moves:
        body += struct.pack("<I48sI",key,field(name,48),cat)
    for label,points,ids in defs:
        body += struct.pack("<16sI4I",field(label,16),points,*ids)
    patches = re.findall(r"memcpy\(data\+(0x\w+),\(byte\[\]\){([^}]+)},(\d+)\);",text)
    if [(int(p,16),int(n)) for p,_,n in patches] != PATCHES:
        raise ValueError("Unexpected unlock ranges")
    for _,values,n in patches:
        patch = bytes(int(v,16) for v in values.split(","))
        if len(patch)!=int(n):
            raise ValueError("Patch length")
        body += patch
    banner = (SOURCE/"banner.bin").read_bytes()
    if len(banner)!=131072:
        raise ValueError("Banner size")
    body += banner
    return struct.pack("<8sIII",b"SHNEPPUU",1,len(body),zlib.crc32(body))+body


def read_labels(raw):
    labels={}
    widths={"player":72,"item":48,"move":48,"record":40}
    for line in raw.decode("utf-8-sig").splitlines():
        if not line or line.startswith("#"):
            continue
        key,sep,value=line.partition("=")
        if not key or not sep or key in labels or len(line.encode())>248:
            raise ValueError(f"Invalid or duplicate label: {key}")
        width=144
        if "." in key:
            kind,ident=key.split(".",1)
            if kind not in widths or not re.fullmatch("[0-9A-F]{8}",ident):
                raise ValueError(f"Unknown name key: {key}")
            width=widths[kind]
        if not value.strip() or len(value.encode())>=width or "\0" in value:
            raise ValueError(f"{key}: expected 1 to {width-1} UTF-8 bytes")
        labels[key]=value
    return labels


if __package__:
    from . import module_build
else:
    import module_build


def translation_index(raw, pack):
    """Offsets into the actual INI, in the same order as the destination arrays."""
    refs = {}
    offset = 0
    for line in raw.splitlines(keepends=True):
        key, sep, value = line.rstrip(b"\r\n").partition(b"=")
        if sep and not key.startswith(b"#"):
            refs[key.decode("utf-8-sig")] = ((offset+len(key)+1)<<8) | len(value)
        offset += len(line)
    keys = re.findall(r'\{"(\w+)",', (SOURCE/"neppuu/labels.inc").read_text("utf8"))
    pos = 20
    for kind, count, fmt in (("player",1578,"<I72x"),("record",73,"<40xII"),
                             ("item",2906,"<I52x"),("move",302,"<I52x")):
        for _ in range(count):
            fields = struct.unpack_from(fmt,pack,pos)
            ident = fields[0] if kind!="record" else (fields[0]<<8)|fields[1]
            keys.append(f"{kind}.{ident:08X}")
            pos += struct.calcsize(fmt)
    offsets = [refs.get(key,0) for key in keys]
    lines = [",".join(map(str,offsets[i:i+16])) for i in range(0,len(offsets),16)]
    if len(raw)>=1<<24:
        raise ValueError("INI too large for translation index")
    return len(offsets), "{%du,%du,{\n%s\n}}" % (len(raw),zlib.crc32(raw),",\n".join(lines))


def make_index(pack,count,indices):
    # A single sorted ID index serves both the UI and user-edited translations.
    ids=[struct.unpack_from("<I",pack,20+i*76)[0] for i in range(1578)]
    if len(set(ids))!=len(ids):
        raise ValueError("Duplicate player ID")
    order=sorted(range(len(ids)),key=ids.__getitem__)
    return ("#define INDEX_PACK_CRC %du\n" % struct.unpack_from("<I",pack,16)[0]
            + "static const unsigned short playerById[]={"+",".join(map(str,order))+"};\n"
            + "static const struct {unsigned size,crc,refs[" + str(count)
            + "];} labelIndex[]={\n" + ",\n".join(indices) + "};\n")


def package(out, sdk=None):
    titles=[]
    indices=[]
    out.mkdir(parents=True, exist_ok=True)
    name="SaveEditHub-Neppuu.zip"
    path="3ds/SaveEditHub/modules/"
    payloads={path+"neppuu/neppuu.shm":neppuu()}
    expected=None
    for lang in ("ja.ini","en.ini"):
        raw=(SOURCE/"neppuu/lang"/lang).read_bytes()
        labels=read_labels(raw)
        titles.append((labels["title"],labels["subtitle"]))
        keys=set(labels)
        if not keys or (expected is not None and keys!=expected):
            raise ValueError(f"Label keys differ: {lang} {sorted(keys^(expected or set()))[:5]}")
        expected=keys
        payloads[path+"neppuu/lang/"+lang]=raw
        count,index=translation_index(raw,payloads[path+"neppuu/neppuu.shm"])
        indices.append(index)
    generated = make_index(payloads[path+"neppuu/neppuu.shm"],count,indices)
    image=module_build.compile_editor("source/neppuu/editor.c",out,sdk,preinclude=generated)
    payloads[path+"neppuu/neppuu.seh"]=module_build.bundle(image,0x00040000000A1B00,*titles,"game.ie",version="0.1.1")
    icons=ROOT/"assets/neppuu-icons.bin"
    if icons.is_file():
        payloads[path+"neppuu/icons.bin"]=icons.read_bytes()
    emblems=(ROOT/"assets/neppuu-emblems.bin").read_bytes()
    if len(emblems)!=218*4+1024*512*2:
        raise ValueError("Invalid emblem texture")
    payloads[path+"neppuu/emblems.bin"]=emblems
    tags=ROOT/"assets/neppuu-tags.bin"
    if tags.is_file():
        raw=tags.read_bytes()
        if len(raw)!=32768:
            raise ValueError("Invalid tag texture")
        payloads[path+"neppuu/tags.bin"]=raw
    pictures=ROOT/"assets/neppuu.shp"
    if pictures.is_file():
        payloads[path+"neppuu/neppuu.shp"]=pictures.read_bytes()
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        dst=Path(tmp)/name
        with zipfile.ZipFile(dst,"w",zipfile.ZIP_DEFLATED) as archive:
            for entry,raw in payloads.items():
                archive.writestr(entry,raw)
        with zipfile.ZipFile(dst) as archive:
            for entry,raw in payloads.items():
                if archive.read(entry)!=raw:
                    raise ValueError(entry)
        dst.replace(out/name)
        print(f"{name}  ->  {path}")


if __name__=="__main__":
    try:
        package(ROOT/"dist")
    except (OSError, RuntimeError, ValueError) as exc:
        raise SystemExit(f"[エラー] {exc}") from None
