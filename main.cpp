#include "raylib.h"
#include "pong.h"

int main(){
    InitWindow(pong::W,pong::H,"Pong");
    SetTargetFPS(120);
    pong::Game game;
    game.Run();
    CloseWindow();
    return 0;
}
