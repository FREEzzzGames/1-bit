#pragma once
#include <initializer_list>
#include "Screen.h"

namespace orbit {
enum Key : uint32_t {
    Left=1, Right=2, Up=4, Down=8, Fire=16, AcceptKey=32, Exit=64, Pause=128,
    Reset=256, Color=512, Sound=1024, Cal=2048, Help=4096, Light=8192,
    Tilt=16384, Axis=32768, Variant=65536, Led=131072, Clean=262144,
    Key1=1UL<<20
};
struct Input {
    uint32_t held=0, tap=0;
    float x=0,y=0,twist=0;
    bool shake=false;
    bool hit(uint32_t key)const{return (tap&key)!=0;}
    bool on(uint32_t key)const{return ((held|tap)&key)!=0;}
    float dx()const{return on(Left|Right)?float(on(Right))-on(Left):x;}
    float dy()const{return on(Up|Down)?float(on(Down))-on(Up):y;}
};
struct Rng {
    uint32_t state=0x8183a552;
    uint32_t next(){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
    int pick(int n){return int(next()%n);}
    float noise(){return (int(next()&65535)-32768)/32768.f;}
};
struct Particle {
    V p,v;
    int life=0;
    Ink color=0;
};
constexpr uint32_t press=Fire|AcceptKey;
constexpr float quarter=tau*.25f;
constexpr V hub={67,116};
constexpr float radius=62.f;
constexpr int count=9;
enum Timbre { Pluck, Click, Shard, Boing };
struct Note { Timbre kind; int pitch,channel; };
struct Session {
    uint32_t ticks=0;
    int score=0,flash=0,nNotes=0,pt=0;
    Ink a=blue, b=ice, led=blue;
    bool finished=false,muted=false;
    Rng rng,fx;
    Particle parts[56];
    Note notes[8];
    void clear(){
        ticks=score=flash=nNotes=pt=0;finished=false;
        for(auto& p:parts)p.life=0;
    }
    void sound(Timbre kind,int hz,int channel=5){
        if(muted)return;
        led=a;flash=10;
        // A display frame may cover several simulation steps. Keep the last
        // event per voice so that a chord never cancels a neighbouring string.
        for(int i=0;i<nNotes;++i)if(notes[i].channel==channel){
            notes[i]={kind,hz,channel};return;
        }
        if(nNotes<8)notes[nNotes++]={kind,hz,channel};
    }
    void burst(V p,Ink c,int n=9,float speed=70.f){
        for(int i=0;i<n;++i){
            parts[pt]={p+hub,polar(fx.noise()*tau,speed*(.69f+.31f*fx.noise())),22+fx.pick(25),c};
            pt=(pt+1)%56;
        }
    }
    void tick(){
        ++ticks;if(flash>0)--flash;
        for(auto& sp:parts)if(sp.life>0){
            --sp.life;sp.p=sp.p+sp.v*step;sp.v.y+=100*step;
        }
    }
    void sparks(Screen& d)const{
        for(auto& sp:parts)if(sp.life>0)
            d.box(ir(sp.p.x),ir(sp.p.y),sp.life>31?2:1,sp.life>31?2:1,dim(sp.color,sp.life));
    }
};
inline float angleWrap(float a){
    while(a>tau*.5f)a-=tau;
    while(a< -tau*.5f)a+=tau;
    return a;
}
inline V rotated(V p,V q){return {p.x*q.x-p.y*q.y,p.x*q.y+p.y*q.x};}
inline V inside(V p,float r){return p.len2()>r*r?p.unit()*r:p;}
// Antialiased strokes in local dial coordinates.
inline void blend(Screen& d,int x,int y,Ink c,int f){
    if(unsigned(x)>=W||unsigned(y)>=H||f<=0)return;
    Ink& px=d.pix[d.offset(x,y)];px=(f>=32)?c:mix(px,c,f);
}
inline void stroke(Screen& d,V p,V q,Ink c){
    p=p+hub;q=q+hub;
    bool steep=fabsf(p.x-q.x)<fabsf(p.y-q.y);
    if(steep){p={p.y,p.x};q={q.y,q.x};}
    if(p.x>q.x){V tmp=p;p=q;q=tmp;}
    float m=(q.y-p.y)/fmaxf(q.x-p.x,.001f);
    int l=ir(p.x),r=ir(q.x);float yy=p.y+(l-p.x)*m;
    for(int x=l;x<=r;++x,yy+=m){
        int y=int(floorf(yy)),alpha=ir((yy-y)*32);
        if(steep){blend(d,y,x,c,32-alpha);blend(d,y+1,x,c,alpha);}
        else {blend(d,x,y,c,32-alpha);blend(d,x,y+1,c,alpha);}
    }
}
inline void arc(Screen& d,float r,float a,float span,Ink c){
    int n=int(r*span*.35f)+3;
    V p=polar(a,r),spin=polar(span/n);
    for(int i=0;i<n;i++){V q=rotated(p,spin);stroke(d,p,q,c);p=q;}
}
inline void ball(Screen& d,V p,int r,Ink c,bool lit=false){
    int x=ir(hub.x+p.x),y=ir(hub.y+p.y);
    if(lit){
        d.disc(x,y,r+3,dim(c,3));d.disc(x,y,r+2,dim(c,7));
        d.disc(x,y,r+1,dim(c,16));
    }
    d.disc(x,y,r,c);
}
inline void capsule(Screen& d,int x,int y,int r,int half,Ink c){
    d.box(x-half,y-r,2*half+1,2*r+1,c);
    d.disc(x-half,y,r,c);d.disc(x+half,y,r,c);
}
inline void halo(Screen& d,V p,V q,Ink c){
    d.tube(p+hub,q+hub,2,dim(c,4));d.tube(p+hub,q+hub,1,dim(c,15));
}
} // namespace orbit
