#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <errno.h>
#include <sys/stat.h>
#include "api.h"
#include "music.h"
#include "lang.h"
typedef uint32_t u32;
typedef uint16_t u16;
typedef uint8_t u8;
typedef int32_t Result;
typedef int FS_MediaType;
typedef unsigned FS_Archive;
enum {MEDIATYPE_SD=1,MEDIATYPE_GAME_CARD=2};
#define R_FAILED(r) ((Result)(r)<0)
#define R_SUCCEEDED(r) (!R_FAILED(r))
enum {KEY_A=1,KEY_B=2,KEY_START=8,KEY_DRIGHT=16,KEY_DLEFT=32,KEY_DUP=64,KEY_DDOWN=128,
 KEY_CPAD_RIGHT=1u<<28,KEY_CPAD_LEFT=1u<<29,KEY_CPAD_UP=1u<<30,KEY_CPAD_DOWN=1u<<31,
 KEY_RIGHT=KEY_DRIGHT|KEY_CPAD_RIGHT,KEY_LEFT=KEY_DLEFT|KEY_CPAD_LEFT,
 KEY_UP=KEY_DUP|KEY_CPAD_UP,KEY_DOWN=KEY_DDOWN|KEY_CPAD_DOWN,
 KEY_R=256,KEY_L=512,KEY_X=1024,KEY_Y=2048,KEY_TOUCH=1<<20};
typedef enum { MODULE_READY,MODULE_ABSENT,MODULE_INVALID,MODULE_MEMORY } ModuleStatus;
enum {top=0,bottom=1,GPU_RGB565=0,GPU_RGBA4=1};
extern bool hubLaunching;
#define C2D_Color32(r,g,b,a) ((u32)(r)|((u32)(g)<<8)|((u32)(b)<<16)|((u32)(a)<<24))
static const u32 white=C2D_Color32(247,249,255,255),muted=C2D_Color32(183,205,226,255),
 accent=C2D_Color32(255,195,86,255),focus=C2D_Color32(31,76,109,255),bg=C2D_Color32(13,26,45,255);
extern u32 request(u32 op,u32 a,u32 b,u32 c);
#define call(op,a,b,c) request(op,(u32)(a),(u32)(b),(u32)(c))
#define args(op,...) call(op,((u32[]){__VA_ARGS__}),0,0)
static inline void screen(int n){call(VM_SCREEN,n,0,0);}
static inline int measure(const char *s){return call(MEASURE,s,0,0);}
#define line(x,y,w,scale,color,s) args(VM_TEXT,x,y,w,color,(u32)(s))
#define C2D_DrawRectSolid(x,y,z,w,h,color) args(VM_BOX,x,y,w,h,color)
typedef struct {int handle,size;void *data;} C3D_Tex;
static inline bool C3D_TexInit(C3D_Tex *t,int w,int h,int fmt){
 t->size=w*h*2;t->data=malloc(t->size);if(!t->data)return false;
 t->handle=call(CREATE_TEXTURE,w,h,fmt);if(!t->handle){free(t->data);return false;}return true;
}
#define C3D_TexSetFilter(t,a,b) ((void)0)
#define C3D_TexFlush(t) call(UPLOAD,(t)->handle,(t)->data,(t)->size)
static inline void C3D_TexDelete(C3D_Tex *t){call(DROP,t->handle,0,0);free(t->data);}
#define sprite(t,x,y,w,h,u,v,scale100) args(VM_IMAGE,(t)->handle,x,y,w,h,u,v,scale100)
#define soundCue(s) call(CUE,s,0,0)
typedef struct {int px,py;} touchPosition;
#define hidTouchRead(t) call(VM_TOUCH,t,0,0)
#define aptSetSleepAllowed(x) call(VM_SLEEP,x,0,0)
#define aptSetChainloader(id,m) call(VM_LAUNCH,id,(id)>>32,m)
#define osGetTime() moduleClock()
static inline unsigned long long moduleClock(void){unsigned long long n;call(VM_CLOCK,&n,0,0);return n;}
typedef int DIR;
struct dirent {char d_name[1024];};
static inline struct dirent *readdir(DIR *dir){
 static struct dirent e;int r=call(DIR_NEXT,dir,e.d_name,sizeof e.d_name);
 if(r<0)errno=EIO;
 return r>0?&e:NULL;
}
#define opendir(p) ((DIR*)call(DIR_OPEN,p,0,0))
#define closedir(p) call(DIR_CLOSE,p,0,0)
static inline int moduleStat(const char *p,struct stat *s){
 int r=call(FILE_TYPE,p,0,0);s->st_mode=r==2?S_IFDIR:S_IFREG;return r?0:-1;
}
#define stat(p,s) moduleStat(p,s)
static inline int moduleMkdir(const char *p){
 int e=call(MAKE_DIR,p,0,0);if(e)errno=e;return e?-1:0;
}
#define mkdir(p,m) moduleMkdir(p)
static inline FILE *moduleOpen(const char *p,const char *mode){
 FILE *f=(FILE*)call(VM_OPEN,p,*mode=='w',0);if(!f)errno=ENOENT;return f;
}
#define fopen moduleOpen
#define fclose(f) ((int)call(VM_CLOSE,f,0,0))
#define fread(p,s,n,f) (call(VM_READ,f,p,(s)*(n))/(s))
#define fwrite(p,s,n,f) (call(VM_WRITE,f,p,(s)*(n))/(s))
#define fseek(f,p,m) ((int)call(VM_SEEK,f,p,m))
#undef ferror
#define ferror(f) call(IOERROR,f,0,0)
#undef fgetc
static inline int moduleGet(FILE *f){u8 c;return call(VM_READ,f,&c,1)?c:EOF;}
#define fgetc moduleGet
#define fgets(p,n,f) (call(READLINE,f,p,n)?(p):NULL)
#define memcpy(d,s,n) call(VM_COPY,d,s,n)
#define memmove(d,s,n) memcpy(d,s,n)
#define memset(d,v,n) call(VM_FILL,d,v,n)
#define memcmp(a,b,n) ((int)call(VM_COMPARE,a,b,n))
#define strcmp(a,b) ((int)call(STRING_COMPARE,a,b,0))
#define strlen(a) ((size_t)call(VM_LENGTH,a,0,0))
#define FSUSER_CloseArchive(a) call(SAVE_CLOSE,a,0,0)
static u32 moduleKeysHeld __attribute__((unused));
#define bindEditor(load,unload,open,update,draw) \
 __attribute__((section(".entry"))) int dispatch(int event,u32 down,u32 nav,u32 held){ \
 switch(event){case 0:return load();case 1:open();break;case 2:moduleKeysHeld=held;return update(down,nav);case 3:draw();break;case 4:unload();break;}return 0;}
