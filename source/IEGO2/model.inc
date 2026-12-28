// All offsets in this module are for the Japanese 149208-byte game.ie.
#define LEN(a) ((int)(sizeof(a)/sizeof((a)[0])))
#define ORDER 0x1c438
#define FIRST 0x5acc
#define STEP 260
#include "module.inc"
static int small(int a,int b){return a<b?a:b;}
static int clamp(int v,int hi){return v<0?0:small(v,hi);}
static int get16(int a){return data[a]+256*data[a+1];}
static void set16(int a,int v){data[a]=(byte)v;data[a+1]=(byte)((unsigned)v>>8);}
static void set32(int a,word v){for(int i=0;i<4;i++)data[a+i]=(byte)(v>>(8*i));}
static void writeText(int a,const char *s){
    size_t n=strlen(s);
    if(n>30||!n||!strncmp((char*)data+a,s,32))return;
    memcpy(data+a,s,n+1);data[a+n+1]=0x88;
}
static void textAt(int a,char *s){memcpy(s,data+a,32);s[32]=0;}
static int teamInfo(int i){return 0x1c074+48*i;}
static int teamName(int i){return i?0x1c2b4+32*(i-1):0x1c3f4;}
static int members(int i){return i?0x1c9b8+64*(i-1):ORDER;}
static const char *nameFor(word id){int i=playerId(id);return i<0?"未登録選手":names[i].name;}
static int findMember(word key){
    if(key)for(int j=0;j<players;j++)if(read32(row[j])==key)return j;
    return -1;
}
static int itemType(int a){return a<0x2cb0?0:a<0x41bc?1:2;}
static int itemAddr(int i){
    return i<512?0x14a4+12*i:i<848?0x2cb0+16*(i-512):0x41bc+8*(i-848);
}
static int findItem(word key){
    if(key)for(int i=0;i<1648;i++){int a=itemAddr(i);if(read32(a)==key)return a;}
    return 0;
}
static const ItemDef *itemDef(word id){
    int lo=0,hi=LEN(itemDB);
    while(lo<hi){int mid=(lo+hi)/2;if(itemDB[mid].id<id)lo=mid+1;else hi=mid;}
    return lo<LEN(itemDB)&&itemDB[lo].id==id?itemDB+lo:NULL;
}
static const char *equipped(int a){
    word key=read32(a);if(!key)return "なし";
    int p=findItem(key);const ItemDef *it=p?itemDef(read32(p+4)):NULL;
    return it?it->name:"未登録";
}
static const char *moveName(word id){
    if(!id)return "なし";
    for(int i=0;i<LEN(moveDB);i++)if(moveDB[i].id==id)return moveDB[i].name;
    return "未登録";
}
static const int gearOff[]={68,80,72,76};
static int worn(word key){
    int n=0;
    if(key)for(int i=0;i<players;i++)for(int j=0;j<4;j++)n+=read32(row[i]+gearOff[j])==key;
    return n;
}
static void syncGear(word key){
    int a=findItem(key);
    if(a&&itemType(a)==1)set32(a+12,worn(key));
}
static bool changeGear(int a,word next){
    word old=read32(a);if(old==next)return true;
    int t=findItem(next);
    if(next&&(!t||itemType(t)!=1||read32(t+8)<=(word)worn(next)))return false;
    set32(a,next);syncGear(old);syncGear(next);return true;
}
static void swapMember(int team,int slot,int pick){
    int base=members(team),a=base+4*slot;
    word key=read32(row[pick]),old=read32(a);
    if(!team&&slot>=players)return;
    for(int j=0;j<(team?16:players);j++)if(read32(base+4*j)==key){set32(base+4*j,old);break;}
    set32(a,key);
    if(!team)for(int i=0;i<players;i++)row[i]=record(i);
}
static bool freeTeam(int t){
    if(t<=0)return false;
    for(int i=0;i<16;i++)if(read32(members(t)+4*i))return false;
    return true;
}
static void createTeam(int t){
    if(!freeTeam(t))return;
    char label[32];snprintf(label,sizeof label,"対戦チーム%d",t);
    memcpy(data+teamInfo(t),data+teamInfo(0),48);
    memcpy(data+members(t),data+ORDER,64);writeText(teamName(t),label);
}
static bool linked(int p){
    // Shared inventory auras (including Hakuryu's) are not roster links.
    word mix=read32(p+20);
    if(mix&&(findMember(mix)>=0||itemType(findItem(mix))!=2))return true;
    for(int j=0;j<players;j++)if(read32(row[j]+20)==read32(p))return true;
    return false;
}
static void releaseSpirit(word spirit){
    if(!spirit)return;
    for(int i=512;i<848;i++){
        int a=itemAddr(i);
        if(read32(a)&&read32(a+4)==spirit&&read32(a+12)){
            int used=0;
            for(int j=0;j<players;j++)if(read32(row[j]+60)==spirit)used++;
            if((word)used<read32(a+12))set32(a+12,used);
        }
    }
}
static bool removeAt(int slot){
    int p=row[slot];if(players<2||linked(p))return false;
    word id=read32(p),spirit=read32(p+60);
    word keys[4];
    for(int j=0;j<4;j++)keys[j]=read32(p+gearOff[j]);
    // A sparse roster may contain unrelated records in the gaps.
    bool dense=true;
    for(int i=0;i<players;i++)if(row[i]>=FIRST+STEP*players)dense=false;
    if(dense){
        memmove(data+p,data+p+STEP,(FIRST+STEP*players)-(p+STEP));
        memset(data+FIRST+STEP*(players-1),0,STEP);
    }else{
        memset(data+p,0,STEP);
    }
    memmove(data+ORDER+slot*4,data+ORDER+(slot+1)*4,(players-slot-1)*4);
    set32(ORDER+(players-1)*4,0);
    for(int i=0;i<160;i++)if(read32(0x1c9b8+4*i)==id)set32(0x1c9b8+4*i,0);
    players--;
    for(int i=0;i<players;i++)row[i]=record(i);
    releaseSpirit(spirit);
    for(int j=0;j<4;j++)syncGear(keys[j]);
    return true;
}
static bool reservedKey(word key){
    if(!key||findMember(key)>=0)return true;
    // A dismissed player's saved snapshot must never be reused by resetPlayer.
    for(int i=0;i<336;i++){
        if(read32(FIRST+STEP*i)==key)return true;
        word old;memcpy(&old,original+FIRST+STEP*i,4);
        if(old==key)return true;
    }
    return false;
}
static int appendSlot(int n){
    if(n<=0||n>=336||read32(ORDER+4*n)!=0)return -1;
    for(int slot=0;slot<336;slot++){
        int pos=FIRST+STEP*slot;
        word key=read32(pos);
        if(key==0)return pos;
        // Issue 001: unused records can retain an ID. Protect all live references.
        if(findMember(key)>=0)continue;
        bool used=false;
        for(int i=0;i<160;i++)if(read32(0x1c9b8+4*i)==key)used=true;
        for(int i=0;i<n;i++)if(read32(row[i]+20)==key)used=true;
        if(!used)return pos;
    }
    return -1;
}
static bool recruit(int id){
    if(id<0||id>=LEN(names)||players>=336)return false;
    int a=appendSlot(players);if(a<0)return false;
    word key=read32(ORDER+4*(players-1));
    do {key+=0x10001u;}while(reservedKey(key));
    memset(data+a,0,STEP);set32(a,key);set32(a+4,names[id].id);
    set16(a+16,defs[id].freePoints);setlevel(a,1);
    for(int j=0;j<6;j++){
        int p=a+88+j*12;
        if(j<4)set32(p,defs[id].moves[j]);
        data[p+4]=1;
    }
    set32(ORDER+4*players,key);row[players++]=a;
    return true;
}
static bool changed(void){return memcmp(original,data,149200)!=0;}
static void setRecord(int i,bool on){
    const RecordDef *r=records+i;
    if(on)data[r->pos]|=r->mask;else data[r->pos]&=~r->mask;
}
static bool isOpen(int i){return !!(data[records[i].pos]&records[i].mask);}
static bool resetPlayer(int p){
    for(int i=0;i<336;i++){
        int old=FIRST+STEP*i;
        if(memcmp(data+p,original+old,4))continue;
        if(memcmp(data+p+4,original+old+4,4)){
            for(int j=0;j<players;j++)if(!memcmp(data+row[j]+4,original+old+4,4))return false;
        }
        word prev[4];
        for(int j=0;j<4;j++){
            prev[j]=read32(p+gearOff[j]);word next;
            memcpy(&next,original+old+gearOff[j],4);
            int t=findItem(next);
            if(next&&next!=prev[j]&&(!t||read32(t+8)<=(word)worn(next)))return false;
        }
        word oldMix,oldSpirit;
        memcpy(&oldMix,original+old+20,4);memcpy(&oldSpirit,original+old+60,4);
        if(oldMix!=read32(p+20)||oldSpirit!=read32(p+60)||
           ((original[old+34]^data[p+34])&2))return false;
        memcpy(data+p,original+old,STEP);
        for(int j=0;j<4;j++){
            word next=read32(p+gearOff[j]);
            if(next!=prev[j]){syncGear(prev[j]);syncGear(next);}
        }
        return true;
    }
    return false;
}
