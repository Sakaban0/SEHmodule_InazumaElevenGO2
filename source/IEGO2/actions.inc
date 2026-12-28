static bool keyboard(const char *label,char *buf,int size,bool numeric,int limit){
    char out[256]={0};
    if(!args(VM_KEYBOARD,(u32)label,(u32)buf,(u32)out,numeric,limit)){soundCue(SE_CANCEL);return false;}
    if((int)strlen(out)>=size){msg(size==31?"UTF-8で30バイト以内です":"入力が長すぎます");return false;}
    strcpy(buf,out);return true;
}
static bool inputInt(const char *label,int *v,int lo,int hi){
    char text[32],title[128];snprintf(text,sizeof text,"%d",*v);
    snprintf(title,sizeof title,"%s  (%d ～ %d)",label,lo,hi);
    if(!keyboard(title,text,sizeof text,lo>=0,10))return false;
    if(!*text)strcpy(text,"0");
    char *end;errno=0;long n=strtol(text,&end,10);
    // A ten-digit keypad entry may exceed LONG_MAX on the 3DS.
    if(*end||(errno&&errno!=ERANGE)||n<lo){msg("入力範囲を確認してください");return false;}
    if(n>hi)n=hi;
    if(*v!=(int)n)soundCue(SE_CHANGE);
    *v=(int)n;return true;
}
static void editText(int a,const char *label){
    char b[33];textAt(a,b);
    if(keyboard(gameText(label),b,31,false,30)){
        if(*b){writeText(a,b);soundCue(SE_CHANGE);}else msg("名前を入力してください");
    }
}
static void editInfo(void){
    int i=V.sel;
    if(!V.tab){
        if(i<2){editText(i?92:60,i?"チーム名":"主人公名");return;}
        if(i==2){msg("現在の章は閲覧のみです");return;}
        word time=read32(32);int n=i==3?time/3600:time/60%60;
        if(inputInt(gameText(i==3?"プレイ時間":"分"),&n,0,i==3?999:59))
            set32(32,i==3?n*3600+time%3600:time-time%3600+n*60+time%60);
    }else if(V.tab==1){
        int a=0x1c060+i*4,n=read32(a);
        if(inputInt(gameText(i?"友情ポイント":"熱血ポイント"),&n,0,999999))set32(a,n);
    }else if(!i){
        int n=data[0x364];
        if(inputInt(gameText("シークレット連動"),&n,0,data[0x10ac]>=10?3:2)){
            if(n==3)prompt(LINKFINAL,0,"シークレット連動　警告",NULL);
            else data[0x364]=n;
        }
    }else if(data[0x10ac]<2)msg("第2章から解放できます。");
    else prompt(UNLOCKYES,0,"追加コンテンツを解放します","配信・パスワード・GO連動");
}
static void pick(int a,int cat){target=a;category=cat;push(PICK);}
static void editPlayer(void){
    int i=V.sel,p=row[selected];
    if(V.tab==1){
        if(i==6)pick(p+60,SPIRIT);
        else if(i==7)pick(p+20,MIX);
        else pick(p+88+12*i,0);
    }
    else if(V.tab==2)pick(p+gearOff[i],i+1);
    else if(i==7){
        push(STATS);
    }
    else if(i==5){toggle(p);soundCue(SE_CHANGE);}
    else{
        int a=p+detailOff[i],n=i?get16(a):data[a];
        if(inputInt(gameText(detailNames[i]),&n,i?0:1,!i?99:i==3||i==4?9999:999)){
            if(!i)setlevel(p,n);else set16(a,n);
        }
    }
}
static void chooseItem(int a){
    if(!category){
        word id=a?moveDB[a-1].id:0;
        if(id!=read32(target)){
            set32(target,id);data[target+4]=1;data[target+5]=0;set32(target+6,id?1:0);
        }
    }else if(category==SPIRIT){
        if(!setSpirit(row[selected],a)){msg("使用できる化身がありません");return;}
    }else if(category==MIX){
        if(!setMix(row[selected],a)){msg("ミキシマックスを解除してください");return;}
    }else if(category<=4){
        if(a<0){prompt(GEARYES,-1-a,"未所持です。1個追加して装備しますか？",itemDB[-1-a].name);return;}
        if(!changeGear(target,a?read32(a):0)){msg("装備の空きがありません");return;}
    }else set32(target,read32(a));
    pop();
}
#include "preset_actions.inc"
static void openRow(void){
    if(V.sel<0||V.sel>=topCount)return;
    soundCue(SE_DECIDE);
    int i=V.sel,j=isList()?list[i].key:0;
    switch(V.page){
    case FAVLIST:break;
    case PRESETS:startPreset(TREVIEW);break;
    case DESIGN:{
        int n=draft.v[i];
        bool neg=n<0||(V.negativeZero&(1u<<i));
        if(n<0)n=-n;
        if(inputInt(gameText(stats[i]),&n,0,999))draftValue(i,neg?-n:n);
        break;
    }
    case FILES:
        if(items[j].folder){
            char path[PATH_CAP];
            if(join(path,current,items[j].name))refreshFiles(path,"game.ie");else {notice="パスが長すぎます";logProblem(notice,0);soundCue(SE_ERROR);}
        }else{
            cursor=j;
            if(loadBackup()){strcpy(restoreFrom,current);direct=false;saved=false;push(HOME);soundCue(SE_LOAD);}else {logProblem(notice?notice:"loadBackup",0);soundCue(SE_ERROR);}
        }
        break;
    case INFO:editInfo();break;
    case RECORDS:setRecord(j,!isOpen(j));soundCue(isOpen(j)?SE_UNLOCK:SE_CHANGE);refresh=true;break;
    case ROSTER:selected=j;push(DETAIL);break;
    case DETAIL:editPlayer();break;
    case STATS:{
        int p=row[selected],n=points(p,i);
        // The numeric keypad has no minus key. Change the sign via FLIPSIGN.
        bool negative=n<0||(n==0&&(V.negativeZero&(1u<<i)));
        if(negative)n=-n;
        if(!inputInt(gameText(stats[i]),&n,0,999))break;
        V.negativeZero&=~(1u<<i);
        if(negative)n=-n;
        int value=cappedInput(p,i,n);
        if(value!=n){
            char summary[96];
            snprintf(summary,sizeof summary,"%s  %d → %d",gameText(stats[i]),n,value);
            prompt(CAPNOTICE,n,"割振り可能な範囲に調整します",summary);
            choice=2; // Cancel
        }else if(!allocatePoints(p,i,n))msg("自由値の上限か能力の範囲を確認");
        break;
    }
    case TEAMS:team=j;push(TACTICS);break;
    case TACTICS:
        if(V.tab){
            if(!team&&i>=players){msg("選手を先に加入させてください");break;}
            slot=i;push(MEMBER);
        }else if(i==0)editText(teamName(team),"チーム名");
        else pick(teamInfo(team)+teamOff[i-1],teamCats[i-1]);
        break;
    case MEMBER:soundCue(SE_CHANGE);swapMember(team,slot,j);pop();break;
    case PICK:soundCue(SE_CHANGE);chooseItem(j);break;
    case NEWITEM:{
        const ItemDef *it=itemDB+j;
        int group=storageGroup(it);
        if(vacantSlot(group)<0){msg("所持品の空き枠がありません");break;}
        amount=1;
        if(group!=2&&!inputInt(it->name,&amount,1,99))break;
        prompt(ITEMYES,j,"この所持品を追加しますか？",it->name);
        break;
    }
    case BAG:{
        if(j<0){
            amount=1;
            prompt(ITEMYES,-1-j,"この所持品を追加しますか？",itemDB[-1-j].name);
            break;
        }
        if(itemType(j)==2){msg("個数のない所持品です");break;}
        int n=read32(j+8),min=1;
        if(itemType(j)==1){
            int used=0;
            if(cats[V.tab][V.sub]==21){
                for(int k=0;k<players;k++)if(read32(row[k]+60)==read32(j+4))used++;
            }else used=worn(read32(j));
            if(read32(j+12)>99||used>99){msg("使用数が上限を超えています");break;}
            if(read32(j+12)>1)min=read32(j+12);
            if(used>min)min=used;
        }
        if(inputInt(list[i].name,&n,min,99)){set32(j+8,n);refresh=true;}
        break;
    }
    case JOIN:{
        int m=markIndex(j);
        if(m>=0){--marked;memmove(marks+m,marks+m+1,(marked-m)*sizeof(int));}
        else if(marked+players>=336)msg("選手枠がいっぱいです");
        else marks[marked++]=j;
        break;
    }
    case REPLACE:
        prompt(ADDYES,j,"この選手に変更しますか？",names[j].name);
        break;
    default:break;
    }
}
static void cancel(void){
    soundCue(SE_CANCEL);
    if(dialog){
        if(dialog==LINKFINAL||dialog==LINK3)data[0x364]=2;
        dialog=0;saved=false;return;
    }
    if(V.page==DESIGN){
        if((editing<(int)book.count&&memcmp(&draft,&book.rows[editing],sizeof draft))||
           (editing==(int)book.count&&(draft.name[0]||memcmp(draft.v,(short[8]){0},sizeof draft.v)))){
            prompt(TDROP,0,"編集を破棄しますか？",draft.name);return;
        }
    }
    if(V.page==STATS&&overLimit(row[selected])){
        int p=row[selected];char summary[96];
        snprintf(summary,sizeof summary,"%s  %d / %d",gameText("自由値"),usedPoints(p),get16(p+16));
        prompt(LEAVESTATS,0,"自由値上限を超えています",summary);
        return;
    }
    if(V.page==SOURCE){leaving=true;return;}
    if(V.page==FILES){
        if(!strcmp(current,GAME_DIR)){pop();return;}
        if(!strcmp(current,SD)){pop();return;}
        char parent[PATH_CAP];strcpy(parent,current);
        char *end=strrchr(parent,'/');*end=0;
        refreshFiles(end==parent+5?SD:parent,end+1);
    }else if(V.page==HOME&&changed())prompt(DISCARD,0,"変更を破棄して戻りますか？",NULL);
    else pop();
}
static void action(int op,int arg){
    if(op==BACK){cancel();return;}
    dialog=0;
    soundCue(SE_DECIDE);
    if(op>=TPAGE&&op<=TDROP){presetAction(op);return;}
    if(V.page==DESIGN&&op==RESET){memset(draft.v,0,sizeof draft.v);V.negativeZero=0;return;}
    switch(op){
    case OPEN:push(arg);break;
    case AUTO_TOGGLE:
        if(autoBackup)prompt(AUTO_DISABLE,0,"自動バックアップをOFFにしますか？",gameText("直接編集時の控えが残りません"));
        else setBackup(true);
        break;
    case AUTO_DISABLE:setBackup(false);break;
    case MEDIA:medium=arg;scanTitles();break;
    case SCAN:scanTitles();V.btn=0;break;
    case BOOT:prompt(LAUNCH,0,"ゲームを起動しますか？",mediaName());break;
    case LAUNCH:
        if(!present(medium)){msg("ソフトが見つかりません");break;}
        progress("起動中",mediaName(),1,1,false);
        aptSetChainloader(LIVE_ID,medium);hubLaunching=leaving=true;break;
    case READLIVE:case SNAPSHOT:startLive(op==SNAPSHOT);break;
    case BROWSE:
        push(FILES);strcpy(current,SD);
        refreshFiles(arg?GAME_DIR:SD,"");
        if(notice){refreshFiles(SD,"");if(arg)msg("バックアップがありません");}
        break;
    case RESTORE:
        if(changed()){msg("変更を破棄して開き直してください");break;}
        if(!present(medium)){msg("ソフトが見つかりません");break;}
        {
            char label[128];const char *tail=strrchr(restoreFrom,'/');
            snprintf(label,sizeof label,"%s  /  %.88s",mediaName(),tail?tail+1:restoreFrom);
            prompt(COMMITLIVE,0,"このデータで上書き復元しますか？",label);
        }break;
    case COMMITLIVE:applyLive();break;
    case LEAVESTATS:pop();break;
    case PAGING:paged=!paged;V.btn=-1;refresh=true;break;
    case BALANCE:balance=!balance;break;
    case NEGATIVE_INPUT:
        if(!allocatePoints(row[selected],V.sel,-arg))msg("自由値の上限か能力の範囲を確認");
        V.btn=-1;
        break;
    case RESETVALUE:
        if(allocatePoints(row[selected],arg,0)){
            V.negativeZero&=~(1u<<arg);
            V.btn=-1;
        }
        break;
    case CAPNOTICE:{
        int p=row[selected];
        if(cappedInput(p,V.sel,arg)!=points(p,V.sel)&&!allocatePoints(p,V.sel,arg))
            msg("自由値の上限か能力の範囲を確認");
        break;
    }
    case FLIPNOTICE:
        if(!flipSign(row[selected],arg))msg("自由値の上限か能力の範囲を確認");
        break;
    case FLIPSIGN:{
        int p=row[selected],i=V.sel,old=points(p,i);
        if(!old){
            V.negativeZero^=1u<<V.sel;
            V.btn=-1;
            break;
        }
        if(old<0){
            int value=cappedInput(p,i,-old);
            if(!value){
                prompt(RESETVALUE,i,"残りの自由値がありません",NULL);
                break;
            }
            if(value < -old){
                char summary[96];
                snprintf(summary,sizeof summary,"%s  %d → %d",gameText(stats[i]),-old,value);
                prompt(FLIPNOTICE,i,"割振り可能な範囲に調整します",summary);
                break;
            }
        }
        if(!flipSign(p,i))msg("自由値の上限か能力の範囲を確認");
        break;
    }
    case REMAIN:case PLUSONE:case MINUSONE:{
        int p=row[selected],delta=op==REMAIN?remainingPoints(p):op==PLUSONE?1:-1;
        if(op==REMAIN&&delta<=0){msg("残りの自由値がありません");break;}
        int old=points(p,V.sel);
        if(!allocatePoints(p,V.sel,(op==REMAIN?positive(old):old)+delta))msg("自由値の上限か能力の範囲を確認");
        break;
    }
    case GEARYES:{
        memcpy(verify,data,sizeof data);
        int a=insertItem(arg,1);
        if(a<0||!changeGear(target,read32(a))){
            memcpy(data,verify,sizeof data);msg("装備を追加できません");break;
        }
        pop();soundCue(SE_CHANGE);break;
    }
    case INHERIT:{
        int p=row[selected];
        if(findMember(read32(p+20))<0)break;
        prompt(INHERITSET,arg,"相手選手から継承する技",NULL);
        choice=data[p+32+arg]<6?data[p+32+arg]:6;break;
    }
    case INHERITSET:{
        int p=row[selected],donor=findMember(read32(p+20));
        if(donor<0||pending<0||pending>1)break;
        if(arg<6&&(!read32(row[donor]+88+12*arg)||data[p+33-pending]==arg)){
            msg("空欄または重複した技です");break;
        }
        data[p+32+pending]=arg==6?255:arg;break;
    }
    case MOVE_SWAP:
        if(V.page==DETAIL&&V.tab==1&&arg>=0&&arg<6)swapFrom=arg;
        break;
    case PLAYER_SWAP:
        if(V.page==ROSTER&&total>1){
            swapFrom=V.sel;
            if(V.sort){
                swapFrom=list[V.sel].key;
                V.sort=0;V.query[0]=0;V.first=0;V.sel=swapFrom;refresh=true;
            }
        }
        break;
    case INHERIT_SWAP:{
        int p=row[selected];
        if(V.page!=DETAIL||V.tab!=1||V.sel!=7||findMember(read32(p+20))<0)break;
        byte first=data[p+32];data[p+32]=data[p+33];data[p+33]=first;
        soundCue(SE_CHANGE);break;
    }
    case EVOLVE:{
        if(V.page!=DETAIL||V.tab!=1||V.sel<0||V.sel>=6)break;
        int a=row[selected]+88+12*V.sel;
        const MoveInfo *m=moveOf(read32(a));
        if(m&&m->path&&arg>=1&&arg<=moveMax(m))data[a+4]=arg;
        break;
    }
    case SKILLLEVEL:case LEARN:case ARMOR:case MIXOFF:{
        int p=row[selected],i=V.sel;
        if(i==7){
            if(op==MIXOFF)setMix(p,0);
            else{
                int member=findMember(read32(p+20));
                if(member<0){msg("所属選手のオーラのみ変更可能");break;}
                int n=data[row[member]+18];
                if(inputInt(gameText("相手選手のレベル"),&n,1,99))setlevel(row[member],n);
            }
            break;
        }
        if(i!=6)break;
        if(!read32(p+60)){msg("先に選択してください");break;}
        if(op==SKILLLEVEL){
            int n=data[p+64];
            if(inputInt(gameText("レベル"),&n,1,6))data[p+64]=n;
        }else if(op==ARMOR){
            if(data[p+34]&8)data[p+34]^=16;
            else msg("先に化身を習得してください");
        }else{
            data[p+34]^=8;
            if(!(data[p+34]&8))data[p+34]&=~16;
        }
        break;
    }
    case TAB:case SUB:
        soundCue(SE_TAB);
        if(op==TAB){V.tab=arg;V.sub=0;}else V.sub=arg;
        V.query[0]=0;V.sort=V.page==BAG?5:0;resetList();break;
    case SEARCH:
        if(keyboard(gameText("検索"),V.query,sizeof V.query,false,24))resetList();
        break;
    case CLEAR:V.query[0]=0;resetList();break;
    case FAVORITE:changeFavorite(false);break;
    case FAVFIRST:changeFavorite(true);break;
    case SORT:prompt(SORTBY,0,"並び替え",NULL);choice=V.sort;break;
    case SORTBY:V.sort=arg;resetList();break;
    case CHECKPOINT:refreshFiles(checkpointRoot(),"");break;
    case AZAHAR:refreshFiles(AZ,"game.ie");break;
    case EXIT:soundCue(SE_CANCEL);leaving=true;break;
    case SAVE:
        if(!changed())msg("変更はありません。");
        else if(direct)prompt(COMMITLIVE,0,"ゲームに上書き保存しますか？",autoBackup?mediaName():gameText("自動バックアップ OFF"));
        else if(keyboard(gameText("新しい保存フォルダ名"),savedName,sizeof savedName,false,24)){
            if(!validName(savedName))msg("別のフォルダ名を入力してください");
            else prompt(WRITE,0,"この名前で保存しますか？",savedName);
        }
        break;
    case WRITE:{
        const char *error=saveNew();
        if(!error){
            memcpy(original,data,sizeof data);saved=true;soundCue(SE_SAVE);
            prompt(OK,0,"別名保存・照合完了",savedName);
        }else msg(error);
        break;
    }
    case DISCARD:soundCue(SE_CANCEL);pop();break;
    case ALL:prompt(ALLYES,arg,arg?"全記録を解放します。":"全記録を未解放に戻します。",NULL);break;
    case ALLYES:soundCue(arg?SE_UNLOCK:SE_CHANGE);for(int i=0;i<LEN(records);i++)setRecord(i,arg);refresh=true;break;
    case LINKFINAL:prompt(LINK3,0,"連動レベル3に変更します。",NULL);break;
    case LINK3:soundCue(SE_CHANGE);data[0x364]=3;break;
    case UNLOCKYES:unlockData();soundCue(SE_UNLOCK);prompt(OK,0,"解放しました。イナリンクを確認",NULL);break;
    case ITEMPAGE:category=cats[V.tab][V.sub];push(NEWITEM);break;
    case ITEMYES:{
        int addr=insertItem(arg,amount);
        if(addr<0){msg("追加できません。所持数を確認");break;}
        soundCue(SE_CHANGE);
        if(V.page==NEWITEM){pop();V.query[0]=0;}
        resetList();focusItem=addr;
        break;
    }
    case JOINPAGE:if(players>=336)msg("選手枠がいっぱいです");else {marked=0;push(JOIN);}break;
    case REPLACEPAGE:if(linked(row[selected]))msg("ミキシマックスを解除してください");else push(REPLACE);break;
    case BATCH:{
        if(!marked){msg("選手を選択してください");break;}
        char summary[96];snprintf(summary,sizeof summary,"%d人 → %d人",players,players+marked);
        prompt(ADDYES,marks[0],marked==1?"この選手を加入させますか？":"選択した選手を加入させますか？",marked==1?names[marks[0]].name:summary);break;
    }
    case ADDYES:
        if(V.page==JOIN){
            int before=players;
            memcpy(verify,data,sizeof data);
            for(int m=0;m<marked;m++)if(!recruit(marks[m]))break;
            if(players!=before+marked){
                char why[112];snprintf(why,sizeof why,"枠 %d は参照中のため加入できません",players+1);
                memcpy(data,verify,sizeof data);players=before;msg(why);break;
            }
            marked=0;
            soundCue(SE_JOIN);pop();resetList();V.query[0]=0;V.sort=0;V.sel=players-1;
        }else{soundCue(SE_CHANGE);set32(row[selected]+4,names[arg].id);pop();}
        break;
    case REMOVE:
        if(V.page==ROSTER){if(!total)break;selected=list[V.sel].key;}
        if(players<2)msg("最後の選手は退去できません");
        else if(linked(row[selected]))msg("ミキシマックスを解除してください");
        else prompt(REMOVEYES,selected,"この選手を退去させますか？",nameFor(read32(row[selected]+4)));
        break;
    case REMOVEYES:
        if(removeAt(arg)){soundCue(SE_REMOVE);if(V.page==DETAIL)pop();refresh=true;selected=0;}
        else msg("退去できません");
        break;
    case STYLE:prompt(STYLESET,0,"スタイル",NULL);choice=clamp(data[row[selected]+35]>>4,5);break;
    case STYLESET:soundCue(SE_CHANGE);data[row[selected]+35]=(data[row[selected]+35]&15)|(arg<<4);break;
    case RESET:prompt(STAT,arg,arg?"振り分けをリセットします。":"保存時の選手に戻します。",NULL);break;
    case STAT:
        soundCue(SE_CHANGE);
        if(arg){memset(data+row[selected]+44,0,16);V.negativeZero=0;}
        else if(!resetPlayer(row[selected]))msg("化身・ミキシや装備の状態を確認");
        break;
    case CREATE:prompt(CREATEYES,arg,"メインから作成しますか？",NULL);break;
    case CREATEYES:soundCue(SE_CHANGE);createTeam(arg);refresh=true;V.btn=-1;break;
    default:break;
    }
}

static void moveButton(int dx,int dy){
    int *index=dialog?&choice:&V.btn;
    if(*index<0||*index>=nb)return;
    Control a=buttons[*index];
    int best=-1,cost=1000000;
    for(int i=0;i<nb;i++){
        Control b=buttons[i];
        int x=b.x+b.w/2-a.x-a.w/2,y=b.y+b.h/2-a.y-a.h/2;
        if(dx?(dx*x<=0||y!=0):dy*y<=0)continue;
        int score=abs(y)*8+abs(x);
        if(score<cost){cost=score;best=i;}
    }
    if(best>=0)*index=best;
    else if(dy<0&&!dialog&&topCount)*index=-1;
}
static void moveRow(int step){
    if(!topCount){if(nb)V.btn=0;return;}
    if(step==1&&V.sel==topCount-1)V.sel=0;
    else if(step==-1&&!V.sel)V.sel=topCount-1;
    else V.sel=clamp(V.sel+step,topCount-1);
    frames=0;
    if(paged&&V.page==ROSTER){V.first=V.sel/16*16;return;}
    if(isList()){
        if(V.sel<V.first)V.first=V.sel;
        if(V.sel>=V.first+per)V.first=V.sel-per+1;
    }
}
static void openEditor(void){
    swapFrom=-1;depth=dialog=choice=nb=topCount=0;
    leaving=saved=false;
    favoriteLoaded=restoreFavorite=false;
    readSettings();
    direct=false;medium=MEDIATYPE_SD;scanTitles();V=(View){.page=SOURCE,.btn=0};refresh=true;
    picturesTried=iconsTried=tagsTried=false;
    loaded=C3D_TexInit(&banner,512,128,GPU_RGB565);
    if(loaded){
        memcpy(banner.data,pitchBanner,512*128*2);
        C3D_TexSetFilter(&banner,GPU_NEAREST,GPU_NEAREST);
        C3D_TexFlush(&banner);
    }
}
// Only a fresh horizontal press in an allocation row can start auto-repeat.
static u32 allocationNav(u32 k,u32 nav){
    static u32 active;
    static int delay;
    const u32 horizontal=KEY_DRIGHT|KEY_DLEFT;
    u32 held=moduleKeysHeld&horizontal;
    if((V.page!=STATS&&V.page!=DESIGN)||dialog||V.btn>=0||swapFrom>=0){
        active=0;
        return nav;
    }
    if(!held){active=0;return nav;}
    nav&=~horizontal;
    if(held==horizontal||((moduleKeysHeld|k|nav)&(KEY_UP|KEY_DOWN|KEY_L|KEY_R|KEY_A|KEY_B|KEY_TOUCH|KEY_START|KEY_CPAD_LEFT|KEY_CPAD_RIGHT))){
        active=0;
        return nav;
    }
    if(k&held){
        active=held;delay=18;
        return nav|held;
    }
    if(active!=held||--delay>0)return nav;
    delay=2;
    return nav|held;
}
static bool update(u32 k,u32 nav){
    nav=allocationNav(k,nav);
    int prevSel=V.sel,prevBtn=V.btn,prevChoice=choice,prevDialog=dialog;
    int dx=!!(nav&KEY_RIGHT)-!!(nav&KEY_LEFT),dy=!!(nav&KEY_DOWN)-!!(nav&KEY_UP);
    int n=(V.page==BAG||V.page==FAVLIST)?4:V.page==INFO||V.page==DETAIL?3:V.page==TACTICS?2:0;
    if(swapFrom>=0){
        bool back=(k&KEY_B)!=0;
        if(k&KEY_TOUCH){
            touchPosition t;hidTouchRead(&t);
            back|=t.px>=8&&t.px<312&&t.py>=184&&t.py<224;
        }
        if(back||(k&KEY_A)){
            if(back||V.sel==swapFrom){
                V.sel=swapFrom;refresh=true;soundCue(SE_CANCEL);
            }else{
                if(V.page==ROSTER){
                    swapMember(0,list[swapFrom].key,list[V.sel].key);
                    refresh=true;
                }else swapMoveSlots(row[selected],swapFrom,V.sel);
                soundCue(SE_CHANGE);
            }
            swapFrom=-1;return true;
        }
        if(V.page==DETAIL){
            if(dy){V.sel=(V.sel+6+dy)%6;soundCue(SE_CURSOR);}
            return true;
        }
        k=0; // Keep normal roster navigation, including L/R paging.
    }
    if(k&KEY_B)cancel();
    else if(k&KEY_TOUCH){
        touchPosition t;hidTouchRead(&t);
        for(int i=0;i<nb;i++){
            Control c=buttons[i];
            if(t.px>=c.x&&t.px<c.x+c.w&&t.py>=c.y&&t.py<c.y+c.h){
                action(c.action,c.arg);break;
            }
        }
    }else if(k&KEY_A){
        int i=dialog?choice:V.btn;
        if(i<0&&!dialog)openRow();
        else if(i>=0&&i<nb)action(buttons[i].action,buttons[i].arg);
    }else if(dialog){if(dx||dy)moveButton(dx,dy);}
    else if(k&KEY_START){
        if(V.page==FILES||V.page==SOURCE)leaving=true;
        else if(V.page==HOME)action(SAVE,0);
    }else if(V.page==FILES&&(k&(KEY_X|KEY_Y)))action(k&KEY_X?CHECKPOINT:AZAHAR,0);
    else if(V.page==HOME&&(k&KEY_X))action(SAVE,0);
    else if(V.page==DETAIL&&(k&(KEY_X|KEY_Y)))action(k&KEY_X?SAVE:RESET,0);
    else if(isList()&&(k&(KEY_X|KEY_Y)))action(k&KEY_X?SEARCH:SORT,0);
    else if(nav&(KEY_L|KEY_R)){
        int step=nav&KEY_L?-1:1;
        if(n)action(TAB,(V.tab+n+step)%n);
        else if(paged&&V.page==ROSTER&&topCount){
            int pages=(topCount+15)/16;
            V.btn=-1;V.first=((V.sel/16+pages+step)%pages)*16;
            V.sel=small(V.first+V.sel%16,topCount-1);
        }else if(isList()&&topCount){V.btn=-1;moveRow(per*step);}
    }else if(dx||dy){
        if(V.btn>=0)moveButton(dx,dy);
        else if(dy)moveRow(dy);
        else if(V.page==DESIGN){int v=draft.v[V.sel]+dx;if(v>=-999&&v<=999)draftValue(V.sel,v);}
        else if(V.page==STATS){
            if(moduleKeysHeld&~k&(KEY_DRIGHT|KEY_DLEFT)){
                // Stop silently at the limit, without repeating the confirm sound.
                int p=row[selected];
                allocatePoints(p,V.sel,points(p,V.sel)+dx);
            }else action(dx>0?PLUSONE:MINUSONE,0);
        }
        else if(paged&&V.page==ROSTER&&topCount){
            int next=V.sel+dx*8;
            if(next>=V.first&&next<small(V.first+16,topCount))V.sel=next;
        }else if(isList()||(V.page==TACTICS&&V.tab))moveRow(dx*8);
    }
    if(leaving&&!(k&KEY_B))soundCue(SE_CANCEL);
    else if(!(k&(KEY_A|KEY_B|KEY_TOUCH|KEY_X|KEY_Y))&&!(nav&(KEY_L|KEY_R)&&n)
            &&prevDialog==dialog&&(prevSel!=V.sel||prevBtn!=V.btn||prevChoice!=choice))
        soundCue(SE_CURSOR);
    if(!leaving)return true;
    if(errorLog){fclose(errorLog);errorLog=NULL;}
    releaseList(items,count);items=NULL;count=cursor=0;
    free(list);list=NULL;capacity=total=0;
    dropIcon();closeIcons();
    if(tagsReady){C3D_TexDelete(&tags);tagsReady=false;}
    closePictures();
    if(loaded)C3D_TexDelete(&banner);
    loaded=false;return false;
}
bindEditor(loadModule,unloadModule,openEditor,update,draw)
