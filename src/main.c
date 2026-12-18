#include "raylib.h"
#include "game_logic.h"
#include "pathfinding.h"
#include "water_handler.h"
#include "world.h"
#include "meshes.h"
#include "player_stats.h"
#include "player_rules.h"
#include "teleport.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(MEGACRAFT_MOBILE)
#include "mobile.h"
#include "input.h"
#endif
#if defined(MEGACRAFT_IOS)
#include <SDL.h>
#include <SDL_main.h>
#include "rlgl.h"
#endif
#define PI_F 3.14159265358979323846f
#define SAVE_FILE "megacraft.edits"
#define STATS_FILE "player_stats.json"
typedef struct { WorldPosition pos; NavPoint path[64]; int count,next,ox,oz,y; float wait; unsigned serial; } Scout;
typedef struct {
    World world; ChunkMesh meshes[VOXEL_CHUNK_MAX]; Texture2D atlas; Material material;
    WorldPosition feet; Vector3 direction; float yaw,pitch,vy,waterClock; bool paused,palette,grounded,wet;
    int selected; Scout scouts[3]; NavScratch nav; const char *notice; float noticeTime;
    char savePath[1024],statsPath[1024];
    PlayerStats stats;
    TeleportMenu teleportMenu; bool teleportOpen;
    float statsClock;
#if defined(MEGACRAFT_MOBILE)
    MobileControls touch; float pendingSave; bool saveDirty;
#endif
} Game;
typedef struct { bool hit; int x,y,z,px,py,pz; } Pick;
static int floori(double f){return (int)floor(f);}
static float clampf(float f,float a,float b){return f<a?a:f>b?b:f;}
static bool solid(Game*g,int x,int y,int z){
    if(y<0)return true;
    if(!VoxelLoaded(&g->world.vox,x,z))return true;
    uint8_t id=VoxelGet(&g->world.vox,x,y,z);return id!=AIR&&id!=WATER;
}
static bool collision(Game*g,WorldPosition p){
    if(!WorldCoordinateValid(p.x)||!WorldCoordinateValid(p.z))return true;
    for(int y=floori(p.y+.001f);y<=floori(p.y+1.78f);y++)
      for(int z=floori(p.z-.28f);z<=floori(p.z+.28f);z++)
        for(int x=floori(p.x-.28f);x<=floori(p.x+.28f);x++)
          if(solid(g,x,y,z))return true;
    return false;
}
static void move(Game*g,float dx,float dy,float dz){
    int steps=1+(int)(fmaxf(fabsf(dx),fmaxf(fabsf(dy),fabsf(dz)))/.15f);
    g->grounded=false;
    for(int i=0;i<steps;i++){
        WorldPosition p=g->feet;p.x+=dx/steps;if(!collision(g,p))g->feet.x=p.x;
        p=g->feet;p.z+=dz/steps;if(!collision(g,p))g->feet.z=p.z;
        p=g->feet;p.y+=dy/steps;if(!collision(g,p))g->feet.y=p.y;
        else {if(dy<0)g->grounded=true;g->vy=0;}
    }
    WorldPosition check=g->feet;check.y-=.03f;if(collision(g,check))g->grounded=true;
}
static void releaseSlot(int slot,void *ctx){World*w=ctx;Game*g=(Game*)w;ReleaseChunkMesh(&g->meshes[slot]);}
static WorldPosition surfaceAt(Game*g,int x,int z,bool*dry){
    int y=WorldSurface(&g->world,x,z,dry);
    return (WorldPosition){x+.5,y>=0?y+1.01f:1.01f,z+.5};
}
static bool waterAt(Game*g,float offset){
    return VoxelGet(&g->world.vox,floori(g->feet.x),floori(g->feet.y+offset),floori(g->feet.z))==WATER;
}
static void resetMotion(Game*g){g->vy=0;g->wet=false;g->grounded=false;}
static void spawn(Game*g){
    VoxelWorldStream(&g->world.vox,0,0,2);
    for(int r=0;r<=12;r++)for(int z=-r;z<=r;z++)for(int x=-r;x<=r;x++){
        if(abs(x)!=r&&abs(z)!=r)continue;
        bool dry;WorldPosition p=surfaceAt(g,x,z,&dry);
        if(dry&&!collision(g,p)){g->feet=p;resetMotion(g);return;}
    }
    g->feet=surfaceAt(g,0,0,0);resetMotion(g);
}
static void teleportSurface(Game*g,int x,int z){
    VoxelWorldStream(&g->world.vox,x,z,2);
    g->feet=surfaceAt(g,x,z,0);resetMotion(g);
}
static void updateDirection(Game*g){
    float cp=cosf(g->pitch);
    g->direction=(Vector3){cosf(g->yaw)*cp,sinf(g->pitch),sinf(g->yaw)*cp};
}
static Vector3 localPosition(WorldPosition p,int ox,int oz){
    return (Vector3){LocalCoordinate(p.x,ox),p.y,LocalCoordinate(p.z,oz)};
}
static Matrix chunkTransform(const VoxelChunk*c,int ox,int oz){
    return (Matrix){.m0=1,.m5=1,.m10=1,.m15=1,
        .m12=LocalCoordinate((double)c->cx*VOXEL_SIDE,ox),
        .m14=LocalCoordinate((double)c->cz*VOXEL_SIDE,oz)};
}
static Camera3D camera(const Game*g,int ox,int oz){
    Vector3 eye=localPosition(g->feet,ox,oz);eye.y+=1.62f;
    return (Camera3D){eye,{eye.x+g->direction.x,eye.y+g->direction.y,eye.z+g->direction.z},{0,1,0},68,CAMERA_PERSPECTIVE};
}
/* Amanatides-Woo grid traversal. */
static Pick pick(Game*g){
    WorldPosition p=g->feet;p.y+=1.62f;Vector3 d=g->direction;
    int x=floori(p.x),y=floori(p.y),z=floori(p.z);
    int sx=d.x<0?-1:1,sy=d.y<0?-1:1,sz=d.z<0?-1:1;
    double tx=d.x==0?INFINITY:((sx>0?x+1:x)-p.x)/d.x;
    double ty=d.y==0?INFINITY:((sy>0?y+1:y)-p.y)/d.y;
    double tz=d.z==0?INFINITY:((sz>0?z+1:z)-p.z)/d.z;
    double ax=d.x==0?INFINITY:fabs(1.0/d.x),ay=d.y==0?INFINITY:fabs(1.0/d.y),az=d.z==0?INFINITY:fabs(1.0/d.z);
    Pick r={0};double t=0;
    for(int i=0;i<40&&t<=7;i++){
        uint8_t id=VoxelGet(&g->world.vox,x,y,z);
        if(id&&(id!=WATER||g->selected==WATER)){r.hit=true;r.x=x;r.y=y;r.z=z;return r;}
        r.px=x;r.py=y;r.pz=z;
        if(tx<=ty&&tx<=tz){t=tx;tx+=ax;x+=sx;}
        else if(ty<=tz){t=ty;ty+=ay;y+=sy;}
        else {t=tz;tz+=az;z+=sz;}
    }
    return r;
}
static bool place(Game*g,Pick p){
    if(!p.hit||p.py<=0||p.py>=VOXEL_HEIGHT)return false;
    int x=p.px,y=p.py,z=p.pz;
    uint8_t id=VoxelGet(&g->world.vox,x,y,z);
    if(id&&id!=WATER)return false;
    if(g->selected!=WATER&&g->feet.x+.28f>x&&g->feet.x-.28f<x+1&&
       g->feet.z+.28f>z&&g->feet.z-.28f<z+1&&g->feet.y+1.78f>y&&g->feet.y<y+1)return false;
    return EditBlock(&g->world,x,y,z,(uint8_t)g->selected);
}
typedef struct {Game*g;Scout*s;} NavContext;
static bool navpass(void *context,int x,int z){
    NavContext*c=context;int wx=c->s->ox+x,wz=c->s->oz+z,y=c->s->y;
    return VoxelLoaded(&c->g->world.vox,wx,wz)&&VoxelGet(&c->g->world.vox,wx,y,wz)==AIR;
}
static void resetScout(Game*g,Scout*s,int index){
    int x=floori(g->feet.x)+5+index*3,z=floori(g->feet.z)+3;
    int y=GroundHeight(&g->world,x,z)+3;if(y<WORLD_SEA+2)y=WORLD_SEA+2;
    s->pos=(WorldPosition){x+.5,y+.5f,z+.5};s->y=y;s->count=s->next=0;s->wait=0;
}
static void updateScouts(Game*g,float dt){
    for(int i=0;i<3;i++){
        Scout*s=&g->scouts[i];
        if(fabs(s->pos.x-g->feet.x)>26||fabs(s->pos.z-g->feet.z)>26||
           !VoxelLoaded(&g->world.vox,floori(s->pos.x),floori(s->pos.z)))resetScout(g,s,i);
        s->wait-=dt;
        if(s->next>=s->count && s->wait<=0){
            int x=floori(s->pos.x),z=floori(s->pos.z);s->ox=x-16;s->oz=z-16;
            NavContext context={g,s};s->serial++;
            NavPoint goal={16+(int)((s->serial*13u+i*7u)%19u)-9,16+(int)((s->serial*7u+i*5u)%19u)-9};
            s->count=NavFind(&g->nav,33,33,(NavPoint){16,16},goal,navpass,&context,1089,s->path,64);
            s->next=0;s->wait=.65f;
        }
        if(s->next<s->count){
            NavPoint p=s->path[s->next];NavContext context={g,s};
            if(!navpass(&context,p.x,p.y)){s->count=s->next=0;continue;}
            float dx=s->ox+p.x+.5-s->pos.x,dz=s->oz+p.y+.5-s->pos.z,dist=sqrtf(dx*dx+dz*dz);
            if(dist<.06f)s->next++;
            else {float m=fminf(dist,2.1f*dt)/dist;s->pos.x+=dx*m;s->pos.z+=dz*m;}
        }
    }
}
static void rebuild(Game*g,int budget){
    while(budget--){
        int nearest=-1;float distance=1e30f;
        for(int i=0;i<VOXEL_CHUNK_MAX;i++){
            VoxelChunk*c=&g->world.vox.chunks[i];if(!c->active||!c->dirty)continue;
            float dx=c->cx*16+8-g->feet.x,dz=c->cz*16+8-g->feet.z,d=dx*dx+dz*dz;
            if(d<distance){nearest=i;distance=d;}
        }
        if(nearest<0)break;
        RebuildChunkMesh(&g->world,&g->world.vox.chunks[nearest],&g->meshes[nearest]);
    }
}
static void increment(uint64_t *value){if(*value<UINT64_MAX)++*value;}
static bool saveStats(Game*g){
    g->stats.seed=g->world.seed;g->stats.x=g->feet.x;g->stats.y=g->feet.y;g->stats.z=g->feet.z;
    g->stats.yaw=g->yaw;g->stats.pitch=g->pitch;g->stats.selected=g->selected;
    g->statsClock=0;
    return SavePlayerStats(g->statsPath,&g->stats);
}
static bool restoreStats(Game*g){
    PlayerStats loaded;
    if(!LoadPlayerStats(g->statsPath,&loaded)||loaded.seed!=g->world.seed)return false;
    int x=floori(loaded.x),z=floori(loaded.z);
    VoxelWorldStream(&g->world.vox,x,z,2);
    WorldPosition p={loaded.x,loaded.y,loaded.z};
    g->feet=collision(g,p)?surfaceAt(g,x,z,0):p;
    g->stats=loaded;g->yaw=loaded.yaw;g->pitch=loaded.pitch;g->selected=loaded.selected;
    resetMotion(g);updateDirection(g);g->statsClock=0;
    for(int i=0;i<3;i++)resetScout(g,&g->scouts[i],i);
    return true;
}
static void doTeleport(Game*g,TeleportAction action,int x,int z){
    if(action==TELEPORT_SPAWN)spawn(g);
    else teleportSurface(g,x,z);
    increment(&g->stats.teleports);
    for(int i=0;i<3;i++)resetScout(g,&g->scouts[i],i);
    rebuild(g,3);
    g->notice=saveStats(g)?"Teleported — player saved":"Teleported — player save failed";
    g->noticeTime=3;
}
static bool init(void*state){
    Game*g=state;g->world.seed=714031u;
#if defined(MEGACRAFT_IOS)
    char *prefs=SDL_GetPrefPath("Benno111","Megacraft3D");
    if(!prefs)return false;
    int length=snprintf(g->savePath,sizeof g->savePath,"%s%s",prefs,SAVE_FILE);
    int statLength=snprintf(g->statsPath,sizeof g->statsPath,"%s%s",prefs,STATS_FILE);
    SDL_free(prefs);
    if(length<0||length>=(int)sizeof g->savePath||statLength<0||statLength>=(int)sizeof g->statsPath)return false;
#else
    snprintf(g->savePath,sizeof g->savePath,"%s",SAVE_FILE);
    snprintf(g->statsPath,sizeof g->statsPath,"%s",STATS_FILE);
#endif
    LoadEdits(&g->world,g->savePath);
    VoxelWorldInit(&g->world.vox,GenerateChunk,releaseSlot,&g->world);
#if defined(MEGACRAFT_ANDROID)
    g->atlas=LoadTexture("blocks.png");
#else
    g->atlas=LoadTexture(TextFormat("%sassets/blocks.png",GetApplicationDirectory()));
#endif
    if(!g->atlas.id){TraceLog(LOG_ERROR,"Missing assets/blocks.png");return false;}
    SetTextureFilter(g->atlas,TEXTURE_FILTER_POINT);
    g->material=LoadMaterialDefault();g->material.maps[MATERIAL_MAP_DIFFUSE].texture=g->atlas;
    g->selected=MOSS;g->yaw=PI_F/2;updateDirection(g);
    if(!restoreStats(g)){
        spawn(g);
        for(int i=0;i<3;i++)resetScout(g,&g->scouts[i],i);
    }
    rebuild(g,9);
#if !defined(MEGACRAFT_MOBILE)
    DisableCursor();
#endif
    return true;
}
static Rectangle tileRect(int id){return (Rectangle){((id-1)%16)*16.f,((id-1)/16)*16.f,16,16};}
static Rectangle paletteCell(int i,int w,int h){
    float size=fminf((w-48)/16.f,(h-125)/8.f);float x=(w-size*16)/2.f,y=(h-size*8)/2.f+10;
    return (Rectangle){x+(i%16)*size,y+(i/16)*size,size-2,size-2};
}
static void cursorForMenu(bool enabled){
#if !defined(MEGACRAFT_MOBILE)
    if(enabled)EnableCursor();else DisableCursor();
#else
    (void)enabled;
#endif
}
static void saveWorld(Game*g){
    bool worldOK=SaveEdits(&g->world,g->savePath);
    bool statsOK=saveStats(g),ok=worldOK&&statsOK;
    g->notice=ok?"World and player saved":"Save failed";g->noticeTime=3;
#if defined(MEGACRAFT_MOBILE)
    if(ok)g->saveDirty=false;
    g->pendingSave=0;
#endif
}
static bool update(void*state,float dt){
    Game*g=state;float elapsed=clampf(dt,0,1);dt=clampf(dt,0,.05f);
    bool pause=IsKeyPressed(KEY_ESCAPE),palette=IsKeyPressed(KEY_E),save=IsKeyPressed(KEY_F5);
    bool teleport=IsKeyPressed(KEY_T),restore=IsKeyPressed(KEY_F9);
    bool jump=IsKeyDown(KEY_SPACE),jumpPressed=IsKeyPressed(KEY_SPACE),down=IsKeyDown(KEY_LEFT_CONTROL);
    bool destroy=IsMouseButtonPressed(MOUSE_BUTTON_LEFT),build=IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
    bool select=destroy;Vector2 selectionPoint=GetMousePosition(),md=GetMouseDelta();
    float f=(float)IsKeyDown(KEY_W)-(float)IsKeyDown(KEY_S),r=(float)IsKeyDown(KEY_D)-(float)IsKeyDown(KEY_A);
#if defined(MEGACRAFT_MOBILE)
    MobileActions a=ReadMobile(&g->touch,g->paused||g->palette||g->teleportOpen);
    pause|=a.pause;palette|=a.palette;save|=a.save;teleport|=a.teleport;
    jump|=a.jump;jumpPressed|=a.jumpPressed;down|=a.down;
    destroy=a.breakBlock;build=a.placeBlock;select=a.tapped;selectionPoint=a.tap;
    md=a.look;f+=a.move.y;r+=a.move.x;
    if(g->paused&&a.tapped&&CheckCollisionPointRec(a.tap,MobileMenuButton()))pause=true;
    if(g->palette&&a.tapped&&CheckCollisionPointRec(a.tap,MobileMenuButton())){palette=true;select=false;}
    if(g->saveDirty){g->pendingSave+=dt;if(g->pendingSave>=2)save=true;}
#endif
    if(IsKeyPressed(KEY_F10))return false;
    if(g->paused&&select&&CheckCollisionPointRec(selectionPoint,RestorePlayerButton()))restore=true;
    if(g->paused&&select&&CheckCollisionPointRec(selectionPoint,TeleportButton()))teleport=true;
    if(g->teleportOpen){
        if(save)saveWorld(g);
        int x=0,z=0;
        TeleportAction action=pause||teleport?TELEPORT_CANCEL:UpdateTeleport(&g->teleportMenu,select,selectionPoint,&x,&z);
        if(action!=TELEPORT_WAIT){
            g->teleportOpen=false;cursorForMenu(false);
            if(action==TELEPORT_GO||action==TELEPORT_SPAWN)doTeleport(g,action,x,z);
        }
        return true;
    }
    if(teleport){
        g->teleportOpen=true;g->paused=false;g->palette=false;
        OpenTeleport(&g->teleportMenu,floori(g->feet.x),floori(g->feet.z));cursorForMenu(true);return true;
    }
    if(restore){
        bool ok=restoreStats(g);g->notice=ok?"Player restored":"No valid player save";g->noticeTime=3;
        if(ok){g->paused=false;g->palette=false;cursorForMenu(false);rebuild(g,3);return true;}
    }
    if(pause){
        g->paused=!g->paused;g->palette=false;cursorForMenu(g->paused);
    }
    if(palette&&!g->paused){g->palette=!g->palette;cursorForMenu(g->palette);}
    if(save)saveWorld(g);
    if(g->noticeTime>0)g->noticeTime-=dt;
    if(g->paused)return true;
    if(g->palette){
        if(select)for(int i=0;i<BLOCK_COUNT;i++)
            if(CheckCollisionPointRec(selectionPoint,paletteCell(i,GetScreenWidth(),GetScreenHeight()))){
                g->selected=i+1;g->palette=false;cursorForMenu(false);break;
            }
        return true;
    }
#if defined(MEGACRAFT_MOBILE)
    float sensitivity=.004f*450.f/fmaxf(300,(float)GetScreenHeight());
#else
    float sensitivity=.0027f;
#endif
    g->yaw=remainderf(g->yaw+md.x*sensitivity,2*PI_F);
    g->pitch=clampf(g->pitch-md.y*sensitivity,-1.52f,1.52f);
    float cx=cosf(g->yaw),sz=sinf(g->yaw);
    updateDirection(g);
    float dx=cx*f-sz*r,dz=sz*f+cx*r,len=sqrtf(dx*dx+dz*dz);
    g->wet=waterAt(g,.8f);
    float speed=g->wet?3.2f:IsKeyDown(KEY_LEFT_SHIFT)?7.4f:4.7f;
    if(len>1){dx/=len;dz/=len;}
    bool wasWet=g->wet;
    WorldPosition previous=g->feet;
    if(wasWet)g->vy=jump?3.0f:down?-3.0f:-.7f;
    else {
        if(g->grounded&&jumpPressed){g->vy=7.6f;increment(&g->stats.jumps);}
        g->vy=fmaxf(-30,g->vy-21*dt);
    }
    move(g,dx*speed*dt,g->vy*dt,dz*speed*dt);
    g->wet=waterAt(g,.8f);
    // Boost once when rising out of the swim volume, not while submerged.
    if(ApplyWaterExitBoost(wasWet,g->wet,jump,previous.y,g->feet.y,&g->vy))increment(&g->stats.waterJumps);
    g->stats.playSeconds+=elapsed;
    g->stats.distance+=hypot((double)g->feet.x-previous.x,(double)g->feet.z-previous.z);
    VoxelWorldStream(&g->world.vox,floori(g->feet.x),floori(g->feet.z),2);
    if(g->feet.y<-2)spawn(g);
    int wheel=(int)GetMouseWheelMove();if(wheel)g->selected=((g->selected-1+wheel)%128+128)%128+1;
    for(int i=0;i<9;i++)if(IsKeyPressed(KEY_ONE+i))g->selected=i+1;
    Pick p=pick(g);
    bool changed=false;
    if(p.hit&&destroy&&EditBlock(&g->world,p.x,p.y,p.z,AIR)){changed=true;increment(&g->stats.broken);}
    if(p.hit&&build&&place(g,p)){changed=true;increment(&g->stats.placed);}
#if defined(MEGACRAFT_MOBILE)
    g->statsClock+=elapsed;
    if(g->statsClock>=8.0f)saveStats(g);
#endif
#if defined(MEGACRAFT_MOBILE)
    if(changed)g->saveDirty=true;
#else
    (void)changed;
#endif
    g->waterClock+=dt;
    if(g->waterClock>=.4f){g->waterClock=0;VoxelWaterStep(&g->world.vox,WATER,floori(g->feet.x),floori(g->feet.z),8);}
    updateScouts(g,dt);rebuild(g,2);
    return true;
}
static void draw(const void*state){
    Game*g=(Game*)state;int w=GetScreenWidth(),h=GetScreenHeight();
    /* Render relative to a nearby integer origin; chunk meshes stay local
     * and need no rebuild just because the origin moves. */
    int ox=floori(g->feet.x),oz=floori(g->feet.z);
    ClearBackground((Color){154,199,223,255});BeginMode3D(camera(g,ox,oz));
    for(int i=0;i<VOXEL_CHUNK_MAX;i++)if(g->meshes[i].solid.vertexCount)DrawMesh(g->meshes[i].solid,g->material,chunkTransform(&g->world.vox.chunks[i],ox,oz));
    for(int i=0;i<3;i++){
        Vector3 p=localPosition(g->scouts[i].pos,ox,oz);
        DrawCube(p,.48f,.42f,.48f,(Color){221,157,67,255});
        DrawCubeWires(p,.5f,.44f,.5f,(Color){65,48,42,255});
    }
    /* Far-to-near chunk ordering for translucent water. */
    bool used[VOXEL_CHUNK_MAX]={0};
    for(int n=0;n<VOXEL_CHUNK_MAX;n++){
        int best=-1;float far=-1;
        for(int i=0;i<VOXEL_CHUNK_MAX;i++)if(!used[i]&&g->meshes[i].water.vertexCount){
            VoxelChunk*c=&g->world.vox.chunks[i];float dx=c->cx*16+8-g->feet.x,dz=c->cz*16+8-g->feet.z;
            float d=dx*dx+dz*dz;if(d>far){far=d;best=i;}
        }
        if(best<0)break;
        used[best]=true;DrawMesh(g->meshes[best].water,g->material,chunkTransform(&g->world.vox.chunks[best],ox,oz));
    }
    Pick p=pick(g);if(p.hit)DrawCubeWires((Vector3){LocalCoordinate(p.x+.5,ox),p.y+.5f,LocalCoordinate(p.z+.5,oz)},1.004f,1.004f,1.004f,(Color){35,44,55,255});
    EndMode3D();
    if(waterAt(g,1.62f))DrawRectangle(0,0,w,h,(Color){20,100,150,90});
    const Color panel={23,36,49,225},accent={246,190,103,255};
    DrawRectangleRounded((Rectangle){14,14,285,70},.15f,8,panel);
#if defined(MEGACRAFT_IOS)
    DrawText("MEGACRAFT 3D  |  Metal",25,23,20,accent);
#else
    DrawText("MEGACRAFT 3D",25,23,20,accent);
#endif
    const char*coords=TextFormat("%d / %d / %d   %d FPS",floori(g->feet.x),floori(g->feet.y),floori(g->feet.z),GetFPS());
    int coordFont=16;while(coordFont>10&&MeasureText(coords,coordFont)>263)coordFont--;
    DrawText(coords,25,52,coordFont,RAYWHITE);
    DrawLine(w/2-7,h/2,w/2+7,h/2,RAYWHITE);DrawLine(w/2,h/2-7,w/2,h/2+7,RAYWHITE);
#if defined(MEGACRAFT_MOBILE)
    int bx=w/2-110,by=h-59;
    DrawRectangleRounded((Rectangle){bx,by,220,43},.15f,8,panel);
    DrawTexturePro(g->atlas,tileRect(g->selected),(Rectangle){bx+8,by+5,32,32},(Vector2){0},0,WHITE);
    DrawText(blockNames[g->selected],bx+47,by+5,14,RAYWHITE);
    DrawText("Tap for materials",bx+47,by+23,12,accent);
    if(!g->palette&&!g->paused&&!g->teleportOpen)DrawMobile(&g->touch);
#else
    int bx=w/2-145,by=h-83;
    DrawRectangleRounded((Rectangle){bx,by,290,69},.15f,8,panel);
    DrawTexturePro(g->atlas,tileRect(g->selected),(Rectangle){bx+12,by+10,48,48},(Vector2){0},0,WHITE);
    DrawText(blockNames[g->selected],bx+70,by+12,19,RAYWHITE);
    DrawText(TextFormat("Material %03d / 128  |  E",g->selected),bx+70,by+39,15,accent);
    DrawText("WASD move | L/R edit | E materials | T teleport | F5 save | F9 load",14,h-105,15,RAYWHITE);
#endif
    if(g->noticeTime>0)DrawText(g->notice,14,94,18,accent);
    if(g->teleportOpen){
        DrawTeleport(&g->teleportMenu);
    }else if(g->paused){
        DrawRectangle(0,0,w,h,(Color){13,23,33,180});
        const char*title="Exploration paused";DrawText(title,w/2-MeasureText(title,36)/2,h/2-65,36,WHITE);
#if defined(MEGACRAFT_MOBILE)
        const char*help="Tap Resume to continue";
#else
        const char*help="Esc resume   |   F5 save   |   F10 quit";
#endif
        DrawText(help,w/2-MeasureText(help,19)/2,h/2,19,accent);
        Rectangle restore=RestorePlayerButton(),tele=TeleportButton();
        DrawRectangleRounded(restore,.15f,8,panel);
        DrawText("Restore player",(int)restore.x+18,(int)restore.y+10,18,RAYWHITE);
        DrawRectangleRounded(tele,.15f,8,panel);
        DrawText("Teleport",(int)tele.x+8,(int)tele.y+10,14,RAYWHITE);
    }else if(g->palette){
        DrawRectangle(0,0,w,h,(Color){13,23,33,235});
        DrawText("Material library",25,20,26,accent);
#if !defined(MEGACRAFT_MOBILE)
        int hovered=0;
#endif
        for(int i=0;i<BLOCK_COUNT;i++){
            Rectangle rect=paletteCell(i,w,h);DrawTexturePro(g->atlas,tileRect(i+1),rect,(Vector2){0},0,WHITE);
            if(i+1==g->selected)DrawRectangleLinesEx(rect,3,accent);
#if !defined(MEGACRAFT_MOBILE)
            if(CheckCollisionPointRec(GetMousePosition(),rect)){DrawRectangleLinesEx(rect,2,WHITE);hovered=i+1;}
#endif
        }
#if defined(MEGACRAFT_MOBILE)
        DrawText("Tap a material to select",25,h-30,18,RAYWHITE);
#else
        DrawText(hovered?blockNames[hovered]:"Choose a material or press E to close",25,h-30,18,RAYWHITE);
#endif
    }
#if defined(MEGACRAFT_MOBILE)
    if(g->paused||g->palette){
        Rectangle b=MobileMenuButton();
        DrawRectangleRounded(b,.2f,8,panel);
        DrawText(g->paused?"Resume":"Close",(int)b.x+5,(int)b.y+10,14,RAYWHITE);
    }
#endif
}
static void shutdown(void*state){
    Game*g=state;
    if(g->atlas.id){SaveEdits(&g->world,g->savePath);saveStats(g);}
    VoxelWorldDestroy(&g->world.vox);
    if(g->material.maps){g->material.maps[MATERIAL_MAP_DIFFUSE].texture=(Texture2D){0};UnloadMaterial(g->material);}
    if(g->atlas.id)UnloadTexture(g->atlas);
    cursorForMenu(true);
}
int main(int argc,char **argv){
    (void)argc;(void)argv;
    Game*g=calloc(1,sizeof *g);if(!g)return 1;
#if defined(MEGACRAFT_ANDROID)
    InitWindow(0,0,"Megacraft 3D");
#elif defined(MEGACRAFT_IOS)
    if(!rlSetGraphicsBackend(RL_METAL)){
        TraceLog(LOG_ERROR,"Unable to initialize the native Metal renderer");free(g);return 1;
    }
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIGHDPI);
    InitWindow(1280,720,"Megacraft 3D");
#else
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);InitWindow(1280,720,"Megacraft 3D");
    SetWindowMinSize(800,500);
#endif
    if(!IsWindowReady()){free(g);return 1;}
#if defined(MEGACRAFT_MOBILE)
    if(!InitInputTouches()){CloseWindow();free(g);return 1;}
#endif
    SetTargetFPS(60);SetExitKey(KEY_NULL);
    bool ok=RunGameLoop((GameLogic){init,update,draw,shutdown},g);
#if defined(MEGACRAFT_MOBILE)
    CloseInputTouches();
#endif
    CloseWindow();free(g);return ok?0:1;
}
