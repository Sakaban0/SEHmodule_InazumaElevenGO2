// Little-endian SHNEPPUU v1. No pointers or executable code on disk.
typedef struct {word id;char name[72];} PlayerName;
typedef struct {char name[40];word pos,mask;} RecordDef;
typedef struct {word id;char name[48];int cat;} ItemDef;
typedef struct {char label[16];int freePoints;word moves[4];} PlayerDef;
typedef struct {
    PlayerName playerNames[1578];
    RecordDef playRecords[73];
    ItemDef itemsById[2906],movesById[302];
    PlayerDef initial[1578];
    byte unlock[791],bannerPixels[131072];
} NeppuuModule;
_Static_assert(sizeof(NeppuuModule)==1578*112+73*48+3208*56+792+131072,"module layout");
static NeppuuModule *pack;
#define names (pack->playerNames)
#define records (pack->playRecords)
#define itemDB (pack->itemsById)
#define moveDB (pack->movesById)
#define defs (pack->initial)
#define pitchBanner (pack->bannerPixels)
static void unloadModule(void){free(pack);pack=NULL;}
static bool validPack(const NeppuuModule *m){
    for(int i=0;i<1578;i++){
        const PlayerDef *d=m->initial+i;
        if(!m->playerNames[i].id||!m->playerNames[i].name[0]||m->playerNames[i].name[71]||
           !d->label[0]||d->label[15]||d->freePoints<0||d->freePoints>999)return false;
    }
    for(int i=0;i<73;i++){
        const RecordDef *r=m->playRecords+i;
        if(r->pos<0x29c||r->pos>0x2a5||!r->mask||r->mask>128||(r->mask&(r->mask-1))||
           !r->name[0]||r->name[39])return false;
    }
    for(int i=0;i<3208;i++){
        const ItemDef *it=i<2906?m->itemsById+i:m->movesById+(i-2906);
        if(!it->name[0]||it->name[47]||it->cat<0||it->cat>23)return false;
        if(i>0&&i<2906&&it->id<=m->itemsById[i-1].id)return false;
    }
    return true;
}
// Translation overrides are keyed by immutable IDs. Never write IDs or save data.
// Keep the original player order for the roster and index IDs separately.
static int playerId(word id){
    int lo=0,hi=LEN(names);
    while(lo<hi){
        int mid=(lo+hi)/2;
        if(names[playerById[mid]].id<id)lo=mid+1;else hi=mid;
    }
    return lo<LEN(names)&&names[playerById[lo]].id==id?playerById[lo]:-1;
}
static void loadName(const char *key,const char *value){
    const char *hex=strchr(key,'.');
    if(!hex||strlen(++hex)!=8||strspn(hex,"0123456789abcdefABCDEF")!=8)return;
    word id=(word)strtoul(hex,NULL,16);
    char *dst=NULL;
    size_t cap=0;
    if(!strncmp(key,"player.",7)){
        int i=playerId(id);
        if(i>=0){dst=names[i].name;cap=sizeof names[i].name;}
    }else if(!strncmp(key,"item.",5)){
        int lo=0,hi=LEN(itemDB);
        while(lo<hi){
            int mid=(lo+hi)/2;
            if(itemDB[mid].id<id)lo=mid+1;else hi=mid;
        }
        if(lo<LEN(itemDB)&&itemDB[lo].id==id){
            dst=itemDB[lo].name;cap=sizeof itemDB[lo].name;
        }
    }else if(!strncmp(key,"move.",5)){
        for(int i=0;i<LEN(moveDB);i++)if(moveDB[i].id==id){
            dst=moveDB[i].name;cap=sizeof moveDB[i].name;break;
        }
    }else if(!strncmp(key,"record.",7)){
        for(int i=0;i<LEN(records);i++)if(((records[i].pos<<8)|records[i].mask)==id){
            dst=records[i].name;cap=sizeof records[i].name;break;
        }
    }
    if(dst&&strlen(value)<cap)strcpy(dst,value);
}
// References are generated with the editor. Only trust them for the exact INI and pack.
static void copyTranslation(char *dst,size_t capacity,const byte *raw,word ref){
    unsigned n=ref&255;
    if(n&&n<capacity){
        memcpy(dst,raw+(ref>>8),n);
        dst[n]=0;
    }
}
static bool indexedLabels(void){
    int lang=call(VM_LANGUAGE,0,0,0)?0:1;
    size_t size=labelIndex[lang].size;
    byte *raw=malloc(size);
    if(!raw)return false;
    bool ok=readFile("sdmc:/3ds/SaveEditHub/modules/neppuu/lang",lang?"en.ini":"ja.ini",raw,size)
        &&call(VM_CRC32,raw,size,0)==labelIndex[lang].crc;
    if(ok){
        _Static_assert(LEN(labelIndex[0].refs)==LEN(gameLabels)+LEN(names)+LEN(records)+LEN(itemDB)+LEN(moveDB),"translation count");
        const unsigned *ref=labelIndex[lang].refs;
        for(int i=0;i<LEN(gameLabels);i++)
            copyTranslation(gameLabels[i].local,sizeof gameLabels[i].local,raw,*ref++);
        if(!lang){free(raw);return true;} // Japanese names are packed at build time.
        for(int i=0;i<LEN(names);i++)copyTranslation(names[i].name,sizeof names[i].name,raw,*ref++);
        for(int i=0;i<LEN(records);i++)copyTranslation(records[i].name,sizeof records[i].name,raw,*ref++);
        for(int i=0;i<LEN(itemDB);i++)copyTranslation(itemDB[i].name,sizeof itemDB[i].name,raw,*ref++);
        for(int i=0;i<LEN(moveDB);i++)copyTranslation(moveDB[i].name,sizeof moveDB[i].name,raw,*ref++);
    }
    free(raw);
    return ok;
}
static ModuleStatus loadModule(void){
    if(pack)return MODULE_READY;
    FILE *f=fopen("sdmc:/3ds/SaveEditHub/modules/neppuu/neppuu.shm","rb");
    if(!f)return errno==ENOENT?MODULE_ABSENT:MODULE_INVALID;
    struct {char magic[8];word version,size,crc;} header;
    size_t size=sizeof(NeppuuModule)-1; // exclude final alignment byte
    if(fread(&header,1,sizeof header,f)!=sizeof header||memcmp(header.magic,"SHNEPPUU",8)||
       header.version!=1||header.size!=size||header.crc!=INDEX_PACK_CRC){fclose(f);return MODULE_INVALID;}
    NeppuuModule *m=malloc(sizeof *m);
    if(!m){fclose(f);return MODULE_MEMORY;}
    bool ok=fread(m,1,size,f)==size&&fgetc(f)==EOF&&!ferror(f);
    fclose(f);
    if(ok){
        ok=call(VM_CRC32,m,size,0)==header.crc&&validPack(m);
    }
    if(!ok){free(m);return MODULE_INVALID;}
    pack=m;
    // Keep direct INI edits working when the bundled byte offsets no longer match.
    if(!indexedLabels())loadGameLabels("neppuu",gameLabels,LEN(gameLabels),loadName);
    return MODULE_READY;
}
static void unlockData(void){
    // The module can supply values only, never arbitrary write addresses.
    const byte *u=pack->unlock;
    memcpy(data+0x2ab,u,6);memcpy(data+0x2b5,u+6,6);
    data[0x2d2]=u[12];memcpy(data+0x2df,u+13,9);
    data[0x2e9]=u[22];memcpy(data+0x242b4,u+23,768);
}
