#pragma once
#include <initializer_list>
#include "Screen.h"

namespace golf {

enum Key : uint32_t {
    Left=1, Right=2, Up=4, Down=8, Fire=16, AcceptKey=16, Exit=32, Pause=64,
    Reset=128, Color=256, Sound=512, Cal=1024, Help=2048, Light=4096, Tilt=8192, Axis=16384,
    Variant=32768, Less=65536, GuideLine=131072, More=1UL<<18, Key1=1UL<<19,
    Gain=1UL<<29, Lock=1UL<<30, Undo=1UL<<31
};
constexpr uint32_t press=Fire|AcceptKey;
struct Input {
    uint32_t held=0,tap=0;
    float twist=0;
    bool hit(uint32_t key)const{return (tap&key)!=0;}
    bool on(uint32_t key)const{return ((held|tap)&key)!=0;}
    int dx()const{return int(on(Right))-int(on(Left));}
    int dy()const{return int(on(Down))-int(on(Up));}
};
struct Rng {
    uint32_t state=0x8183a552;
    uint32_t next(){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
    int pick(int n){return int(next()%n);}
    float noise(){return (int(next()&65535)-32768)/32768.f;}
};
constexpr float quarter=tau*.25f;
constexpr V hub={67,120};
constexpr Ink amber=rgb(255,199,92),teal=rgb(38,235,200),muted=rgb(132,152,172);
constexpr V toward(V v){return {-v.y,v.x};}
inline float bearing(V v){return atan2f(v.y,v.x);}
inline float cross(V v,V w){return v.x*w.y-v.y*w.x;}
inline int rounded(float x){return int(x+(x<0?-.5f:.5f));}
inline int smaller(int a,int b){return a<b?a:b;}
inline int larger(int a,int b){return a>b?a:b;}

enum Timbre { Pluck, Click, Shard, Boing };
struct Note { Timbre kind; int pitch,channel; };
struct Session {
    int flash=0,nNotes=0;
    Ink a=teal,led=amber;
    Rng rng;
    Note notes[8];
    void sound(Timbre kind,int hz,int channel=5,Ink c=amber){
        led=c;flash=10;
        for(int i=0;i<nNotes;++i)if(notes[i].channel==channel){
            notes[i]={kind,hz,channel};return;
        }
        if(nNotes<8)notes[nNotes++]={kind,hz,channel};
    }
};
inline float angleWrap(float a){
    while(a>tau*.5f)a-=tau;
    while(a< -tau*.5f)a+=tau;
    return a;
}
inline V rotated(V p,V q){return {p.x*q.x-p.y*q.y,p.x*q.y+p.y*q.x};}
inline V inside(V p,float r){return p.len2()>r*r?p.unit()*r:p;}
// Antialiased strokes in local coordinates.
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
inline void capsule(Screen& d,int x,int y,int r,int half,Ink c){
    d.box(x-half,y-r,2*half+1,2*r+1,c);
    d.disc(x-half,y,r,c);d.disc(x+half,y,r,c);
}
} // namespace golf
