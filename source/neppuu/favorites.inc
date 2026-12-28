// Settings slot 1 belongs to favorites. Slot 0 holds the direct-backup switch.
typedef struct {word kind,id;} Favorite;
typedef struct {
    word magic,count,first;
    Favorite keys[LEN(names)+LEN(itemDB)+LEN(moveDB)+LEN(records)];
    word crc;
} Favorites;
static Favorites favorites;
static bool favoriteLoaded,favoriteInvalid,restoreFavorite;
static int favoriteKey;
static bool favoritePage(void){
    return V.page==FAVLIST||V.page==JOIN||V.page==REPLACE||
           V.page==BAG||V.page==NEWITEM||V.page==PICK||V.page==RECORDS;
}
static Favorite favoriteOf(int key){
    switch(V.page){
    case FAVLIST:return favorites.keys[key];
    case JOIN:case REPLACE:return (Favorite){1,names[key].id};
    case NEWITEM:return (Favorite){2,itemDB[key].id};
    case BAG:return (Favorite){2,gearID(key)};
    case RECORDS:return (Favorite){4,(records[key].pos<<8)|records[key].mask};
    case PICK:
        if(!key)break;
        if(!category)return (Favorite){3,moveDB[key-1].id};
        if(category==MIX&&key>=FIRST)return (Favorite){1,read32(key+4)};
        return (Favorite){2,gearID(key)};
    }
    return (Favorite){0,0};
}
static int favCompare(Favorite a,Favorite b){
    if(a.kind!=b.kind)return (int)a.kind-(int)b.kind;
    return (a.id>b.id)-(a.id<b.id);
}
static int favoriteIndex(Favorite key){
    int lo=0,hi=favorites.count;
    while(lo<hi){
        int m=(lo+hi)/2;
        if(favCompare(favorites.keys[m],key)<0)lo=m+1;else hi=m;
    }
    return lo;
}
static bool isFavorite(Favorite key){
    int i=favoriteIndex(key);
    return i<(int)favorites.count&&!favCompare(favorites.keys[i],key);
}
static word favoriteCRC(void){
    return call(VM_CRC32,&favorites,sizeof favorites-sizeof(word),0);
}
static void loadFavorites(void){
    favoriteLoaded=true;
    int status=call(VM_STORAGE,5,&favorites,sizeof favorites);
    favoriteInvalid=status!=0&&(status!=1||favorites.magic!=0x31564146||
        favorites.count>LEN(favorites.keys)||favorites.first>1||favorites.crc!=favoriteCRC());
    if(!status||favoriteInvalid){
        memset(&favorites,0,sizeof favorites);
        favorites.magic=0x31564146;favorites.first=1;
    }
}
static void changeFavorite(bool priority){
    if(!favoritePage()||(!priority&&(!total||V.sel>=total)))return;
    if(favoriteInvalid){msg("お気に入りを読み込めません");return;}
    if(priority)favorites.first=!favorites.first;
    else{
        Favorite key=favoriteOf(list[V.sel].key);
        if(!key.kind||!key.id)return;
        int i=favoriteIndex(key);
        Favorite *at=favorites.keys+i;
        if(isFavorite(key)){
            favorites.count--;
            memmove(at,at+1,(favorites.count-i)*sizeof *at);
            favorites.keys[favorites.count]=(Favorite){0,0};
        }else{
            if(favorites.count>=LEN(favorites.keys)){msg("お気に入りの保存に失敗");return;}
            memmove(at+1,at,(favorites.count-i)*sizeof *at);
            *at=key;favorites.count++;
        }
    }
    favorites.crc=favoriteCRC();
    if(call(VM_STORAGE,7,&favorites,sizeof favorites)!=1||
       call(VM_STORAGE,5,verify,sizeof favorites)!=1||memcmp(verify,&favorites,sizeof favorites)){
        loadFavorites();refresh=true;msg("お気に入りの保存に失敗");return;
    }
    if(total&&V.page!=FAVLIST){favoriteKey=list[V.sel].key;restoreFavorite=true;}
    refresh=true;V.btn=-1;
}
