#ifndef MEGA_MESHES_H
#define MEGA_MESHES_H
#include "world.h"
#include "raylib.h"
typedef struct { Mesh solid, water; } ChunkMesh;
void ReleaseChunkMesh(ChunkMesh *mesh);
void RebuildChunkMesh(World *world,VoxelChunk *chunk,ChunkMesh *mesh);
#endif
