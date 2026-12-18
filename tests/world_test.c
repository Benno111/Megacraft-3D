#include "world.h"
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
 remove("world-test.edits");VoxelWorldDestroy(&w->vox);free(w);return 0;
}
