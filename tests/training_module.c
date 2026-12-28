// Test-only entry point. Feed a synthetic MF to the real UI without opening a save.
#include "../sdk/module.h"
#undef bindEditor
#define bindEditor(load,unload,open,update,draw)
#include "../source/IEGO2/editor.c"

__attribute__((section(".entry"))) int dispatch(int event,u32 down,u32 nav,u32 held){
    switch(event){
    case 0:return loadModule();
    case 1:
        openEditor();
        selected=0;players=1;row[0]=FIRST;
        set32(FIRST+4,0xe8bf501eu);
        set16(FIRST+16,55);
        set16(FIRST+46,50);
        V=(View){.page=STATS,.btn=-1,.sel=2};
        break;
    case 2:moduleKeysHeld=held;return update(down,nav);
    case 25:return points(row[selected],V.sel);
    case 3:draw();break;
    case 4:unloadModule();break;
    case 15:
        if(!loadBook()||book.count!=1||book.rows[0].v[2]!=-60)return 1;
        memcpy(&stageBook,&book,sizeof book);
        for(int i=0;i<5;i++)if(!storeBook())return 2;
        return !loadBook()||book.generation!=6;
    case 24:{ // Issue 004: exercise the supplied pair only through mock archive I/O.
        direct=false;autoBackup=false;startLive(false);
        if(!direct||players!=30||row[29]!=FIRST+148*STEP)return 1;
        byte last[STEP];memcpy(last,data+row[29],STEP);
        encode();
        if(memcmp(data,baseline,sizeof data)||decode()!=30)return 2;
        if(!recruit(0)||players!=31||row[30]==row[29])return 3;
        if(memcmp(last,data+row[29],STEP))return 4;
        encode();if(decode()!=31||record(29)!=row[29])return 5;
        if(!removeAt(29)||players!=30)return 6;
        setlevel(row[0],42);
        encode();if(decode()!=30||data[record(0)+18]!=42)return 7;
        for(int i=0;i<players;i++)if(record(i)!=row[i])return 8;
        return 0;
    }
    case 23:startLive(false);return 0;
    case 22:{
        memcpy(verify,data,sizeof data);
        players=18;
        for(int j=0;j<players;j++){
            row[j]=FIRST+j*STEP;set32(row[j],j+1);set32(ORDER+4*j,j+1);
        }
        push(ROSTER);draw();
        update(KEY_DUP,KEY_DUP);if(V.sel!=17)return 1;
        update(KEY_DDOWN,KEY_DDOWN);if(V.sel||V.btn!=-1)return 2;
        action(PLAYER_SWAP,0);draw();
        update(KEY_DUP,KEY_DUP);update(KEY_A,KEY_A);draw();
        if(read32(ORDER)!=18||read32(ORDER+68)!=1||row[17]!=FIRST)return 3;
        action(PLAYER_SWAP,0);draw();update(KEY_DUP,KEY_DUP);update(KEY_B,KEY_B);draw();
        if(V.sel!=17||read32(ORDER+68)!=1)return 4;
        action(PLAYER_SWAP,0);draw();update(KEY_DUP,KEY_DUP);update(KEY_A,KEY_A);draw();
        if(read32(ORDER+64)!=1||read32(ORDER+68)!=17)return 5;
        pop();players=1;row[0]=FIRST;memcpy(data,verify,sizeof data);
        return 0;
    }
    case 21:{
        int p=FIRST,q=FIRST+STEP;
        byte before[STEP*2];memcpy(before,data+p,sizeof before);
        players=2;row[1]=q;
        set32(p,123);set32(q,124);set32(q+20,123);
        data[q+32]=0;data[q+33]=5;
        for(int j=0;j<72;j++)data[p+88+j]=j+1;
        set32(p+88,0x24E5D113u);set32(p+148,0x5335E002u);
        data[p+92]=3;data[p+152]=5;
        byte slots[72];memcpy(slots,data+p+88,72);
        push(DETAIL);V.tab=1;draw();
        action(MOVE_SWAP,0);draw();
        if(dialog||swapFrom!=0||nb!=1)return 1;
        update(KEY_B,KEY_B);if(swapFrom>=0||memcmp(slots,data+p+88,72))return 2;
        action(MOVE_SWAP,0);draw();
        for(int j=0;j<5;j++)update(KEY_DDOWN,KEY_DDOWN);
        update(KEY_A,KEY_A);draw();
        if(V.sel!=5||memcmp(data+p+88,slots+60,12)||memcmp(data+p+148,slots,12)||
           memcmp(data+p+100,slots+12,48)||data[q+32]!=5||data[q+33]!=0)return 3;
        swapMoveSlots(p,5,0);
        if(memcmp(slots,data+p+88,72)||data[q+32]!=0||data[q+33]!=5)return 4;
        memset(data+p+148,0,12);data[q+33]=255;
        swapMoveSlots(p,0,5);
        if(read32(p+88)||memcmp(data+p+148,slots,12)||data[q+32]!=5||data[q+33]!=255)return 5;
        selected=1;V.sel=7;action(INHERIT_SWAP,0);
        if(data[q+32]!=255||data[q+33]!=5)return 6;
        memcpy(data+p,before,sizeof before);
        players=1;selected=0;pop();return 0;
    }
    case 20:{
        push(HOME);draw();
        if(nb<6||buttons[5].arg!=FAVLIST||buttons[5].y!=buttons[4].y||
           buttons[5].x<=buttons[4].x)return 1;
        push(JOIN);draw();if(!total)return 2;
        word player=favoriteOf(list[0].key).id;
        action(FAVORITE,0);draw();pop();
        push(BAG);V.tab=3;V.sub=4;draw();
        word item=favoriteOf(list[0].key).id;
        action(FAVORITE,0);draw();pop();
        pick(FIRST+88,0);draw();V.sel=2;
        word move=favoriteOf(list[2].key).id;
        action(FAVORITE,0);draw();pop();
        push(RECORDS);draw();
        word record=favoriteOf(list[0].key).id;
        action(FAVORITE,0);draw();pop();
        word ids[]={player,item,move,record};
        favoriteLoaded=false;action(OPEN,FAVLIST);draw();
        for(int i=0;i<4;i++){
            if(V.tab!=i||total!=1||favoriteOf(list[0].key).id!=ids[i])return 3+i;
            action(FAVORITE,0);draw();
            if(total||dialog)return 7+i;
            update(KEY_R,KEY_R);draw();
        }
        if(V.tab||favorites.count)return 11;
        pop();pop();return 0;
    }
    case 19:{
        pick(FIRST+88,0);draw();
        V.sel=77;int key=list[V.sel].key;
        action(FAVORITE,0);draw();
        if(dialog||V.sel!=1||list[0].key||list[1].key!=key||!list[1].favorite)return 1;
        action(SORT,0);draw();
        action(FAVFIRST,0);draw();
        if(V.sel!=77||!list[77].favorite||favorites.first)return 2;
        memset(&favorites,0,sizeof favorites);loadFavorites();
        if(favorites.first||!isFavorite(favoriteOf(key)))return 3;
        action(FAVFIRST,0);draw();action(FAVORITE,0);draw();
        if(favorites.count||V.sel!=77||list[V.sel].favorite)return 4;
        pop();
        push(BAG);V.tab=2;V.sub=0;draw();
        V.sel=5;word id=gearID(list[V.sel].key);
        action(FAVORITE,0);draw();
        if(V.sel||gearID(list[0].key)!=id)return 5;
        pop();pick(FIRST+36,1);draw();
        if(list[0].key||!list[1].favorite||gearID(list[1].key)!=id)return 6;
        V.sel=1;action(FAVORITE,0);draw();pop();
        push(ROSTER);draw();action(FAVORITE,0);draw();
        if(list[0].favorite||favoritePage())return 7;
        pop();push(MEMBER);draw();
        if(list[0].favorite||favoritePage())return 8;
        action(FAVORITE,0);draw();pop();
        return favorites.count?9:0;
    }
    case 18:{
        push(BAG);
        V.tab=3;V.sub=4;draw();
        if(total!=218||V.sort!=5||list[0].key>=0||!emblemsReady)return 1;
        word id=gearID(list[0].key);
        openRow();
        if(dialog!=ITEMYES||amount!=1)return 2;
        cancel();
        if(dialog||list[0].key>=0)return 3;
        openRow();action(ITEMYES,pending);draw();
        int a=list[0].key;
        if(a<=0||gearID(a)!=id||list[0].value!=1)return 4;
        set32(a,0);set32(a+4,0);
        for(int c=0;c<4;c++)for(int col=0;col<2;col++){
            V.tab=2;V.sub=c;V.sort=6+col;rebuild();
            if(total<2)return 5;
            for(int i=1;i<total;i++)
                if(gearValue(list[i-1].key,col)<gearValue(list[i].key,col))return 6;
        }
        pop();return 0;
    }
    case 14:
        pick(FIRST+88,0);
        draw();
        if(total!=303)return 1;
        V.sort=3;rebuild();
        if(list[0].key||list[1].value!=1||list[302].value!=15)return 2;
        for(int i=2;i<total;i++)if(list[i-1].value>list[i].value)return 3;
        pop();return 0;
    case 13:{
        action(BALANCE,0);
        if(balance)return 13;
        action(BALANCE,0);
        if(!balance||partner(FIRST,1)!=2)return 14;
        action(TPAGE,0);
        if(V.page!=PRESETS||book.count)return 1;
        action(TNEW,0);draftValue(0,40);draftValue(1,50);
        if(pointCost(draft.v)!=90||usedPoints(FIRST)!=50)return 2;
        for(int mode=B_FW;mode<=B_COUNT;mode++){
            action(TBAL,0);
            if(editBalance!=mode%B_COUNT||playerBalance(FIRST)!=B_MF)return 11;
            for(int i=0;i<8&&editBalance;i++){
                int j=balancePartner(editBalance,i);
                if(j==i||j<0||balancePartner(editBalance,j)!=i)return 12;
            }
        }
        action(TBAL,0);action(TBAL,0);draftValue(1,60);
        if(draft.v[2]!=-60)return 3;
        strcpy(draft.name,"Test");
        action(TUPDATE,0);
        if(!loadBook()||book.count!=1||book.rows[0].v[2]!=-60)return 4;
        action(TREVIEW,0);
        if(!useBalance)return 15;
        if(projectPattern()!=55||previewPattern.v[1]!=60||previewPattern.v[2]!=-45)return 5;
        action(TBAL,0);if(useBalance||!balance)return 16;
        if(projectPattern()!=55||previewPattern.v[1]!=60||previewPattern.v[2]!=-60)return 6;
        action(TBAL,0);if(!useBalance)return 17;
        if(projectPattern()!=55||previewPattern.v[6]!=0)return 8;
        action(TCOMMIT,0);
        if(V.page!=STATS||usedPoints(FIRST)!=55||get16(FIRST+16)!=55)return 9;
        action(TPAGE,0);action(TREMOVE,0);
        if(!loadBook()||book.count)return 10;
        pop();memset(data+FIRST+44,0,16);set16(FIRST+16,55);set16(FIRST+46,50);
        return 0;
    }
    case 12:
        V=(View){.page=ROSTER,.btn=-1};
        refresh=true;draw();
        V=(View){.page=STATS,.btn=-1,.sel=2};
        refresh=true;
        return 0;
    case 11:
        balance=true;
        memset(data+FIRST+44,0,16);
        set16(FIRST+52,-108); // Speed has reached 1, so Stamina cannot borrow more.
        set16(FIRST+44,55);set16(FIRST+56,-55);
        V=(View){.page=STATS,.btn=-1,.sel=5};
        return 0;
    case 8:
        balance=true;
        for(int i=0;i<8;i++)set16(FIRST+44+2*i,0);
        set16(FIRST+50,-8);
        V.sel=3;V.btn=-1;
        return 0;
    case 10:
        set32(FIRST+4,0x960e2ca3u);
        set16(FIRST+16,88);
        for(int i=0;i<8;i++)set16(FIRST+44+2*i,0);
        V=(View){.page=STATS,.btn=-1,.sel=3};
        return partner(FIRST,3)!=1;
    case 9:
        balance=false;
        if(!allocatePoints(FIRST,5,90)||points(FIRST,5)!=90||points(FIRST,4)!=-108||get16(FIRST+16)!=55)return 1;
        set16(FIRST+54,0);set16(FIRST+52,0);
        balance=true;
        return 0;
    case 16:
        if(!autoBackup)return 1;
        action(AUTO_TOGGLE,0);
        if(dialog!=AUTO_DISABLE||!autoBackup)return 2;
        action(AUTO_DISABLE,0);readSettings();
        if(autoBackup)return 3;
        direct=false;startLive(false);
        if(!direct)return 4;
        setlevel(FIRST,97);applyLive();
        return dialog!=LAUNCH;
    case 17:
        startLive(true);
        if(dialog!=OK||pending!=DONE_BACKUP)return 1;
        action(AUTO_TOGGLE,0);readSettings();
        return !autoBackup;
    case 5: // Synthetic archive held entirely in the test service's memory.
        set32(0,0xfffe);set32(4,0x0246c4f1);
        set32(ORDER,1);set32(FIRST,1);data[FIRST+18]=99;
        encode();
        call(SAVE_WRITE,"/game.ie",data,sizeof data);
        startLive(false);
        return !direct;
    case 6:
        setlevel(FIRST,98);
        action(SAVE,0);
        return dialog!=COMMITLIVE;
    case 7:action(COMMITLIVE,0);return dialog!=LAUNCH;
    }
    return 0;
}
