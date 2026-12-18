#ifndef MEGA_TELEPORT_H
#define MEGA_TELEPORT_H
#include "raylib.h"
#include "coordinates.h"
typedef struct { char coord[2][WIDE_TEXT]; int focus; bool invalid; } TeleportMenu;
typedef enum { TELEPORT_WAIT, TELEPORT_CANCEL, TELEPORT_GO, TELEPORT_SPAWN } TeleportAction;
Rectangle TeleportButton(void);
Rectangle RestorePlayerButton(void);
void OpenTeleport(TeleportMenu *menu,WideCoord x,WideCoord z);
TeleportAction UpdateTeleport(TeleportMenu *menu,bool tapped,Vector2 point,GlobalAxis *x,GlobalAxis *z);
void DrawTeleport(const TeleportMenu *menu);
#endif
