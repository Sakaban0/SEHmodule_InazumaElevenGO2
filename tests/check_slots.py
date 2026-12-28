"""Compile the actual slot predicate against synthetic save layouts. No game files."""
from pathlib import Path
import re, subprocess, sys
model=(Path(__file__).resolve().parents[1]/"source/IEGO2/model.inc").read_text("utf8")
defs="\n".join(re.findall(r"^#define (?:ORDER|FIRST|STEP) .*",model,re.M))
check=re.search(r"static int appendSlot.*?^}",model,re.M|re.S)[0].replace("static int","constexpr int")
src=defs+"""
using word=unsigned;
constexpr int row[]={FIRST,FIRST+STEP*148};
constexpr int findMember(word key){return key==201?0:key==204?1:-1;}
constexpr unsigned read32(int p){
    if(p==FIRST)return 201;
    if(p==FIRST+STEP||p==0x1c9b8+4*159)return 202;
    if(p==FIRST+STEP*2||p==row[1]+20)return 203;
    if(p==row[1])return 204;
    if(p==FIRST+STEP*3)return 205;
    return p==ORDER+4*3?201:0;
}
"""+check+"""
static_assert(appendSlot(2)==FIRST+STEP*3,"protect roster, team and sparse mix references");
static_assert(appendSlot(3)==-1,"occupied order");
static_assert(appendSlot(336)==-1&&appendSlot(0)==-1,"limits");
"""
subprocess.run([sys.argv[1],"-std=c++14","-x","c++","-fsyntax-only","-"],input=src.encode(),check=True)

