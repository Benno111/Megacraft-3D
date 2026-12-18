#ifndef MEGA_COORDINATES_H
#define MEGA_COORDINATES_H
#include "voxel_chunks.h"
#include "wide_coord.h"
#include <stdbool.h>
#include <inttypes.h>
#include <math.h>
#include <errno.h>
#include <stdlib.h>

#define WORLD_COORD_MIN VOXEL_COORD_MIN
#define WORLD_COORD_MAX VOXEL_COORD_MAX
#define POSITION_SCALE UINT64_C(4294967296)
/* Continuous game positions are doubles in a rebased local frame. WideCoord
 * stores the exact global origin; integers are only used to index voxels. */
typedef struct { double value; } WorldAxis;
typedef struct { WorldAxis x,y,z; } WorldPosition;
static inline bool ParseInt64(const char*s,VoxelCoord*v){
    const char*p=s;
    if(*p=='-')p++;
    if(!*p)return false;
    for(;*p;p++)if(*p<'0'||*p>'9')return false;
    char*end;errno=0;intmax_t n=strtoimax(s,&end,10);
    if(errno||*end||n<INT64_MIN||n>INT64_MAX)return false;
    *v=(VoxelCoord)n;return true;
}
static inline bool AxisValid(WorldAxis p){return isfinite(p.value)&&fabs(p.value)<1e9;}
static inline VoxelCoord AxisBlock(WorldAxis p){return (VoxelCoord)floor(p.value);}
static inline WorldAxis AxisAt(VoxelCoord block){return (WorldAxis){(double)block};}
static inline double AxisFraction(WorldAxis p){return p.value-floor(p.value);}
static inline WorldAxis AxisWithFraction(VoxelCoord block,double fraction){return (WorldAxis){(double)block+fraction};}
/* A signed difference, calculated in unsigned integer space first to avoid
 * both signed overflow and the loss of nearby differences above 2^53. */
static inline double BlockDelta(VoxelCoord a,VoxelCoord b){
    return a>=b?(double)((uint64_t)a-(uint64_t)b):-(double)((uint64_t)b-(uint64_t)a);
}
static inline double AxisDelta(WorldAxis a,WorldAxis b){return a.value-b.value;}
static inline double AxisLocal(WorldAxis p,VoxelCoord origin){return p.value-(double)origin;}
static inline WorldAxis AxisShift(WorldAxis p,double delta){return (WorldAxis){p.value+delta};}
static inline WorldAxis AxisCenter(VoxelCoord n){return AxisWithFraction(n,.5);}
static inline WorldPosition CenterPosition(VoxelCoord x,VoxelCoord y,VoxelCoord z){
    return (WorldPosition){AxisCenter(x),AxisCenter(y),AxisCenter(z)};
}
#endif
