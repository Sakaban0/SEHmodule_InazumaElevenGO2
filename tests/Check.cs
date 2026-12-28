using System;
using System.IO;
using System.Linq;
using word=System.UInt32;
using InazumaElevenSaveEditor.Tools;
using InazumaElevenSaveEditor.InazumaEleven.Saves.IE;
class Check {
static byte[] data, table=new byte[256];
static word[] primes=new word[256];
// CORE
static void Test(bool result,string test){ if(!result) throw new Exception(test); }
static int Main(string[] args){
try{
foreach(string name in args){
var original=File.ReadAllBytes(name);
data=(byte[])original.Clone();
var file=new IE(); file.Open(new BinaryDataReader(original));
var roster=file.Game.Reserve;
Test(decode()==roster.Count,"decode");
for(int i=0;i<roster.Count;i++){
 int p=record(i);
 Test(p>=0 && read32(p+4)==roster[i].ID && data[p+18]==roster[i].Level,"player");
 Test(((data[p+34]&64)!=0)==roster[i].IsKeyPlayer,"flag");
}
encode();
Test(data.SequenceEqual(original),"unchanged");
data[0]^=1;
Test(decode()==0,"corruption rejection");
data=(byte[])original.Clone();
decode();
int w=roster.FindIndex(x=>x.ID==0x99559230u);
if(w>=0){
 toggle(record(w));
 roster[w].IsKeyPlayer=!roster[w].IsKeyPlayer;
 encode();
 Test(data.SequenceEqual(Level5.Encrypt(file.Game.Save())),"flag output vs Windows");
 Test(Enumerable.Range(0,149200).Count(j=>data[j]!=original[j])==1,"only a single changed payload byte");
 decode();
}
setlevel(record(0),50);roster[0].Level=50;encode();
Test(data.SequenceEqual(Level5.Encrypt(file.Game.Save())),"level output vs Windows");
data=(byte[])original.Clone();
players=decode();
for(int i=0;i<players;i++)row[i]=record(i);
if(players>1){
 var baseline=(byte[])data.Clone();
 swapMember(0,0,1);swapMember(0,0,1);
 Test(data.SequenceEqual(baseline),"swap roundtrip");
 if(freeTeam(10)){
  swapMember(10,9,1);
  Test(read32(members(10)+9*4)==read32(row[1]),"sparse team");
  set32(members(10)+9*4,0);
 }
}
if(w>=0){
 var win=new IE();win.Open(new BinaryDataReader((byte[])original.Clone()));
 win.Game.Reserve.RemoveAt(w);
 Test(removeAt(w),"dismiss Hakuryu");
 encode();
 Test(data.SequenceEqual(Level5.Encrypt(win.Game.Save())),"dismiss vs Windows");
 Test(decode()==roster.Count-1,"roster count");
}
Console.WriteLine("PASS "+name);
}
return 0;
}catch(Exception ex){Console.WriteLine(ex);return 1;}
}
}

