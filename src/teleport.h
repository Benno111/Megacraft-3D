#ifndef MEGA_TELEPORT_H
#define MEGA_TELEPORT_H
#include "raylib.h"
typedef struct { char coord[2][16]; int focus; bool invalid; } TeleportMenu;
typedef enum { TELEPORT_WAIT, TELEPORT_CANCEL, TELEPORT_GO, TELEPORT_SPAWN } TeleportAction;
Rectangle TeleportButton(void);
Rectangle RestorePlayerButton(void);
void OpenTeleport(TeleportMenu *menu,int x,int z);
TeleportAction UpdateTeleport(TeleportMenu *menu,bool tapped,Vector2 point,int *x,int *z);
void DrawTeleport(const TeleportMenu *menu);
#endif
