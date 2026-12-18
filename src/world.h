#ifndef MEGA_WORLD_H
#define MEGA_WORLD_H
#include "voxel_chunks.h"
#include "blocks.h"
#include <stdbool.h>
enum { WORLD_SEA=22, MAX_EDITS=65536 };
typedef struct { int x,y,z; uint8_t id; } Edit;
typedef struct { VoxelWorld vox; Edit edits[MAX_EDITS]; int count; unsigned seed; } World;
int GroundHeight(const World *w,int x,int z);
void GenerateChunk(VoxelChunk *c,void *context);
bool EditBlock(World *w,int x,int y,int z,uint8_t id);
bool SaveEdits(const World *w,const char *path);
bool LoadEdits(World *w,const char *path);
#endif
