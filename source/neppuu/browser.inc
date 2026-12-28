#include <stdlib.h>
#include <strings.h>
#define SD "sdmc:/"
#define ZERO "00000000000000000000000000000000"
#define AZ SD "Nintendo 3DS/" ZERO "/" ZERO "/title/00040000/000a1b00/data/00000001"
#define EXPORT SD "3ds/SaveEditHub/exports"
typedef struct {char *name; int folder;} Entry;
static Entry *items;
static int count,cursor;
static char current[PATH_CAP]=SD;
static const char *notice;
static bool checkpoint;
static unsigned frames;
static int compareEntry(const void *a,const void *b){
    const Entry *x=a,*y=b;
    if(x->folder!=y->folder)return y->folder-x->folder;
    return strcasecmp(x->name,y->name);
}
static void releaseList(Entry *list,int size){
    for(int i=0;i<size;i++)free(list[i].name);
    free(list);
}
static void enter(const char *dir,const char *highlight){
    DIR *d=opendir(dir);
    if(!d){notice="開けません。別の場所を選択";return;}
    Entry *list=NULL;
    int size=0,cap=0;
    struct dirent *e;
    notice=NULL;
    for(;;){
        errno=0;
        e=readdir(d);
        if(!e){if(errno)notice="一覧の読み込みエラー";break;}
        if(!strcmp(e->d_name,".")||!strcmp(e->d_name,".."))continue;
        char path[PATH_CAP];
        struct stat st;
        if(!join(path,dir,e->d_name)||stat(path,&st))continue;
        int folder=S_ISDIR(st.st_mode);
        if(!folder && strcasecmp(e->d_name,"game.ie"))continue;
        if(size==cap){
            cap+=32;
            Entry *next=realloc(list,cap*sizeof *list);
            if(!next)goto full;
            list=next;
        }
        list[size].folder=folder;
        list[size].name=strdup(e->d_name);
        if(!list[size].name)goto full;
        size++;
    }
    closedir(d);
    if(size>1)qsort(list,size,sizeof *list,compareEntry);
    cursor=0;
    for(int i=0;i<size;i++)if(!strcmp(list[i].name,highlight))cursor=i;
    memmove(current,dir,strlen(dir)+1);
    releaseList(items,count);
    items=list;count=size;frames=0;
    return;
full:
    closedir(d);releaseList(list,size);
    notice="メモリが不足しています";
}
static const char *checkpointRoot(void){
    struct stat st;
    if(!stat(ROOT,&st)&&S_ISDIR(st.st_mode))return ROOT;
    if(!stat(ALT_ROOT,&st)&&S_ISDIR(st.st_mode))return ALT_ROOT;
    return ROOT;
}
static bool backupParent(const char *path,const char *root,char *parent){
    size_t n=strlen(root);
    if(strncasecmp(path,root,n)||path[n]!='/')return false;
    const char *title=path+n+1,*end=strchr(title,'/');
    if(!end||title==end||!end[1]||strchr(end+1,'/'))return false;
    memcpy(parent,path,end-path);
    parent[end-path]=0;
    return true;
}
static bool validName(const char *name){
    size_t n=strlen(name);
    if(!n||name[0]==' '||name[n-1]==' '||name[n-1]=='.'||strpbrk(name,"\\/:*?\"<>|"))return false;
    bool visible=false;
    for(const unsigned char *p=(const unsigned char *)name;*p;){
        if(*p<32||*p==127)return false;
        if(*p==' ')p++;
        else if(!strncmp((const char*)p,"　",3))p+=3;
        else {visible=true;p++;}
    }
    return visible;
}
static int loadBackup(void){
    progress("読み込み中","game.ie / head.ie",1,3,false);
    if(!readFile(current,items[cursor].name,data,sizeof data)){
        notice="game.ie のサイズか読込に問題";return 0;
    }
    if(!readFile(current,"head.ie",head,sizeof head)){
        notice="同じ場所に正常な head.ie が必要";return 0;
    }
    notice="非対応または破損したデータ";
    progress("読み込み中","データの確認",2,3,false);
    players=decode();
    if(!players)return 0;
    progress("読み込み中","選手情報の読み込み",3,3,false);
    for(int i=0;i<players;i++){
        row[i]=record(i);if(row[i]<0)return 0;
    }
    memcpy(original,data,sizeof data);
    checkpoint=backupParent(current,ROOT,titlePath)||backupParent(current,ALT_ROOT,titlePath);
    if(!checkpoint)strcpy(titlePath,EXPORT);
    notice=NULL;selected=0;savedName[0]=0;
    return 1;
}
static int ensureDir(const char *path){
    struct stat st;
    if(!stat(path,&st))return S_ISDIR(st.st_mode);
    return mkdir(path,0777)==0;
}
