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
    int coordinate;
    assert(ParseTeleportCoordinate("1000000",&coordinate)&&coordinate==1000000);
    assert(ParseTeleportCoordinate("-1000000",&coordinate)&&coordinate==-1000000);
    assert(ParseTeleportCoordinate("1000000000",&coordinate)&&coordinate==1000000000);
    assert(ParseTeleportCoordinate("-1000000000",&coordinate)&&coordinate==-1000000000);
    char limit[32];snprintf(limit,sizeof limit,"%d",WORLD_COORD_MAX);
    assert(ParseTeleportCoordinate(limit,&coordinate)&&coordinate==WORLD_COORD_MAX);
    snprintf(limit,sizeof limit,"%d",WORLD_COORD_MIN);
    assert(ParseTeleportCoordinate(limit,&coordinate)&&coordinate==WORLD_COORD_MIN);
    assert(!ParseTeleportCoordinate("2147483647",&coordinate));
    assert(!ParseTeleportCoordinate("2147483648",&coordinate));
    assert(!ParseTeleportCoordinate("-2147483649",&coordinate));
    assert(!ParseTeleportCoordinate("999999999999999999999999999",&coordinate));
    assert(!ParseTeleportCoordinate("1e9",&coordinate));
    assert(!ParseTeleportCoordinate("-",&coordinate));
    assert(!ParseTeleportCoordinate("",&coordinate));
    a.x=1000001.125;a.z=-1000001.75;
    assert(SavePlayerStats(path,&a));assert(LoadPlayerStats(path,&b)&&b.x==a.x&&b.z==a.z);
    a.x=WORLD_COORD_MAX+.125;a.z=WORLD_COORD_MIN+.75;
    assert(SavePlayerStats(path,&a));assert(LoadPlayerStats(path,&b)&&b.x==a.x&&b.z==a.z);
    assert(LocalCoordinate(b.x,WORLD_COORD_MAX)==.125f);
    assert(LocalCoordinate(b.z,WORLD_COORD_MIN)==.75f);
    a.x=(double)WORLD_COORD_MAX+1;assert(!SavePlayerStats(path,&a));
    a.x=NAN;assert(!SavePlayerStats(path,&a));
    assert(LoadPlayerStats(path,&b)&&b.x==WORLD_COORD_MAX+.125);
    a.z=0;
    a.x=0;a.placed=8;assert(SavePlayerStats(path,&a));assert(LoadPlayerStats(path,&b)&&b.placed==8);
    /* A syntactically complete save with out-of-range X must not change b. */
    FILE*f=fopen(path,"rb");assert(f);
    char json[4096];size_t n=fread(json,1,sizeof json-1,f);assert(feof(f));fclose(f);json[n]=0;
    char*x=strstr(json,"\"x\": 0,");assert(x);
    f=fopen(path,"wb");assert(f);
    assert(fprintf(f,"%.*s\"x\": 2147483648,%s",(int)(x-json),json,x+strlen("\"x\": 0,"))>0);fclose(f);
    assert(!LoadPlayerStats(path,&b)&&b.x==0&&b.placed==8);
    f=fopen(path,"w");assert(f);fputs("{\"version\":1,\"x\":1e999}",f);fclose(f);
    assert(!LoadPlayerStats(path,&b)&&b.placed==8);
    remove(path);return 0;
}
