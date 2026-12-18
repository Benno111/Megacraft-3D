#include "world.h"
#include "coordinates.h"
#include "water_handler.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(MEGACRAFT_ANDROID)
extern FILE *android_fopen(const char *fileName, const char *mode);
#define fopen android_fopen
#endif
const MapConfig mapConfigs[MAP_COUNT]={
    {"Classic","classic","Original rolling terrain",0,0,1,.43f,.04f},
    {"Diverse","diverse","Mixed climates, rivers and mountains",0,0,1,.43f,.045f},
    {"Highlands","highlands","Tall ranges, valleys and rivers",-.06f,.04f,1.55f,.34f,.038f},
    {"Plains","plains","Broad flat land and gentle rivers",.02f,.02f,.23f,.27f,.048f},
    {"Archipelago","islands","Wide oceans and scattered islands",.10f,.13f,.75f,.63f,.035f},
    {"Desert","desert","Hot dry dunes and rare waterways",.43f,-.45f,.65f,.24f,.025f},
    {"Frozen","frozen","Cold tundra and snow-covered peaks",-.48f,.05f,1.05f,.43f,.04f},
    {"Rainlands","rainlands","Wet forests, rivers and lowlands",.15f,.46f,.65f,.40f,.075f}
};
const char *const biomeNames[BIOME_COUNT]={"Ocean","River","Beach","Desert","Plains","Hills","Mountains","Forest","Snow","Tundra"};
void WorldSetOrigin(World*w,WideCoord x,WideCoord z,VoxelCoord*lx,VoxelCoord*lz){
    *lx=x.word[0]&15u;*lz=z.word[0]&15u;
    WideCoord ox=WideAdd(x,-*lx),oz=WideAdd(z,-*lz);
    if(!WideEqual(w->originX,ox)||!WideEqual(w->originZ,oz)){
        VoxelWorldDestroy(&w->vox);w->originX=ox;w->originZ=oz;
    }
}
static uint32_t hash(WideCoord x,WideCoord z,uint32_t seed){
    uint32_t hx=x.word[1]^((x.word[0]&0x80000000u)?UINT32_MAX:0);
    uint32_t hz=z.word[1]^((z.word[0]&0x80000000u)?UINT32_MAX:0);
    uint32_t n=x.word[0]*0x9e3779b9u^z.word[0]*0x85ebca6bu^seed;
    n^=hx*0xc2b2ae35u^hz*0x27d4eb2fu^WideHash(x)*0x94d049bbu^WideHash(z)*0x369dea0fu;
    n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;return n^(n>>16);
}
static uint32_t localHash(const World*w,VoxelCoord x,VoxelCoord z,uint32_t salt){
    return hash(WideAdd(w->originX,x),WideAdd(w->originZ,z),salt);
}
static float unitHash(WideCoord x,WideCoord z,uint32_t seed){return (hash(x,z,seed)&65535u)/65535.f;}
static float noise(WideCoord x,WideCoord z,unsigned shift,uint32_t seed){
    uint32_t mask=(1u<<shift)-1;
    float tx=(float)(x.word[0]&mask)/(1u<<shift),tz=(float)(z.word[0]&mask)/(1u<<shift);
    tx=tx*tx*(3-2*tx);tz=tz*tz*(3-2*tz);
    WideCoord gx=WideShift(x,shift),gz=WideShift(z,shift),nx=WideAdd(gx,1),nz=WideAdd(gz,1);
    float a=unitHash(gx,gz,seed),b=unitHash(nx,gz,seed),c=unitHash(gx,nz,seed),d=unitHash(nx,nz,seed);
    return (a+(b-a)*tx)*(1-tz)+(c+(d-c)*tx)*tz;
}
static float clamp(float x,float a,float b){return x<a?a:x>b?b:x;}
static float smooth(float a,float b,float x){float t=clamp((x-a)/(b-a),0,1);return t*t*(3-2*t);}
Terrain WorldTerrain(const World*w,VoxelCoord x,VoxelCoord z){
    WideCoord gx=WideAdd(w->originX,x),gz=WideAdd(w->originZ,z);
    unsigned seed=w->seed;
    if(w->preset==MAP_CLASSIC){
        int h=15+(int)(noise(gx,gz,6,seed)*16+noise(gx,gz,4,seed)*5);
        return (Terrain){h,.5f,.5f,h<=WORLD_SEA?BIOME_OCEAN:h<=WORLD_SEA+1?BIOME_BEACH:BIOME_HILLS,
            h<=WORLD_SEA+1?SAND:MOSS,SOIL,h>WORLD_SEA+2?229u:0u};
    }
    const MapConfig*c=&mapConfigs[w->preset];
    float heat=clamp(.65f*noise(gx,gz,11,seed^0x75bcd15u)+.35f*noise(gx,gz,8,seed^0x7f4a7c15u)+c->heat,0,1);
    float wet=clamp(.7f*noise(gx,gz,10,seed^0x96a3d2u)+.3f*noise(gx,gz,7,seed^0xba31u)+c->moisture,0,1);
    float continent=.72f*noise(gx,gz,9,seed^0xe48au)+.28f*noise(gx,gz,7,seed^0x5ca1u);
    float ridge=noise(gx,gz,8,seed^0x5413u);
    float land=smooth(c->ocean-.05f,c->ocean+.13f,continent);
    float hills=(noise(gx,gz,5,seed^0x1183u)-.5f)*8*c->relief*land;
    float peaks=smooth(.53f,.88f,ridge)*land*c->relief*26;
    float h= WORLD_SEA+(continent-c->ocean)*(continent<c->ocean?32:17*clamp(c->relief,.18f,1.f))+hills+peaks;
    float river=fabsf(noise(gx,gz,8,seed^0xa993u)-.5f);
    float channel=(1-smooth(c->river*.4f,c->river,river))*smooth(c->ocean,c->ocean+.07f,continent);
    if(h<WORLD_SEA+15)h=h+(WORLD_SEA-2-h)*channel;
    int height=(int)clamp(h,3,VOXEL_HEIGHT-7);
    heat=clamp(heat-fmaxf(0,height-32)*.012f,0,1);
    Terrain t={height,heat,wet,BIOME_PLAINS,MOSS,SOIL,0};
    if(height<=WORLD_SEA){
        t.biome=channel>.5f&&continent>c->ocean?BIOME_RIVER:BIOME_OCEAN;
        t.surface=t.biome==BIOME_RIVER?101:SAND;t.under=SAND;
    }else if(height<=WORLD_SEA+1){t.biome=BIOME_BEACH;t.surface=SAND;t.under=SAND;}
    else if(heat<.19f){t.biome=BIOME_SNOW;t.surface=104;t.under=3;}
    else if(height>=42){t.biome=BIOME_MOUNTAINS;t.surface=heat<.34f?104:3;t.under=3;}
    else if(heat<.32f){t.biome=BIOME_TUNDRA;t.surface=100;t.under=SOIL;t.treeRate=900;}
    else if(heat>.64f&&wet<.38f){t.biome=BIOME_DESERT;t.surface=SAND;t.under=14;}
    else if(wet>.60f){t.biome=BIOME_FOREST;t.treeRate=70;}
    else if(height>WORLD_SEA+7&&c->relief>.45f){t.biome=BIOME_HILLS;t.treeRate=230;}
    else {t.biome=BIOME_PLAINS;t.treeRate=450;}
    return t;
}
int GroundHeight(const World*w,VoxelCoord x,VoxelCoord z){return WorldTerrain(w,x,z).height;}
static void cell(VoxelChunk*c,VoxelCoord x,VoxelCoord y,VoxelCoord z,uint8_t id){
    if(VoxelChunkCoord(x)!=c->cx||VoxelChunkCoord(z)!=c->cz||y<0||y>=VOXEL_HEIGHT)return;
    int i=VoxelIndex((int)(x-c->cx*16),(int)y,(int)(z-c->cz*16));
    c->cells[i]=id;c->water[i]=id==WATER?VOXEL_WATER_SOURCE:0;
}
static bool nearOrigin(const World*w,VoxelCoord x,VoxelCoord z){
    int64_t gx,gz;
    return WideIsInt64(WideAdd(w->originX,x),&gx)&&WideIsInt64(WideAdd(w->originZ,z),&gz)&&gx>-3&&gx<3&&gz>-3&&gz<3;
}
void GenerateChunk(VoxelChunk*c,void *context){
    World*w=context;VoxelCoord ox=c->cx*16,oz=c->cz*16;
    Terrain map[20][20]; /* The fringe keeps tree roots consistent across chunks. */
    for(int z=0;z<20;z++)for(int x=0;x<20;x++)map[z][x]=WorldTerrain(w,ox+x-2,oz+z-2);
    for(int lz=0;lz<16;lz++)for(int lx=0;lx<16;lx++){
        VoxelCoord x=ox+lx,z=oz+lz;Terrain t=map[lz+2][lx+2];int h=t.height;
        for(int y=0;y<=h;y++){
            uint8_t id=y==0?BASALT:y==h?t.surface:y>=h-3?t.under:STONE;
            if(id==STONE&&y<18&&localHash(w,x,z,(unsigned)y^w->seed)%211<5)id=(uint8_t)(25+localHash(w,x,z,y)%8);
            cell(c,x,y,z,id);
        }
        for(int y=h+1;y<=WORLD_SEA;y++)cell(c,x,y,z,WATER);
    }
    for(int lz=0;lz<20;lz++)for(int lx=0;lx<20;lx++){
        VoxelCoord x=ox+lx-2,z=oz+lz-2;Terrain t=map[lz][lx];int h=t.height;
        if(!t.treeRate||h<=WORLD_SEA+2||localHash(w,x,z,w->seed^831u)%t.treeRate||nearOrigin(w,x,z))continue;
        for(int y=h+1;y<=h+4;y++)cell(c,x,y,z,WOOD);
        for(int dz=-2;dz<=2;dz++)for(int dx=-2;dx<=2;dx++)for(int y=h+3;y<=h+5;y++)
            if((abs(dx)+abs(dz)<4)&&(dx||dz||y>h+4)&&GroundHeight(w,x+dx,z+dz)<y)
                cell(c,x+dx,y,z+dz,LEAVES);
    }
    WideCoord cx=WideShift(WideAdd(w->originX,ox),4),cz=WideShift(WideAdd(w->originZ,oz),4);
    for(int i=0;i<w->count;i++){
        const Edit *e=&w->edits[i];
        if(WideEqual(e->cx,cx)&&WideEqual(e->cz,cz))cell(c,ox+e->x,e->y,oz+e->z,e->id);
    }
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
    WideCoord gx=WideAdd(w->originX,x),gz=WideAdd(w->originZ,z);
    Edit e={WideShift(gx,4),WideShift(gz,4),gx.word[0]&15u,(uint8_t)y,gz.word[0]&15u,id};
    int i;
    for(i=0;i<w->count;i++){
        Edit *old=&w->edits[i];
        if(old->x==e.x&&old->y==e.y&&old->z==e.z&&WideEqual(old->cx,e.cx)&&WideEqual(old->cz,e.cz))break;
    }
    if(i==w->count){if(i>=MAX_EDITS)return false;w->count++;}
    w->edits[i]=e;
    return VoxelSet(&w->vox,x,y,z,id,id==WATER?VOXEL_WATER_SOURCE:0);
}
bool SaveEdits(const World*w,const char*path){
    FILE*f=fopen(path,"w");if(!f)return false;
    bool ok=fprintf(f,"MEGACRAFT3 %u %d %d\n",w->seed,w->count,(int)w->preset)>0;
    for(int i=0;i<w->count&&ok;i++){
        const Edit*e=&w->edits[i];char x[WIDE_TEXT],z[WIDE_TEXT];
        WideFormat(e->cx,x);WideFormat(e->cz,z);
        ok=fprintf(f,"%s %s %u %u %u %u\n",x,z,(unsigned)e->x,(unsigned)e->y,(unsigned)e->z,(unsigned)e->id)>0;
    }
    return fclose(f)==0&&ok;
}
bool LoadEdits(World*w,const char*path){
    FILE*f=fopen(path,"r");if(!f)return false;
    unsigned seed;int count;char magic[16];int preset=MAP_CLASSIC;
    bool ok=fscanf(f,"%15s %u %d",magic,&seed,&count)==3&&count>=0&&count<=MAX_EDITS;
    bool modern=ok&&!strcmp(magic,"MEGACRAFT3");
    if(modern)ok=fscanf(f,"%d",&preset)==1&&preset>=0&&preset<MAP_COUNT;
    else ok=ok&&(!strcmp(magic,"MEGACRAFT1")||!strcmp(magic,"MEGACRAFT2"));
    Edit *edits=ok&&count?malloc((size_t)count*sizeof *edits):NULL;
    if(ok&&count&&!edits)ok=false;
    for(int i=0;ok&&i<count;i++){
        Edit e={0};char x[WIDE_TEXT],z[WIDE_TEXT];int lx,y,lz,id;
        if(modern){
            ok=fscanf(f,"%335s %335s %d %d %d %d",x,z,&lx,&y,&lz,&id)==6&&
                WideParseBlock(x,&e.cx)&&WideParseBlock(z,&e.cz)&&lx>=0&&lx<16&&lz>=0&&lz<16;
        }else{
            WideCoord gx,gz;
            ok=fscanf(f,"%335s %d %335s %d",x,&y,z,&id)==4&&WideParseBlock(x,&gx)&&WideParseBlock(z,&gz);
            if(ok){e.cx=WideShift(gx,4);e.cz=WideShift(gz,4);lx=gx.word[0]&15u;lz=gz.word[0]&15u;}
        }
        ok=ok&&y>0&&y<VOXEL_HEIGHT&&id>=0&&id<=BLOCK_COUNT;
        if(ok){e.x=(uint8_t)lx;e.y=(uint8_t)y;e.z=(uint8_t)lz;e.id=(uint8_t)id;edits[i]=e;}
    }
    fclose(f);
    if(ok){if(count)memcpy(w->edits,edits,(size_t)count*sizeof *edits);w->seed=seed;w->count=count;w->preset=(MapPreset)preset;}
    free(edits);return ok;
}
