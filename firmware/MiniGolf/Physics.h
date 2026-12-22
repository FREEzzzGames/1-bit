#pragma once
#include "Course.h"
namespace golf {
enum Outcome { Flying,Rest,Cup,Splash };
struct Motion {
    V p,v;
    int age=0,gateWait=0,contact=0,bumps=0,teleports=0;
    Kind surface=Rock;
    Outcome state=Rest;
    void launch(V origin,float angle,float power){
        p=origin;v=polar(angle,14+power*299);
        age=gateWait=contact=bumps=teleports=0;state=Flying;surface=Rock;
    }
    void hit(V normal,float depth,V wallSpeed,float bounce,Session* s,Kind type){
        p=p+normal*(depth+.018f);
        float speed=(v-wallSpeed).dot(normal);
        if(speed>=0)return;
        v=v-normal*((1+bounce)*speed);
        if(type==Bumper)v=v+normal*42;
        v=inside(v,318.f);++bumps;
        if(!contact&&s&&speed< -8){
            if(type==Bumper)s->sound(Boing,777,1,pink);
            else s->sound(Click,305+int(fminf(340,-speed)),1,amber);
            contact=5;
        }
    }
    Outcome advance(const Course& c,uint32_t time,Session* sound=nullptr){
        if(state!=Flying)return state;
        ++age;if(contact)--contact;if(gateWait)--gateWait;
        constexpr float dt=step*.5f;
        for(int sub=0;sub<2;sub++){
            p=p+v*dt;surface=Rock;
            V force{};
            for(int j=0;j<c.features;j++){
                const auto& it=c.item[j];
                V diff=p-it.p;
                if(diff.len2()>(it.r+6)*(it.r+6))continue;
                if(it.kind==Mill){
                    V blade=it.arm(time);float spin=it.rate;
                    for(int axis=0;axis<2;axis++){
                        V on=blade*bound((p-it.p).dot(blade)/blade.len2(),-1.f,1.f);
                        V gap=p-it.p-on;float rad=on.len2()<5?golfR+3.4f:golfR+1.65f;
                        if(gap.len2()<rad*rad)hit(gap.unit(),rad-gap.len(),toward(on)*spin,.83f,sound,Mill);
                        blade=toward(blade);
                    }
                }else if(it.kind==Bumper||it.kind==Rock){
                    float rad=it.r+golfR;
                    if(diff.len2()<rad*rad)hit(diff.unit(),rad-diff.len(),{},it.kind==Rock?.75f:1.04f,sound,it.kind);
                }else if(diff.len2()<it.r*it.r){
                    surface=it.kind;
                    if(it.kind==Gate&&!gateWait){
                        const auto& dest=c.item[1-j];gateWait=43;
                        p=dest.p+dest.dir*8.6f;
                        v=dest.dir*bound(v.len()*.72f,40.f,220.f);++teleports;
                        if(sound)sound->sound(Boing,683,2,teal);
                        break;
                    }
                    if(it.kind==Water||it.kind==Lava){
                        if(diff.len()<=it.r-1.6f){
                            if(sound)sound->sound(Shard,it.kind==Water?380:230,1,it.kind==Water?blue:red);
                            state=Splash;v={};return state;
                        }
                    }
                    if(it.kind==Flow)force=force+it.dir*263;
                }
            }
            // Resolve the moving barriers first, then project onto the turf.
            V n;float margin=c.field(p,&n);
            if(margin<golfR)hit(n,golfR-margin,{},.806f,sound,Rock);
            v=inside(v+force*dt,318);
            float speed=v.len();
            float resistance=surface==Sand?337.f:surface==Frost?27.f:107.f;
            if(speed>0)v=v*fmaxf(0,1.f-resistance*dt/speed);
            float range=(p-c.cup).len();
            if(range<4.85f&&speed<163.f-range*13.f){
                state=Cup;v={};p=c.cup;
                if(sound)sound->sound(Pluck,622,2,mint);
                return state;
            }
            if(range<8&&speed<66)v=v+(c.cup-p)*(dt*39);
        }
        if((v.len2()<1.25f&&surface!=Flow)||age>=840){
            state=Rest;v={};
        }
        return state;
    }
};
inline float pace(float distance){
    return bound((sqrtf(2*107.f*distance+144.f)-14.f)/299.f,.03f,1.f);
}
} // namespace golf
