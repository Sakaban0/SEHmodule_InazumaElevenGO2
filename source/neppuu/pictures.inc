// Optional, indexed SD companion. Read just one compressed portrait per selection.
typedef struct {word kind,id,offset,size;} PictureEntry;
static FILE *pictures;
static PictureEntry *pictureIndex;
static word pictureCount,lastKind,lastId;
static C3D_Tex picture;
static bool textureReady,hasPicture;

static void closePictures(void){
    if(pictures)fclose(pictures);
    if(textureReady)C3D_TexDelete(&picture);
    free(pictureIndex);pictureIndex=NULL;pictures=NULL;pictureCount=lastId=0;
    textureReady=hasPicture=false;
}
static void openPictures(void){
    pictures=fopen("sdmc:/3ds/SaveEditHub/modules/neppuu/neppuu.shp","rb");
    if(!pictures)return;
    word tag;
    if(fread(&tag,4,1,pictures)!=1||tag!=0x31504853||
       fread(&pictureCount,4,1,pictures)!=1||!pictureCount||pictureCount>4484)goto fail;
    pictureIndex=malloc(pictureCount*sizeof *pictureIndex);
    if(!pictureIndex||fread(pictureIndex,sizeof *pictureIndex,pictureCount,pictures)!=pictureCount)goto fail;
    if(!C3D_TexInit(&picture,128,128,GPU_RGBA4))goto fail;
    textureReady=true;
    C3D_TexSetFilter(&picture,GPU_NEAREST,GPU_NEAREST);
    return;
fail:
    closePictures();
}
static bool unpackPixels(const byte *buf,int n,u16 *dst){
    int pos=0,pixel=0;
    while(pos<n){
        int h=buf[pos++],count=(h&127)+1;
        if(pixel+count>96*96||pos+((h&128)?2:count*2)>n)return false;
        for(int i=0;i<count;i++,pixel++){
            // The source has twelve 8x8 tiles per row, GPU texture has sixteen.
            dst[pixel+pixel/(96*8)*256]=(u16)(buf[pos]|(buf[pos+1]<<8));
            if(!(h&128))pos+=2;
        }
        if(h&128)pos+=2;
    }
    return pixel==96*96;
}
static bool loadPicture(word kind,word id){
    if(!textureReady||!id){hasPicture=false;lastId=0;return false;}
    if(lastKind==kind&&lastId==id)return hasPicture;
    lastKind=kind;lastId=id;hasPicture=false;
    word lo=0,hi=pictureCount;
    while(lo<hi){
        word mid=(lo+hi)/2;
        const PictureEntry *e=pictureIndex+mid;
        if(e->kind<kind||(e->kind==kind&&e->id<id))lo=mid+1;else hi=mid;
    }
    if(lo==pictureCount)return false;
    const PictureEntry *e=pictureIndex+lo;
    if(e->kind!=kind||e->id!=id||e->offset>0x7fffffffu||!e->size||e->size>96*96*3)return false;
    byte *buf=malloc(e->size);
    if(!buf)return false;
    hasPicture=!fseek(pictures,(long)e->offset,SEEK_SET)&&fread(buf,1,e->size,pictures)==e->size
        &&unpackPixels(buf,e->size,(u16*)picture.data);
    free(buf);
    if(hasPicture)C3D_TexFlush(&picture);
    return hasPicture;
}
static bool preview(word kind,word id,int x,int y){
    if(!loadPicture(kind,id))return false;
    sprite(&picture,x,y,96,96,0,0,100);
    return true;
}
