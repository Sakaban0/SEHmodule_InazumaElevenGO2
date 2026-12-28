#include <stdarg.h>
typedef struct {int x,y,w,h,action,arg;} Control;
static Control buttons[28];
static int nb;
static C3D_Tex banner;
static bool loaded;
static void box(int x,int y,int w,int h,unsigned color){C2D_DrawRectSolid(x,y,0,w,h,color);}
static void txt(int x,int y,int w,unsigned color,const char *s){line(x,y,w,1,color,s);}
static void fmt(int x,int y,int w,unsigned color,const char *f,...){
    char buf[160];va_list args;va_start(args,f);vsnprintf(buf,sizeof buf,f,args);va_end(args);txt(x,y,w,color,buf);
}
static void frame(int x,int y,int w,int h,unsigned c){
    box(x,y,w,2,c);box(x,y+h-2,w,2,c);box(x,y,2,h,c);box(x+w-2,y,2,h,c);
}
static void button(int x,int y,int w,int h,const char *label,int action,int arg){
    label=gameText(label);
    int i=nb++;buttons[i]=(Control){x,y,w,h,action,arg};
    bool sel=dialog?choice==i:V.btn==i;
    bool active=(action==TAB&&V.tab==arg)||(action==SUB&&V.sub==arg);
    box(x,y,w,h,sel||active?focus:C2D_Color32(21,46,71,255));
    if(sel||active)frame(x,y,w,h,sel?accent:C2D_Color32(92,168,208,255));
    int dx=(w-measure(label))/2;
    txt(x+(dx>4?dx:4),y+(h-16)/2,w-8,sel?accent:white,label);
}
static void pair(int y,const char *a,int ac,int av,const char *b,int bc,int bv){
    button(8,y,150,32,a,ac,av);button(162,y,150,32,b,bc,bv);
}
static void tabs(const char *const *labels,int n){
    int x=8;
    for(int i=0;i<n;i++){
        int w=n==4&&V.page!=FAVLIST?(int[]){77,113,45,73}[i]:labels==tabsInfo?(int[]){85,85,138}[i]:308/n;
        button(x,7,w-4,32,labels[i],TAB,i);x+=w;
    }
}
static void foot(void){
    if(V.page!=FILES&&changed())txt(9,209,186,accent,gameText("未保存の変更あり"));
}
static const char *const *orders(void){
    static const char *options[8];
    if(V.page==PICK&&!category)return moveSort;
    if(choosingGear()||V.page==BAG){
        int n=V.page==BAG?6:4;
        for(int i=0;i<n-1;i++)options[i]=V.page==BAG?itemSort[i]:gearSort[i];
        options[n-1]=gearSort[3];
        int c=gearCategory();
        if(c){options[n]=bonusSort[c-1][0];options[n+1]=bonusSort[c-1][1];}
        return options;
    }
    if(isCatalog())return playerSort;
    if(V.page==ROSTER||V.page==MEMBER)return levelSort;
    if(V.page==RECORDS)return recordSort;
    return sortNames;
}
static void tools(int y){
    pair(y,"検索",SEARCH,0,"並び替え",SORT,0);
    if(V.query[0]){
        fmt(9,y+39,208,muted,"%s  %s",gameText("検索"),V.query);
        button(224,y+35,88,26,"解除",CLEAR,0);
    }else fmt(9,y+39,302,muted,"%s  %s",gameText("並び順"),gameText(orders()[V.sort]));
}
static void heading(const char *name,const char *end){
    screen(top);txt(10,8,265,accent,name);int w=small(measure(end),135);
    txt(390-w,8,w,muted,end);box(8,30,384,1,focus);
}
static void field(const char *name,const char *val){
    name=gameText(name);
    int i=topCount++,y=35+25*i;
    bool portrait=V.page==DETAIL&&!V.tab&&hasPicture;
    int left=portrait?120:8;
    if(V.sel==i){if(V.btn<0&&!dialog)frame(left,y,392-left,24,accent);else box(left,y,392-left,24,focus);}
    txt(left+20,y+4,portrait?132:160,white,name);
    txt(portrait?282:192,y+4,portrait?104:192,V.sel==i?accent:muted,val);
}
static void skillRow(const char *label,const char *name,int level,bool learned){
    int i=topCount++,y=35+25*i;
    bool selectedRow=V.sel==i;
    if(selectedRow){
        if(V.btn<0&&!dialog)frame(8,y,384,24,accent);
        else box(8,y,384,24,focus);
    }
    txt(22,y+4,119,white,label);
    txt(145,y+4,level<0?240:145,selectedRow?accent:white,name);
    if(level>=0){
        fmt(294,y+4,49,white,"Lv.%d",level);
        txt(348,y+4,40,learned?white:muted,learned?"ON":"OFF");
    }
}
static void number(const char *name,int value){
    char buf[32];snprintf(buf,sizeof buf,"%d",value);field(name,buf);
}
static void mainMenu(void){
    screen(top);
    if(loaded){
        sprite(&banner,16,58,368,124,0,0,100);
    }
    if(!direct&&(installed||inserted))txt(15,16,360,accent,mediaName());
    txt(31,94,190,white,gameText("イナズマイレブンGO2"));txt(31,128,206,white,gameText("クロノ・ストーン"));
    if(dialog)return;
    screen(bottom);
    const char *const labels[]={"基本情報","記録","選手","チーム","所持品","お気に入り一覧"};
    int pages[]={INFO,RECORDS,ROSTER,TEAMS,BAG,FAVLIST};
    for(int i=0;i<LEN(pages);i++)button(9+i%2*155,10+i/2*48,147,40,labels[i],OPEN,pages[i]);
    if(!direct&&(installed||inserted))button(164,150,147,30,"ゲームに復元",RESTORE,0);
    txt(10,155,150,accent,direct?mediaName():gameText("ファイル編集"));
    box(9,181,302,1,focus);
    button(8,193,98,38,"セーブ",SAVE,0);button(110,193,98,38,"使い方",OPEN,HELP);button(212,193,98,38,"戻る",BACK,0);
}
static void basePanel(word id,int y){
    int lo=0,hi=LEN(baseTable);
    while(lo<hi){int mid=(lo+hi)/2;if(baseTable[mid].id<id)lo=mid+1;else hi=mid;}
    if(lo==LEN(baseTable)||baseTable[lo].id!=id){txt(9,y,300,muted,"基礎値なし");return;}
    for(int i=0;i<10;i++){
        int x=9+154*(i/5),dy=y+19*(i%5);
        txt(x,dy,102,muted,i<2?(i?"TP":"FP"):gameText(stats[i-2]));
        fmt(x+104,dy,43,white,"%u",(unsigned)baseTable[lo].v[i]);
    }
}
#include "tags.inc"
#include "move_ui.inc"
#include "training_ui.inc"
#include "presets.inc"
static void favoriteButton(int x,int y,int w,int h){
    if(!favoritePage()||!total||!favoriteOf(list[V.sel].key).id)return;
    button(x,y,w,h,list[V.sel].favorite?"登録解除":"お気に入り",FAVORITE,0);
}
static const char *const favoriteTabs[]={"選手","所持品","必殺技","記録"};
static const char *favoriteCategory(int cat){
    for(int i=0;i<LEN(cats);i++)for(int j=0;j<6&&types[i][j];j++)
        if(cats[i][j]==cat||(cat==12&&cats[i][j]==5))return gameText(types[i][j]);
    return "";
}
static void drawList(void){
    const char *label=V.page==FILES?"ファイル選択":V.page==ROSTER?"所属選手":V.page==RECORDS?"記録":V.page==JOIN?"選手の加入":
        V.page==NEWITEM?"所持品の追加":V.page==REPLACE?"選手変更":V.page==MEMBER?"メンバー変更":V.page==TEAMS?"チーム":V.page==BAG?types[V.tab][V.sub]:"変更先";
    char buf[144];snprintf(buf,sizeof buf,"%s",gameText("0 件"));
    if(total)snprintf(buf,sizeof buf,"%d～%d / %d",V.first+1,small(V.first+per,total),total);
    label=gameText(label);
    if(paged&&V.page==ROSTER&&total)snprintf(buf,sizeof buf,"%d / %d",1+V.sel/16,(total+15)/16);
    char favoriteTitle[96];
    if(V.page==FAVLIST){
        snprintf(favoriteTitle,sizeof favoriteTitle,"%s / %s",gameText("お気に入り一覧"),gameText(favoriteTabs[V.tab]));
        label=favoriteTitle;
    }
    heading(label,buf);topCount=total;
    bool showItem=(iconCount||emblemsReady)&&((V.page==FAVLIST&&V.tab==1)||V.page==BAG||V.page==NEWITEM||(V.page==PICK&&category&&category!=MIX));
    bool gear=choosingGear();
    int firstY=gear?58:35;
    if(gear){
        txt(54,34,155,accent,gameText("名称"));
        for(int j=0;j<2;j++)txt(223+84*j,34,81,accent,gameText(stats[columns[category-1][j]-2]));
    }
    if(!total)txt(13,56,375,muted,gameText(V.query[0]?"該当する項目がありません。":"項目がありません。"));
    for(int i=0;i<per&&V.first+i<total;i++){
        EntryRow r=list[V.first+i];
        int x=per==16?4+i/8*195:showItem?44:8,w=per==16?191:388-x,y=firstY+(i%8)*25;
        if((V.page==FAVLIST&&V.tab==2)||(V.page==PICK&&!category)){
            word id=V.page==FAVLIST?favorites.keys[r.key].id:r.key?moveDB[r.key-1].id:0;
            moveLine(V.first+i,y,id,moveMax(moveOf(id)));
            if(r.favorite)box(11,y+5,3,14,accent);
            continue;
        }
        if(showItem){
            word id=V.page==FAVLIST?favorites.keys[r.key].id:V.page==NEWITEM?itemDB[r.key].id:gearID(r.key);
            drawItemIcon(id,13,y,1);
        }
        bool sel=V.first+i==V.sel;
        if(sel){if(V.btn<0&&!dialog)frame(x,y,w,24,accent);else box(x,y,w,24,focus);}
        if(swapFrom==V.first+i)box(x+3,y+4,4,16,accent);
        if(r.favorite)box(x+3,y+5,3,14,accent);
        buf[0]=0;
        switch(V.page){
        case PICK:
            if(gear)break;
            if(category==SPIRIT){
                if(read32(target)==gearID(r.key))strcpy(buf,gameText("選択中"));
                break;
            }
            if(read32(target)==(category?(r.key?read32(r.key):0):(r.key?moveDB[r.key-1].id:0)))strcpy(buf,gameText("選択中"));
            break;
        case FAVLIST:
            if(!V.tab)playerTags(r.value,265,y+4,120);
            else if(V.tab==1)snprintf(buf,sizeof buf,"%s",favoriteCategory(r.value));
            else if(V.tab==3)strcpy(buf,gameText(r.value?"解放済み":"未解放"));
            break;
        case FILES:strcpy(buf,r.value?gameText("フォルダ"):"game.ie");break;
        case ROSTER:case MEMBER:snprintf(buf,sizeof buf,"Lv.%d",r.value);break;
        case RECORDS:strcpy(buf,gameText(r.value?"解放済み":"未解放"));break;
        case TEAMS:if(r.key)snprintf(buf,sizeof buf,"%s %d",gameText("対戦"),r.key);else strcpy(buf,gameText("メイン"));break;
        case BAG:snprintf(buf,sizeof buf,"× %d",r.value);break;
        case JOIN:case REPLACE:playerTags(r.key,x+245,y+4,w-250);break;
        }
        int col=V.page==FAVLIST?260-x:gear?223-x:per==16?133:V.page==PICK||V.page==NEWITEM?w-(*buf?70:5):V.page==BAG?w-75:245;
        int pad=per==16?(r.favorite?10:6):showItem?12:20;
        if(V.page==JOIN&&markIndex(r.key)>=0)txt(x+7,y+4,13,accent,"+");
        bool missing=(gear||V.page==BAG)&&r.key<0;
        unsigned gray=C2D_Color32(141,150,162,255);
        txt(x+pad,y+4,col-pad-7,missing?gray:gear&&r.key>0&&read32(target)==read32(r.key)?accent:white,r.name);
        if(gear&&r.key){
            const short *bonus=bonusOf(gearID(r.key));
            for(int j=0;j<2;j++){
                int value=bonus?bonus[columns[category-1][j]]:0;
                if(!bonus)txt(223+84*j,y+4,80,muted,"--");
                else if(value||!j)fmt(223+84*j,y+4,80,missing?gray:white,"%+d",value);
            }
        }
        if(*buf)txt(x+col,y+4,w-col-5,missing?gray:(V.page==RECORDS||(V.page==FAVLIST&&V.tab==3))&&r.value?C2D_Color32(175,235,98,255):muted,buf);
    }
    if(total>per&&!(paged&&V.page==ROSTER)){
        int track=233-firstY,h=track*per/total;if(h<12)h=12;
        box(392,firstY,4,track,focus);box(392,firstY+(track-h)*V.first/(total-per),4,h,accent);
    }
    if(dialog||swapFrom>=0)return;
    screen(bottom);
    if(V.page==FILES){
        const char *tail=current;
        while(strlen(tail)>54||measure(tail)>300){tail++;while((*tail&192)==128)tail++;}
        txt(10,9,300,accent,tail);
        const char *name=total?list[V.sel].name:"";
        int skip=frames/22-2;
        while(skip-->0&&*name){name++;while((*name&192)==128)name++;}
        if(measure(name)<=296&&frames%22==21)frames=0;else frames++;
        txt(10,34,300,white,name);txt(10,56,300,accent,notice?notice:"game.ie と head.ie を使用");
        tools(80);pair(147,"Checkpoint",CHECKPOINT,0,"Azahar",AZAHAR,0);
        pair(201,"ソフト一覧",EXIT,0,"戻る",BACK,0);return;
    }
    if(V.page==FAVLIST){
        tabs(favoriteTabs,4);
        tools(47);
        if(total){
            EntryRow r=list[V.sel];
            word id=favorites.keys[r.key].id;
            int left=9;
            if(!V.tab&&preview(0,id,8,132))left=112;
            if(V.tab==1&&drawItemIcon(id,12,134,2))left=70;
            txt(left,133,311-left,accent,r.name);
            fmt(left,164,311-left,muted,"ID  %08lX",(unsigned long)id);
            favoriteButton(172,198,140,34);
        }else if(favoriteInvalid)txt(9,136,302,red,gameText("お気に入りを読み込めません"));
        return;
    }
    if(V.page==JOIN){
        if(total){
            word id=names[list[V.sel].key].id;
            if(!preview(0,id,12,9))playerTags(list[V.sel].key,14,48,98);
            basePanel(id,139);
        }
        button(119,7,193,30,"並び替え",SORT,0);
        button(119,41,V.query[0]?87:193,30,"検索",SEARCH,0);
        if(V.query[0])button(210,41,102,30,"検索を解除",CLEAR,0);
        button(119,75,193,30,"まとめて加入",BATCH,0);
        favoriteButton(176,107,136,26);
        fmt(9,113,162,accent,"%s    +%d / %d",gameText("基礎値"),marked,336-players);
        box(8,134,304,1,focus);
        return;
    }
    if(V.page==BAG){
        tabs(tabsBag,4);int cols=V.tab==1?3:2;
        for(int i=0;i<6&&types[V.tab][i];i++)button(8+i%cols*(308/cols),42+i/cols*30,308/cols-4,27,types[V.tab][i],SUB,i);
        pair(134,"検索",SEARCH,0,"並び替え",SORT,0);
        button(8,170,104,28,"追加",ITEMPAGE,0);
        if(V.query[0]){
            txt(118,176,106,muted,V.query);
            button(228,170,84,28,"解除",CLEAR,0);
        }else txt(124,176,186,muted,gameText(orders()[V.sort]));
    }else if(V.page==ROSTER){
        rosterCaption();
        pair(36,"加入",JOINPAGE,0,"退去",REMOVE,0);tools(75);
        button(8,150,304,34,paged?"表示切替：ページ":"表示切替：スクロール",PAGING,0);
    }else if(V.page==RECORDS){
        int n=0;for(int j=0;j<LEN(records);j++)n+=isOpen(j);
        fmt(9,9,300,accent,"%s  %d / %d",gameText("解放済み"),n,LEN(records));
        pair(40,"全解除",ALL,0,"全解放",ALL,1);tools(96);
    }else{
        if(V.page==MEMBER)fmt(9,9,199,accent,"枠 %d　選手を入れ替える",slot+1);
        else txt(9,9,300,accent,label);
        if(V.page==MEMBER&&total)playerTags(playerId(read32(row[list[V.sel].key]+4)),216,9,96);
        tools(40);
        if(V.page==PICK&&!category&&total){
            EntryRow r=list[V.sel];
            txt(9,114,302,accent,r.name);
            txt(9,141,302,muted,gameText("一覧は最大進化を表示"));
            const MoveInfo *m=r.key?moveOf(moveDB[r.key-1].id):NULL;
            if(m&&m->stat)fmt(9,169,300,white,"%s +%d",statName(m->stat-1),m->amount);
            else if(m&&m->id==read32(target))txt(9,169,300,white,gameText("選択中"));
        }
        if(gear&&total){
            int key=list[V.sel].key;
            txt(9,112,302,key<0?muted:accent,list[V.sel].name);
            if(key<0)txt(9,134,302,accent,gameText("未所持"));
            const short *v=key?bonusOf(gearID(key)):NULL;
            int y=156;
            if(v)for(int j=0;j<10;j++)if(v[j]){
                fmt(9,y,302,white,"%s  %+d",j<2?(j?"TP":"FP"):gameText(stats[j-2]),v[j]);y+=21;
            }
        }
        if(V.page==TEAMS&&total&&freeTeam(list[V.sel].key))button(8,120,304,36,"メインから作成",CREATE,list[V.sel].key);
        if(V.page==NEWITEM&&!total&&!V.query[0])txt(9,129,302,muted,gameText("追加できる所持品はありません"));
        if((isCatalog()||V.page==NEWITEM)&&total){
            EntryRow r=list[V.sel];
            bool item=V.page==NEWITEM;
            word id=item?itemDB[r.key].id:names[r.key].id;
            int x=item?(drawItemIcon(id,18,128,2)?80:9):(preview(0,id,8,105)?112:9);
            txt(x,121,312-x,white,r.name);
            if(!item)playerTags(r.key,x,147,312-x);
            fmt(x,173,312-x,muted,"ID  %08lX",(unsigned long)id);
        }
    }
    if(V.page==ROSTER&&total>1)button(172,199,140,34,"選手の入れ替え",PLAYER_SWAP,0);
    else favoriteButton(196,201,116,32);
    foot();
}
static void destination(int y){
    const char *path=titlePath;
    while(measure(path)>290){path++;while((*path&192)==128)path++;}
    txt(10,y,300,muted,checkpoint?"開いたバックアップと同じ階層":"保存先");
    txt(10,y+21,300,muted,path);
}
static void folderName(int y){
    char first[sizeof savedName];strcpy(first,savedName);
    while(measure(first)>300){
        size_t len=strlen(first);
        do{len--;}while(len&&(first[len]&192)==128);
        first[len]=0;
    }
    txt(10,y,300,white,first);
    txt(10,y+20,300,white,savedName+strlen(first));
}
static void drawFields(void){
    char buf[64];int p=row[selected];
    if(V.page==INFO){
        heading(gameText(tabsInfo[V.tab]),"");
        if(!V.tab){
            textAt(60,buf);field("主人公名",buf);textAt(92,buf);field("チーム名",buf);
            number("現在の章",data[0x10ac]);number("プレイ時間",read32(32)/3600);number("分",read32(32)/60%60);
        }else if(V.tab==1){
            number("熱血ポイント",read32(0x1c060));number("友情ポイント",read32(0x1c064));
        }else{
            number("シークレット連動",data[0x364]);field("追加コンテンツ",gameText(data[0x10ac]<2?"第2章から":"解放する"));
        }
        if(dialog)return;
        screen(bottom);tabs(tabsInfo,3);
        if(V.tab==2){
            txt(10,64,300,muted,"解放対象　配信・パスワード・GO連動");
            txt(10,125,300,muted,data[0x10ac]<10?"連動レベル3は第10章から":"連動レベル　0 ～ 3");
        }else txt(10,66,300,muted,"上下  項目選択");
    }else if(V.page==DETAIL){
        int id=playerId(read32(p+4));heading(nameFor(read32(p+4)),"");
        playerTags(id,tagsReady?299:280,8,tagsReady?91:110);
        if(!V.tab){
            preview(0,read32(p+4),12,83);
            for(int i=0;i<7;i++){
                if(i==5)field(detailNames[i],gameText(data[p+34]&64?"オン":"オフ"));
                else number(detailNames[i],i?get16(p+detailOff[i]):data[p+18]);
            }
            field("基礎値 / 振り分け",gameText("詳細  >"));
        }else if(V.tab==1){
            for(int i=0;i<6;i++){int a=p+88+12*i;moveLine(i,35+i*25,read32(a),data[a+4]);if(i==swapFrom)box(11,40+i*25,4,15,accent);topCount++;}
            word spirit=read32(p+60);
            const ItemDef *sp=itemDef(spirit);
            skillRow(gameText("化身"),sp?sp->name:spirit?"未登録":"なし",spirit?data[p+64]:-1,(data[p+34]&8)!=0);
            skillRow(gameText("ミキシマックス"),mixName(p),-1,false);
        }else for(int i=0;i<4;i++)field(types[2][i],equipped(p+gearOff[i]));
        if(dialog)return;
        if(swapFrom>=0)return;
        screen(bottom);tabs(tabsPlayer,3);if(V.tab==1){skillPanel(p);foot();return;}int n=0;
        for(int i=0;i<players;i++)n+=!!(data[row[i]+34]&64);
        fmt(8,50,304,accent,"必須 %d人    所属 %d人",n,players);
        button(8,78,115,36,"選手変更",REPLACEPAGE,0);
        int s=data[p+35]>>4;snprintf(buf,sizeof buf,"%s  %s",gameText("スタイル"),gameText(s<6?styles[s]:"未設定"));
        button(128,78,184,36,buf,STYLE,0);
        pair(121,"元に戻す",RESET,0,"退去",REMOVE,0);
        txt(8,167,303,muted,"レベルを変えても経験値は同じです。");
    }else if(V.page==STATS){
        statTable(p);return;
    }else if(V.page==TACTICS){
        heading(gameText("戦術"),gameText(V.tab?"フォーメーション":"基本情報"));
        if(!V.tab){
            textAt(teamName(team),buf);field(teamFields[0],buf);
            int emblem=findItem(read32(teamInfo(team)+teamOff[0]));
            if(emblem)drawItemIcon(read32(emblem+4),154,60,1);
            for(int i=0;i<4;i++)field(teamFields[i+1],equipped(teamInfo(team)+teamOff[i]));
        }else{
            for(int i=0;i<16;i++){
                int j=findMember(read32(members(team)+4*i)),x=5+i/8*197,y=35+i%8*25;
                if(V.sel==i)frame(x,y,193,24,V.btn<0&&!dialog?accent:focus);
                fmt(x+6,y+4,181,white,"%d  %s",i+1,j<0?gameText("未設定"):nameFor(read32(row[j]+4)));
            }
            topCount=16;
        }
        if(dialog)return;
        screen(bottom);pair(7,"基本情報",TAB,0,"フォーメーション",TAB,1);
        if(freeTeam(team))button(8,80,304,36,"メインから作成",CREATE,team);
    }else{
        heading(gameText("使い方"),"");
        const char *lines[]={"上下左右    選択枠の移動","A    決定・項目を変更","B    ひとつ前の画面に戻る","L / R    タブ切替・一覧の早送り","下画面はタッチで操作できます。","セーブはメイン画面から行います。","長い一覧は上下でスクロール。","元データは上書きしません。"};
        for(int i=0;i<8;i++)txt(10,38+i*25,380,white,lines[i]);
        if(dialog)return;
        screen(bottom);txt(9,12,300,accent,"セーブ先");
        if(direct){txt(10,45,300,white,mediaName());txt(10,77,300,autoBackup?muted:red,autoBackup?BACKUPS:gameText("自動バックアップ OFF"));}
        else destination(45);
    }
    foot();
}
static void sourceMenu(void){
    heading(gameText("ネップウ"),"CTR-P-ANPJ");
    if(haveIcon){
        sprite(&titleIcon,20,66,48,48,0,0,150);
    }
    txt(105,67,280,white,gameText("イナズマイレブンGO2"));
    txt(105,95,283,white,gameText("クロノ・ストーン"));
    txt(105,124,285,accent,installed||inserted?mediaName():gameText("未検出"));
    txt(12,183,376,autoBackup?muted:red,gameText(autoBackup?"直接編集の前に自動バックアップします":"自動バックアップ OFF"));
    if(dialog)return;
    screen(bottom);
    if(installed&&inserted){
        pair(6,"ダウンロード版",MEDIA,MEDIATYPE_SD,"ゲームカード",MEDIA,MEDIATYPE_GAME_CARD);
        box(medium==MEDIATYPE_SD?8:162,38,150,2,accent);
    }
    else txt(9,12,300,accent,installed||inserted?mediaName():gameText("ネップウが見つかりません"));
    if(installed||inserted){
        pair(44,"直接編集",READLIVE,0,"ゲーム起動",BOOT,0);
        pair(83,"バックアップ",SNAPSHOT,0,"復元データ選択",BROWSE,1);
    }
    button(8,121,304,32,"ファイルから開く",BROWSE,0);
    button(8,159,304,32,"設定",OPEN,SETTINGS);
    pair(197,"再検索",SCAN,0,"戻る",BACK,0);
}
static void settingsMenu(void){
    heading(gameText("設定"),gameText("ネップウ"));
    txt(14,56,370,white,gameText("直接編集でのバックアップ"));
    txt(14,87,370,autoBackup?accent:red,gameText(autoBackup?"自動バックアップ ON":"自動バックアップ OFF"));
    txt(14,134,370,muted,gameText("手動バックアップは常に使用できます"));
    txt(14,162,370,muted,gameText("復元前は必ずバックアップします"));
    if(dialog)return;
    screen(bottom);
    txt(9,14,300,accent,gameText("直接編集でのバックアップ"));
    button(8,45,304,36,autoBackup?"自動バックアップ ON":"自動バックアップ OFF",AUTO_TOGGLE,0);
    button(8,197,304,32,"戻る",BACK,0);
}
static bool picturesTried,iconsTried,tagsTried;
static void draw(void){
    if(!picturesTried&&((V.page==FAVLIST&&!V.tab)||V.page==DETAIL||V.page==JOIN||V.page==REPLACE||V.page==ROSTER)){
        picturesTried=true;openPictures();
    }
    bool emblemPage=(V.page==BAG&&cats[V.tab][V.sub]==20)||
        ((V.page==NEWITEM||V.page==PICK)&&category==20)||(V.page==TACTICS&&!V.tab);
    if(emblemPage||(V.page==FAVLIST&&V.tab==1))openEmblems();
    if(!emblemPage&&!iconsTried&&((V.page==FAVLIST&&V.tab==1)||V.page==BAG||V.page==NEWITEM||(V.page==PICK&&category&&category!=MIX))){
        iconsTried=true;openIcons();
    }
    if(!tagsTried&&(V.page==FAVLIST||V.page==ROSTER||V.page==MEMBER||V.page==DETAIL||isCatalog()||(V.page==PICK&&!category))){
        tagsTried=true;openTags();
    }
    nb=topCount=0;red=C2D_Color32(255,102,102,255);
    if(refresh)rebuild();
    if(V.page==SETTINGS)settingsMenu();else if(V.page==PRESETS||V.page==DESIGN||V.page==REVIEW)drawPresets();else if(V.page==SOURCE)sourceMenu();else if(V.page==HOME)mainMenu();else if(isList())drawList();else drawFields();
    if(swapFrom>=0){
        screen(bottom);nb=0;
        txt(10,14,300,accent,gameText("入れ替え先を選択"));
        const char *from=V.page==ROSTER?list[swapFrom].name:moveName(read32(row[selected]+88+12*swapFrom));
        const char *to=V.page==ROSTER?list[V.sel].name:moveName(read32(row[selected]+88+12*V.sel));
        fmt(12,55,295,white,"%d   %s",swapFrom+1,from);
        fmt(12,93,295,accent,"%d   %s",V.sel+1,to);
        txt(12,142,295,muted,gameText("A 決定   B キャンセル"));
        button(8,184,304,40,"キャンセル",BACK,0);
        return;
    }
    if(!dialog){
        if(topCount||V.btn>=nb)V.btn=-1;
        return;
    }
    screen(bottom);nb=0;
    bool complete=(dialog==LAUNCH&&pending==DONE_SAVE)||(dialog==OK&&(saved||pending==DONE_BACKUP));
    unsigned titleColor=complete?C2D_Color32(94,227,151,255):
        dialog==LAUNCH?white:dialog==OK||dialog==RESETVALUE||dialog==SORTBY||dialog==STYLESET?accent:red;
    txt(10,14,300,titleColor,gameText(question));
    if(dialog==LAUNCH){
        txt(10,52,300,muted,contextText);
        if(complete)txt(10,99,300,white,gameText("ゲームを起動しますか？"));
        pair(156,"はい",LAUNCH,0,"いいえ",BACK,0);
    }else if(dialog==INHERITSET){
        int donor=findMember(read32(row[selected]+20));
        if(donor>=0)for(int i=0;i<6;i++)
            button(8+i%2*154,47+i/2*46,150,39,moveName(read32(row[donor]+88+i*12)),INHERITSET,i);
        pair(190,"継承しない",INHERITSET,6,"戻る",BACK,0);
    }else if(dialog==SORTBY||dialog==STYLESET){
        const char *const *labels=dialog==STYLESET?styles:orders();
        int n=dialog==STYLESET||isCatalog()?6:labels==sortNames?3:labels==moveSort?4:
            V.page==BAG?(gearCategory()?8:6):choosingGear()?6:5;
        for(int i=0;i<n;i++)button(8+i%2*156,49+i/2*(n>6?36:47),148,n>6?32:36,labels[i],dialog,i);
        if(dialog==SORTBY&&V.page!=FAVLIST&&favoritePage())
            button(8,197,174,36,favorites.first?"お気に入り優先 ON":"お気に入り優先 OFF",FAVFIRST,0);
        button(188,197,124,36,"戻る",BACK,0);
    }else if(dialog==LEAVESTATS){
        txt(10,54,300,red,contextText);
        txt(10,98,300,white,gameText("このまま画面を離れますか？"));
        pair(156,"はい",LEAVESTATS,0,"いいえ",BACK,0);
    }else if(dialog==RESETVALUE){
        button(24,111,272,36,"この値をリセット",RESETVALUE,pending);
        button(80,159,160,36,"閉じる",BACK,0);
    }else if(dialog==FLIPNOTICE){
        txt(10,61,300,white,contextText);
        pair(156,"決定",FLIPNOTICE,pending,"キャンセル",BACK,0);
    }else if(dialog==OK||dialog==CAPNOTICE){
        if(saved){folderName(48);destination(97);}
        else txt(10,61,300,white,contextText);
        if(dialog==CAPNOTICE){
            char label[96];
            snprintf(label,sizeof label,"%s  (-%d)",gameText("負の値で割り振る"),pending);
            button(24,91,272,36,label,NEGATIVE_INPUT,pending);
            button(24,135,272,36,"決定",CAPNOTICE,pending);
            button(24,179,272,36,"キャンセル",BACK,0);
        }else button(80,159,160,36,"閉じる",BACK,0);
    }else if((dialog==ADDYES&&(V.page!=JOIN||marked==1))||dialog==REMOVEYES||dialog==ITEMYES){
        bool item=dialog==ITEMYES;
        word id=item?itemDB[pending].id:dialog==REMOVEYES?read32(row[pending]+4):names[pending].id;
        int x=item?(drawItemIcon(id,18,67,2)?80:10):(preview(0,id,8,46)?112:10);
        txt(x,53,312-x,white,contextText);
        if(item&&storageGroup(itemDB+pending)!=2)fmt(x,81,312-x,muted,"%s  %d",gameText("個数"),amount);
        else if(!item)playerTags(playerId(id),x,81,312-x);
        txt(x,119,312-x,red,gameText("本当にいいですか？"));
        pair(156,"はい",dialog,pending,"いいえ",BACK,0);
    }else if(dialog==LINKFINAL){
        const char *warn[]={"限定チームに勝利する前に","レベル3にすると、セーブに","不具合が生じます。","限定チームに勝利しましたか？","未確認なら「いいえ」を選択"};
        for(int i=0;i<5;i++)txt(10,40+i*23,300,i<3?red:white,warn[i]);
        pair(188,"はい",dialog,pending,"いいえ",BACK,0);
    }else{
        if(dialog==WRITE){folderName(48);destination(97);}
        else{
            txt(10,52,300,white,contextText);
            txt(10,106,300,red,gameText("本当にいいですか？"));
        }
        pair(156,"はい",dialog,pending,"いいえ",BACK,0);
    }
}
