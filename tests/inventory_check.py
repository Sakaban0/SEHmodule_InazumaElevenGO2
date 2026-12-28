"""Generate C# for the same Windows cross-check used by check_model.py."""
import contextlib,io,re
with contextlib.redirect_stdout(io.StringIO()) as output:
    import check_model as base
source=output.getvalue()
code=(base.src/'inventory.inc').read_text('utf8')
code=code.replace('const ItemDef *it=itemDB+index','ItemDef it=itemDB[index]').replace('const ItemDef *it','ItemDef it').replace('->','.')
code=code.replace('const int ends[]={0,512,848,1648},sizes[]={12,16,8};','int[] ends={0,512,848,1648},sizes={12,16,8};')
code=code.replace('const byte empty[16]={0};','').replace('!memcmp(data+a,empty,sizes[group])','data.Skip(a).Take(sizes[group]).All(b=>b==0)')
code=code.replace('LEN(itemDB)','itemDB.Length').replace('!it.id','it.id==0').replace('&&read32(a))','&&read32(a)!=0)').replace('!key||findItem(key)||','key==0||findItem(key)!=0||')
code=code.replace('word key=group','word key=(word)(group').replace('0x2000u;', '0x2000u);').replace('set32(dst+8,amount)','set32(dst+8,(word)amount)').replace('set32(dst+12,used)','set32(dst+12,(word)used)')
code+="""
class ItemDef { public word id; public int cat; }
static ItemDef[] itemDB;
"""
test="""
players=decode();
for(int i=0;i<players;i++)row[i]=record(i);
itemDB=file.Game.Items.Where(x=>x.Key!=0).Select(x=>new ItemDef{id=x.Key,cat=x.Value.SubCategory}).ToArray();
foreach(var it in itemDB) Test(storageGroup(it)+1==file.Game.Items[it.id].Category,"group "+it.id);
var owned=file.Game.Inventory.Values.Select(x=>x.ID).ToList();
foreach(int cat in new[]{6,1,19,20,16,7,21,23}){
 int i=Array.FindIndex(itemDB,x=>x.cat==cat&&!owned.Contains(x.id));
 if(i<0)continue;
 int g=storageGroup(itemDB[i]),amount=g==2?1:7;
 var before=(byte[])data.Clone();
 Test(insertItem(i,0)==-1 && insertItem(i,100)==-1 && before.SequenceEqual(data),"invalid amount");
 int a=insertItem(i,amount);
 Test(a>=0,"insert "+cat);
 var after=(byte[])data.Clone();
 Test(insertItem(i,amount)==-1 && after.SequenceEqual(data),"duplicate");
 Test(Enumerable.Range(0,149200).All(j=>before[j]==data[j]||(j>=a&&j<a+(g==0?12:g==1?16:8))),"bounds");
 int key=(int)read32(a);
 encode();
 var check=new IE();check.Open(new BinaryDataReader((byte[])data.Clone()));
 var current=check.Game.Inventory[key];
 Test(current.ID==itemDB[i].id && (g==2 || current.Quantity==amount),"PC read");
 Test(decode()==players && data.Take(149200).SequenceEqual(after.Take(149200)),"round trip");
 Console.WriteLine("PASS category "+cat+" "+current.Name+" "+key.ToString("X8"));
}
for(int i=0;i<1648;i++)set32(itemAddr(i),1);
for(int i=0;i<3;i++)Test(vacantSlot(i)<0,"full");
data=(byte[])original.Clone();
"""
print(source.replace('static int Main',code+'\nstatic int Main').replace('Test(decode()==roster.Count,"decode");',test+'Test(decode()==roster.Count,"decode");'))

