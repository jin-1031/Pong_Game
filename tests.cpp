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
            assert(fabs(g.power()-p)<1e-9);
            Game shot=g;
            shot.start();
            assert(fabs(shot.ball.vx-(side?-620:620)*(1+.4*p))<1e-6);
            for(int i=0;i<240 && (side?shot.ball.x>465:shot.ball.x<495);i++)
                shot.tick(0,0);
            assert(shot.phase==Rally && (side?shot.ball.x<=465:shot.ball.x>=495));
            g.tick(0,0,true);
        }
    }
    for(int ticks=0;ticks<=210;ticks++){
        Game g;
        g.phase=Rally;
        g.ball={540,215,270,-360};
        for(int i=0;i<ticks;i++) g.tick(0,0,true);
        double p=limit(ticks/192.,0,1);
        assert(fabs(g.power()-p)<1e-9);
        g.paused=true;
        g.advance(.2,0,0,true);
        g.paused=false;
        g.tick(0,0,false);
        assert(fabs(g.power()-p)<1e-9);
        for(int dx : {-1,0,1}){
            Game hit=g;
            hit.ball={889,316,700,0};
            hit.tick(dx,0,false);
            assert(hit.rally==1 && hit.power()==0);
            assert(fabs(hit.ball.vx+638*(1+.4*p-.1*dx))<1e-6);
            hit.tick(0,0,true);
            assert(hit.chargeTick==1);
        }
    }
    Game early;
    early.pressSpace(false);
    assert(early.phase==Rally);
    for(int i=0;i<192;i++){
        early.tick(0,0,true);
        if((i+1)%48==0) assert(early.power()==(i+1)/192.);
    }
    for(int i=0;i<240 && early.rally==0;i++) early.tick(0,0,false);
    assert(early.rally==1 && early.ball.vx>0 && early.power()==1);
    early.pressSpace(true);
    early.tick(0,0,true);
    assert(early.power()==0 && early.phase==Rally);
    early.tick(0,0,false);
    early.tick(0,0,true);
    early.tick(0,0,false);
    early.tick(0,0,true);
    assert(early.chargeTick==2);
    early.paused=true;
    early.pressSpace(false);
    assert(early.chargeTick==2);
    early.paused=false;
    early.pressSpace(false);
    assert(early.power()==0);
    Game wall;
    wall.phase=Rally;
    wall.player.x=948;
    wall.ball={931,316,700,0};
    wall.tick(1,0,true);
    assert(fabs(wall.ball.vx+638*(1+.4*1./192))<1e-6);
    for(int fps : {30,60,120,144}){
        Game g;
        g.phase=Rally;
        g.ball={540,215,270,-360};
        for(int i=0;i<fps/6;i++) g.advance(1./fps,0,0,true);
        assert(g.chargeTick==40);
        g.award(1);
        assert(g.power()==0 && !g.chargeTick);
    }
    puts("PASS: serve sweep, charge, release, pause, impact speed, movement and resets");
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
