#ifndef MEGA_PLAYER_RULES_H
#define MEGA_PLAYER_RULES_H
#include <stdbool.h>
/* Only a rising transition from swimming to air receives an impulse. */
static inline bool ApplyWaterExitBoost(bool wasWet,bool wet,bool jumpHeld,float previousY,float currentY,float *velocity){
    if(!wasWet||wet||!jumpHeld||currentY<=previousY||*velocity<=0)return false;
    if(*velocity<9.0f)*velocity=9.0f;
    return true;
}
#endif
