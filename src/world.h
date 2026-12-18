#ifndef MEGA_WORLD_H
#define MEGA_WORLD_H
#include "voxel_chunks.h"
#include "blocks.h"
#include "wide_coord.h"
#include <stdbool.h>
enum { WORLD_SEA=22, MAX_EDITS=65536 };
typedef enum { MAP_CLASSIC, MAP_DIVERSE, MAP_HIGHLANDS, MAP_PLAINS, MAP_ISLANDS, MAP_DESERT, MAP_FROZEN, MAP_WET, MAP_COUNT } MapPreset;
typedef enum { BIOME_OCEAN, BIOME_RIVER, BIOME_BEACH, BIOME_DESERT, BIOME_PLAINS, BIOME_HILLS, BIOME_MOUNTAINS, BIOME_FOREST, BIOME_SNOW, BIOME_TUNDRA, BIOME_COUNT } Biome;
typedef struct { const char *name,*file,*description; float heat,moisture,relief,ocean,river; } MapConfig;
extern const MapConfig mapConfigs[MAP_COUNT];
extern const char *const biomeNames[BIOME_COUNT];
typedef struct { int height; float heat,moisture; Biome biome; uint8_t surface,under; unsigned treeRate; } Terrain;
typedef struct { WideCoord cx,cz; uint8_t x,y,z,id; } Edit;
typedef struct { VoxelWorld vox; Edit edits[MAX_EDITS]; int count; unsigned seed; MapPreset preset; WideCoord originX,originZ; } World;
/* Rebase on a chunk boundary, so all engine indices stay local. */
void WorldSetOrigin(World *w,WideCoord x,WideCoord z,VoxelCoord *lx,VoxelCoord *lz);
Terrain WorldTerrain(const World *w,VoxelCoord x,VoxelCoord z);
int GroundHeight(const World *w,VoxelCoord x,VoxelCoord z);
int WorldSurface(World *w,VoxelCoord x,VoxelCoord z,bool *dry);
void GenerateChunk(VoxelChunk *c,void *context);
bool EditBlock(World *w,VoxelCoord x,VoxelCoord y,VoxelCoord z,uint8_t id);
bool SaveEdits(const World *w,const char *path);
bool LoadEdits(World *w,const char *path);
#endif
