// Native-size player badges. The data labels remain available for sorting and fallback.
static const unsigned char grades[]={
#include "grades.inc"
};
_Static_assert(LEN(grades)==LEN(defs),"grade count");
static C3D_Tex tags;
static bool tagsReady;
static void openTags(void){
    if(!C3D_TexInit(&tags,256,64,GPU_RGBA4))return;
    if(!readFile("sdmc:/3ds/SaveEditHub/modules/neppuu","tags.bin",tags.data,32768)){
        C3D_TexDelete(&tags);
        return;
    }
    C3D_TexSetFilter(&tags,GPU_NEAREST,GPU_NEAREST);
    C3D_TexFlush(&tags);
    tagsReady=true;
}
static void playerTags(int id,int x,int y,int width){
    if(id<0||id>=LEN(defs))return;
    const char *label=defs[id].label;
    int grade=grades[id];
    if(!tagsReady){
        static const char *const text[]={"？","1年","2年","3年","大人"};
        fmt(x,y,width,muted,"%s %s",label,text[grade]);
        return;
    }
    static const char *const parts[]={"FW","DF","GK","MF","風","林","火","山","無","男","女"};
    int slots[3]={-1,-1,-1};
    for(int i=0;i<LEN(parts);i++){
        if(strstr(label,parts[i]))slots[i<4?0:i<9?1:2]=i;
    }
    for(int i=0;i<3;i++){
        int k=slots[i];
        if(k<0)continue;
        int w=i?14:27,u=i?128+16*(k-4):32*k;
        if(width<w)break;
        sprite(&tags,x,y+1,w,14,u,0,100);
        x+=w+3;width-=w+3;
    }
    if(width>=27)sprite(&tags,x,y+1,27,14,grade*32,16,100);
}
static void rosterCaption(void){
    if(!total)return;
    EntryRow r=list[V.sel];
    int id=playerId(read32(row[r.key]+4));
    int room=id<0?302:tagsReady?202:171;
    txt(9,9,room,accent,r.name);
    int x=17+small(room,measure(r.name));
    playerTags(id,x,9,312-x);
}
