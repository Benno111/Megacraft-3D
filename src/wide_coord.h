#ifndef MEGA_WIDE_COORD_H
#define MEGA_WIDE_COORD_H
#include <stdbool.h>
#include <stdint.h>
/* A 1056-bit signed block key, wider than every finite binary64 value.
   The engine sees only nearby chunk indices, not this global address. */
enum { WIDE_WORDS=33, WIDE_TEXT=336 };
typedef struct { uint32_t word[WIDE_WORDS]; } WideCoord;
typedef struct { WideCoord block; double fraction; } GlobalAxis;
WideCoord WideFromInt(int64_t n);
WideCoord WideAdd(WideCoord n,int64_t delta);
WideCoord WideShift(WideCoord n,unsigned bits);
bool WideEqual(WideCoord a,WideCoord b);
bool WideIsInt64(WideCoord n,int64_t *out);
bool WideParse(const char *s,GlobalAxis *out);
bool WideParseBlock(const char *s,WideCoord *out);
void WideFormat(WideCoord n,char out[WIDE_TEXT]);
void WideShort(WideCoord n,char out[32]);
uint32_t WideHash(WideCoord n);
#endif
