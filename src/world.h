#ifndef MEGA_WORLD_H
#define MEGA_WORLD_H
#include "voxel_chunks.h"
#include "blocks.h"
#include <stdbool.h>
enum { WORLD_SEA=22, MAX_EDITS=65536 };
typedef struct { VoxelCoord x,y,z; uint8_t id; } Edit;
typedef struct { VoxelWorld vox; Edit edits[MAX_EDITS]; int count; unsigned seed; } World;
int GroundHeight(const World *w,VoxelCoord x,VoxelCoord z);
/* Highest occupied voxel (including water) in a loaded column, or -1. */
int WorldSurface(World *w,VoxelCoord x,VoxelCoord z,bool *dry);
void GenerateChunk(VoxelChunk *c,void *context);
bool EditBlock(World *w,VoxelCoord x,VoxelCoord y,VoxelCoord z,uint8_t id);
bool SaveEdits(const World *w,const char *path);
bool LoadEdits(World *w,const char *path);
#endif
