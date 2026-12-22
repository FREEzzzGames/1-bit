#pragma once
#include "Common.h"

namespace orbit {
struct Cradle {
    static constexpr float arm=52.f,limit=.72f;
    struct Bob {float angle=0,vel=0;};
    Bob b[5];
    int group=1,pull=0,last=1,cooldown=0,gesture=0;
    float lift=0;
    static V pivot(int i){return {float(12*(i-2)),-32.f};}
    V point(int i)const{return pivot(i)+V{sinf(b[i].angle)*arm,cosf(b[i].angle)*arm};}
    void raise(int side){
        for(int i=0;i<5;++i){
            bool selected=side<0?i<group:i>=5-group;
            b[i]={selected?lift*side:0,0};
        }
    }
    void tick(Session& s,const Input& in){
        if(cooldown)--cooldown;
        if(gesture)--gesture;
        if(in.hit(Up|Variant)){group=3-group;s.sound(Click,500+135*group);}
        if(in.hit(Down)){for(auto& t:b)t={};pull=0;return;}
        int side=in.on(Left)?-1:in.on(Right)?1:in.on(press)?(pull?pull:-last):0;
        if(side){
            if(side!=pull){lift=.24f;pull=side;last=pull;}
            lift=fminf(limit,lift+step*1.95f);raise(side);return;
        }
        if(pull)pull=0;
        else if(in.shake||(!gesture&&fabsf(in.twist)>139)){
            lift=.677f;last=in.shake?-last:(in.twist>0?1:-1);raise(last);gesture=89;
        }
        // Pendulum angles are integrated in radians. A contact impulse acts
        // only along the two tangents. The supports take the radial component.
        for(int sub=0;sub<2;++sub){
            V pos[5],tan[5];
            for(int i=0;i<5;i++){
                Bob& v=b[i];
                v.vel-=sinf(v.angle)*25.4f*(.5f*step);
                v.vel*=.99972f;
                v.angle+=v.vel*(.5f*step);
                if(fabsf(v.angle)>limit){v.angle=copysignf(limit,v.angle);v.vel*=-.75f;}
                pos[i]=point(i);tan[i]={cosf(v.angle),-sinf(v.angle)};
            }
            float impulse=0;
            // Alternating sweep order lets an impulse traverse a touching row
            // within the same substep, from either side or both at once.
            for(int pass=0;pass<4;++pass)for(int j=0;j<4;++j){
                int i=pass%2?3-j:j;V delta=pos[i+1]-pos[i];
                if(delta.len2()>144.005f)continue;
                V n=delta.unit();
                float a=n.dot(tan[i]),c=n.dot(tan[i+1]);
                float inv=1.f/fmaxf(.1f,a*a+c*c);
                float close=a*b[i].vel-c*b[i+1].vel;
                if(close>0){
                    float kick=1.992f*close*inv;
                    b[i].vel-=kick*a;b[i+1].vel+=kick*c;impulse=fmaxf(impulse,kick);
                }
                float slip=fmaxf(0,12-delta.len())*inv/arm;
                b[i].angle-=slip*a;b[i+1].angle+=slip*c;
                pos[i]=pos[i]-tan[i]*(slip*a*arm);
                pos[i+1]=pos[i+1]+tan[i+1]*(slip*c*arm);
            }
            if(impulse>.44f&&!cooldown){
                cooldown=17;s.sound(Click,579+int(impulse*86));++s.score;
            }
        }
    }
    void draw(Screen& d,const Session& s)const{
        for(int i=0;i<5;i++){
            V p=point(i);
            stroke(d,pivot(i),p,s.a);ball(d,pivot(i),1,s.b);
            if(fabsf(b[i].vel)>.37f)ball(d,p-V{1,0}*b[i].vel,6,dim(s.a,7));
        }
        capsule(d,67,84,1,39,s.b);
        for(int i=0;i<5;i++)ball(d,point(i),9,dim(s.a,5));
        for(int i=0;i<5;i++)ball(d,point(i),7,dim(s.a,17));
        for(int i=0;i<5;i++)ball(d,point(i),6,s.b);
    }
};
} // namespace orbit
