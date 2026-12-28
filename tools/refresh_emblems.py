"""Extract GO2 emblem textures by item_config ID; preserve the native Morton tile order."""
from pathlib import Path
import csv, re, struct, sys

ROOT = Path(__file__).resolve().parents[1]
ROM = ROOT.parent / "開発/RomFS"
sys.path.insert(0, str(ROM))
from extract_go2_names import xpck, unpack
from gds_mod import Archive


def decode(data):
    if data[0]&7 != 4:
        return unpack(data)
    size = int.from_bytes(data[:4],"little")>>3
    out = bytearray()
    i = 4
    while len(out)<size:
        flag = data[i]
        i += 1
        if flag&128:
            out.extend([data[i]]*((flag&127)+3))
            i += 1
        else:
            out.extend(data[i:i+flag+1])
            i += flag+1
    if len(out)!=size:
        raise ValueError("Bad RLE")
    return out


def main():
    catalog = (ROOT/"source/neppuu/catalog.inc").read_text("utf8")
    ids = set(map(int, re.findall(r'\{(\d+)u,"[^"]+",20\}', catalog)))
    config = Archive(ROM/"ie5_a.fa").files["item_config_0.03.cfg.bin.nat"]
    words = [x for x, in struct.iter_unpack("<I", config)]
    with (ROM/"ie5_b_files.csv").open(encoding="utf-8-sig") as index:
        row = next(r for r in csv.reader(index) if r[1]=="data/img/emb_small.xb")
    with (ROM/"ie5_b.fa").open("rb") as archive:
        archive.seek(int(row[2],16))
        images = xpck(archive.read(int(row[3])))
    numbers = {int(k[3:7]) for k in images}
    refs = {x:words[i+3]&65535 for i,x in enumerate(words[:-3])
            if x in ids and words[i+3]>>16==1 and words[i+3]&65535 in numbers}
    if len(ids)!=218 or set(refs)!=ids or set(refs.values())!=numbers:
        raise ValueError("Incomplete emblem mapping")
    atlas = bytearray(1024*512*2)
    for slot,key in enumerate(sorted(ids)):
        b = images[f"ems{refs[key]:04d}.xi"]
        if b[:4]!=b"IMGC" or b[10]!=0 or struct.unpack_from("<HH",b,16)!=(40,40):
            raise ValueError(key)
        tiles = struct.unpack("<25H", unpack(b[72:128]))
        pixels = decode(b[128:])
        for i,t in enumerate(tiles):
            if t==65535:  # transparent tile
                continue
            dst = ((slot//25*5+i//5)*128+slot%25*5+i%5)*128
            for j in range(64):
                a,blue,g,r = struct.unpack_from("4B",pixels,(t*64+j)*4)
                struct.pack_into("<H",atlas,dst+2*j,(r>>4)<<12|(g>>4)<<8|(blue>>4)<<4|(a>>4))
    (ROOT/"assets/neppuu-emblems.bin").write_bytes(struct.pack("<218I",*sorted(ids))+atlas)


if __name__=="__main__":
    main()
