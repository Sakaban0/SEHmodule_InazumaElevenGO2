"""Reuse the byte operations and roster functions in the desktop regression harness."""
from pathlib import Path
import re
base=Path(__file__).resolve().parents[1]
src=base/'source/IEGO2'
model=(src/'model.inc').read_text('utf8')
def function(name):
    return re.search(r'^static \w+ '+name+r'\([^\n]+(?:\n(?!static)[\s\S]*?^})?',model,re.M)[0]
code='\n'.join(function(n) for n in ('set32','members','findMember','itemType','itemAddr','findItem','worn','syncGear','swapMember','freeTeam','linked','releaseSpirit','removeAt','appendSlot'))
# Only adapt C syntax, library calls and type conversions. The offsets and logic
# must come from the actual editor, including moves of unmodelled record tails.
for key,value in re.findall(r'#define (FIRST|STEP|ORDER) (\w+)',model):
    code='const int '+key+'='+value+';\n'+code
code='static int players;static int[] row=new int[336];\n'+re.search(r'static const int gearOff.*',model)[0].replace('const int gearOff[]','readonly int[] gearOff')+'\n'+code
code=code.replace('if(key)','if(key!=0)').replace('if(a&&','if(a!=0&&').replace('if(mix&&','if(mix!=0&&').replace('if(!spirit)','if(spirit==0)').replace('if(read32(a)&&','if(read32(a)!=0&&').replace('&&read32(a+12))','&&read32(a+12)!=0)').replace('if(read32(members(t)+4*i))','if(read32(members(t)+4*i)!=0)').replace('word keys[4];','word[] keys=new word[4];').replace('a+12,worn(key)','a+12,(word)worn(key)').replace('a+12,used','a+12,(word)used')
code=re.sub(r'memmove\(data\+([^,]+),data\+([^,]+),',r'Array.Copy(data,\2,data,\1,',code).replace('memset(data+','Array.Clear(data,').replace(',0,STEP);',',STEP);')
code=code.replace('==key;', '==key?1:0;').replace('base','start').replace('!team','team==0').replace('team?','team!=0?').replace('return i?','return i!=0?')
core=(src/'save.h').read_text('utf8')
harness=(base/'tests/Check.cs').read_text('utf8')
print(harness.replace('// CORE',core[core.index('static word read32'):]+code))

