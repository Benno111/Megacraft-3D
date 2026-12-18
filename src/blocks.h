#ifndef MEGA_BLOCKS_H
#define MEGA_BLOCKS_H
#include <stdint.h>
enum { AIR=0, MOSS=1, SOIL=2, STONE=3, SAND=4, WATER=5, WOOD=6, LEAVES=7, BASALT=8, BLOCK_COUNT=128 };
extern const char *const blockNames[BLOCK_COUNT+1];
#endif
