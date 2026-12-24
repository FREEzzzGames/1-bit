#pragma once
#include "../src/Render.h"
// This fixture feeds physical tilt samples and a debounced button into the game.
// No route, collision, score or landing overrides.
namespace test {
using namespace rail;
struct Pilot{
    IMU imu;OneButton button;float lastR=0,lastP=0;
    uint32_t stepNo=0;
    Pilot(){imu.apply(Zero{});}
    void tick(Game& g){
        const auto& f=g.live;
        Segment e=segment(g.data.seed,f.index);
        float eta=(e.start-f.pos)/zones[e.zone].speed;
        float r=0,p=0;bool down=false;
        if(!g.patrol&&!g.tape.playing){
            if(e.kind==Gate||e.kind==Relic)r=(f.handled?0:e.target*.65f);
            if(e.kind==Bar&&eta<.6f&&eta>-.19f)p=.72f;
            if(e.kind==Node&&eta<.37f&&f.pos<e.start+8.8f)down=true;
            if(e.kind==Gap&&eta<.43f&&eta>.32f)down=true;
            if(f.phase==AIRBORNE){
                p=-.48f;
                down=f.remaining()<.167f&&f.remaining()>.066f;
            }
        }
        float R=r*(FULL_ROLL-DEAD_DEG)+(r==0?0:copysignf(DEAD_DEG,r));
        float P=p*(FULL_PITCH-DEAD_DEG)+(p==0?0:copysignf(DEAD_DEG,p));
        float x=-sinf(R*.01745329f),y=-sinf(P*.01745329f);
        Sample sample{{x,y,sqrtf(1-x*x-y*y)},{-(P-lastP)/DT,(R-lastR)/DT,0}};
        lastR=R;lastP=P;
        imu.update(sample,DT,0,0);
        button.sample(down,uint32_t((uint64_t(stepNo++)*1000)/60));
        g.tick(imu.out,button.take());if(g.swallow)button.swallow();
    }
};
}
