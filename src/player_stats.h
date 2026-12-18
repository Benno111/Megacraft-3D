#ifndef MEGA_PLAYER_STATS_H
#define MEGA_PLAYER_STATS_H
#include <stdbool.h>
#include <stdint.h>
#include "coordinates.h"
typedef struct {
    unsigned seed;
    WorldPosition pos;
    WideCoord originX,originZ;
    float yaw,pitch;
    int selected;
    double playSeconds,distance;
    uint64_t placed,broken,jumps,waterJumps,teleports;
} PlayerStats;
/* Versioned flat JSON; parse into a temporary object before changing live state. */
bool LoadPlayerStats(const char *path,PlayerStats *out);
bool SavePlayerStats(const char *path,const PlayerStats *stats);
#endif
