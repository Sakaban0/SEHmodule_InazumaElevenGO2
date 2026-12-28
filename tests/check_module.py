"""Run the packaged code with a C# translation of the hub instruction loop and mock I/O."""
import os, subprocess, tempfile, zipfile, sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/"tools"))
import module_build
src = (root.parent/"SaveEditHub/source/vm.inc").read_text()
src = src[src.index("static inline"):].replace("static inline","static")
for old,new in [("u32","uint"),("u8","byte"),("int32_t","int"),("int16_t","short"),("int8_t","sbyte"),
                ("uint r[16]={eventId,down,nav};","uint[] r=new uint[16];r[0]=eventId;r[1]=down;r[2]=nav;"),
                ("fault=true;return 0;\n}",'throw new Exception("fault at "+pc.ToString("X"));\n}')]:
    src=src.replace(old,new)
src=src.replace("uint t=getMem(pc,2);","instructions++;uint t=getMem(pc,2);")
ops=(root/"sdk/api.h").read_text().split("{")[1].split("}")[0].split(",")
defs="".join(f"const uint {op.strip()}={i};" for i,op in enumerate(ops))
compiler=os.environ.get("CSC",r"C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\Roslyn\csc.exe")
with tempfile.TemporaryDirectory(dir=root/"tests") as folder:
    p=Path(folder)
    env=dict(os.environ,TEMP=folder,TMP=folder)
    if len(sys.argv)>2:
        for name in ("game","head"):
            (p/("fixture."+name)).write_bytes((Path(sys.argv[2])/(name+".ie")).read_bytes())
    with zipfile.ZipFile(sys.argv[1] if len(sys.argv)>1 else root/"dist/IEGO2.zip") as z:
        z.extractall(p/"3ds/SaveEditHub/modules")
    image=module_build.compile_editor("sdk/example.c",p)
    example=module_build.bundle(image,0,("テスト","確認"),("Test","Example"),"-")
    folder=p/"3ds/SaveEditHub/modules/example"
    folder.mkdir()
    (folder/"example.seh").write_bytes(example)
    (folder.parent/"example.seh").write_bytes(example)
    import pack_modules
    module=p/"3ds/SaveEditHub/modules/IEGO2"
    pack=(module/"IEGO2.shm").read_bytes()
    indices=[]
    for lang in ("ja","en"):
        count,index=pack_modules.translation_index((module/"lang"/(lang+".ini")).read_bytes(),pack)
        indices.append(index)
    image=module_build.compile_editor("tests/training_module.c",p,preinclude=pack_modules.make_index(pack,count,indices))
    (p/"training.bin").write_bytes(image)
    image=module_build.compile_editor("tests/discovery_module.c",p)
    (p/"discovery.bin").write_bytes(image)
    code=(root/"tests/ModuleCheck.cs").read_text("utf8").replace("//CORE",defs+src)
    (p/"Run.cs").write_text(code,"utf-8-sig")
    subprocess.run([compiler,"/nologo","/optimize+","/checked-","Run.cs"],cwd=p,env=env,check=True)
    subprocess.run([p/"Run.exe"],cwd=p,env=env,check=True,timeout=30)
