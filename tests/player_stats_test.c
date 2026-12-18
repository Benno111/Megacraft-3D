#ifdef NDEBUG
#undef NDEBUG
#endif
#include "player_stats.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void sameAxis(WorldAxis a,WorldAxis b){
    assert(a.block==b.block&&a.fraction==b.fraction);
}
static void checkRoundtrip(const char*path,PlayerStats*a,PlayerStats*b){
    assert(SavePlayerStats(path,a));assert(LoadPlayerStats(path,b));
    sameAxis(a->pos.x,b->pos.x);sameAxis(a->pos.y,b->pos.y);sameAxis(a->pos.z,b->pos.z);
}
int main(void){
    const char*path="player-stats-test.json";
    /* Old saves with decimal positions are imported without changing the seed
       or stats; new saves retain the integer block and fraction separately. */
    FILE*f=fopen(path,"w");assert(f);
    fputs("{\"version\":1,\"seed\":12,\"x\":-22.25,\"y\":24,\"z\":112.5,\"yaw\":2,\"pitch\":-0.5,"
          "\"selected_block\":128,\"play_seconds\":25.125,\"distance_traveled\":142.5,\"blocks_placed\":18446744073709551615,"
          "\"blocks_broken\":5,\"jumps\":7,\"water_exit_jumps\":3,\"teleports\":4}",f);fclose(f);
    PlayerStats a={0},b={0};
    assert(LoadPlayerStats(path,&a));assert(a.seed==12&&a.selected==128&&a.placed==UINT64_MAX);
    assert(a.pos.x.block==-23&&a.pos.x.fraction==POSITION_SCALE*3/4);
    assert(a.pos.y.block==24&&!a.pos.y.fraction&&a.pos.z.block==112&&a.pos.z.fraction==POSITION_SCALE/2);
    assert(a.playSeconds==25.125&&a.distance==142.5&&a.waterJumps==3&&a.teleports==4);
    checkRoundtrip(path,&a,&b);
    VoxelCoord coordinate;
    assert(ParseTeleportCoordinate("2147483648",&coordinate)&&coordinate==INT64_C(2147483648));
    assert(ParseTeleportCoordinate("-2147483649",&coordinate)&&coordinate==-INT64_C(2147483649));
    assert(ParseTeleportCoordinate("9007199254740993",&coordinate)&&coordinate==INT64_C(9007199254740993));
    assert(ParseTeleportCoordinate("-9007199254740993",&coordinate)&&coordinate==-INT64_C(9007199254740993));
    assert(ParseTeleportCoordinate("9223372036854775679",&coordinate)&&coordinate==WORLD_COORD_MAX);
    assert(ParseTeleportCoordinate("-9223372036854775680",&coordinate)&&coordinate==WORLD_COORD_MIN);
    assert(!ParseTeleportCoordinate("9223372036854775807",&coordinate));
    assert(!ParseTeleportCoordinate("-9223372036854775808",&coordinate));
    assert(!ParseTeleportCoordinate("9223372036854775808",&coordinate));
    assert(!ParseTeleportCoordinate("-9223372036854775809",&coordinate));
    assert(!ParseTeleportCoordinate("999999999999999999999999999",&coordinate));
    assert(!ParseTeleportCoordinate("1e9",&coordinate));
    assert(!ParseTeleportCoordinate("-",&coordinate));
    assert(!ParseTeleportCoordinate("",&coordinate));
    a.pos.x=AxisShift(AxisAt(INT64_C(9007199254740993)),.125);
    a.pos.z=AxisShift(AxisAt(-INT64_C(9007199254740993)),.75);
    checkRoundtrip(path,&a,&b);
    a.pos.x=AxisShift(AxisAt(WORLD_COORD_MAX),.125);
    a.pos.z=AxisShift(AxisAt(WORLD_COORD_MIN),.75);
    checkRoundtrip(path,&a,&b);
    assert(AxisLocal(b.pos.x,WORLD_COORD_MAX)==.125);
    assert(AxisLocal(b.pos.z,WORLD_COORD_MIN)==.75);
    WorldAxis moved=AxisShift(AxisShift(a.pos.x,-.25),.25);sameAxis(moved,a.pos.x);
    moved=AxisShift(AxisShift(a.pos.z,-1.25),1.25);sameAxis(moved,a.pos.z);
    assert(BlockDelta(WORLD_COORD_MAX,WORLD_COORD_MIN)>1.8e19);
    assert(BlockDelta(WORLD_COORD_MIN,WORLD_COORD_MAX)<-1.8e19);
    assert(AxisShift(AxisAt(INT64_MAX),1).block==INT64_MAX);
    assert(AxisShift(AxisAt(INT64_MIN),-1).block==INT64_MIN);
    a.pos.x=AxisAt(WORLD_COORD_MAX+1);assert(!SavePlayerStats(path,&a));
    a.pos.x=AxisAt(0);a.pos.x.fraction=POSITION_SCALE;assert(!SavePlayerStats(path,&a));
    assert(LoadPlayerStats(path,&b)&&b.pos.x.block==WORLD_COORD_MAX);
    a.pos.x=AxisAt(0);a.pos.z=AxisAt(0);a.placed=8;checkRoundtrip(path,&a,&b);
    /* A complete save with a coordinate that overflows int64 must not change b. */
    f=fopen(path,"rb");assert(f);
    char json[4096];size_t n=fread(json,1,sizeof json-1,f);assert(feof(f));fclose(f);json[n]=0;
    char*x=strstr(json,"\"x\": 0,");assert(x);
    f=fopen(path,"wb");assert(f);
    assert(fprintf(f,"%.*s\"x\": 9223372036854775808,%s",(int)(x-json),json,x+strlen("\"x\": 0,"))>0);fclose(f);
    assert(!LoadPlayerStats(path,&b)&&b.pos.x.block==0&&b.placed==8);
    f=fopen(path,"w");assert(f);fputs("{\"version\":1,\"x\":1e999}",f);fclose(f);
    assert(!LoadPlayerStats(path,&b)&&b.placed==8);
    remove(path);return 0;
}
