#include "world.h"
#include "water_handler.h"
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#if defined(MEGACRAFT_ANDROID)
extern FILE *android_fopen(const char *fileName, const char *mode);
#define fopen android_fopen
#endif
static uint32_t hash(uint32_t x,uint32_t z,uint32_t seed){
    uint32_t n=x*0x9e3779b9u^z*0x85ebca6bu^seed;
    n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;return n^(n>>16);
}
static float noise(const World*w,int x,int z,int scale){
    int gx=x/scale-(x%scale<0),gz=z/scale-(z%scale<0);
    float tx=(float)(x-gx*scale)/scale,tz=(float)(z-gz*scale)/scale;
    tx=tx*tx*(3-2*tx);tz=tz*tz*(3-2*tz);
    float a=(hash(gx,gz,w->seed)&65535)/65535.f,b=(hash(gx+1,gz,w->seed)&65535)/65535.f;
    float c=(hash(gx,gz+1,w->seed)&65535)/65535.f,d=(hash(gx+1,gz+1,w->seed)&65535)/65535.f;
    return (a+(b-a)*tx)*(1-tz)+(c+(d-c)*tx)*tz;
}
int GroundHeight(const World*w,int x,int z){return 15+(int)(noise(w,x,z,64)*16+noise(w,x,z,16)*5);}
static void cell(VoxelChunk*c,int x,int y,int z,uint8_t id){
    int64_t lx=(int64_t)x-(int64_t)c->cx*16,lz=(int64_t)z-(int64_t)c->cz*16;
    if(lx<0||lx>=16||lz<0||lz>=16||y<0||y>=VOXEL_HEIGHT)return;
    int i=VoxelIndex((int)lx,y,(int)lz);
    c->cells[i]=id;c->water[i]=id==WATER?VOXEL_WATER_SOURCE:0;
}
void GenerateChunk(VoxelChunk*c,void *context){
    World*w=context;int ox=c->cx*16,oz=c->cz*16;
    for(int z=oz;z<oz+16;z++)for(int x=ox;x<ox+16;x++){
        int h=GroundHeight(w,x,z);
        for(int y=0;y<=h;y++){
            uint8_t id=y==0?BASALT:y==h?(h<=WORLD_SEA+1?SAND:MOSS):y>=h-3?SOIL:STONE;
            if(id==STONE&&y<18&&hash(x,z,(unsigned)y^w->seed)%211<5)id=(uint8_t)(25+hash(x,z,y)%8);
            cell(c,x,y,z,id);
        }
        for(int y=h+1;y<=WORLD_SEA;y++)cell(c,x,y,z,WATER);
    }
    /* Include roots beyond each border so trees have no chunk seams. */
    for(int z=oz-2;z<oz+18;z++)for(int x=ox-2;x<ox+18;x++){
        int h=GroundHeight(w,x,z);
        if(h<=WORLD_SEA+2||hash(x,z,w->seed^831u)%229!=0)continue;
        if(abs(x)<3&&abs(z)<3)continue;
        for(int y=h+1;y<=h+4;y++)cell(c,x,y,z,WOOD);
        for(int dz=-2;dz<=2;dz++)for(int dx=-2;dx<=2;dx++)for(int y=h+3;y<=h+5;y++)
            if((abs(dx)+abs(dz)<4)&&(dx||dz||y>h+4)&&GroundHeight(w,x+dx,z+dz)<y)
                cell(c,x+dx,y,z+dz,LEAVES);
    }
    for(int i=0;i<w->count;i++){Edit e=w->edits[i];cell(c,e.x,e.y,e.z,e.id);}
}
int WorldSurface(World*w,int x,int z,bool*dry){
    if(dry)*dry=false;
    if(!VoxelLoaded(&w->vox,x,z))return -1;
    for(int y=VOXEL_HEIGHT-1;y>=0;y--){
        uint8_t id=VoxelGet(&w->vox,x,y,z);
        if(id!=AIR){if(dry)*dry=id!=WATER;return y;}
    }
    return -1;
}
bool EditBlock(World*w,int x,int y,int z,uint8_t id){
    if(y<=0||y>=VOXEL_HEIGHT||id>BLOCK_COUNT||!VoxelLoaded(&w->vox,x,z))return false;
    int i;
    for(i=0;i<w->count;i++)if(w->edits[i].x==x&&w->edits[i].y==y&&w->edits[i].z==z)break;
    if(i==w->count){if(i>=MAX_EDITS)return false;w->count++;}
    w->edits[i]=(Edit){x,y,z,id};
    return VoxelSet(&w->vox,x,y,z,id,id==WATER?VOXEL_WATER_SOURCE:0);
}
bool SaveEdits(const World*w,const char*path){
    FILE*f=fopen(path,"w");if(!f)return false;
    bool ok=fprintf(f,"MEGACRAFT1 %u %d\n",w->seed,w->count)>0;
    for(int i=0;i<w->count&&ok;i++){Edit e=w->edits[i];ok=fprintf(f,"%d %d %d %u\n",e.x,e.y,e.z,(unsigned)e.id)>0;}
    return fclose(f)==0&&ok;
}
bool LoadEdits(World*w,const char*path){
    FILE*f=fopen(path,"r");if(!f)return false;
    unsigned seed,id;int count;bool ok=fscanf(f,"MEGACRAFT1 %u %d",&seed,&count)==2&&count>=0&&count<=MAX_EDITS;
    for(int i=0;ok&&i<count;i++){
        Edit e;
        ok=fscanf(f,"%d %d %d %u",&e.x,&e.y,&e.z,&id)==4&&e.y>0&&e.y<VOXEL_HEIGHT&&id<=BLOCK_COUNT;
        if(ok){e.id=(uint8_t)id;w->edits[i]=e;}
    }
    fclose(f);
    if(ok){w->seed=seed;w->count=count;}return ok;
}
