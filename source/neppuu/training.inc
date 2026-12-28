#include "base.inc"
#include "effects_db.inc"
static const unsigned short *baseOf(word id){
    int lo=0,hi=LEN(baseTable);
    while(lo<hi){int mid=(lo+hi)/2;if(baseTable[mid].id<id)lo=mid+1;else hi=mid;}
    return lo<LEN(baseTable)&&baseTable[lo].id==id?baseTable[lo].v:NULL;
}
static const short *bonusOf(word id){
    int lo=0,hi=LEN(gearDB);
    while(lo<hi){int m=(lo+hi)/2;if(gearDB[m].id<id)lo=m+1;else hi=m;}
    return lo<LEN(gearDB)&&gearDB[lo].id==id?gearDB[lo].bonus:NULL;
}
static int ownedGear(word id){
    for(int i=512;i<848;i++){
        int a=itemAddr(i);
        if(read32(a)&&read32(a+4)==id)return a;
    }
    return 0;
}
static word gearID(int key){
    if(!key)return 0;
    return key<0?itemDB[-key-1].id:read32(key+4);
}
static bool isAura(word id){
    for(int i=0;i<LEN(auraIDs);i++)if(auraIDs[i]==id)return true;
    return false;
}
static bool isDonor(int p){
    for(int i=0;i<players;i++)if(read32(row[i]+20)==read32(p))return true;
    return false;
}
static const char *mixName(int p){
    int i=findMember(read32(p+20));
    return i<0?equipped(p+20):nameFor(read32(row[i]+4));
}
static bool setMix(int p,int a){
    word old=read32(p+20),next=a?read32(a):0;
    if(old==next)return true;
    int donor=findMember(old);
    if(next&&(isDonor(p)||(data[p+34]&2)||a==p))return false;
    bool member=a&&findMember(next)>=0;
    if(member&&(read32(a+20)||isDonor(a)||(data[a+34]&2)))return false;
    if(a&&!member&&!isAura(read32(a+4)))return false;
    set32(p+20,next);
    data[p+32]=member&&!read32(a+88)?255:0;
    data[p+33]=member&&!read32(a+100)?255:next?1:0;
    data[p+34]=(data[p+34]&~1)|(next&&!member?1:0);
    if(donor>=0&&!isDonor(row[donor]))data[row[donor]+34]&=~2;
    if(member)data[a+34]|=2;
    return true;
}
// Each slot includes the move ID, evolution, learning state and progress.
static void swapMoveSlots(int p,int from,int to){
    if(from==to||from<0||from>=6||to<0||to>=6)return;
    byte tmp[12],*a=data+p+88+12*from,*b=data+p+88+12*to;
    memcpy(tmp,a,sizeof tmp);memcpy(a,b,sizeof tmp);memcpy(b,tmp,sizeof tmp);
    // Mixi Max stores two indexes into the donor's move list.
    word key=read32(p);
    if(!key)return;
    for(int i=0;i<players;i++){
        int q=row[i];
        if(read32(q+20)!=key)continue;
        for(int j=32;j<=33;j++){
            if(data[q+j]==from)data[q+j]=to;
            else if(data[q+j]==to)data[q+j]=from;
        }
    }
}
static int spiritUsers(word id){
    int n=0;
    for(int i=0;i<players;i++)n+=read32(row[i]+60)==id;
    return n;
}
static bool setSpirit(int p,int a){
    word old=read32(p+60),id=a?read32(a+4):0;
    if(old==id)return true;
    if(a&&(itemType(a)!=1||read32(a+8)<=(word)spiritUsers(id)))return false;
    set32(p+60,id);data[p+64]=id?1:0;data[p+65]=0;
    data[p+34]=(data[p+34]&~24)|(id?8:0);
    releaseSpirit(old);
    if(a)set32(a+12,spiritUsers(id));
    return true;
}
enum {B_OFF,B_FW,B_MF,B_GK,B_DF,B_COUNT};
static int playerBalance(int p){
    int index=playerId(read32(p+4));
    if(index<0)return B_OFF;
    static const char *const positions[]={"","FW","MF","GK","DF"};
    for(int j=1;j<B_COUNT;j++)if(!strncmp(defs[index].label,positions[j],2))return j;
    return B_OFF;
}
static const char *balanceLabel(int mode){
    static const char *const labels[]={"天秤 OFF","天秤[FW]","天秤[MF]","天秤[GK]","天秤[DF]"};
    return labels[mode];
}
static int balancePartner(int mode,int i){
    static const int table[B_COUNT][8]={
        {-1,-1,-1,-1,-1,-1,-1,-1},
        {2,3,0,1,5,4,7,6}, {6,2,1,7,5,4,0,3},
        {7,3,6,1,5,4,2,0}, {6,7,3,2,5,4,0,1}
    };
    return table[mode][i];
}
static int partner(int p,int i){return balancePartner(playerBalance(p),i);}
static int points(int p,int i){return (short)get16(p+44+2*i);}
static int positive(int value){return value>0?value:0;}
static void allocations(int p,short *v){
    for(int k=0;k<8;k++)v[k]=points(p,k);
}
static int pointCost(const short *v){
    int used=0;
    for(int i=0;i<8;i++)used+=positive(v[i]);
    return used;
}
// Only a paired reduction above the free allowance can fund a transfer.
// Manual negatives never increase the available free points.
static int freeCost(int p,const short *v){
    int total=pointCost(v),excess=positive(total-get16(p+16));
    const unsigned short *base=baseOf(read32(p+4));
    if(!excess||!base)return total;
    int mode=playerBalance(p),credit=0;
    for(int i=0;i<8;i++)if(v[i]>0){
        int j=balancePartner(mode,i);
        if(j>=0&&v[j]<0)credit+=small(v[i],small(-v[j],positive(base[j+2]-1)));
    }
    return total-small(excess,credit);
}
// For the counter, all negative allocations offset only the excess.
// Transfers still use freeCost and the actual positional pair.
static int displayedCost(int p,const short *v){
    int total=pointCost(v),negative=0;
    for(int i=0;i<8;i++)negative+=positive(-v[i]);
    return total-small(negative,positive(total-get16(p+16)));
}
static int usedPoints(int p){
    short v[8];allocations(p,v);return displayedCost(p,v);
}
static bool overLimit(int p){return usedPoints(p)>get16(p+16);}
static int remainingPoints(int p){return positive(get16(p+16)-usedPoints(p));}
// Work on a copy for previews, warnings and template application.
static void adjustPoints(int p,short *v,int i,int requested,bool seesaw){
    if(!seesaw){v[i]=requested;return;}
    int prev=v[i],limit=get16(p+16);
    const unsigned short *base=baseOf(read32(p+4));
    int j=base?partner(p,i):-1;
    int used=freeCost(p,v);
    if(requested<=prev){
        if(j>=0&&prev>0&&v[j]<0){
            int refund=small(positive(prev-positive(requested)),pointCost(v)-used);
            v[j]+=small(refund,-v[j]);
        }
        v[i]=requested;
        return;
    }
    // Returning a transferred point to the donor undoes the matching gain.
    if(j>=0&&prev<0&&v[j]>0){
        int back=small(pointCost(v)-used,small(v[j],positive(small(requested,0)-prev)));
        v[j]-=back;
    }
    if(requested<=0){v[i]=requested;return;}
    int free=positive(limit-used);
    int value=small(requested,positive(prev)+free);
    if(j>=0&&requested>value){
        int floor=1-(int)base[j+2];
        if(floor < -999)floor=-999;
        int transfer=small(requested-value,positive(v[j]-floor));
        v[j]-=transfer;
        value+=transfer;
    }
    v[i]=value;
}
static int cappedInput(int p,int i,int requested){
    short v[8];allocations(p,v);
    adjustPoints(p,v,i,requested,balance);
    return v[i];
}
static bool applyPoints(int p,int i,int requested,bool reversing){
    if(requested < -999||requested>999)return false;
    short v[8];allocations(p,v);
    adjustPoints(p,v,i,requested,balance);
    if(reversing&&requested>0&&!v[i])return false;
    if(v[i]==points(p,i))return requested==v[i];
    for(int k=0;k<8;k++)set16(p+44+2*k,v[k]);
    return true;
}
static bool allocatePoints(int p,int i,int requested){
    return applyPoints(p,i,requested,false);
}
static bool flipSign(int p,int i){
    return applyPoints(p,i,-points(p,i),true);
}
