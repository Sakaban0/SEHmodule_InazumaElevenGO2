static const char *moveType(const MoveInfo *m){
    static const char *const kinds[]={"スキル","シュート","ドリブル","ブロック","キャッチ"};
    return gameText(kinds[m->kind==15?0:m->kind]);
}
static int moveMax(const MoveInfo *m){
    return !m||!m->path?1:m->path<=3?4:5;
}
static int rankTile(const MoveInfo *m,int level){
    static const unsigned char tiles[][4]={
        {0},{0,1,2},{0,1,3},{0,1,4},{5,6,7,8},{5,6,7,9},{5,6,7,10},{11,12,13,14}
    };
    return level>=2&&level<=moveMax(m)?tiles[m->path][level-2]:-1;
}
static bool moveIcons(void){
    return tagsReady&&!strcmp(gameText("シュート"),"シュート");
}
static void badge(int tile,int x,int y,int scale){
    sprite(&tags,x,y,12,tile<15?9:7,16*(tile%16),32+16*(tile/16),scale);
}
static void rankBadge(int tile,int x,int y){
    static const char *const text[]={"改","真","超","絶","極","V2","V3","V4","A","S","Z","G2","G3","G4","GX"};
    if(tile<0)return;
    if(moveIcons())badge(tile,x,y,200);
    else txt(x,y,32,accent,text[tile]);
}
static void moveCost(const MoveInfo *m,int x,int y){
    if(moveIcons()){
        if(m->count>1)badge(13+m->count,x,y+1,200);
        badge(17,x+41,y+1,200);
        fmt(x+64,y,36,white,"%d",m->tp);
    }else{
        if(m->count>1)fmt(x,y,41,muted,"%d%s",m->count,gameText("人"));
        fmt(x+42,y,58,white,"TP%d",m->tp);
    }
}
static int typeSlot(const MoveInfo *m){return m->kind==15?4:m->kind-1;}
static const char *statName(int index){
    return index<2?(index?"TP":"FP"):gameText(stats[index-2]);
}
static void moveDetails(const MoveInfo *m,int level){
    if(!m)return;
    if(moveIcons())sprite(&tags,9,77,19,14,160+19*typeSlot(m),16,200);
    else txt(9,83,120,white,moveType(m));
    if(m->stat)fmt(9,112,300,accent,"%s +%d",statName(m->stat-1),m->amount);
    if(m->kind==15)return;
    moveCost(m,206,83);
    if(!m->path)return;
    txt(9,116,302,muted,gameText("進化段階"));
    int max=moveMax(m),step=305/max;
    for(int n=1;n<=max;n++){
        int x=9+(n-1)*step,w=step-4;
        button(x,143,w,46,n==1?"無印":"",EVOLVE,n);
        if(n==level)box(x+5,183,w-10,3,accent);
        if(n>1)rankBadge(rankTile(m,n),x+(w-24)/2,156);
    }
}
static void moveLine(int i,int y,word id,int level){
    const MoveInfo *m=moveOf(id);
    if(V.sel==i){
        if(V.btn<0&&!dialog)frame(8,y,384,24,accent);
        else box(8,y,384,24,focus);
    }
    if(!m){
        if(V.page==PICK){txt(18,y+4,360,white,gameText(moveName(id)));return;}
        fmt(16,y+4,105,muted,"%s %d",gameText("必殺技"),i+1);
        txt(125,y+4,255,white,gameText(moveName(id)));
        return;
    }
    if(V.page==PICK&&id==read32(target))box(10,y+3,3,18,accent);
    int slot=typeSlot(m);
    bool icon=moveIcons();
    if(icon)sprite(&tags,16,y+5,19,14,160+19*slot,16,100);
    else txt(15,y+4,82,muted,moveType(m));
    int x=icon?43:100;
    txt(x,y+4,(m->kind==15?385:252)-x,V.sel==i?accent:white,moveName(id));
    if(m->kind==15)return;
    rankBadge(rankTile(m,level),256,y+3);
    moveCost(m,290,y+4);
}
