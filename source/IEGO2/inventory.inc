// Storage group is distinct from the menu category. Spirit tokens are
// stackable even though the other category-12 entries have no quantity.
static int storageGroup(const ItemDef *it){
    int c=it->cat;
    if((c>=6&&c<=11)||c==23||(c==12&&it->id==0x2554fadfu))return 0;
    if((c>=1&&c<=5)||c==21)return 1;
    if(c>=12&&c<=20)return 2;
    return -1;
}
static bool inCategory(const ItemDef *it,int cat){
    return it->cat==cat||(cat==5&&it->cat==12);
}
static int vacantSlot(int group){
    if(group<0||group>2)return -1;
    const int ends[]={0,512,848,1648},sizes[]={12,16,8};
    const byte empty[16]={0};
    for(int i=ends[group];i<ends[group+1];i++){
        int a=itemAddr(i);
        if(!memcmp(data+a,empty,sizes[group]))return a;
    }
    return -1;
}
static int insertItem(int index,int amount){
    if(index<0||index>=LEN(itemDB))return -1;
    const ItemDef *it=itemDB+index;
    int group=storageGroup(it),dst=vacantSlot(group);
    if(!it->id||dst<0||amount<1||amount>99||(group==2&&amount!=1))return -1;
    int used=0;
    if(it->cat==21){
        for(int i=0;i<players;i++)if(read32(row[i]+60)==it->id)used++;
        if(used>amount)return -1;
    }
    word key=group==0?0x10000u:group==1?0x1000u:0x2000u;
    for(int i=0;i<1648;i++){
        int a=itemAddr(i);
        if(read32(a+4)==it->id)return -1;
        if(a<dst&&itemType(a)==group&&read32(a))key=read32(a)+0x10001u;
    }
    // Each group has its own low 12-bit slot range. Preserve existing keys.
    for(int i=0;i<4096;i++,key+=0x10001u){
        if((key&0xf000u)!=(word)group*4096u)key=(key&0xffff0000u)|(word)group*4096u;
        if(!key||findItem(key)||findMember(key)>=0)continue;
        set32(dst,key);set32(dst+4,it->id);
        if(group!=2)set32(dst+8,amount);
        if(group==1)set32(dst+12,used);
        return dst;
    }
    return -1;
}
