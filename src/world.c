#include "world.h"
#include "coordinates.h"
#include <string.h>
#include "water_handler.h"
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#if defined(MEGACRAFT_ANDROID)
extern FILE *android_fopen(const char *fileName, const char *mode);
#define fopen android_fopen
#endif
static uint32_t hash(VoxelCoord x,VoxelCoord z,uint32_t seed){
    uint32_t n=(uint32_t)x*0x9e3779b9u^(uint32_t)z*0x85ebca6bu^seed;
    /* Preserve terrain inside the old signed 32-bit range while mixing all
       coordinate bits in the expanded world. */
    uint32_t hx=(uint32_t)((uint64_t)x>>32)^(((uint32_t)x&0x80000000u)?UINT32_MAX:0);
    uint32_t hz=(uint32_t)((uint64_t)z>>32)^(((uint32_t)z&0x80000000u)?UINT32_MAX:0);
    n^=hx*0xc2b2ae35u^hz*0x27d4eb2fu;
    n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;return n^(n>>16);
}
static float noise(const World*w,VoxelCoord x,VoxelCoord z,int scale){
    VoxelCoord gx=x/scale-(x%scale<0),gz=z/scale-(z%scale<0);
    int rx=(int)(x%scale),rz=(int)(z%scale);
    float tx=(float)(rx<0?rx+scale:rx)/scale,tz=(float)(rz<0?rz+scale:rz)/scale;
    tx=tx*tx*(3-2*tx);tz=tz*tz*(3-2*tz);
    float a=(hash(gx,gz,w->seed)&65535)/65535.f,b=(hash(gx+1,gz,w->seed)&65535)/65535.f;
    float c=(hash(gx,gz+1,w->seed)&65535)/65535.f,d=(hash(gx+1,gz+1,w->seed)&65535)/65535.f;
    return (a+(b-a)*tx)*(1-tz)+(c+(d-c)*tx)*tz;
}
int GroundHeight(const World*w,VoxelCoord x,VoxelCoord z){return 15+(int)(noise(w,x,z,64)*16+noise(w,x,z,16)*5);}
static void cell(VoxelChunk*c,VoxelCoord x,VoxelCoord y,VoxelCoord z,uint8_t id){
    if(VoxelChunkCoord(x)!=c->cx||VoxelChunkCoord(z)!=c->cz||y<0||y>=VOXEL_HEIGHT)return;
    int i=VoxelIndex((int)(x-c->cx*16),(int)y,(int)(z-c->cz*16));
    c->cells[i]=id;c->water[i]=id==WATER?VOXEL_WATER_SOURCE:0;
}
void GenerateChunk(VoxelChunk*c,void *context){
    World*w=context;VoxelCoord ox=c->cx*16,oz=c->cz*16;
    for(VoxelCoord z=oz;z<oz+16;z++)for(VoxelCoord x=ox;x<ox+16;x++){
        int h=GroundHeight(w,x,z);
        for(int y=0;y<=h;y++){
            uint8_t id=y==0?BASALT:y==h?(h<=WORLD_SEA+1?SAND:MOSS):y>=h-3?SOIL:STONE;
            if(id==STONE&&y<18&&hash(x,z,(unsigned)y^w->seed)%211<5)id=(uint8_t)(25+hash(x,z,y)%8);
            cell(c,x,y,z,id);
        }
        for(int y=h+1;y<=WORLD_SEA;y++)cell(c,x,y,z,WATER);
    }
    /* Include roots beyond each border so trees have no chunk seams. */
    for(VoxelCoord z=oz-2;z<oz+18;z++)for(VoxelCoord x=ox-2;x<ox+18;x++){
        int h=GroundHeight(w,x,z);
        if(h<=WORLD_SEA+2||hash(x,z,w->seed^831u)%229!=0)continue;
        if(x>-3&&x<3&&z>-3&&z<3)continue;
        for(int y=h+1;y<=h+4;y++)cell(c,x,y,z,WOOD);
        for(int dz=-2;dz<=2;dz++)for(int dx=-2;dx<=2;dx++)for(int y=h+3;y<=h+5;y++)
            if((abs(dx)+abs(dz)<4)&&(dx||dz||y>h+4)&&GroundHeight(w,x+dx,z+dz)<y)
                cell(c,x+dx,y,z+dz,LEAVES);
    }
    for(int i=0;i<w->count;i++){Edit e=w->edits[i];cell(c,e.x,e.y,e.z,e.id);}
}
int WorldSurface(World*w,VoxelCoord x,VoxelCoord z,bool*dry){
    if(dry)*dry=false;
    if(!VoxelLoaded(&w->vox,x,z))return -1;
    for(int y=VOXEL_HEIGHT-1;y>=0;y--){
        uint8_t id=VoxelGet(&w->vox,x,y,z);
        if(id!=AIR){if(dry)*dry=id!=WATER;return y;}
    }
    return -1;
}
bool EditBlock(World*w,VoxelCoord x,VoxelCoord y,VoxelCoord z,uint8_t id){
    if(y<=0||y>=VOXEL_HEIGHT||id>BLOCK_COUNT||!VoxelLoaded(&w->vox,x,z))return false;
    int i;
    for(i=0;i<w->count;i++)if(w->edits[i].x==x&&w->edits[i].y==y&&w->edits[i].z==z)break;
    if(i==w->count){if(i>=MAX_EDITS)return false;w->count++;}
    w->edits[i]=(Edit){x,y,z,id};
    return VoxelSet(&w->vox,x,y,z,id,id==WATER?VOXEL_WATER_SOURCE:0);
}
bool SaveEdits(const World*w,const char*path){
    FILE*f=fopen(path,"w");if(!f)return false;
    bool ok=fprintf(f,"MEGACRAFT2 %u %d\n",w->seed,w->count)>0;
    for(int i=0;i<w->count&&ok;i++){Edit e=w->edits[i];ok=fprintf(f,"%" PRId64 " %" PRId64 " %" PRId64 " %u\n",e.x,e.y,e.z,(unsigned)e.id)>0;}
    return fclose(f)==0&&ok;
}
bool LoadEdits(World*w,const char*path){
    FILE*f=fopen(path,"r");if(!f)return false;
    unsigned seed,id;int count;char magic[16];bool ok=fscanf(f,"%15s %u %d",magic,&seed,&count)==3&&
        (!strcmp(magic,"MEGACRAFT1")||!strcmp(magic,"MEGACRAFT2"))&&count>=0&&count<=MAX_EDITS;
    for(int i=0;ok&&i<count;i++){
        Edit e;
        char x[24],y[24],z[24],block[24];VoxelCoord bid;
        ok=fscanf(f,"%23s %23s %23s %23s",x,y,z,block)==4&&
            ParseInt64(x,&e.x)&&ParseInt64(y,&e.y)&&ParseInt64(z,&e.z)&&ParseInt64(block,&bid)&&
            e.y>0&&e.y<VOXEL_HEIGHT&&bid>=0&&bid<=BLOCK_COUNT;
        id=ok?(unsigned)bid:0;
        if(ok){e.id=(uint8_t)id;w->edits[i]=e;}
    }
    fclose(f);
    if(ok){w->seed=seed;w->count=count;}return ok;
}
