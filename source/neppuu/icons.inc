// One SD read per editor session. The two textures are shared by all visible rows.
typedef struct { word id,slot; } IconRef;
static IconRef *iconRefs;
static word iconCount;
static C3D_Tex itemSheets[2];
static int allocatedSheets;

static word emblemIDs[218];
static C3D_Tex emblems;
static bool emblemsReady,emblemsTried;
static void openEmblems(void){
    if(emblemsTried)return;
    emblemsTried=true;
    FILE *f=fopen("sdmc:/3ds/SaveEditHub/modules/neppuu/emblems.bin","rb");
    if(!f)return;
    if(fread(emblemIDs,1,sizeof emblemIDs,f)==sizeof emblemIDs&&C3D_TexInit(&emblems,1024,512,GPU_RGBA4)){
        if(fread(emblems.data,1,1024*512*2,f)==1024*512*2){
            C3D_TexFlush(&emblems);
            free(emblems.data);emblems.data=NULL;
            emblemsReady=true;
        }else C3D_TexDelete(&emblems);
    }
    fclose(f);
}
static void closeIcons(void){
    if(emblemsReady)C3D_TexDelete(&emblems);
    emblemsReady=emblemsTried=false;
    while(allocatedSheets)C3D_TexDelete(&itemSheets[--allocatedSheets]);
    free(iconRefs);iconRefs=NULL;iconCount=0;
}
static void openIcons(void){
    FILE *file=fopen("sdmc:/3ds/SaveEditHub/modules/neppuu/icons.bin","rb");
    if(!file)return;
    word header[2];
    if(fread(header,sizeof header,1,file)!=1||header[0]!=0x31494853u||
       !header[1]||header[1]>LEN(itemDB))goto fail;
    iconCount=header[1];
    iconRefs=malloc(iconCount*sizeof *iconRefs);
    if(!iconRefs||fread(iconRefs,sizeof *iconRefs,iconCount,file)!=iconCount)goto fail;
    for(word i=0;i<iconCount;i++){
        if(!iconRefs[i].id||iconRefs[i].slot>=441+105||
           (i&&iconRefs[i-1].id>=iconRefs[i].id))goto fail;
    }
    for(int i=0;i<2;i++){
        int height=i?128:512;
        C3D_Tex *tex=itemSheets+i;
        if(!C3D_TexInit(tex,512,height,GPU_RGBA4))goto fail;
        allocatedSheets++;
        if(fread(tex->data,512*height*2,1,file)!=1)goto fail;
        C3D_TexSetFilter(tex,GPU_NEAREST,GPU_NEAREST);
        C3D_TexFlush(tex);
    }
    if(fgetc(file)!=EOF||ferror(file))goto fail;
    fclose(file);
    return;
fail:
    fclose(file);
    closeIcons();
}
static bool drawItemIcon(word id,int x,int y,int scale){
    if(emblemsReady){
        int l=0,h=LEN(emblemIDs);
        while(l<h){int i=(l+h)/2;if(emblemIDs[i]<id)l=i+1;else h=i;}
        if(l<LEN(emblemIDs)&&emblemIDs[l]==id){
            sprite(&emblems,x,y,40,40,l%25*40,l/25*40,scale*60);
            return true;
        }
    }
    word lo=0,hi=iconCount;
    while(lo<hi){
        word mid=(lo+hi)/2;
        if(iconRefs[mid].id<id)lo=mid+1;else hi=mid;
    }
    if(lo==iconCount||iconRefs[lo].id!=id)return false;
    int slot=iconRefs[lo].slot,page=slot>=441;
    if(page)slot-=441;
    int u=slot%21*24,v=slot/21*24;
    sprite(itemSheets+page,x,y,24,24,u,v,scale*100);
    return true;
}
