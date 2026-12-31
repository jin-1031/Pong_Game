#include <initializer_list>
#include "pong.h"
#include <cassert>
#include <cstdio>
using namespace pong;

static void testPower(){
    for(int side : {0,1}){
        Game g;
        if(!side){g.award(0);g.award(1);}
        assert(g.server()==side);
        for(int tick=0;tick<=1152;tick++){
            int t=tick%576;
            double p=(t<=288?t:576-t)/288.;
            assert(fabs(g.servePower()-p)<1e-9);
            Game shot=g;
            shot.start();
            assert(fabs(shot.ball.vx-(side?-620:620)*(1+.4*p))<1e-6);
            for(int i=0;i<240 && (side?shot.ball.x>465:shot.ball.x<495);i++)
                shot.tick(0,0);
            assert(shot.phase==Rally && (side?shot.ball.x<=465:shot.ball.x>=495));
            g.tick(0,0);
        }
    }
    const int expected[]={80,100,120,140};
    const int degrees[]={5,9,14,20};
    for(int dx : {-1,0,1}) for(int rally : {0,6,15}){
        for(int pos=-44;pos<=44;pos++){
            double previous=-1;
            for(int i=0;i<4;i++){
                Game hit;
                assert(hit.shot==1);
                hit.start();
                hit.rally=rally;
                hit.selectShot(i);
                // 충돌 시 공의 높이는 일정하게 두고 라켓의 높이만 변경한다.
                hit.player.y=316-pos;
                hit.ball={889,316,700,-gravity*dt/2};
                hit.tick(dx,0);
                assert(hit.rally==rally+1 && hit.shot==i);
                double speed=limit(620+18*(rally+1),620,850)*(expected[i]/100.-dx*.1);
                assert(fabs(hit.ball.vx+speed)<1e-6);
                Game center=hit;
                center.strike(true,0,-1,-dx);
                double delta=(atan2(hit.ball.vy,speed)-atan2(center.ball.vy,speed))*180/3.141592653589793;
                assert(fabs(delta-pos*degrees[i]/44.)<1e-6);
                if(pos!=0) assert(fabs(delta)>previous);
                previous=fabs(delta);
            }
        }
    }
    Game game;
    game.selectShot(3);
    assert(game.shot==1);
    game.start();
    game.selectShot(2);
    game.paused=true;
    game.selectShot(3);
    assert(game.shot==2);
    game.paused=false;
    game.selectShot(3);
    for(int i=0;i<400 && game.rally==0;i++) game.tick(0,0);
    assert(game.rally==1 && game.shot==3);
    game.award(1);
    game.start();
    assert(game.shot==3 && game.ball.vx==-620);
    game.score[1]=10;
    game.award(1);
    game.start();
    assert(game.phase==Ready && game.shot==1);
    Game wall;
    wall.start();
    wall.player.x=948;
    wall.ball={931,316,700,0};
    wall.tick(1,0);
    assert(fabs(wall.ball.vx+638)<1e-6);
    puts("PASS: 2306 serve samples, 3204 shot combinations, selection and resets");
}

int main(){
    testPower();
    for(int fps : {30,60,120,144}){
        Game g;
        g.phase=Rally;
        g.ball={200,220,200,-100};
        for(int i=0;i<fps/2;i++) g.advance(1./fps,0,0);
        assert(fabs(g.ball.y-326.25)<1e-6 && fabs(g.ball.vy-525)<1e-6);
        assert(fabs(g.ball.x-300)<1e-6);
    }
    for(int dir : {-1,1}){
        Game g;
        g.phase=Rally;
        g.ball={mid-dir*60.,360,dir*40000.,0};
        g.tick(0,0);
        assert(g.phase==Rebound && g.ball.vx*dir<0);
        assert(g.ball.x==mid-dir*12);
        g.paused=true;
        g.advance(.2,0,0);
        assert(g.wait==delay);
        g.paused=false;
        for(int i=0;i<155;i++) g.tick(0,0);
        assert(!g.score[0] && !g.score[1] && g.ball.vx*dir<0);
        g.tick(0,0);
        for(int i=0;i<300;i++) g.tick(0,0);
        assert(g.score[dir>0]==1 && g.score[dir<0]==0 && g.phase==Ready);
    }
    assert((Ball{480,328,40,400}.netTime(dt)<dt));
    assert((Ball{420,323,40000,0}.netTime(dt)>dt));
    Game a;
    a.start();
    a.ball={700,426,200,300};
    a.tick(0,0);
    assert(a.bounces==1 && a.ball.vy<0 && a.ball.y<bottom);
    a.ball={700,426,200,300};
    a.tick(0,0);
    assert(a.score[0]==1);
    for(int goal : {3,11}){
        Game g;
        g.goal=goal;
        assert(g.server()==1);
        for(int i=0;i<goal-1;i++){g.award(1);g.award(0);}
        assert(g.deuce() && g.server()==1);
        g.award(1);
        assert(g.phase==Ready && g.server()==0);
        g.award(0); g.award(0); g.award(0);
        assert(g.phase==Finished && g.score[0]==goal+2);
        g.start();
        assert(!g.score[0] && !g.score[1] && g.goal==goal);
    }
    for(int sign : {-1,1}){
        Paddle p{900,300};
        p.move(sign*2000,sign*2000,true);
        assert(p.x>=mid+64 && p.x<=W-p.hw && p.y>=96+p.hh && p.y<=table-p.hh);
        p.move(sign*2000,sign*2000,false);
        assert(p.x>=p.hw && p.x<=mid-64 && p.y>=96+p.hh && p.y<=table-p.hh);
    }
    for(int y=103;y<=427;y++) for(int r=0;r<20;r++){
        Game g;
        g.phase=Rally;
        g.ball={70,double(y),0,0};
        g.rally=r;
        g.strike(false,0);
        for(int i=0;i<400 && g.phase==Rally && g.ball.x<500;i++) g.tick(0,0);
        assert(g.phase==Rally && g.ball.x>=500);
    }
    Game g;
    g.start();
    for(int i=0;i<4800 && g.phase==Rally;i++) g.tick(0,0);
    assert(g.best>=2);
    puts("PASS: physics, net, scoring, controls, rallies and 6500 CPU returns");
}
