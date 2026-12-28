// Run the hub's actual discovery loop with mock directory and file services.
#include "../sdk/module.h"
#include "../../SaveEditHub/source/discovery.inc"
// Exercise confirmation and directory boundaries with in-memory file operations.
static bool confirming,deleteSelected,loadError;
static const char *menuNotice;
static struct {bool active;} camera;
enum {QR_WAIT,QR_URL};
static int qrState,qrPage,qrPages;
static struct {char url[1024];} scanner;
static bool openCamera(void){return false;}
static void closeCamera(void){}
static bool updateCamera(void){return false;}
static bool startEditor(int i){(void)i;return false;}
static bool hit(u32 k,int x,int y,int width){(void)k;(void)x;(void)y;(void)width;return false;}
static int deleted,opened,step;
static DIR *mockDir(const char *p){
    if(strcmp(p,MODULE_DIR "/neppuu"))return NULL;
    opened++;step=0;return &opened;
}
static struct dirent *mockNext(void){
    static struct dirent e;
    if(step++)return NULL;
    strcpy(e.d_name,"neppuu.seh");return &e;
}
static int mockDelete(const char *p,const char *expected){
    if(strcmp(p,expected))return -1;
    deleted++;return 0;
}
#undef opendir
#undef readdir
#undef closedir
#define opendir(p) mockDir(p)
#define readdir(d) mockNext()
#define closedir(d) ((void)0)
#define unlink(p) mockDelete(p,MODULE_DIR "/neppuu/neppuu.seh")
#define rmdir(p) mockDelete(p,MODULE_DIR "/neppuu")
#define MOCK_UPDATES
static struct {bool offer,fresh;char status[32],folder[192];} up;
static const char *checkUpdate(int *index,const char *url){(void)index;(void)url;return "no_url";}
static const char *installUpdate(const Entry *e){(void)e;return "update_error";}
#include "../../SaveEditHub/source/module_actions.inc"
__attribute__((section(".entry"))) int dispatch(void){
    loadEditors();
    if(available!=2)return 1;
    if(strcmp(library[0].path,MODULE_DIR "/neppuu/neppuu.seh"))return 2;
    if(strcmp(library[1].path,MODULE_DIR "/example/example.seh"))return 3;
    int index=0;bool active=false;
    if(strcmp(library[0].h.release,"0.1.1")||strlen(library[0].h.built)!=10)return 4;
    manageLibrary(KEY_Y,0,&index,&active);
    if(!confirming||deleteSelected||deleted)return 5;
    manageLibrary(KEY_A,0,&index,&active);
    if(confirming||deleted||opened)return 6;
    manageLibrary(KEY_Y,0,&index,&active);
    manageLibrary(KEY_LEFT,0,&index,&active);
    manageLibrary(KEY_B,0,&index,&active);
    if(confirming||deleted||opened)return 7;
    if(safeName("..")||safeName("../other")||safeName("sdmc:"))return 8;
    manageLibrary(KEY_Y,0,&index,&active);
    manageLibrary(KEY_LEFT,0,&index,&active);
    manageLibrary(KEY_A,0,&index,&active);
    if(confirming||deleted!=2||opened!=2||strcmp(menuNotice,"removed"))return 9;
    return 0;
}
