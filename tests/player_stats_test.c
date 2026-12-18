#ifdef NDEBUG
#undef NDEBUG
#endif
#include "player_stats.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
    const char*path="player-stats-test.json";
    PlayerStats a={.seed=12,.x=-22.25f,.y=24,.z=112.5f,.yaw=2,.pitch=-.5f,.selected=128,
        .playSeconds=25.125,.distance=142.5,.placed=UINT64_MAX,.broken=5,.jumps=7,.waterJumps=3,.teleports=4},b={0};
    assert(SavePlayerStats(path,&a));assert(LoadPlayerStats(path,&b));
    assert(b.seed==a.seed&&b.x==a.x&&b.y==a.y&&b.z==a.z&&b.selected==128&&b.placed==UINT64_MAX);
    assert(b.playSeconds==a.playSeconds&&b.distance==a.distance&&b.waterJumps==3&&b.teleports==4);
    a.x=1000001;assert(!SavePlayerStats(path,&a));assert(LoadPlayerStats(path,&b)&&b.x==-22.25f);
    a.x=0;a.placed=8;assert(SavePlayerStats(path,&a));assert(LoadPlayerStats(path,&b)&&b.placed==8);
    FILE*f=fopen(path,"w");assert(f);fputs("{\"version\":1,\"x\":1e999}",f);fclose(f);
    assert(!LoadPlayerStats(path,&b)&&b.placed==8);
    remove(path);return 0;
}
