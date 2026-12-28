// Minimal read-only editor used to check module discovery and return.
#include "module.h"
static int load(void){return MODULE_READY;}
static void unload(void){}
static void start(void){}
static bool update(u32 down,u32 nav){
    (void)nav;
    return !(down&KEY_B);
}
static void draw(void){
    screen(top);
    line(16,20,360,1,white,"SEH1 example");
    screen(bottom);
    line(16,20,280,1,white,"B  Back");
}
bindEditor(load,unload,start,update,draw)
