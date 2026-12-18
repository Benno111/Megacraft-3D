#ifndef MEGA_COORDINATES_H
#define MEGA_COORDINATES_H
#include "voxel_chunks.h"
#include <stdbool.h>
#include <inttypes.h>
#include <math.h>
#include <errno.h>
#include <stdlib.h>

#define WORLD_COORD_MIN VOXEL_COORD_MIN
#define WORLD_COORD_MAX VOXEL_COORD_MAX
#define POSITION_SCALE UINT64_C(4294967296)
/* Full signed 64-bit block address, plus an integer sub-block fraction.
 * Never combine the absolute block address with a floating point value. */
typedef struct { VoxelCoord block; uint64_t fraction; } WorldAxis;
typedef struct { WorldAxis x,y,z; } WorldPosition;
static inline bool WorldCoordinateValid(VoxelCoord n){return VoxelCoordinateValid(n);}
static inline bool ParseInt64(const char*s,VoxelCoord*v){
    const char*p=s;
    if(*p=='-')p++;
    if(!*p)return false;
    for(;*p;p++)if(*p<'0'||*p>'9')return false;
    char*end;errno=0;intmax_t n=strtoimax(s,&end,10);
    if(errno||*end||n<INT64_MIN||n>INT64_MAX)return false;
    *v=(VoxelCoord)n;return true;
}
static inline bool ParseTeleportCoordinate(const char*s,VoxelCoord*v){
    VoxelCoord n;
    if(!ParseInt64(s,&n)||!WorldCoordinateValid(n))return false;
    *v=n;return true;
}
static inline bool AxisValid(WorldAxis p){return p.fraction<POSITION_SCALE;}
static inline WorldAxis AxisAt(VoxelCoord block){return (WorldAxis){block,0};}
static inline double AxisFraction(WorldAxis p){return (double)p.fraction/POSITION_SCALE;}
/* A signed difference, calculated in unsigned integer space first to avoid
 * both signed overflow and the loss of nearby differences above 2^53. */
static inline double BlockDelta(VoxelCoord a,VoxelCoord b){
    return a>=b?(double)((uint64_t)a-(uint64_t)b):-(double)((uint64_t)b-(uint64_t)a);
}
static inline double AxisDelta(WorldAxis a,WorldAxis b){
    return BlockDelta(a.block,b.block)+AxisFraction(a)-AxisFraction(b);
}
static inline double AxisLocal(WorldAxis p,VoxelCoord origin){
    return BlockDelta(p.block,origin)+AxisFraction(p);
}
/* Movement offsets are local, bounded values rather than world coordinates.
 * Saturate at integer endpoints before overflowing; game collision rejects
 * the reserved boundary margin. */
static inline WorldAxis AxisShift(WorldAxis p,double delta){
    if(!isfinite(delta)||fabs(delta)>=2147483647.0)return p;
    int64_t ticks=(int64_t)p.fraction+(int64_t)llround(delta*POSITION_SCALE);
    int64_t whole=ticks/(int64_t)POSITION_SCALE,frac=ticks%(int64_t)POSITION_SCALE;
    if(frac<0){--whole;frac+=(int64_t)POSITION_SCALE;}
    if(whole>0&&p.block>INT64_MAX-whole)return AxisAt(INT64_MAX);
    if(whole<0&&p.block<INT64_MIN-whole)return AxisAt(INT64_MIN);
    return (WorldAxis){p.block+whole,(uint64_t)frac};
}
static inline WorldAxis AxisCenter(VoxelCoord n){return (WorldAxis){n,POSITION_SCALE/2};}
static inline WorldPosition CenterPosition(VoxelCoord x,VoxelCoord y,VoxelCoord z){
    return (WorldPosition){AxisCenter(x),AxisCenter(y),AxisCenter(z)};
}
#endif
