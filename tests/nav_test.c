#ifdef NDEBUG
#undef NDEBUG
#endif
#include "pathfinding.h"
#include <assert.h>
static bool pass(void *ctx,int x,int z){(void)ctx;return x!=1||z==2;}
int main(void){
 NavScratch s;NavPoint path[16];
 int n=NavFind(&s,5,5,(NavPoint){0,0},(NavPoint){4,0},pass,0,100,path,16);
 assert(n==8);for(int i=0;i<n;i++)assert(pass(0,path[i].x,path[i].y));
 return 0;
}
