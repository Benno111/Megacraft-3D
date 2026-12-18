#ifndef MEGA_COORDINATES_H
#define MEGA_COORDINATES_H
#include <stdbool.h>
#include <limits.h>
#include <math.h>
#include <errno.h>
#include <stdlib.h>

/* The engine addresses voxels with signed int coordinates. Keep room for
 * streamed neighboring chunks, 64-block terrain interpolation and scouts. */
enum { WORLD_COORD_MIN=INT_MIN+128, WORLD_COORD_MAX=INT_MAX-128 };
typedef struct { double x; float y; double z; } WorldPosition;
static inline bool WorldCoordinateValid(double n){
    return isfinite(n)&&n>=WORLD_COORD_MIN&&n<(double)WORLD_COORD_MAX+1;
}
static inline bool ParseTeleportCoordinate(const char*s,int*v){
    const char*p=s;
    if(*p=='-')p++;
    if(!*p)return false;
    for(;*p;p++)if(*p<'0'||*p>'9')return false;
    char*end;errno=0;long long n=strtoll(s,&end,10);
    if(errno||*end||n<WORLD_COORD_MIN||n>WORLD_COORD_MAX)return false;
    *v=(int)n;return true;
}
/* Subtract before converting to the renderer's single precision. */
static inline float LocalCoordinate(double n,int origin){return (float)(n-origin);}
#endif
