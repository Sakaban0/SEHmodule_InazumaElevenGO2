// Japanese Neppuu base application only. Do not select the 0004000E update.
#define LIVE_ID 0x00040000000A1B00ULL
#define BACKUPS SD "3ds/SaveEditHub/backups"
#define GAME_DIR BACKUPS "/00040000000A1B00"
static bool installed,inserted,direct,haveIcon;
static FS_MediaType medium;
static C3D_Tex titleIcon;
static byte baseline[sizeof data],oldHead[sizeof head],candidate[sizeof data];
static Result fsError;
static bool autoBackup=true;
static FILE *errorLog;
static void logProblem(const char *s,unsigned code){
    unsigned long long now=osGetTime();
    unsigned days=(unsigned)(now/86400000ULL),sec=(unsigned)(now%86400000ULL)/1000;
    unsigned year=1900,month=1;
    if(days>3652424)return;
    for(;;year++){
        unsigned span=365+(year%4==0&&(year%100!=0||year%400==0));
        if(days<span)break;
        days-=span;
    }
    static const unsigned char lengths[]={31,28,31,30,31,30,31,31,30,31,30,31};
    while(month<12){
        unsigned span=lengths[month-1]+(month==2&&year%4==0&&(year%100!=0||year%400==0));
        if(days<span)break;
        days-=span;month++;
    }
    char stamp[36],line[512];
    snprintf(stamp,sizeof stamp,"%04u-%02u-%02u_%02u-%02u-%02u",year,month,days+1,sec/3600,sec/60%60,sec%60);
    if(!errorLog){
        if(!ensureDir(SD "3ds/SaveEditHub/log"))return;
        for(int i=0;i<10&&!errorLog;i++){
            snprintf(line,sizeof line,SD "3ds/SaveEditHub/log/%s_IEGO2_%d.log",stamp,i);
            errorLog=fopen(line,"wb");
        }
        if(!errorLog)return;
    }
    snprintf(line,sizeof line,"%s IEGO2 v0.2.0 title=00040000000A1B00 media=%s sd=%d card=%d backup=%d page=%d rc=%08lX %s\n",
        stamp,medium==MEDIATYPE_SD?"SD":"CARD",installed,inserted,autoBackup,V.page,(unsigned long)code,s);
    size_t n=strlen(line);
    // Seeking to the current position also flushes buffered output in newlib.
    if(fwrite(line,1,n,errorLog)!=n||fseek(errorLog,0,1)){
        fclose(errorLog);errorLog=NULL;
    }
}
static char backupPath[PATH_CAP];
static const char *mediaName(void){return medium==MEDIATYPE_SD?gameText("ダウンロード版"):gameText("ゲームカード");}
static bool present(FS_MediaType m){return call(PRESENT,LIVE_ID,LIVE_ID>>32,m);}
static void dropIcon(void){
    if(haveIcon)C3D_TexDelete(&titleIcon);
    haveIcon=false;
}
static void scanTitles(void){
    dropIcon();
    installed=present(MEDIATYPE_SD);
    inserted=present(MEDIATYPE_GAME_CARD);
    if(!installed||!inserted)medium=installed?MEDIATYPE_SD:MEDIATYPE_GAME_CARD;
    if(!installed&&!inserted){logProblem("scan: no installed title or game card",0);return;}
    byte icon[48*48*2];
    if(!args(ICON,(u32)LIVE_ID,LIVE_ID>>32,medium,(u32)icon)||!C3D_TexInit(&titleIcon,64,64,GPU_RGB565))return;
    memset(titleIcon.data,0,8192);
    for(int i=0;i<6;i++)memcpy((byte*)titleIcon.data+i*1024,icon+i*768,768);
    C3D_TexFlush(&titleIcon);haveIcon=true;
}
static bool openLive(FS_Archive *a){
    if(!present(medium)){fsError=0;logProblem("open: title not present",0);return false;}
    *a=1;fsError=call(SAVE_OPEN,LIVE_ID,LIVE_ID>>32,medium);
    if(!R_SUCCEEDED(fsError))logProblem("SAVE_OPEN",fsError);
    return R_SUCCEEDED(fsError);
}
static bool transferLive(FS_Archive a,const char *name,byte *buf,u32 len,bool write){
    (void)a;
    fsError=call(write?SAVE_WRITE:SAVE_READ,name,buf,len);
    if(!R_SUCCEEDED(fsError)){
        char detail[80];snprintf(detail,sizeof detail,"%s %s size=%u",write?"SAVE_WRITE":"SAVE_READ",name,(unsigned)len);
        logProblem(detail,fsError);
    }
    return R_SUCCEEDED(fsError);
}
static bool livePair(FS_Archive a,byte *g,byte *h){
    return transferLive(a,"/game.ie",g,sizeof data,false)&&transferLive(a,"/head.ie",h,sizeof head,false);
}
static bool equalLive(FS_Archive a,byte *g,byte *h){
    byte tmp[sizeof head];
    return livePair(a,verify,tmp)&&!memcmp(verify,g,sizeof data)&&!memcmp(tmp,h,sizeof tmp);
}
static bool snapshot(void){
    if(!ensureDir(SD "3ds")||!ensureDir(SD "3ds/SaveEditHub")||!ensureDir(BACKUPS)||!ensureDir(GAME_DIR))return false;
    for(int i=0;i<100;i++){
        snprintf(backupPath,sizeof backupPath,GAME_DIR "/%s-%llu-%02d",medium==MEDIATYPE_SD?"SD":"CARD",(unsigned long long)osGetTime(),i);
        if(mkdir(backupPath,0777)){if(errno==EEXIST)continue;return false;}
        return writeVerified(backupPath,"head.ie",oldHead,sizeof head)&&
               writeVerified(backupPath,"game.ie",baseline,sizeof data)&&pairOnly(backupPath);
    }
    return false;
}
static bool snapshotOK(void){
    return readFile(backupPath,"game.ie",verify,sizeof data)&&!memcmp(verify,baseline,sizeof data)&&
        readFile(backupPath,"head.ie",verify,sizeof head)&&!memcmp(verify,oldHead,sizeof head);
}
// Missing or interrupted settings writes default to automatic backups.
enum {SETTING_READ=4,SETTING_WRITE=6};
static void readSettings(void){
    word value=0;
    autoBackup=call(VM_STORAGE,SETTING_READ,&value,sizeof value)!=1||value!=0x424b5000u;
}
static void setBackup(bool enabled){
    word value=0x424b5000u|enabled,check=0;
    if(call(VM_STORAGE,SETTING_WRITE,&value,sizeof value)!=1||
       call(VM_STORAGE,SETTING_READ,&check,sizeof check)!=1||value!=check){
        autoBackup=true;msg("設定の保存に失敗しました");return;
    }
    autoBackup=enabled;
}
static void reportLiveSave(void){
    char detail[100];
    const char *reason;
    switch(decodeError){
    case 1:reason="チェックサム不一致";break;
    case 2:reason="セーブ形式が異なります";break;
    case 3:reason="所属順に空きがあります";break;
    case 4:reason="所属順のIDが重複";break;
    case 5:reason="選手IDが重複";break;
    case 6:reason="所属順と選手IDが不一致";break;
    case 7:reason="選手情報が未登録";break;
    case 8:reason="レベルが範囲外";break;
    default:reason="所属選手がいません";break;
    }
    snprintf(detail,sizeof detail,"decode D%02d slot=%d %s",decodeError,decodeSlot,reason);
    logProblem(detail,0);
    soundCue(SE_ERROR);
    if(decodeSlot)snprintf(detail,sizeof detail,"D%02d  枠%d  %s",decodeError,decodeSlot,reason);
    else snprintf(detail,sizeof detail,"D%02d  %s",decodeError,reason);
    prompt(OK,0,decodeError==9?"選手加入後にセーブしてください":"セーブを編集できません",detail);
}
static void startLive(bool onlyBackup){
    int steps=onlyBackup||!autoBackup?3:4;
    progress("読み込み中","game.ie / head.ie",1,steps,false);
    FS_Archive a;
    if(!openLive(&a)){char err[60];if(fsError)snprintf(err,sizeof err,"FS %08lX",(unsigned long)fsError);else strcpy(err,gameText("ソフトが見つかりません"));prompt(OK,0,(word)fsError==0xC8A04555u?"ゲームでセーブを作成してください":"セーブ領域を開けません",err);return;}
    bool ok=livePair(a,baseline,oldHead);
    FSUSER_CloseArchive(a);
    if(!ok){msg("game.ie / head.ie 読込失敗");return;}
    progress("読み込み中","データの確認",2,steps,false);
    // Manual backup preserves the original pair even when editing is unsupported.
    if(!onlyBackup){
        memcpy(data,baseline,sizeof data);players=decode();
        if(!players){reportLiveSave();return;}
    }
    if(onlyBackup||autoBackup){
        progress("読み込み中","バックアップの作成",3,steps,false);
        if(!snapshot()){msg("バックアップ失敗。処理中止");return;}
    }
    if(onlyBackup){prompt(OK,DONE_BACKUP,"バックアップ完了",strrchr(backupPath,'/')+1);return;}
    progress("読み込み中","選手情報の読み込み",steps,steps,false);
    memcpy(original,data,sizeof data);memcpy(head,oldHead,sizeof head);
    for(int i=0;i<players;i++)row[i]=record(i);
    selected=0;direct=true;saved=false;checkpoint=false;
    strcpy(titlePath,GAME_DIR);push(HOME);soundCue(SE_LOAD);
}
static bool commitPair(FS_Archive a,byte *g,byte *h){
    // Direct editing keeps head.ie untouched. Only restore operations may change it.
    bool ok=transferLive(a,"/game.ie",g,sizeof data,true)&&
        (direct||transferLive(a,"/head.ie",h,sizeof head,true))&&equalLive(a,g,h)&&
        R_SUCCEEDED(fsError=call(SAVE_COMMIT,a,0,0));
    if(!ok)logProblem("commitPair: write/verify/commit failed",fsError);
    return ok;
}
static void applyLive(void){
    const char *title=direct?"保存中":"復元中";
    bool protectedSave=!direct||autoBackup;
    int steps=direct&&autoBackup?5:4;
    progress(title,"データの確認",1,steps,true);
    if(!direct){
        // Restore only a verified pair from the selected folder, never a stale preview.
        if(!readFile(restoreFrom,"head.ie",verify,sizeof head)||memcmp(head,verify,sizeof head)){
            msg("復元元が変わりました");return;
        }
        if(!readFile(restoreFrom,"game.ie",verify,sizeof data)){msg("復元元が変わりました");return;}
        encode();bool same=!memcmp(data,verify,sizeof data);transform();
        if(!same){msg("復元元が変わりました");return;}
        FS_Archive src;
        if(!openLive(&src)){msg("復元先を開けません");return;}
        bool ok=livePair(src,baseline,oldHead);
        FSUSER_CloseArchive(src);
        if(!ok||!snapshot()){msg("復元前のバックアップ失敗");return;}
    }
    progress(title,protectedSave?"バックアップの照合":"保存データの検査",2,steps,true);
    if(protectedSave&&!snapshotOK()){msg("バックアップを照合できません");return;}
    memcpy(verify,data,sizeof data);encode();memcpy(candidate,data,sizeof data);
    bool ok=decode()==players&&!memcmp(data,verify,149200);
    memcpy(data,verify,sizeof data);
    if(!ok){msg("保存前のデータ検査に失敗");return;}
    FS_Archive a;
    if(!openLive(&a)){msg("セーブ領域を開けません");return;}
    if(!equalLive(a,baseline,oldHead)){FSUSER_CloseArchive(a);msg("元データが変わりました。中止");return;}
    progress(title,"データの書き込み",3,steps,true);
    aptSetSleepAllowed(false);
    if(!commitPair(a,candidate,head)){
        bool restored=commitPair(a,baseline,oldHead);
        FSUSER_CloseArchive(a);
        aptSetSleepAllowed(true);
        msg(restored?"保存失敗。元データを書き戻しました":protectedSave?"保存失敗。バックアップを確認":"保存と書き戻しに失敗しました");return;
    }
    FSUSER_CloseArchive(a);
    aptSetSleepAllowed(true);
    progress(title,"保存データの照合",4,steps,true);
    if(!openLive(&a)){msg("保存後に再読込できません");return;}
    ok=equalLive(a,candidate,head);FSUSER_CloseArchive(a);
    if(!ok){msg("保存後の照合失敗。起動中止");return;}
    memcpy(original,data,sizeof data);
    if(direct){
        if(autoBackup)progress(title,"バックアップの作成",5,steps,true);
        memcpy(baseline,candidate,sizeof data);memcpy(oldHead,head,sizeof head);
        if(autoBackup&&!snapshot()){msg("保存済み。再編集前に開き直してください");return;}
    }
    soundCue(SE_SAVE);prompt(LAUNCH,DONE_SAVE,"保存完了",mediaName());
}
