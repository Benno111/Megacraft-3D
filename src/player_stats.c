#include "player_stats.h"
#include <ctype.h>
#include <errno.h>
#include <float.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#if defined(MEGACRAFT_ANDROID)
extern FILE *android_fopen(const char *fileName,const char *mode);
#define fopen android_fopen
#endif
static bool valid(const PlayerStats*s){
    return WorldCoordinateValid(s->pos.x.block)&&WorldCoordinateValid(s->pos.z.block)&&
        AxisValid(s->pos.x)&&AxisValid(s->pos.y)&&AxisValid(s->pos.z)&&
        s->pos.y.block>=0&&s->pos.y.block<=128&&(s->pos.y.block<128||s->pos.y.fraction==0)&&
        isfinite(s->yaw)&&fabsf(s->yaw)<=6.4f&&isfinite(s->pitch)&&fabsf(s->pitch)<=1.53f&&
        s->selected>=1&&s->selected<=128&&isfinite(s->playSeconds)&&s->playSeconds>=0&&
        isfinite(s->distance)&&s->distance>=0;
}
static void ws(const char **p){while(isspace((unsigned char)**p))++*p;}
static bool take(const char **p,char c){ws(p);if(**p!=c)return false;++*p;return true;}
/* Accept only JSON numbers (rather than libc extensions such as NaN or hex). */
static bool number(const char **p,char *out,size_t cap){
    ws(p);const char*start=*p,*q=start;
    if(*q=='-')q++;
    if(*q=='0')q++;
    else if(*q>='1'&&*q<='9'){do q++;while(isdigit((unsigned char)*q));}
    else return false;
    if(*q=='.'){q++;if(!isdigit((unsigned char)*q))return false;while(isdigit((unsigned char)*q))q++;}
    if(*q=='e'||*q=='E'){q++;if(*q=='+'||*q=='-')q++;if(!isdigit((unsigned char)*q))return false;while(isdigit((unsigned char)*q))q++;}
    size_t n=(size_t)(q-start);if(n>=cap)return false;memcpy(out,start,n);out[n]=0;*p=q;return true;
}
static bool u64(const char *s,uint64_t *v){
    if(!isdigit((unsigned char)*s))return false;
    for(const char*p=s;*p;p++)if(!isdigit((unsigned char)*p))return false;
    char*end;errno=0;uintmax_t n=strtoumax(s,&end,10);
    if(errno||*end||n>UINT64_MAX)return false;
    *v=(uint64_t)n;return true;
}
static bool decimal(const char*s,double*v){
    char*end;errno=0;double n=strtod(s,&end);if(errno||*end||!isfinite(n))return false;*v=n;return true;
}
/* Legacy saves used doubles and were limited to signed 32-bit positions.
   Convert their decimal offsets once; never convert a new block address. */
static bool legacyAxis(const char*s,WorldAxis*out){
    VoxelCoord block;
    if(ParseInt64(s,&block)){*out=AxisAt(block);return true;}
    double n;
    if(!decimal(s,&n)||n<INT32_MIN||n>(double)INT32_MAX+1)return false;
    double whole=floor(n);
    *out=AxisShift(AxisAt((VoxelCoord)whole),n-whole);
    return true;
}
bool LoadPlayerStats(const char*path,PlayerStats*out){
    if(!out)return false;
    FILE*f=fopen(path,"rb");if(!f)return false;
    char buf[4096];size_t n=fread(buf,1,sizeof buf-1,f);
    bool ok=!ferror(f)&&feof(f);fclose(f);
    if(!ok||memchr(buf,0,n))return false;
    buf[n]=0;
    const char*p=buf;PlayerStats s={0};unsigned seen=0;uint64_t version=0;char position[3][80]={{0}};
    const char *names[]={"version","seed","x","y","z","yaw","pitch","selected_block","play_seconds",
        "distance_traveled","blocks_placed","blocks_broken","jumps","water_exit_jumps","teleports",
        "x_fraction","y_fraction","z_fraction"};
    if(!take(&p,'{'))return false;
    while(true){
        if(!take(&p,'"'))return false;
        const char*start=p;while(*p&&*p!='"')p++;
        if(!*p)return false;
        size_t len=(size_t)(p-start);int field=-1;
        for(int i=0;i<18;i++)if(strlen(names[i])==len&&!memcmp(start,names[i],len)){field=i;break;}
        p++;
        if(field<0||(seen&(1u<<field))||!take(&p,':'))return false;
        char value[80];if(!number(&p,value,sizeof value))return false;
        uint64_t iv=0;double dv=0;
        if(field==0||field==1||field==7||field>=10){if(!u64(value,&iv))return false;}
        else if(field>=5&&!decimal(value,&dv))return false;
        if((field==5||field==6)&&fabs(dv)>FLT_MAX)return false;
        switch(field){
            case 0:if(iv!=1&&iv!=2)return false;version=iv;break;
            case 1:if(iv>UINT32_MAX)return false;s.seed=(unsigned)iv;break;
            case 2:case 3:case 4:strcpy(position[field-2],value);break;
            case 5:s.yaw=(float)dv;break;case 6:s.pitch=(float)dv;break;
            case 7:if(iv>128)return false;s.selected=(int)iv;break;
            case 8:s.playSeconds=dv;break;case 9:s.distance=dv;break;
            case 10:s.placed=iv;break;case 11:s.broken=iv;break;case 12:s.jumps=iv;break;
            case 13:s.waterJumps=iv;break;case 14:s.teleports=iv;break;
            case 15:s.pos.x.fraction=iv;break;case 16:s.pos.y.fraction=iv;break;
            case 17:s.pos.z.fraction=iv;break;
        }
        seen|=1u<<field;ws(&p);
        if(*p=='}'){p++;break;}
        if(!take(&p,','))return false;
    }
    ws(&p);
    if(*p)return false;
    if(version==1){
        if(seen!=((1u<<15)-1)||!legacyAxis(position[0],&s.pos.x)||
            !legacyAxis(position[1],&s.pos.y)||!legacyAxis(position[2],&s.pos.z))return false;
    }else if(version==2){
        if(seen!=((1u<<18)-1)||!ParseInt64(position[0],&s.pos.x.block)||
            !ParseInt64(position[1],&s.pos.y.block)||!ParseInt64(position[2],&s.pos.z.block))return false;
    }else return false;
    if(!valid(&s))return false;
    *out=s;return true;
}
bool SavePlayerStats(const char*path,const PlayerStats*s){
    if(!s||!valid(s))return false;
#if defined(MEGACRAFT_ANDROID)
    /* Raylib's Android wrapper writes relative names into app-private storage. */
    FILE*f=fopen(path,"wb");
#else
    char temp[1200];int n=snprintf(temp,sizeof temp,"%s.tmp",path);
    if(n<0||n>=(int)sizeof temp)return false;
    FILE*f=fopen(temp,"wb");
#endif
    if(!f)return false;
    bool ok=fprintf(f,"{\n  \"version\": 2,\n  \"seed\": %u,\n  \"x\": %" PRId64 ",\n  \"y\": %" PRId64 ",\n  \"z\": %" PRId64 ",\n  \"x_fraction\": %" PRIu64 ",\n  \"y_fraction\": %" PRIu64 ",\n  \"z_fraction\": %" PRIu64 ",\n  \"yaw\": %.9g,\n  \"pitch\": %.9g,\n  \"selected_block\": %d,\n  \"play_seconds\": %.17g,\n  \"distance_traveled\": %.17g,\n  \"blocks_placed\": %" PRIu64 ",\n  \"blocks_broken\": %" PRIu64 ",\n  \"jumps\": %" PRIu64 ",\n  \"water_exit_jumps\": %" PRIu64 ",\n  \"teleports\": %" PRIu64 "\n}\n",
        s->seed,s->pos.x.block,s->pos.y.block,s->pos.z.block,
        s->pos.x.fraction,s->pos.y.fraction,s->pos.z.fraction,s->yaw,s->pitch,s->selected,s->playSeconds,s->distance,
        s->placed,s->broken,s->jumps,s->waterJumps,s->teleports)>0;
    if(fclose(f)!=0)ok=false;
#if !defined(MEGACRAFT_ANDROID)
    if(ok){
#ifdef _WIN32
        ok=MoveFileExA(temp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
#else
        ok=rename(temp,path)==0;
#endif
    }
    if(!ok)remove(temp);
#endif
    return ok;
}
