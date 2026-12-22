#pragma once
#include "Common.h"

namespace orbit {
struct Zipper {
    float open=.28f,speed=0,goal=-1;
    int side=0;
    void tick(Session& s,const Input& in){
        float control=in.dy();
        if(in.on(Left|Right))control=in.dx();
        if(in.hit(press)||in.shake)goal=(goal>=0?goal:open)>.5f?0:1;
        if(in.on(Up|Down|Left|Right))goal=-1;
        if(goal>=0)control=bound((goal-open)*17,-1.f,1.f);
        speed+=.26f*(control*2.15f-speed);
        int prev=ir(open*22);
        open=bound(open+speed*step,0.f,1.f);
        if(goal>=0&&fabsf(goal-open)<.005f){open=goal;goal=-1;speed=0;}
        if(ir(open*22)!=prev)s.sound(Click,(speed>0?447:602)+prev%3*49);
        if(open==0||open==1){
            int end=open==0?-1:1;
            if(side!=end){++s.score;side=end;s.sound(Click,264,6);}
            speed=0;
        }
    }
    void draw(Screen& d,const Session& s,bool glow)const{
        int pos=ir(67+open*98);
        for(int i=0;i<24;i++){
            int y=66+int(i*4.35f);float u=bound((pos-y)/40.f,0.f,1.f);
            int spread=ir(4+15*u*u*(3-2*u));
            Ink ink=(y<pos&&!glow)?dim(s.a,13):s.b;
            if(glow&&y<pos)d.box(67-spread,y,2*spread+1,1,dim(s.a,11));
            for(int j:{-1,1}){
                int x=67+spread*j;
                if(glow)d.box(x-4,y-1,9,4,dim(s.a,9));
                d.box(x-3,y,7,2,ink);
                if(glow)d.box(x-3,y+2,7,1,s.a);
            }
        }
        if(glow)for(int r=4;r>0;--r)capsule(d,67,pos,6+r,4,dim(s.a,24-r*5));
        capsule(d,67,pos,6,4,s.b);capsule(d,67,pos,3,1,glow?dim(s.a,8):dark);
        if(glow)d.box(65,pos-3,5,1,s.a);
    }
};
struct Harp {
    struct Cord {float offset=0,velocity=0,envelope=0;};
    Cord string[5];
    int dir=1,next=-1,delayTicks=0,last=-1,scale=0;
    float finger=0;
    void pluck(Session& s,int i,int sign){
        static const int tones[3][5]={{523,587,659,784,880},{392,466,523,587,698},{440,554,659,831,988}};
        string[i]={sign*10.f,sign*60.f,1};
        last=i;s.sound(Pluck,tones[scale][i],i);++s.score;
    }
    void tick(Session& s,const Input& in){
        if(in.hit(Up|Down|Variant))scale=(scale+(in.hit(Down)?2:1))%3;
        for(int i=0;i<5;i++){
            auto& w=string[i];
            float rate=43.f+i*5.f;
            w.velocity+=(-w.offset*rate*rate-9.2f*w.velocity)*step;
            w.offset+=w.velocity*step;w.envelope*=.977f;
        }
        bool manual=false;
        for(int i=0;i<5;i++)if(in.hit(Key1<<i)){
            pluck(s,i,1);manual=true;next=-1;
        }
        if(in.hit(press|Left|Right)||in.shake){
            if(in.hit(Left))dir=-1;
            else if(in.hit(Right))dir=1;
            else dir=last>=2?-1:1;
            next=dir>0?0:4;delayTicks=0;
        }
        if(next>=0){
            if(delayTicks>0)--delayTicks;
            else{
                pluck(s,next,dir);next+=dir;delayTicks=7;
                if(next<0||next>4)next=-1;
            }
        }else if(!manual){
            float old=finger;
            finger+=.136f*(in.x*1.25f-finger);
            for(int i=0;i<5;i++){
                float target=(i-2)*.465f;
                if((old<target&&finger>=target)||(old>target&&finger<=target))
                    pluck(s,i,finger>old?1:-1);
            }
        }
    }
    void draw(Screen& d,const Session& s)const{
        const V axis={.393f,.9195f},normal={.9195f,-.393f};
        for(int i=0;i<5;++i){
            float x=(i-2)*21.f,h=sqrtf(56.5f*56.5f-x*x);
            const auto& w=string[i];
            V p[17];
            for(int j=0;j<=16;++j){
                float u=(j-8)/8.f;
                p[j]=normal*(x+w.offset*(1-u*u))+axis*(h*u);
            }
            int brightness=ir(18*w.envelope);
            for(int j=1;j<=16;j++){
                d.tube(hub+p[j-1],hub+p[j],2,dim(s.a,4+brightness/2));
                d.tube(hub+p[j-1],hub+p[j],1,dim(s.a,14+brightness));
            }
            for(int j=1;j<=16;j++)stroke(d,p[j-1],p[j],mix(s.a,s.b,14+brightness));
            for(int j:{0,16}){
                ball(d,p[j],2,s.a);ball(d,p[j],1,s.b);
            }
        }
    }
};
struct SpringToy {
    float h=81,v=0,x=0;
    bool held=false;
    int detent=0;
    void tick(Session& s,const Input& in){
        bool push=in.on(press|Down);
        if(in.shake||in.hit(Up)){v=297;s.sound(Boing,625);}
        if(push&&!held){v=-410;s.sound(Click,320);}
        if(!push&&held){
            ++s.score;v=fmaxf(v,152);s.sound(Boing,385+int(h));
        }
        held=push;
        x+=.083f*(in.dx()*19-x);
        float rest=held?19.f:81.f-in.y*10;
        float force=held?450:196,drag=held?37:6.35f;
        v+=(force*(rest-h)-drag*v)*step;
        h+=v*step;
        if(h<18||h>104){h=bound(h,18.f,104.f);v*=-.42f;}
        if(int(h/9)!=detent&&held)s.sound(Click,415+int(h*4));
        detent=int(h/9);
    }
    void draw(Screen& d,const Session& s)const{
        V p[13];float head=54-h;
        for(int i=0;i<=12;++i){
            float t=i/12.f;
            p[i]={x*t+(i==0||i==12?0:i%2?12.f:-12.f),50.f+(head+8-50)*t};
        }
        for(int i=1;i<=12;++i)halo(d,p[i-1],p[i],s.a);
        for(int i=1;i<=12;++i)d.tube(hub+p[i-1],hub+p[i],1,s.b);
        int px=67+ir(22+x)-22,py=ir(116+head);
        for(int i=3;i>=1;--i){
            capsule(d,px,py,9+i,10,dim(s.a,23-6*i));capsule(d,67,169,3+i,13,dim(s.a,23-i*6));
        }
        capsule(d,67,169,3,13,s.b);
        capsule(d,px,py,9,10,s.b);d.disc(px,py,4,s.a);d.disc(px,py,3,panel);
    }
};
struct Rotor {
    float angle=0,omega=0,travel=0;
    int cooldown=0,peak=0;
    void tick(Session& s,const Input& in){
        if(cooldown)--cooldown;
        if(in.hit(Left|Right|press)||in.shake){
            int dir=in.hit(Left)?-1:in.hit(Right)?1:(omega<0?-1:1);
            if(dir*omega<0)omega=0;
            omega+=dir*12.7f;
        }
        if(in.on(Left|Right))omega+=in.dx()*step*18;
        if(fabsf(in.twist)>52&&!cooldown){
            omega-=bound(in.twist*.052f,-18.f,18.f);cooldown=31;
        }
        if(in.on(Down))omega*=.91f;
        float mag=fmaxf(0.f,fabsf(omega)*.9984f-.0065f);
        omega=copysignf(fminf(mag,43.f),omega);
        if(fabsf(omega)<.028f)omega=0;
        int rpm=ir(fabsf(omega)*60/tau);if(rpm>peak)peak=rpm;
        angle=angleWrap(angle+omega*step);
        int tooth=int(travel*8/tau);
        travel+=fabsf(omega)*step;
        if(int(travel*8/tau)!=tooth)s.sound(Click,336+rpm);
        if(travel>=tau){travel-=tau;++s.score;}
    }
    void draw(Screen& d,const Session& s)const{
        for(int trail=6;trail>=1&&fabsf(omega)>1.2f;--trail){
            Ink color=dim(s.a,19-trail*3);
            for(int i=0;i<3;i++){
                V p=polar(angle+i*tau/3-omega*trail*.0055f,36);
                ball(d,p,13,color);d.tube(hub,p+hub,4,color);
            }
        }
        for(int pass=3;pass>=0;--pass){
            Ink col=pass==0?s.b:dim(s.a,31-pass*8);
            for(int i=0;i<3;i++){
                V p=polar(angle+i*tau/3,36);d.tube(hub,p+hub,4+pass,col);
                ball(d,p,13+pass,col);
            }
            ball(d,{},10+pass,col);
        }
        for(int i=0;i<4;i++){
            V p=i<3?polar(angle+i*tau/3,36):V{};
            ball(d,p,5,s.a);ball(d,p,4,dim(s.a,6));
        }
    }
};
} // namespace orbit
