#pragma once
#include "Common.h"

namespace orbit {
struct Labyrinth {
    static constexpr int walls=4;
    struct Wall {float r,gap,half;V gate,l,rim;};
    Wall wall[walls];
    V ballPos,velocity;
    int round=0,win=0,elapsed=0,deepest=0;
    void reset(Session& s,int level=0){
        round=level;win=elapsed=deepest=0;velocity={};
        const float gap[]={-2.94f,.03f,1.97f,-1.34f};
        float offset=round?s.rng.noise()*tau:0;
        for(int i=0;i<walls;++i){
            auto& w=wall[i];w.r=15+i*12;
            w.gap=angleWrap(offset+gap[i]+(round?s.rng.noise()*.31f:0));
            w.half=(9.f-.36f*bound(level,0,6))/w.r;
            w.gate=polar(w.gap,w.r);
            w.l=polar(w.gap-w.half,w.r);w.rim=polar(w.gap+w.half,w.r);
        }
        ballPos=polar(wall[3].gap-2.46f,45);
    }
    void rebound(V n,Session& s){
        float v=velocity.dot(n);
        if(v<0)velocity=velocity-n*(v*1.23f);
        if(v< -34)s.sound(Click,370+deepest*98);
    }
    void tick(Session& s,const Input& in){
        if(win>0){
            if(++win>115)reset(s,round+1);
            else if(win==18||win==36)s.sound(Pluck,win==18?782:1046,6);
            return;
        }
        if(elapsed<120*5999)++elapsed;
        bool slow=in.on(press);
        V force=inside(V{in.dx(),in.dy()},1);
        velocity=inside(velocity*(slow?.89f:.973f)+force*(step*(slow?334.f:452.f)),108);
        ballPos=ballPos+velocity*step;
        float len=ballPos.len();
        if(len>58.4f){V n=ballPos.unit();ballPos=n*58.4f;rebound(n*(-1),s);len=58.4f;}
        for(auto& w:wall){
            if(fabsf(len-w.r)>3.96f)continue;
            // Inside a cutout the nearest wall point is one of its two ends.
            V n=ballPos.unit(),near=n*w.r;
            if((near-w.gate).len2()<(w.l-w.gate).len2()){
                near=(ballPos-w.l).len2()<(ballPos-w.rim).len2()?w.l:w.rim;
            }
            V diff=ballPos-near;
            if(diff.len2()<3.96f*3.96f){
                n=diff.unit();ballPos=near+n*3.96f;rebound(n,s);
            }
        }
        for(int i=3;i>=0;--i)if(len<wall[i].r-3.5f&&4-i>deepest){
            deepest=4-i;s.sound(Pluck,400+63*deepest,6);
        }
        if(len<=6.5f){
            win=1;velocity={};ballPos={};++s.score;
            s.sound(Pluck,585);s.burst({},s.a,29,116);
        }
    }
    void draw(Screen& d,const Session& s)const{
        for(auto& w:wall){
            float a=w.gap+w.half,span=tau-2*w.half;
            arc(d,w.r+.65f,a,span,dim(s.a,13));arc(d,w.r,a,span,s.b);
        }
        d.ring(67,116,6,dim(s.a,15));d.disc(67,116,1,s.a);
        if(win)arc(d,win*.49f,-quarter,tau,dim(s.a,32-win/4));
        ball(d,ballPos,3,s.b,true);
    }
};
} // namespace orbit
