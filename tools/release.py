"""Build a stored ZIP and flat JSON for manual updates. Does not publish."""
import argparse, json, re, zipfile, zlib
from pathlib import Path

def release(src, out, info, download, notes):
    for url in (info, download):
        if not re.fullmatch(r'https://[a-zA-Z0-9.-]+(?::[0-9]+)?(?:[/?][!-~]*)?',url) or len(url)>1023 or '#' in url or any(c in url for c in '"\\'):
            raise ValueError("Expected a direct HTTPS URL")
    if info==download: raise ValueError("JSON and ZIP URLs must differ")
    if len(notes.encode())>180 or any(c in notes for c in '"\\') or not notes.isprintable() and notes:
        raise ValueError("Use one short line without quotes or backslashes")
    out.mkdir(parents=True,exist_ok=True)
    with zipfile.ZipFile(src) as z:
        entries=[p for p in z.namelist() if p.endswith('.seh')]
        if len(entries)!=1:
            raise ValueError("Expected one module")
        key=Path(entries[0]).stem
        if not re.fullmatch('[a-zA-Z0-9_-]{1,63}',key): raise ValueError(key)
        prefix=f'3ds/SaveEditHub/modules/{key}/'
        header=z.read(prefix+key+'.seh')
        version=header[476:492].split(b'\0')[0].decode()
        if not re.fullmatch(r'[0-9]{1,4}(\.[0-9]{1,4}){2}',version): raise ValueError(version)
        target=out/(key+'.zip')
        if target.resolve()==src.resolve(): raise ValueError("Separate release folder required")
        with zipfile.ZipFile(target,'w',zipfile.ZIP_STORED) as dest:
            for p in z.namelist():
                if not p.startswith(prefix): raise ValueError(p)
                if p!=prefix+'update.url': dest.writestr(p,z.read(p))
            dest.writestr(prefix+'update.url',info+'\n')
    data=target.read_bytes()
    if len(data)>16*1024**2: raise ValueError("Package exceeds 16 MiB")
    manifest=dict(id=key,version=version,updated=header[492:508].split(b'\0')[0].decode(),
                  url=download,size=len(data),crc32=f'{zlib.crc32(data):08x}',notes=notes)
    (out/'module.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2),'utf8')
    (out/'update.url').write_bytes((info+'\n').encode('ascii'))
    return manifest

if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('info_url')
    ap.add_argument('zip_url')
    ap.add_argument('--notes',default='')
    ap.add_argument('--version',default=None,help='Require this version in the compiled module')
    dist=Path(__file__).resolve().parents[1]/'dist'
    ap.add_argument('--source',type=Path,default=dist/'SaveEditHub-Neppuu.zip')
    args=ap.parse_args()
    if args.version:
        with zipfile.ZipFile(args.source) as z:
            raw=z.read(next(p for p in z.namelist() if p.endswith('.seh')))
            if raw[476:492].split(b'\0')[0].decode()!=args.version: ap.error("Rebuild with the requested version first")
    print(release(args.source,dist/'release'/args.source.stem,args.info_url,args.zip_url,args.notes))
