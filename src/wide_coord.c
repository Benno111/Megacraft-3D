#include "wide_coord.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
static bool negative(WideCoord n){return (n.word[WIDE_WORDS-1]>>31)!=0;}
WideCoord WideFromInt(int64_t n){
    WideCoord r;
    for(int i=0;i<WIDE_WORDS;i++)r.word[i]=n<0?UINT32_MAX:0;
    r.word[0]=(uint32_t)n;r.word[1]=(uint32_t)((uint64_t)n>>32);return r;
}
WideCoord WideAdd(WideCoord n,int64_t delta){
    uint64_t carry=0,k=(uint64_t)delta;
    for(int i=0;i<WIDE_WORDS;i++){
        uint32_t d=i==0?(uint32_t)k:i==1?(uint32_t)(k>>32):delta<0?UINT32_MAX:0;
        uint64_t sum=(uint64_t)n.word[i]+d+carry;n.word[i]=(uint32_t)sum;carry=sum>>32;
        if(i>=1&&((delta>=0&&!carry)||(delta<0&&carry)))break;
    }
    return n;
}
static WideCoord negate(WideCoord n){
    for(int i=0;i<WIDE_WORDS;i++)n.word[i]=~n.word[i];
    return WideAdd(n,1);
}
WideCoord WideShift(WideCoord n,unsigned bits){
    if(!bits)return n; /* Used only for terrain scales (1..16 bits). */
    uint32_t fill=negative(n)?UINT32_MAX:0;
    for(int i=0;i<WIDE_WORDS;i++){
        uint32_t hi=i+1<WIDE_WORDS?n.word[i+1]:fill;
        n.word[i]=(n.word[i]>>bits)|(hi<<(32-bits));
    }
    return n;
}
bool WideEqual(WideCoord a,WideCoord b){return !memcmp(a.word,b.word,sizeof a.word);}
bool WideIsInt64(WideCoord n,int64_t*out){
    bool neg=(n.word[1]>>31)!=0;
    for(int i=2;i<WIDE_WORDS;i++)if(n.word[i]!=(neg?UINT32_MAX:0))return false;
    uint64_t u=((uint64_t)n.word[1]<<32)|n.word[0];
    *out=neg?-1-(int64_t)(~u):(int64_t)u;return true;
}
static bool mul10(WideCoord*n,unsigned digit){
    uint64_t carry=digit;
    for(int i=0;i<WIDE_WORDS;i++){
        uint64_t p=(uint64_t)n->word[i]*10+carry;n->word[i]=(uint32_t)p;carry=p>>32;
    }
    /* Leave a full high-order bit for motion past a teleported location. */
    return !carry&&n->word[WIDE_WORDS-1]<UINT32_C(0x40000000);
}
bool WideParse(const char*s,GlobalAxis*out){
    if(!s||!out)return false;
    bool neg=*s=='-';if(*s=='-'||*s=='+')s++;
    char digits[WIDE_TEXT];int count=0,point=-1;
    while((*s>='0'&&*s<='9')||*s=='.'){
        if(*s=='.'){if(point>=0)return false;point=count;s++;continue;}
        if(count>=(int)sizeof digits)return false;
        digits[count++]=*s++;
    }
    if(!count)return false;
    if(point<0)point=count;
    int exponent=0;
    if(*s=='e'||*s=='E'){
        s++;bool eneg=*s=='-';if(*s=='+'||*s=='-')s++;
        if(*s<'0'||*s>'9')return false;
        while(*s>='0'&&*s<='9'){
            if(exponent>1000)return false;
            exponent=exponent*10+(*s++-'0');
        }
        if(eneg)exponent=-exponent;
    }
    if(*s)return false;
    point+=exponent;
    WideCoord n=WideFromInt(0);int start=0;
    while(start<count&&digits[start]=='0')start++;
    if(start<count){
        if(point-start>WIDE_TEXT-1)return false;
        for(int i=start;i<point;i++)if(!mul10(&n,i<count?(unsigned)(digits[i]-'0'):0))return false;
    }
    double fraction=0,weight=point<0?pow(10.0,point-1):.1;
    for(int i=point>0?point:0;i<count&&weight>0;i++,weight*=.1)fraction+=(digits[i]-'0')*weight;
    if(fraction>=1)fraction=nextafter(1.0,0.0);
    if(neg){
        n=negate(n);
        if(fraction>0){n=WideAdd(n,-1);fraction=1-fraction;if(fraction>=1)fraction=nextafter(1.0,0.0);}
    }
    *out=(GlobalAxis){n,fraction};return true;
}
bool WideParseBlock(const char*s,WideCoord*out){
    if(!s||!out)return false;
    const char*p=s;if(*p=='-')p++;
    if(!*p)return false;
    for(;*p;p++)if(*p<'0'||*p>'9')return false;
    GlobalAxis a;if(!WideParse(s,&a))return false;*out=a.block;return true;
}
void WideFormat(WideCoord n,char out[WIDE_TEXT]){
    bool neg=negative(n);if(neg)n=negate(n);
    uint32_t groups[WIDE_TEXT/9+2];int count=0,top=WIDE_WORDS-1;
    do{
        uint64_t rem=0;
        for(int i=top;i>=0;i--){
            uint64_t v=(rem<<32)|n.word[i];n.word[i]=(uint32_t)(v/1000000000u);rem=v%1000000000u;
        }
        groups[count++]=(uint32_t)rem;
        while(top>=0&&!n.word[top])top--;
    }while(top>=0);
    int at=snprintf(out,WIDE_TEXT,"%s%u",neg?"-":"",groups[--count]);
    while(count>0)at+=snprintf(out+at,WIDE_TEXT-at,"%09u",groups[--count]);
}
void WideShort(WideCoord n,char out[32]){
    char full[WIDE_TEXT];WideFormat(n,full);size_t len=strlen(full);
    if(len<=22)memcpy(out,full,len+1);
    else snprintf(out,32,"%.12s...%s",full,full+len-7);
}
uint32_t WideHash(WideCoord n){
    uint32_t h=0,sign=(n.word[1]>>31)?UINT32_MAX:0;
    for(int i=2;i<WIDE_WORDS;i++){
        uint32_t v=n.word[i]^sign;
        if(v){v^=v>>16;v*=0x7feb352du;v^=v>>15;h^=v*(0x9e3779b9u+(uint32_t)i*2u);}
    }
    return h;
}
