// Write and verify the inactive slot before switching.
typedef struct {char name[64];short v[8];} Pattern;
typedef struct {word magic,generation,count;Pattern rows[32];word check;} PatternBook;
static PatternBook book,stageBook;
static Pattern draft,previewPattern;
static int activeSlot,editing;
static int editBalance;
static bool useBalance;
static word bookCheck(const PatternBook *b){
    word h=2166136261u;
    const byte *src=(const byte*)b;
    for(unsigned i=0;i<sizeof(*b)-sizeof(word);i++)h=(h^src[i])*16777619u;
    return h;
}
static bool validBook(const PatternBook *b){
    if(b->magic!=0x32504d54||b->count>32||b->check!=bookCheck(b))return false;
    for(unsigned i=0;i<b->count;i++){
        if(!b->rows[i].name[0]||b->rows[i].name[63])return false;
        for(int j=0;j<8;j++)if(b->rows[i].v[j]<-999||b->rows[i].v[j]>999)return false;
    }
    return true;
}
static bool loadBook(void){
    memset(&book,0,sizeof book);
    activeSlot=-1;
    bool empty=true;
    for(int i=0;i<2;i++){
        int status=call(VM_STORAGE,i,&stageBook,sizeof stageBook);
        if(!status)continue;
        empty=false;
        if(status!=1||!validBook(&stageBook))continue;
        if(activeSlot<0||stageBook.generation>book.generation){
            memcpy(&book,&stageBook,sizeof book);
            activeSlot=i;
        }
    }
    return empty||activeSlot>=0;
}
static bool storeBook(void){
    int slot=activeSlot==0?1:0;
    stageBook.magic=0x32504d54;
    stageBook.generation=book.generation+1;
    stageBook.check=bookCheck(&stageBook);
    if(!stageBook.generation||!validBook(&stageBook)||
       call(VM_STORAGE,slot|2,&stageBook,sizeof stageBook)!=1||
       call(VM_STORAGE,slot,verify,sizeof stageBook)!=1||
       memcmp(verify,&stageBook,sizeof stageBook)){
        msg("テンプレートの保存に失敗");return false;
    }
    activeSlot=slot;
    memcpy(&book,&stageBook,sizeof book);
    return true;
}
static void draftValue(int i,int n){
    int old=draft.v[i],j=balancePartner(editBalance,i);
    draft.v[i]=n;V.negativeZero&=~(1u<<i);
    if(j>=0&&(n>0||(old>0&&draft.v[j]==-old))){
        draft.v[j]=-positive(n);V.negativeZero&=~(1u<<j);
    }
}
// Recompute automatic reductions against the receiving player's base stats.
static int projectPattern(void){
    int p=row[selected];
    memcpy(&previewPattern,&draft,sizeof draft);
    short *v=previewPattern.v;
    if(!useBalance)return displayedCost(p,v);
    for(int i=0;i<8;i++){
        int j=partner(p,i);
        if(v[i]>0||(j>=0&&draft.v[j]>0))v[i]=0;
    }
    for(int i=0;i<8;i++)if(draft.v[i]>0)
        adjustPoints(p,v,i,draft.v[i],useBalance);
    return displayedCost(p,v);
}
static void drawPresets(void){
    int p=row[selected];
    char title[96];
    if(V.page==PRESETS){
        int n=book.count;topCount=n;
        snprintf(title,sizeof title,"%d / 32",n);
        heading(gameText("テンプレート"),title);
        if(V.sel>=n)V.sel=n?n-1:0;
        if(V.sel<V.first)V.first=V.sel;
        if(V.sel>=V.first+8)V.first=V.sel-7;
        for(int k=V.first;k<n&&k<V.first+8;k++){
            int y=35+25*(k-V.first);
            if(k==V.sel)frame(8,y,384,24,accent);
            txt(17,y+4,255,white,book.rows[k].name);
            fmt(281,y+4,105,muted,"%s %d",gameText("自由値"),pointCost(book.rows[k].v));
        }
        if(!n)txt(15,62,370,muted,gameText("項目がありません。"));
        if(dialog)return;
        screen(bottom);
        pair(9,"新規作成",TNEW,0,"現在の値を保存",TCURRENT,0);
        if(n){
            txt(9,54,302,accent,book.rows[V.sel].name);
            pair(83,"適用を確認",TREVIEW,0,"編集",TEDIT,0);
            button(8,131,150,32,"削除",TDELETE,0);
        }
        return;
    }
    bool review=V.page==REVIEW;
    int cost=review?projectPattern():pointCost(draft.v);
    snprintf(title,sizeof title,"%s %d",gameText("自由値"),cost);
    heading(draft.name[0]?draft.name:gameText("新規作成"),title);
    topCount=review?0:8;
    for(int i=0;i<8;i++){
        int y=35+i*25;
        if(!review&&i==V.sel)frame(8,y,384,24,accent);
        txt(17,y+4,112,white,gameText(stats[i]));
        int v=draft.v[i];
        if(review){
            allocationText(138,y+4,66,points(p,i),muted);
            allocationText(220,y+4,66,v,white);
            if(previewPattern.v[i]!=v)box(300,y+5,3,15,red);
            allocationText(308,y+4,78,previewPattern.v[i],accent);
        }else{
            if(V.negativeZero&(1u<<i))txt(148,y+4,80,red,"-0");
            else allocationText(148,y+4,80,v,white);
            if(i==balancePartner(editBalance,V.sel))txt(112,y+4,22,muted,"↓");
        }
    }
    if(dialog)return;
    screen(bottom);
    if(review){
        txt(9,8,304,white,gameText("現在 → テンプレート → 適用後"));
        button(8,39,304,32,useBalance?"天秤 ON":"天秤 OFF",TBAL,0);
        fmt(9,82,300,cost>get16(p+16)?red:accent,"%s %d / %d",gameText("自由値"),cost,get16(p+16));
        txt(9,108,300,muted,gameText("補正は上の項目から順に適用"));
        pair(151,"適用",TAPPLY,0,"キャンセル",BACK,0);
    }else{
        pair(10,balanceLabel(editBalance),TBAL,0,"リセット",RESET,0);
        pair(54,(draft.v[V.sel]<0||(V.negativeZero&(1u<<V.sel)))?"正の値にする":"負の値にする",TSIGN,0,"保存",TSAVE,0);
        txt(9,109,302,muted,gameText("自由値上限なし・選手には未反映"));
    }
}
