#pragma once
#include <math.h>

namespace pong {
constexpr int W=960, H=540, table=434, net=336, mid=W/2, halfNet=5;
constexpr double radius=7, bottom=table-radius, gravity=1250, dt=1.0/240, delay=.65;
inline double limit(double v,double lo,double hi){ return v<lo?lo:v>hi?hi:v; }

struct Ball {
    double x=0,y=0,vx=0,vy=0;
    double height(double t) const { return y+vy*t+gravity*t*t/2; }
    void fly(double t){
        x+=vx*t;
        y=height(t);
        vy+=gravity*t;
    }
    // 아래로 통과하는 시각. 화면 아래쪽이 +y이다.
    double crossing(double level) const {
        double d=vy*vy+2*gravity*(level-y);
        return d<0 ? 1e9 : (sqrt(d)-vy)/gravity;
    }
    // 정사각형 공의 중심이 확장된 네트 폭에 머무는 구간에서 접촉 시각을 구한다.
    double netTime(double span) const {
        double side=halfNet+radius;
        double enter=0, leave=span;
        if(vx==0){
            if(fabs(x-mid)>side) return 1e9;
        }else{
            double edge=vx>0?-side:side;
            double a=(mid+edge-x)/vx, b=(mid-edge-x)/vx;
            if(a>enter) enter=a;
            if(b<leave) leave=b;
        }
        if(enter>leave) return 1e9;
        if(height(enter)>=net-radius) return enter;
        double t=crossing(net-radius);
        return t>=enter && t<=leave ? t : 1e9;
    }
};

struct Paddle {
    double x,y;
    static constexpr int hw=8, hh=44;
    void move(double dx,double dy,bool human){
        x=limit(x+dx,human?mid+64:hw+4,human?W-hw-4:mid-64);
        y=limit(y+dy,96+hh,table-hh);
    }
};

enum Phase { Ready, Rally, Rebound, Finished };
struct Game {
    Paddle cpu{55,316}, player{905,316};
    Ball ball;
    int score[2]={}, rally=0,best=0,bounces=0,pending=0;
    int goal=11;
    double wait=0,acc=0,flash=0;
    // 240 Hz 기준 서브 편도 1.2초, 랠리 최대 충전 0.8초
    static constexpr int sweep=288, fullCharge=192;
    int serveTick=0, chargeTick=0;
    bool waitForRelease=false;
    double power() const {
        if(phase==Ready)
            return (serveTick<=sweep?serveTick:2*sweep-serveTick)/double(sweep);
        return double(chargeTick)/fullCharge;
    }
    Phase phase=Ready;
    bool paused=false;
    Game(){ resetPoint(); }
    bool deuce() const { return score[0]>=goal-1 && score[1]>=goal-1; }
    int server() const {
        int total=score[0]+score[1];
        return 1-(deuce()?total:total/2)%2;
    }
    void resetPoint(){
        phase=Ready;
        cpu={55,316}; player={905,316};
        ball={server()?883.:77.,316,0,0};
        rally=bounces=0;
        wait=flash=0;
        serveTick=chargeTick=0;
        waitForRelease=false;
    }
    void award(int side){
        ++score[side];
        if(score[side]>=goal && score[side]-score[1-side]>=2)
            phase=Finished;
        else resetPoint();
    }
    // 상대 코트 착지점을 정하고 네트 양쪽 모서리를 지나는 데 필요한 발사각을 계산한다.
    void strike(bool human, double offset, double boost=0, double forward=0){
        double pace=limit(620+18*rally,620,850);
        pace*=1+.40*boost+.10*forward;
        double landing=human?190.:690.+((rally+score[0]+score[1])%4)*35;
        ball.vx=human?-pace:pace;
        double flight=(landing-ball.x)/ball.vx;
        double vy=(bottom-ball.y)/flight-gravity*flight/2;
        for(int sign=-1;sign<=1;sign+=2){
            double t=(mid+sign*(halfNet+radius)-ball.x)/ball.vx;
            double clear=(net-radius-28-ball.y)/t-gravity*t/2;
            if(vy>clear) vy=clear;
        }
        // 라켓 아래쪽에 맞으면 낮게, 위쪽에 맞으면 높게 나간다.
        ball.vy=vy+(human?offset*160:0);
        // 높은 위치에서 반구할 때 화면 위쪽에 부딪히지 않도록 최고점을 제한한다.
        double upward=-sqrt(2*gravity*limit(ball.y-104,0,table));
        if(!human && ball.vy<upward){
            ball.vy=upward;
            double time=ball.crossing(bottom);
            ball.vx=(landing-ball.x)/time;
        }
        bounces=0;
    }
    void start(){
        if(phase==Finished){
            int mode=goal;
            *this=Game{};
            goal=mode;
        }else if(phase==Ready){
            double selected=power();
            phase=Rally;
            strike(server()==1,0,selected);
        }
    }
    void pressSpace(bool shift){
        if(paused) return;
        if(phase==Rally){
            chargeTick=0;
            waitForRelease=shift;
        }else start();
    }
    void tick(int dx,int dy,bool shift=false){
        if(phase==Ready){
            serveTick=(serveTick+1)%(2*sweep);
            return;
        }
        if(phase==Rebound){
            ball.fly(dt);
            if(ball.y>bottom){
                ball.y=bottom;
                ball.vy=-fabs(ball.vy)*.62;
            }
            wait-=dt;
            if(wait<=1e-9) award(pending);
            return;
        }
        if(phase!=Rally) return;
        // 타격 직후부터 다시 충전할 수 있다. 취소 시에는 Shift를 놓을 때까지 대기한다.
        if(!shift) waitForRelease=false;
        if(shift && !waitForRelease && chargeTick<fullCharge) ++chargeTick;
        double previousX=player.x;
        double speed=420*dt*(dx && dy?.70710678:1);
        player.move(dx*speed,dy*speed,true);
        double target=ball.vx<0?ball.y:316;
        cpu.move(0,limit(target-cpu.y,-230*dt,230*dt),false);
        flash=limit(flash-dt,0,1);
        double left=dt;
        while(left>1e-10){
            double tn=ball.netTime(left);
            double floorTime=ball.crossing(bottom);
            if(floorTime<0) floorTime=0;
            if(tn<=left && tn<=floorTime){
                ball.fly(tn);
                pending=ball.vx>0?1:0;
                ball.vx=ball.vx>0?-240:240;
                ball.vy=-220;
                phase=Rebound;
                wait=delay;
                return;
            }
            if(floorTime>left){ ball.fly(left); break; }
            ball.fly(floorTime);
            left-=floorTime;
            int receiver=ball.vx>0?1:0;
            if((ball.x>mid)!=bool(receiver)){ award(receiver); return; }
            if(++bounces==2){ award(1-receiver); return; }
            ball.y=bottom;
            ball.vy=-ball.vy*.77;
        }
        if(ball.y<96+radius){
            ball.y=96+radius;
            ball.vy=fabs(ball.vy);
        }
        bool right=ball.vx>0;
        Paddle p=right?player:cpu;
        if(fabs(ball.x-p.x)<=p.hw+radius && fabs(ball.y-p.y)<=p.hh+radius){
            ball.x=p.x+(right?-1:1)*(p.hw+radius);
            ++rally;
            if(rally>best) best=rally;
            double forward=(previousX-player.x)/(420*dt);
            strike(right,(ball.y-p.y)/(p.hh+radius),right?power():0,right?forward:0);
            if(right) chargeTick=0;
            flash=.12;
        } else if(ball.x<-radius || ball.x>W+radius) award(right?0:1);
    }
    void advance(double seconds,int dx,int dy,bool shift=false){
        if(paused) return;
        acc+=limit(seconds,0,.25);
        while(acc+1e-12>=dt){ tick(dx,dy,shift); acc-=dt; }
    }
    void Run();
    void draw() const;
};
}
