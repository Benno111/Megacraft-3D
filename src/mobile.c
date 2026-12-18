#include "mobile.h"
#include "input.h"
#include "teleport.h"
#include <math.h>
enum { ROLE_NONE,ROLE_STICK,ROLE_LOOK,ROLE_JUMP,ROLE_DOWN };
static float limit(float n,float lo,float hi){return fmaxf(lo,fminf(hi,n));}
static float unit(void){return limit(GetScreenHeight()*.16f,42,90);}
static Vector2 stickCenter(void){float r=unit();return (Vector2){r+38,GetScreenHeight()-r-26};}
static Rectangle button(int col,int row){
    float size=unit()*.8f, gap=8;
    return (Rectangle){GetScreenWidth()-40-(col+1)*size-col*gap,GetScreenHeight()-26-(row+1)*size-row*gap,size,size};
}
Rectangle MobileMenuButton(void){return (Rectangle){GetScreenWidth()-102,15,62,38};}
Rectangle MobileSaveButton(void){return (Rectangle){GetScreenWidth()-178,15,68,38};}
static Rectangle materialButton(void){return (Rectangle){GetScreenWidth()/2.f-110,GetScreenHeight()-59,220,43};}
MobileActions ReadMobile(MobileControls *c,bool modal){
    MobileActions a={0};MobileFinger next[MOBILE_TOUCH_MAX];int count=0;
    PollInput(0,0,0);
    const InputTouch *points;size_t n=GetInputTouches(&points);
    if(n>MOBILE_TOUCH_MAX)n=MOBILE_TOUCH_MAX;
    for(size_t i=0;i<n;i++){
        InputTouch t=points[i];int old=-1;
        for(int j=0;j<c->count;j++)if(c->fingers[j].id==t.id){old=j;break;}
        bool fresh=old<0;
        int role=fresh?ROLE_NONE:c->fingers[old].role;
        if(fresh){
            if(modal){a.tap=t.position;a.tapped=true;}
            else if(CheckCollisionPointRec(t.position,MobileMenuButton()))a.pause=true;
            else if(CheckCollisionPointRec(t.position,MobileSaveButton()))a.save=true;
            else if(CheckCollisionPointRec(t.position,TeleportButton()))a.teleport=true;
            else if(CheckCollisionPointRec(t.position,materialButton()))a.palette=true;
            else if(CheckCollisionPointRec(t.position,button(1,1)))a.breakBlock=true;
            else if(CheckCollisionPointRec(t.position,button(0,1)))a.placeBlock=true;
            else if(CheckCollisionPointRec(t.position,button(0,0))){role=ROLE_JUMP;a.jumpPressed=true;}
            else if(CheckCollisionPointRec(t.position,button(1,0)))role=ROLE_DOWN;
            else if(CheckCollisionPointCircle(t.position,stickCenter(),unit()*1.25f))role=ROLE_STICK;
            else if(t.position.x>GetScreenWidth()*.37f&&t.position.y>60)role=ROLE_LOOK;
        }
        if(!modal&&t.down){
            if(role==ROLE_STICK){
                Vector2 center=stickCenter();float x=(t.position.x-center.x)/(unit()*.7f),y=(center.y-t.position.y)/(unit()*.7f);
                float len=fmaxf(1,sqrtf(x*x+y*y));a.move=(Vector2){x/len,y/len};
            }else if(role==ROLE_LOOK&&!fresh){
                a.look.x+=t.position.x-c->fingers[old].pos.x;
                a.look.y+=t.position.y-c->fingers[old].pos.y;
            }else if(role==ROLE_JUMP)a.jump=true;
            else if(role==ROLE_DOWN)a.down=true;
        }
        if(t.down&&count<MOBILE_TOUCH_MAX)next[count++]=(MobileFinger){t.id,role,t.position};
    }
    for(int i=0;i<count;i++)c->fingers[i]=next[i];
    c->count=count;c->stick=a.move;return a;
}
static void drawButton(Rectangle r,const char*name){
    DrawRectangleRounded(r,.22f,8,(Color){25,39,50,200});
    int font=(int)limit(r.height*.32f,13,22);
    DrawText(name,(int)(r.x+(r.width-MeasureText(name,font))*.5f),(int)(r.y+(r.height-font)*.5f),font,RAYWHITE);
}
void DrawMobile(const MobileControls*c){
    float r=unit();Vector2 center=stickCenter();
    DrawCircleV(center,r,(Color){25,39,50,180});
    DrawCircleLines((int)center.x,(int)center.y,r,RAYWHITE);
    DrawCircleV((Vector2){center.x+c->stick.x*r*.64f,center.y-c->stick.y*r*.64f},r*.28f,RAYWHITE);
    drawButton(button(1,1),"Break");drawButton(button(0,1),"Place");
    drawButton(button(1,0),"Dive");drawButton(button(0,0),"Jump");
    drawButton(MobileMenuButton(),"Pause");drawButton(MobileSaveButton(),"Save");drawButton(TeleportButton(),"Teleport");
}
