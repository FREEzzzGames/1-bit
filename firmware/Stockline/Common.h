#pragma once
#include <initializer_list>
#include "Screen.h"

namespace stock {

enum Key : uint32_t {
    Left=1, Right=2, Up=4, Down=8, Fire=16, AcceptKey=16, Exit=32, Pause=64,
    Reset=128, Sound=256, Help=512, Light=1024, Assist=2048, Stats=4096, Lamps=8192
};
constexpr uint32_t press=Fire|AcceptKey;
inline uint32_t keyFor(char c){
    uint32_t result=0;
    if(c>='A'&&c<='Z')c+='a'-'A';
    switch(c){
        case ',':case '<':result|=Left;break;
        case 'l':result|=Right;break;
        case '9':case '(':result|=Up;break;
        case '0':case ')':result|=Down;break;
        case ' ':result|=Fire;break;
        case 'q':result|=Exit;break;
        case 'p':result|=Pause;break;
        case 'r':result|=Reset;break;
        case 'm':result|=Sound;break;
        case 'h':result|=Help;break;
        case 'b':result|=Light;break;
        case 'a':result|=Assist;break;
        case 't':result|=Stats;break;
        case 'f':result|=Lamps;break;
    }
    return result;
}
struct Input {
    uint32_t held=0,tap=0;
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
inline float slide(float a,float target,float cap){return a+bound(target-a,-cap,cap);}
} // namespace stock
