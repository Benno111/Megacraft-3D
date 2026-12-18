#ifndef MEGA_MOBILE_H
#define MEGA_MOBILE_H
#include "raylib.h"
#include <stdbool.h>
enum { MOBILE_TOUCH_MAX=10 };
typedef struct { int id,role; Vector2 pos; } MobileFinger;
typedef struct { MobileFinger fingers[MOBILE_TOUCH_MAX]; int count; Vector2 stick; } MobileControls;
typedef struct {
    Vector2 move,look,tap;
    bool tapped,jump,jumpPressed,down,breakBlock,placeBlock,palette,pause,save,teleport;
} MobileActions;
MobileActions ReadMobile(MobileControls *controls,bool modal);
void DrawMobile(const MobileControls *controls);
Rectangle MobileMenuButton(void);
Rectangle MobileSaveButton(void);
#endif
