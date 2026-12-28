#include "../../sdk/module.h"
#include "save.h"
#include <stdlib.h>

#define ROOT "sdmc:/Checkpoint/saves"
#define ALT_ROOT "sdmc:/3ds/Checkpoint/saves"
#define PATH_CAP 1024
static char restoreFrom[PATH_CAP],titlePath[PATH_CAP], savedName[97];
static byte head[200], verify[sizeof data], original[sizeof data];
static int players, selected, row[336];


static int join(char *dst,const char *dir,const char *name){
    int n=snprintf(dst,PATH_CAP,"%s%s%s",dir,dir[strlen(dir)-1]=='/'?"":"/",name);
    return n>0 && n<PATH_CAP;
}
static int readFile(const char *dir,const char *name,byte *dst,size_t len){
    char path[PATH_CAP];
    if(!join(path,dir,name))return 0;
    FILE *f=fopen(path,"rb");
    if(!f)return 0;
    int ok=fread(dst,1,len,f)==len && fgetc(f)==EOF && !ferror(f);
    return fclose(f)==0 && ok;
}
static int pairOnly(const char *dir){
    DIR *d=opendir(dir);
    if(!d)return 0;
    int flags=0;
    struct dirent *e;
    while((e=readdir(d))){
        if(!strcmp(e->d_name,".") || !strcmp(e->d_name,".."))continue;
        if(!strcmp(e->d_name,"game.ie"))flags|=1;
        else if(!strcmp(e->d_name,"head.ie"))flags|=2;
        else flags|=4;
    }
    closedir(d);
    return flags==3;
}
#include "labels.inc"
static void progress(const char *title,const char *detail,int stage,int count,bool writing){
    call(VM_PROGRESS,gameText(title),gameText(detail),stage|(count<<8)|(writing?65536:0));
}
#include "browser.inc"
static int writeVerified(const char *dir,const char *name,const byte *src,size_t len){
    char path[PATH_CAP];
    if(!join(path,dir,name))return 0;
    FILE *f=fopen(path,"wb"); // Only called inside a newly created directory.
    if(!f)return 0;
    int ok=fwrite(src,1,len,f)==len;
    if(fclose(f)!=0)ok=0;
    return ok && readFile(dir,name,verify,len) && !memcmp(src,verify,len);
}
static const char *saveNew(void){
    char dst[PATH_CAP],file[PATH_CAP];
    if(!join(dst,titlePath,savedName)||!join(file,dst,"game.ie"))return "保存先のパスが長すぎます";
    if(!checkpoint && (!ensureDir(SD "3ds") || !ensureDir(SD "3ds/SaveEditHub") || !ensureDir(EXPORT)))return "保存先を作成できません";
    struct stat st;
    if(!stat(dst,&st))return "同じ名前が既にあります";
    progress("保存中","データの確認",1,3,true);
    memcpy(verify,data,sizeof data);
    encode();
    if(decode()!=players||memcmp(verify,data,149200)){
        memcpy(data,verify,sizeof data);
        return "保存前のデータ検査に失敗";
    }
    progress("保存中","データの書き込み",2,3,true);
    // mkdir is exclusive. Never open files in an existing backup for writing.
    if(mkdir(dst,0777)!=0)return errno==EEXIST?"同じ名前が既にあります":"フォルダを作成できません";
    encode();
    int ok=writeVerified(dst,"head.ie",head,sizeof head)
        && writeVerified(dst,"game.ie",data,sizeof data);
    if(ok)progress("保存中","保存データの照合",3,3,true);
    ok=ok && read32(149200)==checksum() && pairOnly(dst);
    transform();
    if(ok)strcpy(restoreFrom,dst);
    return ok?NULL:"保存失敗。復元しないでください";
}
#include "model.inc"
#include "inventory.inc"
enum Page {SOURCE,FILES,HOME,INFO,RECORDS,ROSTER,DETAIL,STATS,TEAMS,TACTICS,BAG,NEWITEM,JOIN,REPLACE,MEMBER,PICK,HELP,PRESETS,DESIGN,REVIEW,SETTINGS,FAVLIST};
enum Action {NONE,CAPNOTICE,FLIPNOTICE,RESETVALUE,NEGATIVE_INPUT,LEAVESTATS,PAGING,BALANCE,REMAIN,FLIPSIGN,PLUSONE,MINUSONE,GEARYES,MOVE_SWAP,PLAYER_SWAP,INHERIT_SWAP,EVOLVE,SKILLLEVEL,LEARN,ARMOR,MIXOFF,INHERIT,INHERITSET,MEDIA,SCAN,BOOT,LAUNCH,READLIVE,SNAPSHOT,BROWSE,RESTORE,COMMITLIVE,BATCH,OPEN,BACK,TAB,SUB,SEARCH,CLEAR,FAVORITE,FAVFIRST,SORT,SORTBY,CHECKPOINT,AZAHAR,EXIT,
 SAVE,WRITE,DISCARD,LINKFINAL,LINK3,UNLOCKYES,
 ALL,ALLYES,JOINPAGE,REMOVE,REMOVEYES,REPLACEPAGE,ADD,ADDYES,ITEMPAGE,ITEMYES,
 STYLE,STYLESET,RESET,STAT,CREATE,CREATEYES,OK,TPAGE,TNEW,TCURRENT,TEDIT,TDELETE,TREMOVE,TSAVE,TUPDATE,TSIGN,TBAL,TREVIEW,TAPPLY,TCOMMIT,TDROP,AUTO_TOGGLE,AUTO_DISABLE};
typedef struct {int page,tab,sub,first,sel,sort,btn;char query[100];unsigned negativeZero;} View;
static View views[12];
static int depth,team,slot,target,category;
#define V (views[depth])
static bool refresh,leaving;
static const char *const styles[]={"すべて","元気","楽しい","激しい","クール","かわいい"};
static const char *const stats[]={"キック","ドリブル","テクニック","ブロック","スピード","スタミナ","キャッチ","ラッキー"};
static const char *const tabsInfo[]={"基本情報","ポイント","追加コンテンツ"};
static const char *const tabsPlayer[]={"基本情報","必殺技","装備"};
static const char *const tabsBag[]={"アイテム","必殺技・化身","装備","チーム"};
static const char *const types[][6]={
 {"消費アイテム","大切なもの","キズナックス","話題","写真","その他"},
 {"シュート","ドリブル","ブロック","キャッチ","スキル","化身"},
 {"シューズ","グローブ","ミサンガ","ペンダント"},
 {"陣形","監督","戦術","ユニフォーム","エンブレム"}};
static const int cats[][6]={{6,13,23,14,15,5},{7,8,9,10,11,21},{1,2,3,4},{16,17,18,19,20}};
static const int teamOff[]={12,8,4,0},teamCats[]={20,19,16,17};
static const char *const teamFields[]={"チーム名","エンブレム","ユニフォーム","フォーメーション","監督"};
static const char *const detailNames[]={"レベル","FP","TP","得点","出場数","必須選手","自由値","振り分け"};
static const int detailOff[]={18,12,14,38,36,34,16};
static const char *const moveSort[]={"登録順","名前順","名前逆順","技の種類順"};
static const char *const gearSort[]={"登録順","名前順","名前逆順","所持&ID順"};
static const char *const sortNames[]={"登録順","名前順","名前逆順"};
static const char *const levelSort[]={"登録順","名前順","名前逆順","レベルが高い順","レベルが低い順"};
static const char *const recordSort[]={"登録順","名前順","名前逆順","解放済み順","未解放順"};
static const char *const itemSort[]={"登録順","名前順","名前逆順","個数が多い順","個数が少ない順"};
static const char *const bonusSort[][2]={{"キック順","スピード順"},{"テクニック順","キャッチ順"},{"スタミナ順","ラッキー順"},{"ドリブル順","ブロック順"}};
static const char *const playerSort[]={"登録順","名前順","名前逆順","ポジション","属性","ID順"};
typedef struct {const char *name;int key,value,order;bool favorite;} EntryRow;
static EntryRow *list;
static int capacity,total,per,topCount;
static char teamLabels[11][33];
static int swapFrom=-1;
static int dialog,pending,choice,amount,focusItem;
static char question[128],contextText[128];
static bool saved;
static unsigned red;
static bool paged,balance=true;
enum {SPIRIT=21,MIX=30};
#include "training.inc"
static int fold(const char **s){
    const unsigned char *p=(const unsigned char*)*s;
    int c=*p++;
    if(c>=192){
        int n=c<224?1:c<240?2:3;c&=63>>n;
        while(n--&&(*p&192)==128)c=(c<<6)|(*p++&63);
    }
    *s=(const char*)p;
    if(c>=0xff01&&c<=0xff5e)c-=0xfee0;
    if(c>='A'&&c<='Z')c+=32;
    if(c>=0x30a1&&c<=0x30f6)c-=96;
    return c;
}
static bool matches(const char *s){
    if(!V.query[0])return true;
    while(*s){
        const char *a=s,*b=V.query;
        while(*a&&*b){
            int l=fold(&a),r=fold(&b);
            while((l==32||l==0x3000)&&*a)l=fold(&a);
            while((r==32||r==0x3000)&&*b)r=fold(&b);
            if(l!=r)break;
            if(!*b)return true;
        }
        fold(&s);
    }
    return false;
}
typedef struct {word id; unsigned char kind,path,tp,count,stat,amount;} MoveInfo;
static const MoveInfo moveInfo[]={
#include "move_data.inc"
};
static const MoveInfo *moveOf(word id){
    int lo=0,hi=LEN(moveInfo);
    while(lo<hi){
        int mid=(lo+hi)/2;
        if(moveInfo[mid].id<id)lo=mid+1;else hi=mid;
    }
    return lo<LEN(moveInfo)&&moveInfo[lo].id==id?moveInfo+lo:NULL;
}
static const int columns[4][2]={{2,6},{4,8},{7,9},{3,5}};
static int gearCategory(void){
    int c=V.page==BAG?cats[V.tab][V.sub]:V.page==PICK?category:0;
    return c>=1&&c<=4?c:0;
}
static int gearValue(int key,int column){
    const short *b=bonusOf(gearID(key));
    return b?b[columns[gearCategory()-1][column]]:0;
}
static bool choosingGear(void){return V.page==PICK&&category>=1&&category<=4;}
static void logProblem(const char *s,unsigned code);
static void msg(const char *s);
#include "favorites.inc"
static int compare(const void *a,const void *b){
    const EntryRow *l=a,*r=b;int n=0;
    if(V.page==PICK&&(!l->key||!r->key))return (l->key!=0)-(r->key!=0);
    if(favoritePage()&&favorites.first&&l->favorite!=r->favorite)return l->favorite?-1:1;
    if(!V.sort)return l->order-r->order;
    if(V.page==PICK&&!category){
        if(!l->key||!r->key)return (l->key!=0)-(r->key!=0);
        if(V.sort==3)return l->value!=r->value?l->value-r->value:l->key-r->key;
    }
    if(choosingGear()||V.page==BAG){
        if(!l->key||!r->key)return (l->key!=0)-(r->key!=0);
        int first=V.page==BAG?6:4;
        if(gearCategory()&&V.sort>=first&&V.sort<first+2){
            int diff=gearValue(r->key,V.sort-first)-gearValue(l->key,V.sort-first);
            if(diff)return diff;
        }
        if(V.sort==(V.page==BAG?5:3)||V.sort>=first){
            if((l->key>0)!=(r->key>0))return l->key>0?-1:1;
            word left=gearID(l->key),right=gearID(r->key);
            return (left>right)-(left<right);
        }
    }
    if(V.sort==1||V.sort==2){
        const char *x=l->name,*y=r->name;
        do{n=fold(&x)-fold(&y);}while(!n&&x[-1]&&y[-1]);
        if(V.sort==2)n=-n;
    }else if(V.page==JOIN||V.page==REPLACE){
        if(V.sort==5)n=(names[l->key].id>names[r->key].id)-(names[l->key].id<names[r->key].id);
        else if(V.sort>=3)n=strncmp(defs[l->key].label+(V.sort==4?3:0),defs[r->key].label+(V.sort==4?3:0),V.sort==4?3:2);
    }else if(V.sort>=3){
        n=(l->value>r->value)-(l->value<r->value);if(V.sort==3)n=-n;
    }
    return n?n:l->key-r->key;
}
static void addRow(const char *s,int key,int value){
    if(!(choosingGear()&&!key)&&!matches(s)){
        if(V.page!=JOIN&&V.page!=REPLACE&&V.page!=NEWITEM)return;
        char id[12];snprintf(id,sizeof id,"%08lX",(unsigned long)(V.page==NEWITEM?itemDB[key].id:names[key].id));
        if(!matches(id))return;
    }
    if(total<capacity){
        bool starred=favoritePage()&&favorites.count&&isFavorite(favoriteOf(key));
        list[total]=(EntryRow){s,key,value,total,starred};
        total++;
    }
}
static bool isCatalog(void){return V.page==JOIN||V.page==REPLACE;}
static bool isList(void){
    return V.page==FAVLIST||V.page==FILES||V.page==ROSTER||V.page==MEMBER||V.page==TEAMS||V.page==RECORDS||V.page==PICK||V.page==BAG||V.page==NEWITEM||isCatalog();
}
static void rebuild(void){
    total=0;refresh=false;per=V.page==ROSTER?16:choosingGear()?7:8;
    if(!isList())return;
    if(favoritePage()&&!favoriteLoaded)loadFavorites();
    int need=count>LEN(itemDB)?count:LEN(itemDB);
    if(capacity<need){
        EntryRow *p=realloc(list,need*sizeof *list);
        if(!p){notice="メモリ不足";logProblem(notice,0);return;}
        list=p;capacity=need;
    }
    switch(V.page){
    case FAVLIST:
        for(int i=0;i<(int)favorites.count;i++){
            Favorite entry=favorites.keys[i];
            if(entry.kind!=(word)V.tab+1)continue;
            const char *name="未登録";
            int detail=-1;
            if(V.tab==0){
                detail=playerId(entry.id);
                if(detail>=0)name=names[detail].name;
            }else if(V.tab==1){
                const ItemDef *it=itemDef(entry.id);
                if(it){name=it->name;detail=it->cat;}
            }else if(V.tab==2)name=moveName(entry.id);
            else for(int j=0;j<LEN(records);j++){
                if(((records[j].pos<<8)|records[j].mask)==entry.id){
                    name=records[j].name;detail=isOpen(j);break;
                }
            }
            addRow(name,i,detail);
        }
        break;
    case FILES:
        for(int i=0;i<count;i++)addRow(items[i].name,i,items[i].folder);
        break;
    case ROSTER:case MEMBER:
        for(int i=0;i<players;i++)addRow(nameFor(read32(row[i]+4)),i,data[row[i]+18]);
        break;
    case RECORDS:
        for(int i=0;i<LEN(records);i++)addRow(records[i].name,i,isOpen(i));
        break;
    case TEAMS:
        for(int i=0;i<11;i++){textAt(teamName(i),teamLabels[i]);addRow(teamLabels[i],i,i);}
        break;
    case JOIN:case REPLACE:{
        bool owned[LEN(names)]={false};
        for(int i=0;i<players;i++){int j=playerId(read32(row[i]+4));if(j>=0)owned[j]=true;}
        for(int i=0;i<LEN(names);i++)if(!owned[i])addRow(names[i].name,i,0);
        break;
    }
    case NEWITEM:{
        static bool owned[LEN(itemDB)];
        memset(owned,0,sizeof owned);
        for(int i=0;i<1648;i++){
            const ItemDef *it=itemDef(read32(itemAddr(i)+4));
            if(it)owned[it-itemDB]=true;
        }
        for(int i=0;i<LEN(itemDB);i++){
            const ItemDef *it=itemDB+i;
            if(it->id&&!owned[i]&&inCategory(it,category)&&storageGroup(it)>=0)addRow(it->name,i,0);
        }
        break;
    }
    case BAG:case PICK:{
        int cat=V.page==PICK?category:cats[V.tab][V.sub];
        if(V.page==PICK&&(cat<=4||cat==SPIRIT||cat==MIX))addRow("なし",0,0);
        if(V.page==PICK&&cat==MIX){
            int p=row[selected];
            for(int i=0;i<players;i++){
                int a=row[i];
                if(a!=p&&!read32(a+20)&&((!(data[a+34]&2)&&!isDonor(a))||read32(p+20)==read32(a)))
                    addRow(nameFor(read32(a+4)),a,0);
            }
            for(int i=848;i<1648;i++){
                int a=itemAddr(i);const ItemDef *it=itemDef(read32(a+4));
                if(read32(a)&&it&&isAura(it->id))addRow(it->name,a,0);
            }
            break;
        }
        if(V.page==PICK&&cat>=1&&cat<=4){
            for(int i=0;i<LEN(itemDB);i++)if(itemDB[i].cat==cat){
                int a=ownedGear(itemDB[i].id);
                addRow(itemDB[i].name,a?a:-1-i,0);
            }
            break;
        }
        if(!cat){
            for(int i=0;i<LEN(moveDB);i++){
                const MoveInfo *m=moveOf(moveDB[i].id);
                addRow(moveDB[i].name,i+1,m?m->kind:16);
            }
            break;
        }
        static bool present[LEN(itemDB)];
        if(V.page==BAG)memset(present,0,sizeof present);
        for(int i=0;i<1648;i++){
            int a=itemAddr(i);if(!read32(a))continue;
            const ItemDef *it=itemDef(read32(a+4));
            if(it&&inCategory(it,cat)){
                if(V.page==BAG)present[it-itemDB]=true;
                addRow(it->name,a,itemType(a)==2?1:(int)read32(a+8));
            }
        }
        if(V.page==BAG)for(int i=0;i<LEN(itemDB);i++){
            const ItemDef *it=itemDB+i;
            if(!present[i]&&it->id&&inCategory(it,cat)&&storageGroup(it)>=0)addRow(it->name,-1-i,0);
        }
        break;
    }
    }
    if(total>1&&(V.sort||(favoritePage()&&favorites.first&&favorites.count)))
        qsort(list,total,sizeof *list,compare);
    if(restoreFavorite){
        for(int i=0;i<total;i++)if(list[i].key==favoriteKey){V.sel=i;break;}
        restoreFavorite=false;
    }
    if(V.page==BAG&&focusItem){
        for(int i=0;i<total;i++)if(list[i].key==focusItem){V.sel=i;break;}
        focusItem=0;
    }
    V.sel=clamp(V.sel,total?total-1:0);
    V.first=clamp(V.first,total>per?total-per:0);
    if(paged&&V.page==ROSTER){V.first=V.sel/16*16;return;}
    if(V.sel<V.first)V.first=V.sel;
    if(V.sel>=V.first+per)V.first=V.sel-per+1;
}
static void resetList(void){V.first=V.sel=0;V.btn=-1;refresh=true;}
static void push(int page){
    if(depth==LEN(views)-1)return;
    soundCue(SE_OPEN);
    ++depth;V=(View){.page=page,.btn=page==HOME||page==HELP||page==SETTINGS?0:-1};
    if(choosingGear())V.sort=3;else if(page==BAG)V.sort=5;
    refresh=true;
}
static void pop(void){if(depth)depth--;refresh=true;}
enum {DONE_BACKUP=1,DONE_SAVE=2};
static void prompt(int action,int arg,const char *title,const char *detail){
    if(action!=OK&&action!=SORTBY&&action!=STYLESET&&action!=WRITE&&action!=LAUNCH)soundCue(SE_WARNING);
    dialog=action;pending=arg;choice=action==OK?0:1;
    snprintf(question,sizeof question,"%s",title);
    snprintf(contextText,sizeof contextText,"%s",detail?detail:"");
}
static void msg(const char *s){logProblem(s,0);soundCue(SE_ERROR);prompt(OK,0,s,NULL);}
static void refreshFiles(const char *path,const char *name){
    notice=NULL;enter(path,name);if(notice){logProblem(notice,0);soundCue(SE_ERROR);}V=(View){.page=FILES,.sel=cursor,.btn=-1};refresh=true;
}
static int marks[336],marked;
static int markIndex(int key){
    for(int i=0;i<marked;i++)if(marks[i]==key)return i;
    return -1;
}
#include "live.inc"
#include "pictures.inc"
#include "icons.inc"
#include "render.inc"
#include "actions.inc"

