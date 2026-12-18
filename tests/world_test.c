#include "world.h"
#include "player_rules.h"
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
 bool dry=false;
 assert(WorldSurface(w,1000,1000,&dry)==-1&&!dry);
 VoxelWorldStream(&w->vox,-300,900,2);
 assert(EditBlock(w,-300,63,900,STONE));
 assert(WorldSurface(w,-300,900,&dry)==63&&dry);
 assert(EditBlock(w,-300,63,900,WATER));
 assert(WorldSurface(w,-300,900,&dry)==63&&!dry);
 float vy=3;
 assert(ApplyWaterExitBoost(true,false,true,22.f,22.1f,&vy)&&vy==9);
 assert(!ApplyWaterExitBoost(false,false,true,22.1f,22.2f,&vy)&&vy==9);
 vy=3;
 assert(!ApplyWaterExitBoost(true,true,true,22.f,22.1f,&vy)&&vy==3);
 assert(!ApplyWaterExitBoost(true,false,false,22.f,22.1f,&vy)&&vy==3);
 assert(!ApplyWaterExitBoost(true,false,true,22.f,22.f,&vy)&&vy==3);
 remove("world-test.edits");VoxelWorldDestroy(&w->vox);free(w);return 0;
}
