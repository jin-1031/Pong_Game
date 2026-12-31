#include <stdlib.h>
#include "raylib.h"
#include "pong.h"

namespace pong {
namespace {
constexpr Color ink{13,16,39,255},ice{101,241,232,255},coral{255,126,102,255},
    white{253,248,220,255},muted{161,177,211,255},grid{53,60,106,255};
void center(const char* s,int x,int y,int size,Color c){
    DrawText(s,x-MeasureText(s,size)/2,y,size,c);
}
void bat(Paddle p,Color c,bool lit){
    int x=int(p.x)-p.hw,y=int(p.y)-p.hh;
    DrawRectangle(x-4,y-4,24,96,Fade(c,.14f));
    DrawRectangle(x,y,16,88,lit?white:c);
    DrawRectangle(x+4,y+6,3,76,Fade(white,.55f));
}
void court(){
    DrawRectangleGradientV(0,96,W,338,{23,24,57,255},{98,57,115,255});
    for(int i=1;i<=80;i++)
        DrawRectangle(i*113%W,100+i*i*73%190,i%3+1,2,Fade(white,.48f));
    for(int h=-81;h<=81;h++){
        if(h>0 && h%10<2+h/21) continue;
        int r=int(sqrt(81*81-h*h));
        DrawRectangle(mid-r,274+h,2*r,1,Color{255,(unsigned char)(155-h),114,255});
    }
    for(int layer=0;layer<2;layer++){
        for(int x=0;x<W;x+=6){
            int d=abs(x-mid);
            int y=378+layer*47-d/5-abs((x+layer*80)%168-84)/2;
            DrawRectangle(x,y,6,table-y,layer?Color{28,27,65,255}:Color{62,43,95,255});
        }
    }
    for(int i=0;i<12;i++) DrawLine(mid,348,i*120-180,table,grid);
    for(int i=0;i<6;i++) DrawLine(0,354+i*i*3,W,354+i*i*3,grid);
    DrawRectangle(0,table,W,6,white);
    DrawRectangle(0,table+6,mid,5,ice);
    DrawRectangle(mid,table+6,mid,5,coral);
    DrawRectangle(mid-halfNet,net,halfNet*2,table-net,white);
    for(int y=net+6;y<table;y+=6) DrawRectangle(mid-3,y,6,3,ink);
}
}

void Game::draw() const {
    ClearBackground(ink);
    court();
    DrawText("PC",36,37,22,ice);
    DrawText("YOU",W-88,37,22,coral);
    center(TextFormat("%02d",score[0]),155,19,56,ice);
    center(TextFormat("%02d",score[1]),W-155,19,56,coral);
    if(phase!=Finished) DrawCircle(server()?738:222,47,5,white);
    center("P O N G",mid,15,32,white);
    center(TextFormat("FIRST TO %d   /   WIN BY 2",goal),mid,62,16,muted);
    bat(opponent,ice,flash>0 && ball.vx>0);
    bat(player,coral,flash>0 && ball.vx<0);
    if(phase!=Finished){
        int x=int(ball.x),y=int(ball.y);
        DrawRectangle(x-11,y-11,22,22,Fade(white,.22f));
        DrawRectangle(x-7,y-7,14,14,white);
    }
    const char* banner=nullptr;
    if(paused) banner="PAUSED   /   P TO RESUME";
    else if(phase==Ready) banner=server()?"YOUR SERVE    [ SPACE ]":"PC SERVE    [ SPACE ]";
    else if(phase==Finished) banner=score[1]>score[0]?"YOU WIN    [ SPACE ]":"PC WINS    [ SPACE ]";
    else if(phase==Rebound) banner="NET !";
    if(banner){
        int w=MeasureText(banner,22)+48;
        DrawRectangle(mid-w/2,119,w,46,ink);
        center(banner,mid,131,22,white);
    }
    if(deuce() && phase!=Finished)
        center(score[0]==score[1]?"DEUCE":score[0]>score[1]?"ADV PC":"ADV YOU",mid,173,20,white);
    DrawText(TextFormat("RALLY  %02d",rally),32,464,20,white);
    DrawText(TextFormat("BEST  %02d",best),W-145,464,20,white);
    if(phase==Ready){
        double value=servePower();
        DrawText("SERVE",225,465,18,white);
        constexpr int start=306, span=340;
        DrawRectangle(start,464,span,18,grid);
        int fill=int(span*value+.5);
        for(int i=0;i<20;i++){
            Color tint=i<10?ice:i<16?Color{255,207,106,255}:coral;
            int x=i*17;
            DrawRectangle(start+x,464,15,18,Fade(tint,.18f));
            DrawRectangle(start+x,464,int(limit(fill-x,0,15)),18,tint);
        }
        for(int mark=1;mark<=3;mark++){
            int x=start+span*mark/4;
            DrawRectangle(x-2,461,3,24,ink);
            DrawRectangle(x-1,458,2,7,white);
            DrawRectangle(x-1,481,2,7,white);
        }
        DrawRectangle(start+fill-2,460,4,26,white);
        DrawText(TextFormat("%3d%%",int(value*100+.5)),665,464,20,white);
    }else if(phase==Rally){
        const char* labels[]={"Q  SOFT","W  NORMAL","E  HARD","R  SMASH"};
        for(int i=0;i<4;i++){
            int x=mid-222+i*148;
            bool active=i==shot;
            DrawRectangle(x-70,452,140,42,active?coral:grid);
            center(labels[i],x,456,18,active?ink:white);
            center(TextFormat("%d%%",percent[i]),x,476,14,active?ink:muted);
        }
    }else center(phase==Finished?"MATCH OVER":"POINT PENDING",mid,465,18,muted);
    if(phase==Ready && !score[0] && !score[1])
        DrawText("TAB   3 / 11 PTS",32,124,16,muted);
    center("ARROWS   MOVE     Q W E R   SHOT     P   PAUSE     BACKSPACE   RESET     ESC   EXIT",mid,505,16,muted);
}

void Game::Run(){
    while(!WindowShouldClose()){
        if(IsKeyPressed(KEY_BACKSPACE)){
            int mode=goal;
            *this=Game{};
            goal=mode;
        }
        if(phase==Ready && !score[0] && !score[1] && IsKeyPressed(KEY_TAB))
            goal=goal==3?11:3;
        if(IsKeyPressed(KEY_P) && (phase==Rally || phase==Rebound)) paused=!paused;
        if(!paused && IsKeyPressed(KEY_SPACE)) start();
        const int keys[]={KEY_Q,KEY_W,KEY_E,KEY_R};
        for(int i=0;i<4;i++) if(IsKeyPressed(keys[i])) selectShot(i);
        int dx=IsKeyDown(KEY_RIGHT)-IsKeyDown(KEY_LEFT);
        int dy=IsKeyDown(KEY_DOWN)-IsKeyDown(KEY_UP);
        advance(GetFrameTime(),dx,dy);
        BeginDrawing();
        draw();
        EndDrawing();
    }
}
}
