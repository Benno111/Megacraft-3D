#ifdef NDEBUG
#undef NDEBUG
#endif
#include "player_stats.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void equalPosition(PlayerStats*a,PlayerStats*b){
    assert(WideEqual(WideAdd(a->originX,AxisBlock(a->pos.x)),WideAdd(b->originX,AxisBlock(b->pos.x))));
    assert(WideEqual(WideAdd(a->originZ,AxisBlock(a->pos.z)),WideAdd(b->originZ,AxisBlock(b->pos.z))));
    assert(AxisFraction(a->pos.x)==AxisFraction(b->pos.x)&&AxisFraction(a->pos.z)==AxisFraction(b->pos.z));
    assert(AxisBlock(a->pos.y)==AxisBlock(b->pos.y)&&AxisFraction(a->pos.y)==AxisFraction(b->pos.y));
}
int main(void){
    const char*path="player-stats-test.json";
    FILE*f=fopen(path,"w");assert(f);
    fputs("{\"version\":1,\"seed\":12,\"x\":-22.25,\"y\":24,\"z\":112.5,\"yaw\":2,\"pitch\":-0.5,"
          "\"selected_block\":128,\"play_seconds\":25.125,\"distance_traveled\":142.5,\"blocks_placed\":18446744073709551615,"
          "\"blocks_broken\":5,\"jumps\":7,\"water_exit_jumps\":3,\"teleports\":4}",f);fclose(f);
    PlayerStats a={0},b={0};
    assert(LoadPlayerStats(path,&a));assert(a.seed==12&&a.selected==128&&a.placed==UINT64_MAX);
    assert(WideEqual(WideAdd(a.originX,AxisBlock(a.pos.x)),WideFromInt(-23))&&AxisFraction(a.pos.x)==.75);
    assert(AxisBlock(a.pos.y)==24&&!AxisFraction(a.pos.y)&&WideEqual(WideAdd(a.originZ,AxisBlock(a.pos.z)),WideFromInt(112))&&AxisFraction(a.pos.z)==.5);
    assert(a.playSeconds==25.125&&a.distance==142.5&&a.waterJumps==3&&a.teleports==4);
    assert(SavePlayerStats(path,&a)&&LoadPlayerStats(path,&b));equalPosition(&a,&b);
    f=fopen(path,"w");assert(f);
    fputs("{\"version\":2,\"seed\":12,\"x\":9223372036854775679,\"y\":24,\"z\":-9223372036854775680,"
          "\"x_fraction\":536870912,\"y_fraction\":0,\"z_fraction\":3221225472,"
          "\"yaw\":2,\"pitch\":-0.5,\"selected_block\":128,\"play_seconds\":25,\"distance_traveled\":142,"
          "\"blocks_placed\":4,\"blocks_broken\":5,\"jumps\":7,\"water_exit_jumps\":3,\"teleports\":4}",f);fclose(f);
    assert(LoadPlayerStats(path,&a));assert(AxisFraction(a.pos.x)==.125&&AxisFraction(a.pos.z)==.75);
    assert(WideEqual(WideAdd(a.originX,AxisBlock(a.pos.x)),WideFromInt(INT64_MAX-128)));
    GlobalAxis x,z;
    assert(WideParse("1.7976931348623157e308",&x)&&WideParse("-1e308",&z));
    a.originX=x.block;a.originZ=z.block;a.pos.x=AxisShift(AxisAt(11),.25);a.pos.z=AxisShift(AxisAt(-7),.125);
    assert(SavePlayerStats(path,&a)&&LoadPlayerStats(path,&b));equalPosition(&a,&b);
    assert(WideParse("9223372036854775808.5",&x)&&x.fraction==.5);
    assert(WideParse("-9223372036854775808.25",&z)&&z.fraction==.75);
    char text[WIDE_TEXT];WideFormat(z.block,text);assert(!strcmp(text,"-9223372036854775809"));
    WideFormat(WideAdd(x.block,1),text);assert(!strcmp(text,"9223372036854775809"));
    assert(WideParse("1e100",&x));WideFormat(x.block,text);assert(strlen(text)==101&&text[0]=='1');
    assert(WideParseBlock(text,&z.block)&&WideEqual(z.block,x.block));
    assert(!WideParse("1e9999",&x)&&!WideParse("NaN",&x)&&!WideParse("inf",&x)&&!WideParse("1e-",&x));
    assert(!WideParse(".",&x)&&!WideParse("1.2.3",&x)&&!WideParse("-",&x));
    assert(!WideParse("1e3099",&x));assert(WideParse("-0.125",&x));
    assert(WideEqual(x.block,WideFromInt(-1))&&x.fraction==.875);
    a.pos.x.value=NAN;assert(!SavePlayerStats(path,&a));
    f=fopen(path,"w");assert(f);fputs("{\"version\":3,\"x\":\"1e9999\"}",f);fclose(f);
    assert(!LoadPlayerStats(path,&b));
    remove(path);return 0;
}
