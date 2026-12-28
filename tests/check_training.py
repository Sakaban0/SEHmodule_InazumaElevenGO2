"""Compile-time regression checks using the 3DS allocation routine."""
from pathlib import Path
import subprocess,sys
model=(Path(__file__).resolve().parents[1]/"source/neppuu/training.inc").read_text("utf8")
code=model[model.index("static int points("):].replace("static int ","constexpr int ").replace("static bool ","constexpr bool ")
code=code.replace("static void ","constexpr void ").replace("short v[8];","short v[8]={};")
source="""
struct Player {
    bool balance=true;
    int cap=5, values[8]={};
    unsigned short baseStats[10]={100,100,10,10,10,10,10,10,10,10};
    constexpr int playerBalance(int){return 1;}
    constexpr int balancePartner(int,int i){return i==1?2:i==2?1:i^1;}
    constexpr int partner(int p,int i){return balancePartner(1,i);}
    constexpr int read32(int){return 0;}
    constexpr const unsigned short* baseOf(int){return baseStats;}
    constexpr int small(int a,int b){return a<b?a:b;}
    constexpr int get16(int p){return p==16?cap:values[(p-44)/2];}
    constexpr void set16(int p,int v){if(p==16)cap=v;else values[(p-44)/2]=v;}
"""+code+"""
};
constexpr bool checks(){
    Player mf;
    mf.cap=55;mf.baseStats[4]=85;
    if(!mf.allocatePoints(0,1,55)||mf.values[2]!=0)return false;
    if(!mf.allocatePoints(0,1,90)||mf.values[2]!=-35||mf.usedPoints(0)!=55)return false;
    if(mf.cappedInput(0,1,999)!=139||!mf.allocatePoints(0,1,999)||mf.values[2]!=-84)return false;
    if(mf.allocatePoints(0,1,140)||mf.remainingPoints(0))return false;
    if(!mf.allocatePoints(0,1,50)||mf.values[2]||mf.remainingPoints(0)!=5)return false;
    if(!mf.allocatePoints(0,2,10)||mf.values[1]!=45||mf.usedPoints(0)!=55)return false;
    Player p;
    p.balance=false;
    if(!p.allocatePoints(0,1,50)||p.values[1]!=50||p.values[2])return false;
    if(!p.allocatePoints(0,1,999)||p.cap!=5||p.values[1]!=999||p.values[2])return false;
    p.values[2]=7;
    if(!p.flipSign(0,1)||!p.flipSign(0,1)||p.values[2]!=7||p.values[1]!=999)return false;
    p.values[2]=0;
    if(!p.allocatePoints(0,1,-999)||p.usedPoints(0)!=0||p.values[1]!=-999)return false;
    if(p.allocatePoints(0,1,-1000)||p.allocatePoints(0,1,1000))return false;
    Player counter;
    counter.cap=55;
    counter.values[1]=90;counter.values[4]=-20;
    if(counter.usedPoints(0)!=70||!counter.overLimit(0))return false;
    counter.values[4]=-35;
    if(counter.usedPoints(0)!=55||counter.overLimit(0))return false;
    counter.values[4]=-80;
    if(counter.usedPoints(0)!=55)return false;
    counter.values[1]=30;
    if(counter.usedPoints(0)!=30||counter.remainingPoints(0)!=25)return false;
    Player zero;
    zero.cap=0;
    if(!zero.allocatePoints(0,1,20)||zero.values[1]!=9||zero.values[2]!=-9||zero.usedPoints(0))return false;
    return true;
}
static_assert(checks(),"training");
"""
subprocess.run([sys.argv[1],"-std=c++14","-x","c++","-fsyntax-only","-"],input=source.encode(),check=True)
