static void allocationText(int x,int y,int width,int value,unsigned neutral){
    unsigned lime=C2D_Color32(175,235,98,255);
    fmt(x,y,width,value>0?lime:value<0?red:neutral,value>0?"+%d":"%d",value);
}
static void statTable(int p){
    const unsigned short *base=baseOf(read32(p+4));
    int sum[10]={0};bool known=true;
    for(int i=0;i<4;i++){
        word key=read32(p+gearOff[i]);if(!key)continue;
        int a=findItem(key);const short *v=a?bonusOf(read32(a+4)):NULL;
        if(!v){known=false;continue;}
        for(int j=0;j<10;j++)sum[j]+=v[j];
    }
    int skill[10]={0};
    for(int i=0;i<6;i++){
        const MoveInfo *m=moveOf(read32(p+88+12*i));
        if(m&&m->stat)skill[m->stat-1]+=m->amount;
    }
    for(int j=0;j<10;j++)sum[j]+=skill[j];
    char title[90];snprintf(title,sizeof title,"%s  FP %d  TP %d",gameText("振り分け"),get16(p+12),get16(p+14));
    heading(title,nameFor(read32(p+4)));
    int used=usedPoints(p),limit=get16(p+16),j=balance?partner(p,V.sel):-1;
    fmt(6,35,122,used>limit?red:accent,"%s %d/%d",gameText("自由値"),used,limit);
    const char *const cols[]={"基礎値","割振り","装備補正","統合値"};
    const int x[]={127,192,255,334};
    for(int k=0;k<4;k++)txt(x[k],35,k==2?75:61,accent,gameText(cols[k]));
    topCount=8;
    for(int i=0;i<8;i++){
        int y=56+i*23,v=points(p,i);
        if(i==V.sel)frame(4,y,392,23,accent);
        txt(10,y+3,92,white,gameText(stats[i]));
        if(i==j)txt(104,y+3,20,used>=limit?red:muted,"↓");
        if(base)fmt(x[0]+5,y+3,55,muted,"%d",base[i+2]);
        else txt(x[0],y+3,55,muted,"--");
        if(v)V.negativeZero&=~(1u<<i);
        if(V.negativeZero&(1u<<i))txt(x[1],y+3,62,red,"-0");
        else allocationText(x[1],y+3,62,v,white);
        if(known)fmt(x[2]+8,y+3,65,muted,"%+d",sum[i+2]);
        else txt(x[2],y+3,55,muted,"--");
        if(base&&known){
            int total=base[i+2]+v+sum[i+2];
            fmt(x[3],y+3,59,accent,"%d",total<1?1:total);
        }
        else txt(x[3],y+3,55,muted,"--");
    }
    if(dialog)return;
    screen(bottom);
    pair(8,balance?"天秤 ON":"天秤 OFF",BALANCE,0,"リセット",RESET,1);
    button(8,48,304,32,"残りを振る",REMAIN,0);
    button(8,88,150,32,"テンプレート",TPAGE,0);
    button(162,88,150,32,(points(p,V.sel)<0||(V.negativeZero&(1u<<V.sel)))?"正の値にする":"負の値にする",FLIPSIGN,0);
    fmt(10,130,300,accent,"%s  %d",gameText("残り"),remainingPoints(p));
    txt(10,154,300,muted,gameText("統合値は基礎値＋割振り＋装備"));
    if(skill[V.sel+2])fmt(10,179,300,white,"%s  %s +%d",gameText("スキル"),gameText(stats[V.sel]),skill[V.sel+2]);
    if(balance&&j>=0)fmt(10,205,300,used>=limit?red:muted,"%s  ↓ %s",gameText("上限後"),gameText(stats[j]));
}
static void skillPanel(int p){
    int i=V.sel;
    if(i==7){
        int donor=findMember(read32(p+20));
        if(donor>=0){
            fmt(9,50,300,accent,"%s  Lv.%d",mixName(p),data[row[donor]+18]);
            button(9,82,302,32,"相手選手のレベル",SKILLLEVEL,0);
        }else txt(9,50,300,accent,mixName(p));
        if(read32(p+20)){
            if(donor>=0){
                for(int k=0;k<2;k++){
                    int slot=data[p+32+k];
                    const char *name=slot<6?moveName(read32(row[donor]+88+12*slot)):gameText("なし");
                    char label[80];snprintf(label,sizeof label,"%d  %s",k+1,name);
                    button(8+154*k,119,150,32,label,INHERIT,k);
                }
                button(176,200,136,32,"継承技を入替",INHERIT_SWAP,0);
            }
            button(9,157,302,32,"ミキシマックス解除",MIXOFF,0);
        }
        return;
    }
    int a=i==6?p+60:p+88+12*i;
    word id=read32(a);
    if(i<6)button(176,200,136,32,"技の入れ替え",MOVE_SWAP,i);
    if(!id)return;
    if(i<6){
        txt(9,52,302,accent,moveName(id));
        moveDetails(moveOf(id),data[a+4]);
        return;
    }
    const ItemDef *it=itemDef(id);
    fmt(9,52,300,accent,"%s  Lv.%d",it?it->name:moveName(id),data[a+4]);
    bool learned=(data[p+34]&8)!=0;
    pair(82,"レベル",SKILLLEVEL,0,learned?"習得 ON":"習得 OFF",LEARN,0);
    button(9,126,302,32,(data[p+34]&16)?"アームド ON":"アームド OFF",ARMOR,0);
}
