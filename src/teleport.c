#include "teleport.h"
#include "player_stats.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
Rectangle TeleportButton(void){return (Rectangle){GetScreenWidth()-268,15,82,38};}
Rectangle RestorePlayerButton(void){return (Rectangle){GetScreenWidth()/2.f-100,GetScreenHeight()/2.f+40,200,40};}
static float scale(void){return fminf(1.0f,fminf((GetScreenWidth()-30)/440.f,(GetScreenHeight()-20)/340.f));}
static Rectangle rect(float x,float y,float w,float h){
    float s=scale();return (Rectangle){(GetScreenWidth()-440*s)*.5f+x*s,(GetScreenHeight()-340*s)*.5f+y*s,w*s,h*s};
}
static Rectangle field(int i){return rect(20+210*i,46,200,42);}
static Rectangle digit(int i){return rect(20+100*(i%4),94+40*(i/4),94,35);}
static Rectangle action(int i){return rect(20+134*i,278,126,42);}
void OpenTeleport(TeleportMenu*m,WideCoord x,WideCoord z){
    *m=(TeleportMenu){0};
    WideFormat(x,m->coord[0]);WideFormat(z,m->coord[1]);
}
static void edit(TeleportMenu*m,int key){
    char*s=m->coord[m->focus];size_t n=strlen(s);m->invalid=false;
    if(key=='C')s[0]=0;
    else if(key=='B'){if(n)s[n-1]=0;}
    else if(key=='S'){
        if(s[0]=='-')memmove(s,s+1,n);
        else if(n<sizeof m->coord[0]-1){memmove(s+1,s,n+1);s[0]='-';}
    }else if(((key>='0'&&key<='9')||key=='.'||key=='e'||key=='E'||key=='-'||key=='+')&&n<sizeof m->coord[0]-1){
        s[n]=(char)key;s[n+1]=0;
    }
}
TeleportAction UpdateTeleport(TeleportMenu*m,bool tapped,Vector2 point,GlobalAxis*x,GlobalAxis*z){
    const char keys[]="123S456B789C0.e-";
    if(IsKeyPressed(KEY_TAB))m->focus=1-m->focus;
    if(IsKeyPressed(KEY_BACKSPACE))edit(m,'B');
    if(IsKeyPressed(KEY_DELETE))edit(m,'C');
    int k;while((k=GetCharPressed())>0)if((k>='0'&&k<='9')||k=='-'||k=='+'||k=='.'||k=='e'||k=='E')edit(m,k);
    bool go=IsKeyPressed(KEY_ENTER);
    if(tapped){
        for(int i=0;i<2;i++)if(CheckCollisionPointRec(point,field(i)))m->focus=i;
        for(int i=0;i<16;i++)if(CheckCollisionPointRec(point,digit(i)))edit(m,keys[i]);
        if(CheckCollisionPointRec(point,action(0)))return TELEPORT_CANCEL;
        if(CheckCollisionPointRec(point,action(1)))return TELEPORT_SPAWN;
        if(CheckCollisionPointRec(point,action(2)))go=true;
    }
    if(go){
        if(WideParse(m->coord[0],x)&&WideParse(m->coord[1],z))return TELEPORT_GO;
        m->invalid=true;
    }
    return TELEPORT_WAIT;
}
static void centered(Rectangle r,const char*s,int font,Color color){
    font=(int)fmaxf(8,font*scale());
    while(font>6&&MeasureText(s,font)>r.width-4)font--;
    DrawText(s,(int)(r.x+(r.width-MeasureText(s,font))*.5f),(int)(r.y+(r.height-font)*.5f),font,color);
}
void DrawTeleport(const TeleportMenu*m){
    const Color panel={25,39,50,245},button={51,67,81,255},accent={246,190,103,255};
    DrawRectangle(0,0,GetScreenWidth(),GetScreenHeight(),(Color){13,23,33,185});
    DrawRectangleRounded(rect(0,0,440,340),.08f,8,panel);
    centered(rect(20,7,400,34),"Teleport to surface coordinates",23,accent);
    for(int i=0;i<2;i++){
        Rectangle r=field(i);DrawRectangleRounded(r,.15f,8,button);
        if(m->focus==i)DrawRectangleLinesEx(r,2,accent);
        const char*s=m->coord[i];char preview[28];size_t n=strlen(s);
        if(n>22){snprintf(preview,sizeof preview,"%.10s...%s",s,s+n-9);s=preview;}
        centered(r,TextFormat("%s: %s",i?"Z":"X",s),14,RAYWHITE);
    }
    const char*keys[]={"1","2","3","+/-","4","5","6","Del","7","8","9","Clear","0",".","e","-"};
    for(int i=0;i<16;i++){Rectangle r=digit(i);DrawRectangleRounded(r,.12f,8,button);centered(r,keys[i],19,RAYWHITE);}
    centered(rect(20,251,400,22),m->invalid?"Invalid or unrepresentable coordinate":"Decimals and scientific notation, e.g. 1e100",14,m->invalid?ORANGE:RAYWHITE);
    const char*labels[]={"Cancel","Spawn","Teleport"};
    for(int i=0;i<3;i++){Rectangle r=action(i);DrawRectangleRounded(r,.12f,8,i==2?accent:button);centered(r,labels[i],18,i==2?panel:RAYWHITE);}
}
