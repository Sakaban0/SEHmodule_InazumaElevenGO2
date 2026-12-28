"""Compile the actual slot predicate against synthetic save layouts. No game files."""
from pathlib import Path
import re, subprocess, sys
model=(Path(__file__).resolve().parents[1]/"source/neppuu/model.inc").read_text("utf8")
defs="\n".join(re.findall(r"^#define (?:ORDER|FIRST|STEP) .*",model,re.M))
check=re.search(r"static bool canAppend.*?^}",model,re.M|re.S)[0].replace("static bool","constexpr bool")
src=defs+"""
using word=unsigned;
constexpr unsigned read32(int p){
    if(p==FIRST+STEP*30)return 0x220020;
    if(p==FIRST+STEP*123||p==ORDER+4*3)return 201;
    if(p==FIRST+STEP*124||p==0x1c9b8+4*159)return 202;
    if(p==FIRST+STEP*125||p==FIRST+STEP*3+20)return 203;
    return (p==FIRST+STEP*122||p==ORDER+4*128)?123+p:0;
}
"""+check+"""
static_assert(canAppend(119)&&canAppend(120)&&canAppend(121),"unused trailing data");
static_assert(canAppend(30)&&canAppend(122),"unreferenced stale records");
static_assert(!canAppend(123)&&!canAppend(124)&&!canAppend(125),"roster, team, mix");
static_assert(!canAppend(128),"occupied order");
static_assert(canAppend(335)&&!canAppend(336)&&!canAppend(0),"limits");
"""
subprocess.run([sys.argv[1],"-std=c++14","-x","c++","-fsyntax-only","-"],input=src.encode(),check=True)

