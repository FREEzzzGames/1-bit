#pragma once
#include "../firmware/MiniGolf/Physics.h"
// Test player. It may inspect the geometry but only applies legal shots.
namespace golftest {
using namespace golf;
struct Command {float angle=0,power=0;int wait=0;};
inline float progress(const Course& c,V p){
    int i=c.nearSegment(p);
    V a=c.nodes[i],b=c.nodes[i+1];V d=b-a;
    float t=bound((p-a).dot(d)/d.len2(),0.f,1.f);
    float off=(p-a-d*t).len();
    return i+t-.018f*off-.012f*(p-c.cup).len();
}
inline Command choose(const Course& c,V origin,uint32_t tick,Rng& rng,int batch=92){
    Command best;float merit=-1.e6f;
    int leg=c.nearSegment(origin)+1;
    for(int k=0;k<batch;k++){
        V point=k==0?c.cup:c.nodes[smaller(c.n-1,leg+(k%3))];
        if(c.split>=0&&leg<=c.split)point=c.nodes[c.split];
        float dist=(point-origin).len();
        Command cmd={bearing(point-origin),pace(dist),0};
        if(k>2){
            cmd.angle+=rng.noise()*(k%5==1?3.13f:.42f);
            cmd.power=bound(cmd.power*(1.18f+.65f*rng.noise()),.06f,1.f);
            if(c.world==Windmills||c.world==Volcano||c.world==Pinball)cmd.wait=rng.pick(112);
        }
        Motion t;t.launch(origin,cmd.angle,cmd.power);
        while(t.state==Flying)t.advance(c,tick+cmd.wait+t.age+1);
        if(t.state==Cup)return cmd;
        if(t.state==Splash)continue;
        float value=progress(c,t.p)+rng.noise()*.04f;
        if(value>merit&&(t.p-origin).len()>3){merit=value;best=cmd;}
    }
    if(!best.power)return {rng.noise()*3.14f,.46f,0};
    return best;
}
}
