#include "world.h"
#include "player_rules.h"
#include "coordinates.h"
#include "water_handler.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
int main(void){
 World *w=calloc(1,sizeof *w);assert(w);w->seed=1294;
 VoxelWorldInit(&w->vox,GenerateChunk,0,w);
 VoxelWorldStream(&w->vox,-1,0,1);
 uint8_t original=VoxelGet(&w->vox,-1,5,0);
 assert(original!=0);assert(EditBlock(w,-1,5,0,128));
 VoxelWorldStream(&w->vox,1000,1000,1);
 VoxelWorldStream(&w->vox,-1,0,1);
 assert(VoxelGet(&w->vox,-1,5,0)==128);
 assert(!EditBlock(w,-1,0,0,AIR));
 assert(SaveEdits(w,"world-test.edits"));w->count=0;
 assert(LoadEdits(w,"world-test.edits"));assert(w->count==1);
 FILE*f=fopen("world-test.edits","w");assert(f);fputs("MEGACRAFT1 1294 1\n-1 5 0 128\n",f);fclose(f);
 assert(LoadEdits(w,"world-test.edits")&&w->count==1);
 bool dry=false;
 assert(WorldSurface(w,1000,1000,&dry)==-1&&!dry);
 VoxelWorldStream(&w->vox,-300,900,2);
 assert(EditBlock(w,-300,63,900,STONE));
 assert(WorldSurface(w,-300,900,&dry)==63&&dry);
 assert(EditBlock(w,-300,63,900,WATER));
 assert(WorldSurface(w,-300,900,&dry)==63&&!dry);
 /* Opposite ends of the coordinate space must stream directly, preserve
    edits, and avoid overflowing chunk-local offsets. */
 VoxelCoord farX=WORLD_COORD_MAX,farZ=WORLD_COORD_MIN;
 /* Well above the precision range of double, nearby voxels remain distinct. */
 VoxelCoord huge=INT64_C(9007199254740993);
 VoxelWorldStream(&w->vox,huge,-huge,2);
 assert(EditBlock(w,huge,63,-huge,STONE));
 assert(EditBlock(w,huge+1,63,-huge,LEAVES));
 assert(VoxelGet(&w->vox,huge,63,-huge)==STONE);
 assert(VoxelGet(&w->vox,huge+1,63,-huge)==LEAVES);
 VoxelWorldStream(&w->vox,farX,farZ,2);
 assert(WorldSurface(w,farX,farZ,&dry)>=0);
 assert(EditBlock(w,farX,63,farZ,STONE));
 VoxelWaterStep(&w->vox,WATER,farX,farZ,8);
 VoxelWorldStream(&w->vox,farZ,farX,2);
 assert(WorldSurface(w,farZ,farX,&dry)>=0);
 assert(EditBlock(w,farZ,63,farX,LEAVES));
 VoxelWorldStream(&w->vox,farX,farZ,2);
 assert(VoxelGet(&w->vox,farX,63,farZ)==STONE);
 assert(SaveEdits(w,"world-test.edits"));w->count=0;
 assert(LoadEdits(w,"world-test.edits"));
 VoxelWorldStream(&w->vox,farZ,farX,2);
 assert(VoxelGet(&w->vox,farZ,63,farX)==LEAVES);
 float vy=3;
 assert(ApplyWaterExitBoost(true,false,true,22.f,22.1f,&vy)&&vy==9);
 assert(!ApplyWaterExitBoost(false,false,true,22.1f,22.2f,&vy)&&vy==9);
 vy=3;
 assert(!ApplyWaterExitBoost(true,true,true,22.f,22.1f,&vy)&&vy==3);
 assert(!ApplyWaterExitBoost(true,false,false,22.f,22.1f,&vy)&&vy==3);
 assert(!ApplyWaterExitBoost(true,false,true,22.f,22.f,&vy)&&vy==3);
 remove("world-test.edits");VoxelWorldDestroy(&w->vox);free(w);return 0;
}
