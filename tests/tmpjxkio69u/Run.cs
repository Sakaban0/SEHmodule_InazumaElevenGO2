using System;
using System.IO;
using System.Text;
class Run {
 const uint ARENA=8388608,CODE_START=4096;
 static byte[] ram=new byte[ARENA];
 static uint imageEnd;
 static bool fault;
 static long instructions;
 const uint VM_LANGUAGE=0;const uint VM_SCREEN=1;const uint VM_TEXT=2;const uint MEASURE=3;const uint VM_BOX=4;const uint CREATE_TEXTURE=5;const uint UPLOAD=6;const uint VM_IMAGE=7;const uint DROP=8;const uint CUE=9;const uint VM_TOUCH=10;const uint VM_KEYBOARD=11;const uint VM_OPEN=12;const uint VM_CLOSE=13;const uint VM_READ=14;const uint VM_WRITE=15;const uint VM_SEEK=16;const uint IOERROR=17;const uint READLINE=18;const uint DIR_OPEN=19;const uint DIR_NEXT=20;const uint DIR_CLOSE=21;const uint FILE_TYPE=22;const uint MAKE_DIR=23;const uint VM_CLOCK=24;const uint PRESENT=25;const uint ICON=26;const uint SAVE_OPEN=27;const uint SAVE_CLOSE=28;const uint SAVE_READ=29;const uint SAVE_WRITE=30;const uint SAVE_COMMIT=31;const uint VM_SLEEP=32;const uint VM_LAUNCH=33;const uint VM_COPY=34;const uint VM_FILL=35;const uint VM_COMPARE=36;const uint STRING_COMPARE=37;const uint VM_LENGTH=38;const uint VM_CRC32=39;const uint VM_PROGRESS=40;const uint VM_STORAGE=41;static uint getMem(uint p,uint n){
    if(p<CODE_START||p>ARENA-n){fault=true;return 0;}
    uint v=ram[p];
    if(n>=2)v|=(uint)ram[p+1]<<8;
    if(n==4)v|=((uint)ram[p+2]<<16)|((uint)ram[p+3]<<24);
    return v;
}
static void putMem(uint p,uint n,uint v){
    if(p<CODE_START||p>ARENA-n){fault=true;return;}
    ram[p]=(byte)v;
    if(n>=2)ram[p+1]=(byte)(v>>8);
    if(n==4){ram[p+2]=(byte)(v>>16);ram[p+3]=(byte)(v>>24);}
}
static uint execute(uint eventId,uint down,uint nav){
    uint[] r=new uint[16];r[0]=eventId;r[1]=down;r[2]=nav;
    uint pc=CODE_START,carry=0;
    bool neg=false,zero=false,overflow=false;
    r[13]=ARENA;r[14]=1;
    for(uint budget=160000000;budget!=0&&!fault;budget--){
        if(pc==0)return r[0];
        if(pc<CODE_START||pc+1>=imageEnd||pc>=ARENA-1)break;
        instructions++;uint t=getMem(pc,2);pc+=2;r[15]=pc+2;
        uint rd=t&7,rs=(t>>3)&7,rn=(t>>6)&7,imm=t&255;
        uint x=r[rd],y=r[rs],v=0,k=0,op=0,cin=0;
        bool write=true;
        if(t<0x1800){
            x=y;k=(t>>6)&31;op=t>>11;
            if(op!=0&&k==0)k=32;
            goto shift;
        }
        if(t<0x2000){
            x=y;y=(t&1024)!=0?rn:r[rn];
            if((t&512)!=0){y=~y;cin=1;}
            goto add;
        }
        if(t<0x4000){
            rd=(t>>8)&7;x=r[rd];y=imm;op=(t>>11)&3;
            if(op==0){v=y;goto flags;}
            if(op==1)write=false;
            if(op!=2){y=~y;cin=1;}
            goto add;
        }
        if(t<0x4400){
            op=(t>>6)&15;
            switch(op){
                case 0:v=x&y;break;
                case 1:v=x^y;break;
                case 2:case 3:case 4:case 7:k=y&255;op-=2;goto shift;
                case 5:cin=carry;goto add;
                case 6:cin=carry;y=~y;goto add;
                case 8:v=x&y;write=false;break;
                case 9:x=0;y=~y;cin=1;goto add;
                case 10:y=~y;cin=1;write=false;goto add;
                case 11:write=false;goto add;
                case 12:v=x|y;break;
                case 13:v=x*y;break;
                case 14:v=x&~y;break;
                case 15:v=~y;break;
            }
            goto flags;
        }
        if(t<0x4800){
            rd|=(t>>4)&8;x=r[rd];y=r[(t>>3)&15];op=(t>>8)&3;
            if(op==1){y=~y;cin=1;write=false;goto add;}
            if(op==3){if((t&128)!=0)r[14]=pc|1;pc=y&~1u;}
            else{r[rd]=op==0?x+y:y;if(rd==15)pc=r[rd]&~1u;}
            continue;
        }
        if(t<0x5000){r[(t>>8)&7]=getMem(((pc+2)&~3u)+4*imm,4);continue;}
        if(t<0x9000){
            uint width=4,addr=0;
            if(t<0x6000){
                addr=y+r[rn];op=(t>>9)&7;
                if(op==3){r[rd]=(uint)(sbyte)getMem(addr,1);continue;}
                if(op==7){r[rd]=(uint)(short)getMem(addr,2);continue;}
                width=(op&3)==0?4u:(op&3)==1?2u:1u;
                write=op<4;
            }else{
                width=t>=0x8000?2u:t>=0x7000?1u:4u;
                addr=y+width*((t>>6)&31);write=(t&2048)==0;
            }
            if(write)putMem(addr,width,x);else r[rd]=getMem(addr,width);
            continue;
        }
        if(t<0xa000){
            rd=(t>>8)&7;v=r[13]+4*imm;
            if(t<0x9800)putMem(v,4,r[rd]);else r[rd]=getMem(v,4);
            continue;
        }
        if(t<0xb000){r[(t>>8)&7]=(t<0xa800?((pc+2)&~3u):r[13])+4*imm;continue;}
        if(t<0xb100){v=4*(t&127);r[13]=(t&128)==0?r[13]+v:r[13]-v;continue;}
        if((t>>8)==0xb2){
            op=(t>>6)&3;
            r[rd]=op==0?(uint)(short)y:op==1?(uint)(sbyte)y:op==2?y&65535:y&255;
            continue;
        }
        if((t>>8)==0xba){
            v=((y&0xff00ffu)<<8)|((y>>8)&0xff00ffu);
            op=(t>>6)&3;
            r[rd]=op==0?(v>>16)|(v<<16):op==1?v:(uint)(short)v;
            continue;
        }
        if((t&0xf600)==0xb400){
            if((t&2048)==0){
                if((t&256)!=0){r[13]-=4;putMem(r[13],4,r[14]);}
                for(int i=7;i>=0;i--)if((imm&(1u<<i))!=0){r[13]-=4;putMem(r[13],4,r[i]);}
            }else{
                for(int i=0;i<8;i++)if((imm&(1u<<i))!=0){r[i]=getMem(r[13],4);r[13]+=4;}
                if((t&256)!=0){pc=getMem(r[13],4)&~1u;r[13]+=4;}
            }
            continue;
        }
        if(t==0xbf00)continue;
        if(t<0xc000)break;
        if(t<0xd000){
            rd=(t>>8)&7;v=r[rd];
            for(int i=0;i<8;i++)if((imm&(1u<<i))!=0){
                if(t<0xc800)putMem(v,4,r[i]);else r[i]=getMem(v,4);
                v+=4;
            }
            if(t<0xc800||(imm&(1u<<(int)rd))==0)r[rd]=v;
            continue;
        }
        if(t==0xde00){r[0]=service(r[0],r[1],r[2],r[3]);continue;}
        if(t<0xde00){
            op=(t>>9)&7;
            bool yes=op==0?zero:op==1?carry!=0:op==2?neg:op==3?overflow:
                     op==4?carry!=0&&!zero:op==5?neg==overflow:neg==overflow&&!zero;
            if(yes==((t&256)==0))pc+=2+(uint)(sbyte)imm*2;
            continue;
        }
        if((t>>11)==28){pc+=2+(uint)((int)(t<<21)>>20);continue;}
        if((t>>11)==30){
            uint b=getMem(pc,2);if((b&0xd000)!=0xd000)break;
            uint sign=(t>>10)&1;
            v=(sign<<24)|((1^sign^((b>>13)&1))<<23)|((1^sign^((b>>11)&1))<<22)|((t&1023)<<12)|((b&2047)<<1);
            r[14]=(pc+2)|1;pc+=2+(uint)((int)(v<<7)>>7);continue;
        }
        break;
shift:
        if(k==0)v=x;
        else if(op==0){carry=k<=32?(x>>(int)(32-k))&1:0u;v=k<32?x<<(int)k:0u;}
        else if(op==1){carry=k<=32?(x>>(int)(k-1))&1:0u;v=k<32?x>>(int)k:0u;}
        else if(op==2){carry=k<32?(x>>(int)(k-1))&1:x>>31;v=(uint)((int)x>>(int)(k<32?k:31u));}
        else{k&=31;v=k==0?x:(x>>(int)k)|(x<<(int)(32-k));carry=v>>31;}
        goto flags;
add:
        v=x+y+cin;carry=(v<x||(v==x&&cin!=0))?1u:0u;
        overflow=((~(x^y)&(x^v))>>31)!=0;
flags:
        neg=(v>>31)!=0;zero=v==0;
        if(write)r[rd]=v;
    }
    throw new Exception("fault at "+pc.ToString("X"));
}

 static Stream[] files=new Stream[12];
 static string read(uint a){return Encoding.UTF8.GetString(ram,(int)a,Array.IndexOf<byte>(ram,0,(int)a)-(int)a);}
 static string inputValue="10";
 static string focus;
 static string[] entries;
 static int next;
 static string screenText="";
 static string tags="",badges="";
 static bool japanese=true;
 static bool archiveTest,failOpen;
 static byte[] archive=new byte[149208];
 static MemoryStream game=new MemoryStream(), head=new MemoryStream();
 static string progress="";
 static uint success,launch,warning;
 static uint service(uint op,uint a,uint b,uint c){
   switch(op){
    case VM_PROGRESS:
      progress+=(c&255)+"/"+((c>>8)&255)+" ";
      Console.WriteLine(read(a)+" "+read(b));
      break;
    case VM_TOUCH:putMem(a,4,200);putMem(a+4,4,100);return 0;
    case VM_CLOCK:BitConverter.GetBytes(4000000000000UL).CopyTo(ram,(int)a);return 0;
    case PRESENT:return archiveTest?1u:0u;
    case SAVE_OPEN:return failOpen?0xC8804478u:0u;
    case SAVE_WRITE:Buffer.BlockCopy(ram,(int)b,archive,0,(int)c);break;
    case SAVE_READ:
      if(read(a)=="/game.ie")Buffer.BlockCopy(archive,0,ram,(int)b,(int)c);
      else if(File.Exists("fixture.head"))Buffer.BlockCopy(File.ReadAllBytes("fixture.head"),0,ram,(int)b,(int)c);
      else Array.Clear(ram,(int)b,(int)c);
      break;
    case VM_WRITE:files[a].Write(ram,(int)b,(int)c);return c;
    case VM_KEYBOARD:
      if(getMem(a+12,4)!=1||read(getMem(a+4,4)).StartsWith("-"))throw new Exception("keypad");
      Encoding.ASCII.GetBytes(inputValue+"\0").CopyTo(ram,(int)getMem(a+8,4));
      return 1;
    case DIR_OPEN:
      if(archiveTest){entries=new[]{"game.ie","head.ie"};next=0;return 1;}
      entries=read(a)=="sdmc:/3ds/SaveEditHub/modules" ?
          new[]{"IEGO2.seh","example.seh","IEGO2","example","invalid.seh"} : new string[0];
      next=0;return 1;
    case DIR_NEXT:
      if(next>=entries.Length)return 0;
      Encoding.UTF8.GetBytes(entries[next++]+"\0").CopyTo(ram,(int)b);return 1;
    case FILE_TYPE:
      return archiveTest||read(a).EndsWith("/SaveEditHub/log")||read(a).EndsWith("/modules/IEGO2")||read(a).EndsWith("/modules/example")?2u:1u;
    case VM_STORAGE:{
      if(a>7||c>65536)throw new Exception("storage bounds");
      string slot=((a&4)!=0?"setting-":"slot-")+(a&1)+".bin";
      if((a&2)!=0){
        byte[] data=new byte[c];Buffer.BlockCopy(ram,(int)b,data,0,(int)c);
        File.WriteAllBytes(slot,data);
      }else{
        if(!File.Exists(slot))return 0;
        byte[] data=File.ReadAllBytes(slot);
        if(data.Length!=c)return 2;
        data.CopyTo(ram,(int)b);
      }
      return 1;
    }
    case VM_LANGUAGE:return japanese?1u:0u;
    case CREATE_TEXTURE:return 1;
    case VM_OPEN:{
      string path=read(a);
      if(path.StartsWith("sdmc:/3ds/SaveEditHub/log/")&&b!=0){
        files[10]=new MemoryStream();return 10;
      }
      if(archiveTest&&path.StartsWith("sdmc:/3ds/SaveEditHub/backups/")){
        MemoryStream stream=path.EndsWith("game.ie")?game:head;
        stream.Position=0;
        if(b!=0)stream.SetLength(0);
        files[11]=stream;return 11;
      }
      if(!path.StartsWith("sdmc:/3ds/SaveEditHub/modules/")||path.Contains("..")||b!=0)throw new Exception(path);
      path=path.Substring(6);
      if(!File.Exists(path))return 0;
      int n=Array.IndexOf<Stream>(files,null,1);files[n]=File.OpenRead(path);return (uint)n;}
    case VM_CLOSE:if(files[a]!=game&&files[a]!=head)files[a].Dispose();files[a]=null;break;
    case VM_READ:return (uint)files[a].Read(ram,(int)b,(int)c);
    case VM_SEEK:files[a].Seek((int)b,(SeekOrigin)c);break;
    case READLINE:{
      uint i=0;while(i+1<c){int v=files[a].ReadByte();if(v<0)break;ram[b+i++]=(byte)v;if(v==10)break;}
      ram[b+i]=0;return i;}
    case VM_COPY:Buffer.BlockCopy(ram,(int)b,ram,(int)a,(int)c);return a;
    case VM_FILL:for(uint i=0;i<c;i++)ram[a+i]=(byte)b;return a;
    case VM_COMPARE:case STRING_COMPARE:
      for(uint i=0;op==STRING_COMPARE||i<c;i++){
        if(ram[a+i]!=ram[b+i])return (uint)(ram[a+i]-ram[b+i]);
        if(op==STRING_COMPARE&&ram[a+i]==0)break;
      }break;
    case VM_LENGTH:{uint n=0;while(ram[a+n]!=0)n++;return n;}
    case VM_CRC32:{
      uint crc=~0u;while(b-->0){crc^=ram[a++];for(int i=0;i<8;i++)crc=(crc>>1)^((crc&1)==0?0u:0xedb88320u);}return ~crc;}
    case VM_IMAGE:
      if(getMem(a+16,4)==7)badges+=getMem(a+20,4)+" ";
      if(getMem(a+16,4)==14)tags+=getMem(a+20,4)+" ";
      break;
    case VM_TEXT:
      if(read(getMem(a+16,4))=="保存完了")success=getMem(a+12,4);
      if(read(getMem(a+16,4))=="ゲームを起動しますか？")launch=getMem(a+12,4);
      if(read(getMem(a+16,4))=="ゲームに上書き保存しますか？")warning=getMem(a+12,4);
      if(getMem(a+12,4)==0xff56c3ff)focus=read(getMem(a+16,4));screenText+=read(getMem(a+16,4))+" ";break;
    case MEASURE:return (uint)read(a).Length*10;
   }
   return 0;
 }
 static void Training(){
   byte[] image=File.ReadAllBytes("training.bin");
   image.CopyTo(ram,4096);
   imageEnd=4096+(uint)image.Length;
   if(execute(0,0,0)!=0)throw new Exception("training setup");
   execute(1,0,0);
   uint test=execute(13,0,0);
   if(test!=0||fault)throw new Exception("presets "+test);
   if(Directory.GetFiles(".","slot-*.bin").Length!=2)throw new Exception("storage slots");
   File.WriteAllBytes("slot-1.bin",new byte[3]);
   if(execute(15,0,0)!=0||fault)throw new Exception("preset recovery");
   screenText="";
   if(execute(14,0,0)!=0||!screenText.Contains("45")||!badges.Contains("0 16 ")||!screenText.Contains("一覧は最大進化を表示"))
      throw new Exception("move picker "+screenText);
   test=execute(19,0,0);
   if(test!=0||fault)throw new Exception("favorites "+test);
   test=execute(22,0,0);if(test!=0||fault)throw new Exception("roster swap "+test);
   test=execute(21,0,0);
   if(test!=0||fault)throw new Exception("move swap "+test);
   test=execute(20,0,0);
   if(test!=0||fault)throw new Exception("favorites page "+test);
   test=execute(18,0,0);
   if(test!=0||fault)throw new Exception("bag/sort "+test);
   tags="";
   execute(12,0,0);
   if(File.Exists("3ds/SaveEditHub/modules/IEGO2/tags.bin")){
     Console.WriteLine("Roster tag offsets "+tags);
     if(tags!="96 128 208 32 ")throw new Exception("MF wind male first year");
   }else if(!screenText.Contains("MF 風 男"))throw new Exception("roster text fallback");
   execute(3,0,0);
   screenText="";
   execute(2,1,1);
   execute(3,0,0);
   Console.WriteLine("Training: "+screenText);
   if(!screenText.Contains("自由値 55/55")||!screenText.Contains("154 +45 ")||!screenText.Contains("102 +10 "))
      throw new Exception("training balance");
   execute(11,0,0);execute(3,0,0);
   inputValue="1";
   execute(2,1,1);
   screenText="";execute(3,0,0);
   if(!screenText.Contains("負の値で割り振る  (-1)")||focus!="キャンセル")throw new Exception("cap choice");
   execute(2,64,64);execute(3,0,0);
   if(focus!="決定")throw new Exception("middle button");
   execute(2,64,64);execute(2,1,1);
   screenText="";execute(3,0,0);
   if(!screenText.Contains("107 -1 ")||!screenText.Contains("自由値 55/55"))throw new Exception("negative choice");
   execute(11,0,0);execute(3,0,0);
   foreach(uint key in new uint[]{1u<<20}){
     execute(2,key,key);screenText="";execute(3,0,0);
   }
   if(!screenText.Contains("107 -0 ")||!screenText.Contains("正の値にする"))throw new Exception("negative zero");
   inputValue="23";
   execute(2,1,1);screenText="";execute(3,0,0);
   if(!screenText.Contains("107 -23 ")||!screenText.Contains("自由値 55/55")||!screenText.Contains("88 -55 "))throw new Exception("negative entry");
   foreach(uint key in new uint[]{1u<<20}){
     execute(2,key,key);screenText="";execute(3,0,0);
   }
   if(!screenText.Contains("残りの自由値がありません")||!screenText.Contains("この値をリセット")||focus!="閉じる")
       throw new Exception("reset choice");
   foreach(uint close in new uint[]{1,2}){
     execute(2,close,close);screenText="";execute(3,0,0);
     if(!screenText.Contains("107 -23 ")||screenText.Contains("この値をリセット"))throw new Exception("close reset");
     execute(2,1u<<20,0);execute(3,0,0);
   }
   execute(2,64,64);execute(3,0,0);
   execute(2,1,1);screenText="";execute(3,0,0);
   if(!screenText.Contains("107 0 ")||!screenText.Contains("121 +55 ")||!screenText.Contains("88 -55 ")||!screenText.Contains("自由値 55/55"))
       throw new Exception("reset single value");
   if(execute(9,0,0)!=0)throw new Exception("balance off");
   // From Stamina move down to Catch (-55) and activate the sign button.
   foreach(uint key in new uint[]{128,1u<<20}){
     execute(2,key,key);screenText="";execute(3,0,0);
   }
   if(!screenText.Contains("121 0 ")||!screenText.Contains("88 +55 ")||!screenText.Contains("自由値 55/55"))
       throw new Exception("reverse balance");
   execute(8,0,0);
   screenText="";execute(3,0,0);
   if(!screenText.Contains("自由値 0/55")||!screenText.Contains("111 -8 ")||!screenText.Contains("残り  55"))throw new Exception("negative");
   inputValue="";execute(2,1,1);
   inputValue="999";
   execute(2,1,1);
   screenText="";execute(3,0,0);
   if(!screenText.Contains("999 → 170"))throw new Exception("cap warning");
   foreach(uint cancel in new uint[]{1,2}){
     execute(2,cancel,cancel);screenText="";execute(3,0,0);
     if(!screenText.Contains("111 0 ")||!screenText.Contains("116 0 ")||screenText.Contains("999 → 170"))
         throw new Exception("cap cancellation");
     execute(2,1,1);execute(3,0,0);
   }
   execute(2,64,64);execute(3,0,0);
   execute(2,1,1);
   screenText="";execute(3,0,0);
   if(!screenText.Contains("自由値 55/55")||!screenText.Contains("111 +170 ")||!screenText.Contains("116 -115 +0 1 "))throw new Exception("cap");
   inputValue="90";execute(2,1,1);screenText="";execute(3,0,0);
   if(!screenText.Contains("111 +90 ")||!screenText.Contains("116 -35 "))throw new Exception("overflow only");
   execute(2,32,32);screenText="";execute(3,0,0);
   if(!screenText.Contains("自由値 55/55")||!screenText.Contains("116 -34 "))throw new Exception("left");
   execute(2,16,16);screenText="";execute(3,0,0);
   if(!screenText.Contains("自由値 55/55")||!screenText.Contains("116 -35 "))throw new Exception("right");
   if(execute(10,0,0)!=0)throw new Exception("GK partner");
   inputValue="9999999999";
   execute(3,0,0);
   execute(2,1,1);
   screenText="";execute(3,0,0);
   if(!screenText.Contains("999 → 172"))throw new Exception("GK warning");
   execute(2,64,64);execute(3,0,0);
   execute(2,1,1);
   screenText="";execute(3,0,0);
   Console.WriteLine("GK: "+screenText);
   if(!screenText.Contains("自由値 88/88")||!screenText.Contains("116 +172 ")||!screenText.Contains("85 -84 +0 1 "))
       throw new Exception("GK balance");
   execute(2,64,64);execute(2,64,64);
   inputValue="1234";execute(2,1,1);
   screenText="";execute(3,0,0);
   if(!screenText.Contains("85 -999 +0 1 "))throw new Exception("negative keypad");
   foreach(uint key in new uint[]{1u<<20}){
     execute(2,key,key);screenText="";execute(3,0,0);
   }
   if(!screenText.Contains("999 → 203")||!screenText.Contains("85 -999 ")||focus!="キャンセル"||!screenText.Contains("決定"))
       throw new Exception("missing sign correction warning");
   foreach(uint cancel in new uint[]{1,2}){
     execute(2,cancel,cancel);screenText="";execute(3,0,0);
     if(!screenText.Contains("85 -999 ")||!screenText.Contains("116 +172 ")||screenText.Contains("999 → 203"))
         throw new Exception("sign cancellation");
     execute(2,1u<<20,0);execute(3,0,0);
   }
   execute(2,32,32);execute(3,0,0);
   if(focus!="決定")throw new Exception("sign confirmation focus");
   execute(2,1,1);screenText="";execute(3,0,0);
   if(!screenText.Contains("85 +203 ")||!screenText.Contains("116 -115 ")||!screenText.Contains("自由値 88/88"))
       throw new Exception("sign correction after warning");
   inputValue="10";
   archiveTest=true;
   if(execute(5,0,0)!=0||progress!="1/4 2/4 3/4 4/4 ")throw new Exception("load "+progress);
   progress="";
   if(execute(6,0,0)!=0)throw new Exception("confirm");
   execute(3,0,0);
   if(execute(7,0,0)!=0||progress!="1/5 2/5 3/5 4/5 5/5 ")throw new Exception("save "+progress);
   execute(3,0,0);
   Console.WriteLine("Colors {0:X} {1:X} {2:X}",warning,success,launch);
   if(warning!=0xff6666ff||success!=0xff97e35e||launch!=0xfffff9f7)throw new Exception("colors");
   progress="";
   if(execute(16,0,0)!=0||progress!="1/3 2/3 3/3 1/4 2/4 3/4 4/4 ")throw new Exception("backup off "+progress);
   progress="";
   if(execute(17,0,0)!=0||progress!="1/3 2/3 3/3 ")throw new Exception("manual backup "+progress);
   failOpen=true;
   execute(23,0,0);execute(23,0,0);
   string log=Encoding.UTF8.GetString(((MemoryStream)files[10]).ToArray());
   if(log.Split(new[]{"rc=C8804478 SAVE_OPEN"},StringSplitOptions.None).Length!=3||
      !log.Contains("IEGO2 v0.2.0"))throw new Exception("direct error log "+log);
   failOpen=false;
   if(File.Exists("fixture.game")){
     archive=File.ReadAllBytes("fixture.game");
     uint result=execute(24,0,0);
     if(result!=0)throw new Exception("sparse roster step "+result);
     Console.WriteLine("PASS issue 004 direct load, recruit, dismiss, save roundtrip");
   }
   archiveTest=false;
   screenText="";
   execute(4,0,0);
 }
 static int Main(){try{Check();return 0;}catch(Exception e){Console.WriteLine("Failure: "+e.Message+" "+screenText);return 1;}}
 static void Check(){
   const string path="3ds/SaveEditHub/modules/";
   File.Copy(path+"IEGO2/IEGO2.seh",path+"IEGO2.seh");
   File.WriteAllText(path+"invalid.seh","bad header");
   byte[] discovery=File.ReadAllBytes("discovery.bin");
   discovery.CopyTo(ram,4096);
   imageEnd=4096+(uint)discovery.Length;
   uint status=execute(0,0,0);
   Console.WriteLine("Discovery "+status);
   if(status!=0||fault)throw new Exception("discovery");
   Array.Clear(ram,0,ram.Length);
   Training();
   RunEditor(path+"IEGO2/IEGO2.seh","ファイルから開く");
   RunEditor(path+"example/example.seh","SEH1 example");
   japanese=false;
   RunEditor(path+"IEGO2/IEGO2.seh","Open file");
   japanese=true;
   string ini=path+"IEGO2/lang/ja.ini";
   File.WriteAllText(ini,File.ReadAllText(ini).Replace("live_file=ファイルから開く","live_file=差し替え確認"));
   RunEditor(path+"IEGO2/IEGO2.seh","差し替え確認");
 }
 static void RunEditor(string name,string expected){
   Array.Clear(ram,0,ram.Length);
   byte[] blob=File.ReadAllBytes(name);
   Buffer.BlockCopy(blob,508,ram,4096,blob.Length-508);
   imageEnd=(uint)(4096+blob.Length-508);
   foreach(uint ev in new uint[]{0,1,3,2,4}){
     instructions=0;
     uint result=execute(ev,ev==2?2u:0u,ev==2?2u:0u);
     Console.WriteLine("Event "+ev+" instructions="+instructions+" -> "+result+" "+screenText);
     if(result!=0||fault||(ev==3&&!screenText.Contains(expected)))throw new Exception("failed");
     screenText="";
     if(ev==0&&name.EndsWith("IEGO2.seh")&&expected!="差し替え確認"&&instructions>1000000)
        throw new Exception("translation index was not used");
     if(ev==3&&japanese&&name.EndsWith("IEGO2.seh")){
       foreach(uint mask in new uint[]{1,1u<<24,1u|(1u<<24)}){
         int i=0;
         foreach(uint key in new uint[]{128,128,16,32,64,64}){
           focus="";screenText="";
           execute(2,mask==1?0:key*mask,key*mask);
           execute(3,0,0);
           Console.WriteLine("nav "+(key*mask)+" -> "+focus);
           if(focus!=new[]{"設定","再検索","戻る","再検索","設定",expected}[i++])throw new Exception("direction");
         }
       }
       screenText="";
       if(execute(2,1,1)!=1)throw new Exception("A");
       execute(3,0,0);
       Console.WriteLine("Browser "+screenText);
       if(!screenText.Contains("Checkpoint")||execute(2,2,2)!=1)throw new Exception("browser");
       screenText="";
     }
   }
 }
}
