#include "module.h"
bool hubLaunching;
// This halfword belongs to the VM instruction set and is only interpreted.
__asm__(".thumb\n.global request\n.thumb_func\nrequest:\n.hword 0xde00\nbx lr\n");
void *_sbrk_r(struct _reent *state,int n){
 (void)state;
 extern char end[];
 static uintptr_t pos=(uintptr_t)end;
 uintptr_t old=pos;
 if(n<0||(u32)n>ARENA-262144-pos){errno=ENOMEM;return (void*)-1;}
 pos+=n;return (void*)old;
}
void loadGameLabels(const char *module,Label *entries,size_t count,NameLoader loadName){
 char path[160],buf[260];
 snprintf(path,sizeof path,"sdmc:/3ds/SaveEditHub/modules/%s/lang/%s.ini",module,call(VM_LANGUAGE,0,0,0)?"ja":"en");
 FILE *f=fopen(path,"rb");if(!f)return;
 while(call(READLINE,f,buf,sizeof buf)){
    char *key=buf;
    if(!strncmp(key,"\xef\xbb\xbf",3))key+=3;
    char *v=strchr(key,'=');if(!v||key[0]=='#')continue;
    *v++=0;v[strcspn(v,"\r\n")]=0;
    if(!*v||strlen(v)>=sizeof entries[0].local)continue;
    if(strchr(key,'.')){if(loadName)loadName(key,v);continue;}
    for(size_t i=0;i<count;i++)if(!strcmp(entries[i].key,key)){strcpy(entries[i].local,v);break;}
 }
 fclose(f);
}
