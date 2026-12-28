"""Check the contents of the SD module independently of the ARM compiler."""
import re
import struct
import sys
import tempfile
import unittest
import zipfile
import zlib
from pathlib import Path

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
import pack_modules as pack


class Packages(unittest.TestCase):
    def test_move_metadata(self):
        src=pack.SOURCE/'IEGO2'
        rows={int(k,16):tuple(map(int,v.split(','))) for k,v in
              re.findall(r'\{0x([0-9A-F]{8})u,([\d,]+)\}',(src/'move_data.inc').read_text('utf8'))}
        names={int(k,16):v for k,v in re.findall(r'^move\.([0-9A-F]{8})=(.*)$',
              (src/'lang/ja.ini').read_text('utf8'),re.M)}
        self.assertEqual(set(rows),set(names))
        self.assertEqual(len(rows),302)
        for k,expected in [(0x24E5D113,(2,1,32,1)),(0x5335E002,(3,6,19,1)),
                           (0xE67C2662,(3,5,31,2)),(0xB3C3C912,(1,6,50,3)),
                           (0x0A30B064,(4,3,25,1)),(0xAFD40B6E,(4,7,45,1))]:
            self.assertEqual(rows[k][:4],expected)
        effects={names[k]:r[-2:] for k,r in rows.items() if r[-1]}
        self.assertEqual(len(effects),30)
        for index,name in enumerate(('ＧＰ','ＴＰ','キック','ドリブル','テクニック','ブロック',
                                     'スピード','スタミナ','キャッチ','ラッキー'),1):
            for n,amount in [('１０',10),('２０',20),('３０',30)]:
                self.assertEqual(effects[name+'プラス'+n],(index,amount))

    def test_packages(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp)
            pack.package(out)
            self.assertEqual([p.name for p in out.iterdir()],["IEGO2.zip"])
            with zipfile.ZipFile(out/"IEGO2.zip") as archive:
                path="IEGO2/"
                expected=[path+"IEGO2.shm"]
                for lang in ["ja.ini","en.ini"]:
                    entry=path+"lang/"+lang
                    expected.append(entry)
                    self.assertEqual(archive.read(entry),(pack.SOURCE/"IEGO2/lang"/lang).read_bytes())
                expected.append(path+"IEGO2.seh")
                code=archive.read(expected[-1])
                h=pack.module_build.HEADER.unpack_from(code)
                self.assertEqual(h[-3].rstrip(b"\0"),b"game.ie")
                self.assertEqual(h[-2].rstrip(b"\0"),b"0.1.1")
                self.assertRegex(h[-1].rstrip(b"\0").decode(),r"^\d{4}-\d{2}-\d{2}$")
                self.assertEqual(h[:5],(b"SEHMOD01",3,len(code)-508,zlib.crc32(code[508:]),0x40000000A1B00))
                if (pack.ROOT/"assets/IEGO2-icons.bin").exists():
                    expected.append(path+"icons.bin")
                expected.append(path+"emblems.bin")
                emblems=archive.read(expected[-1])
                self.assertEqual(len(emblems),218*4+1024*512*2)
                ids=struct.unpack_from("<218I",emblems)
                catalog=(pack.SOURCE/"IEGO2/catalog.inc").read_text("utf8")
                self.assertEqual(list(ids),sorted(int(x) for x in re.findall(r'\{(\d+)u,"[^"]+",20\}',catalog)))
                if (pack.ROOT/"assets/IEGO2-tags.bin").exists():
                    expected.append(path+"tags.bin")
                    self.assertEqual(len(archive.read(expected[-1])),32768)
                if (pack.ROOT/"assets/IEGO2.shp").exists():
                    expected.append(path+"IEGO2.shp")
                self.assertEqual(archive.namelist(), expected)
                self.assertTrue(all(f.compress_type==zipfile.ZIP_STORED for f in archive.infolist()))
                self.assertIsNone(archive.testzip())

    def test_item_icons(self):
        if not (pack.ROOT/"assets/IEGO2-icons.bin").exists():
            self.skipTest("Optional icon sheets absent")
        raw=(pack.ROOT/"assets/IEGO2-icons.bin").read_bytes()
        magic,count=struct.unpack_from("<4sI",raw)
        self.assertEqual(magic,b"SHI1")
        end=8+count*8
        index=dict(struct.iter_unpack("<II",raw[8:end]))
        self.assertEqual(count,len(index))
        self.assertEqual(list(index),sorted(index))
        self.assertEqual(index[0x33D01FA2],0)
        self.assertEqual(len(raw)-end,512*(512+128)*2)
        self.assertTrue(any(i>=441 for i in index.values()))
        for i in set(index.values()):
            self.assertLess(i,546)
            x,y=i%441%21*3,i%441//21*3
            start=end+(512*512*2 if i>=441 else 0)+(64*y+x)*128
            self.assertTrue(any(any(raw[a:a+384]) for a in range(start,start+3*8192,8192)))

    def test_module(self):
        raw=pack.catalog_image()
        tag,v,size,crc=struct.unpack_from("<8sIII",raw)
        body=raw[20:]
        self.assertEqual((tag,v,size,len(body)),(b"SHNEPPUU",1,491751,491751))
        self.assertEqual(crc,zlib.crc32(body))
        self.assertNotEqual(crc,zlib.crc32(body[:-1]))
        pos=0
        def read(fmt,n):
            nonlocal pos
            end=pos+struct.calcsize(fmt)*n
            rows=list(struct.iter_unpack(fmt,body[pos:end]))
            pos=end
            for row in rows:
                for value in row:
                    if isinstance(value,bytes):
                        self.assertEqual(value[-1],0)
                        self.assertTrue(value.rstrip(b"\0").decode("utf8"))
            return rows
        names=read("<I72s",1578)
        self.assertEqual(len(set(x[0] for x in names)),1578)
        self.assertEqual(dict(names)[0x99559230].rstrip(b"\0").decode(),"白竜")
        records=read("<40sII",73)
        self.assertTrue(all(668<=p<=677 and m in (1,2,4,8,16,32,64,128) for _,p,m in records))
        items=read("<I48sI",2906)
        self.assertEqual([x[0] for x in items],sorted(set(x[0] for x in items)))
        moves=read("<I48sI",302)
        valid={0}|{x[0] for x in moves}
        self.assertTrue(all(0<=x[2]<=23 for x in items+moves))
        players=read("<16sI4I",1578)
        self.assertTrue(all(p[1]<=999 and set(p[2:])<=valid for p in players))
        self.assertEqual(body[pos+791:],(pack.SOURCE/"banner.bin").read_bytes())

    def test_pictures(self):
        path=pack.ROOT/"assets/IEGO2.shp"
        if not path.exists():
            self.skipTest("No optional portraits installed")
        data=path.read_bytes()
        magic,count=struct.unpack_from("<4sI",data)
        self.assertEqual(magic,b"SHP1")
        self.assertTrue(0<count<=4484)
        prev=(-1,0)
        offsets={}
        for kind,key,pos,size in struct.iter_unpack("<4I",data[8:8+16*count]):
            self.assertLess(prev,(kind,key))
            prev=kind,key
            self.assertTrue(kind<=1 and key and pos>=8+16*count and pos+size<=len(data))
            offsets[prev]=pos
            end=pos+size
            pixels=0
            while pos<end:
                h=data[pos]
                n=1+(h&127)
                pixels+=n
                pos+=1+(2 if h&128 else n*2)
            self.assertEqual((pos,pixels),(end,96*96))
        self.assertEqual(len({offsets[0,k] for k in (0x22711170,0x35797189,0x3BA2F9BB)}),3)
        self.assertNotIn((0,0xFD68220B),offsets)

    def test_training_catalog(self):
        src=pack.SOURCE/"IEGO2"
        db=(src/"effects_db.inc").read_text("utf8")
        items=(src/"catalog.inc").read_text("utf8")
        entries={int(k):int(c) for k,c in re.findall(r'\{(\d+)u,"[^"]+",(\d+)\}',items)}
        pairs=re.findall(r'\{0x([0-9A-F]+)u,\{([^}]+)\}',db)
        self.assertEqual({int(k,16) for k,_ in pairs},{k for k,c in entries.items() if 1<=c<=4})
        self.assertEqual(len(pairs),199)
        for _,values in pairs:
            bonuses=list(map(int,values.split(',')))
            self.assertEqual(len(bonuses),10)
            self.assertLessEqual(sum(v!=0 for v in bonuses),2)
        levels=re.findall(r'\{0x([0-9A-F]+)u,\d+,(\d+),',(src/'move_data.inc').read_text('utf8'))
        self.assertEqual({int(k,16) for k,_ in levels},{k for k,c in entries.items() if c==0})
        self.assertTrue(all(0<=int(level)<=7 for _,level in levels))

    def test_button_labels(self):
        src=pack.SOURCE/"IEGO2"
        editor=(src/"editor.c").read_text("utf8")
        render=(src/"render.inc").read_text("utf8")+(src/"training_ui.inc").read_text("utf8")+(src/"presets.inc").read_text("utf8")
        keys={jp:key for key,jp in re.findall(r'\{"(\w+)","([^"]+)",""\}',(src/"labels.inc").read_text("utf8"))}
        strings=lambda s:re.findall(r'"([^"]+)"',s)
        groups=[]
        for row in re.findall(r'\{([^{}]+)\}',editor.split('types[][6]={')[1].split('};')[0]):
            group=strings(row)
            groups.append((90 if group[0]=="シュート" else 142,group))
        self.assertEqual(sum(len(g) for _,g in groups),21)
        for name in ("styles","sortNames","levelSort","recordSort","itemSort","playerSort"):
            groups.append((140,strings(editor.split(name+'[]={')[1].split('};')[0])))
        for name in ("tabsInfo","tabsPlayer","tabsBag"):
            labels=strings(editor.split(name+'[]={')[1].split('};')[0])
            widths={"tabsInfo":[85,85,138],"tabsPlayer":[102]*3,"tabsBag":[77,113,45,73]}[name]
            groups.extend((w-12,[label]) for label,w in zip(labels,widths))
        for args in re.findall(r'\b(?:button|pair)\(([^;]+?)\);',render):
            for label in strings(args):
                self.assertIn(label,keys)
        glyphs={chr(k):width for k,width,_ in struct.iter_unpack("<HBB",(pack.ROOT.parent/"SaveEditHub/source/glyph.bin").read_bytes())}
        for lang in ("ja","en"):
            labels=pack.read_labels((src/"lang"/(lang+".ini")).read_bytes())
            for width,group in groups:
                for jp in group:
                    text=labels[keys[jp]]
                    self.assertLessEqual(sum(glyphs[c] for c in text),width,text)

    def test_language_keys(self):
        for folder,code in (("IEGO2","IEGO2/labels.inc"),):
            source=(pack.SOURCE/code).read_text("utf8")
            expected=set(re.findall(r'\{"(\w+)",',source))
            self.assertTrue(expected)
            for lang in ("ja","en"):
                raw=(pack.SOURCE/folder/"lang"/(lang+".ini")).read_bytes()
                labels=pack.read_labels(raw)
                if folder:
                    src=pack.SOURCE/folder
                    sections=(src/"catalog.inc").read_text("utf8").split("static ")[1:4]
                    records,items,moves=[pack.rows(s,n) for s,n in zip(sections,(73,2906,302))]
                    names=pack.rows((src/"names.h").read_text("utf8"),1578)
                    for kind,group in (("player",names),("item",items),("move",moves)):
                        expected.update(f"{kind}.{key:08X}" for key,*_ in group)
                    expected.update(f"record.{(pos<<8)|mask:08X}" for _,pos,mask in records)
                    self.assertEqual(labels["player.99559230"],"白竜" if lang=="ja" else "Bailong")
                    self.assertEqual(labels["player.E9B3ABB5"],"根室 君之" if lang=="ja" else "Nelson Rockwell")
                else:
                    self.assertLessEqual(len(raw),4096)
                self.assertEqual(set(labels),expected)
                self.assertTrue(all(0<len(v.encode())<144 for v in labels.values()))

if __name__=="__main__":
    unittest.main()
