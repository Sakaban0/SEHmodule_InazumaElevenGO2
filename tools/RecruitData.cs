// Run against the desktop editor. Only new, empty player templates are exported.
using System;
using System.IO;
using System.Linq;
using InazumaElevenSaveEditor.InazumaEleven.Saves.IE;
using InazumaElevenSaveEditor.InazumaEleven.Games.IEGOCS;
using InazumaElevenSaveEditor.Tools;
class RecruitData {
 static void Main(string[] args) {
  var ie=new IE();ie.Open(new BinaryDataReader(File.ReadAllBytes(args[0])));
  var g=(CS)ie.Game;
  if(!g.IsJapanese)throw new Exception();
  int n=g.Reserve.Count;
  using(var output=new BinaryWriter(File.Create(args[1]))){
   foreach(var kv in g.Players.Where(v=>v.Key!=0)){
    try {
     // JP roster has Fire Tornado TC (2) in Kinako's fourth slot.
     if(kv.Key==0x521BE5FFu && kv.Value.UInt32Moves[3]==0x196E4A75u)
         kv.Value.UInt32Moves[3]=0x3454CC3Fu;
     g.RecruitPlayer(kv.Value,true);
     var p=g.Reserve.Last();p.ID=kv.Key;
     var tmp=(byte[])typeof(CS).GetMethod("SerializeModel",System.Reflection.BindingFlags.Instance|System.Reflection.BindingFlags.NonPublic).Invoke(g,null);
     var pos=Enumerable.Range(0,n+1).Select(i=>0x5acc+260*i).Single(i=>BitConverter.ToInt32(tmp,i)==p.Index);
     output.Write(tmp,pos+4,156);
    } catch(Exception ex){Console.WriteLine(kv.Key.ToString("X8")+" "+ex.GetBaseException().GetType().Name);} finally {if(g.Reserve.Count>n)g.Reserve.RemoveAt(n);}
   }
  }
 }
}

