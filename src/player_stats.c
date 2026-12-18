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
    return AxisValid(s->pos.x)&&AxisValid(s->pos.y)&&AxisValid(s->pos.z)&&s->pos.y.value>=0&&s->pos.y.value<=128&&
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
    char*end;errno=0;double n=strtod(s,&end);if(*end||!isfinite(n))return false;*v=n;return true;
}
static bool globalAxis(const char*s,WideCoord*origin,WorldAxis*local,bool legacy){
    GlobalAxis a;
    if(legacy){if(!WideParse(s,&a))return false;}
    else {if(!WideParseBlock(s,&a.block))return false;a.fraction=0;}
    VoxelCoord block=a.block.word[0]&15u;*local=AxisWithFraction(block,a.fraction);
    *origin=WideAdd(a.block,-block);return true;
}
static bool verticalAxis(const char*s,WorldAxis*out){
    double n;if(!decimal(s,&n)||n<0||n>128)return false;
    *out=AxisShift(AxisAt(0),n);return true;
}
static bool quotedNumber(const char**p,char*out,size_t cap){
    ws(p);if(**p!='"')return number(p,out,cap);
    const char*start=++*p;while(**p&&**p!='"')++*p;
    size_t n=(size_t)(*p-start);if(**p!='"'||n>=cap)return false;
    memcpy(out,start,n);out[n]=0;++*p;return true;
}
bool LoadPlayerStats(const char*path,PlayerStats*out){
    if(!out)return false;
    FILE*f=fopen(path,"rb");if(!f)return false;
    char buf[4096];size_t n=fread(buf,1,sizeof buf-1,f);
    bool ok=!ferror(f)&&feof(f);fclose(f);
    if(!ok||memchr(buf,0,n))return false;
    buf[n]=0;
    const char*p=buf;PlayerStats s={0};unsigned seen=0;uint64_t version=0;char position[3][WIDE_TEXT]={{0}},fractions[3][WIDE_TEXT]={{0}};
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
        char value[WIDE_TEXT];if(!((field==2||field==4)?quotedNumber(&p,value,sizeof value):number(&p,value,sizeof value)))return false;
        uint64_t iv=0;double dv=0;
        if(field==0||field==1||field==7||(field>=10&&field<15)){if(!u64(value,&iv))return false;}
        else if(field>=5&&field<10&&!decimal(value,&dv))return false;
        if((field==5||field==6)&&fabs(dv)>FLT_MAX)return false;
        switch(field){
            case 0:if(iv<1||iv>3)return false;version=iv;break;
            case 1:if(iv>UINT32_MAX)return false;s.seed=(unsigned)iv;break;
            case 2:case 3:case 4:strcpy(position[field-2],value);break;
            case 5:s.yaw=(float)dv;break;case 6:s.pitch=(float)dv;break;
            case 7:if(iv>128)return false;s.selected=(int)iv;break;
            case 8:s.playSeconds=dv;break;case 9:s.distance=dv;break;
            case 10:s.placed=iv;break;case 11:s.broken=iv;break;case 12:s.jumps=iv;break;
            case 13:s.waterJumps=iv;break;case 14:s.teleports=iv;break;
            case 15:case 16:case 17:strcpy(fractions[field-15],value);break;
        }
        seen|=1u<<field;ws(&p);
        if(*p=='}'){p++;break;}
        if(!take(&p,','))return false;
    }
    ws(&p);
    if(*p)return false;
    if(version==1){
        if(seen!=((1u<<15)-1)||!globalAxis(position[0],&s.originX,&s.pos.x,true)||
            !verticalAxis(position[1],&s.pos.y)||!globalAxis(position[2],&s.originZ,&s.pos.z,true))return false;
    }else if(version==2||version==3){
        if(seen!=((1u<<18)-1)||!globalAxis(position[0],&s.originX,&s.pos.x,false)||
            !verticalAxis(position[1],&s.pos.y)||AxisFraction(s.pos.y)!=0||!globalAxis(position[2],&s.originZ,&s.pos.z,false))return false;
        WorldAxis*axes[]={&s.pos.x,&s.pos.y,&s.pos.z};
        for(int i=0;i<3;i++){
            double fraction;
            if(version==2){
                uint64_t ticks;if(!u64(fractions[i],&ticks)||ticks>=POSITION_SCALE)return false;
                fraction=(double)ticks/POSITION_SCALE;
            }else if(!decimal(fractions[i],&fraction)||fraction<0||fraction>=1)return false;
            *axes[i]=AxisWithFraction(AxisBlock(*axes[i]),fraction);
        }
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
    char x[WIDE_TEXT],z[WIDE_TEXT];WideFormat(WideAdd(s->originX,AxisBlock(s->pos.x)),x);WideFormat(WideAdd(s->originZ,AxisBlock(s->pos.z)),z);
    bool ok=fprintf(f,"{\n  \"version\": 3,\n  \"seed\": %u,\n  \"x\": \"%s\",\n  \"y\": %" PRId64 ",\n  \"z\": \"%s\",\n  \"x_fraction\": %.17g,\n  \"y_fraction\": %.17g,\n  \"z_fraction\": %.17g,\n  \"yaw\": %.9g,\n  \"pitch\": %.9g,\n  \"selected_block\": %d,\n  \"play_seconds\": %.17g,\n  \"distance_traveled\": %.17g,\n  \"blocks_placed\": %" PRIu64 ",\n  \"blocks_broken\": %" PRIu64 ",\n  \"jumps\": %" PRIu64 ",\n  \"water_exit_jumps\": %" PRIu64 ",\n  \"teleports\": %" PRIu64 "\n}\n",
        s->seed,x,AxisBlock(s->pos.y),z,
        AxisFraction(s->pos.x),AxisFraction(s->pos.y),AxisFraction(s->pos.z),s->yaw,s->pitch,s->selected,s->playSeconds,s->distance,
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
