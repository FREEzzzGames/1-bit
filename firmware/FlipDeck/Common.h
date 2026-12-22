#pragma once
#include "Screen.h"

namespace flip {
enum Key : uint32_t {
    Left=1, Right=2, Up=4, Down=8, Fire=16, AcceptKey=32, Exit=64, Pause=128,
    Reset=256, Color=512, Sound=1024, Cal=2048, Help=4096, Light=8192,
    Tilt=16384, Axis=32768, Voice=65536, Led=131072, Flip=262144,
    Key1=1UL<<20
};
struct Input {
    uint32_t held=0, tap=0;
    float x=0,y=0,twist=0,wind=0;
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
struct Session {
    uint32_t ticks=0;
    int score=0,flash=0,note=0,ms=0,pt=0;
    Ink a=red,b=cyan,led=red;
    bool finished=false,mic=false;
    Rng rng,fx;
    Particle parts[56];
    void event(int hz,int duration,Ink c){
        note=hz;ms=duration;led=c;flash=14;
    }
    void burst(V p,Ink c,int n=9,float speed=70.f){
        for(int i=0;i<n;++i){
            parts[pt]={p,polar(fx.noise()*tau,speed*(.69f+.31f*fx.noise())),22+fx.pick(25),c};
            pt=(pt+1)%56;
        }
    }
    void gain(int n,V p,Ink c,int freq=840,int count=9){
        score=bound(score+n,0,9999999); burst(p,c,count);event(freq,48,c);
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
constexpr const char* names[]={"VOLT","BREAKER","ORBIT","RIFT","INVASION","POP IT","TURBINE","MAZE","HOURGLASS","ECHO"};
constexpr const char* goals[]={
    "ЗАЖГИ ТРИ БАМПЕРА","РАЗБЕЙ ВСЕ БЛОКИ","ОТКРОЙ ЯДРО","ПРЫГАЙ В ПОРТАЛЫ","СБЕЙ ВСЕ ДРОНЫ",
    "ЛОПНИ ВСЕ ПУЗЫРИ","РАЗГОНИ РОТОР","СОБЕРИ КРИСТАЛЛЫ","НАПОЛНИ СБОРНИК","ПОВТОРИ МЕЛОДИЮ"};
constexpr const char* tips[]={
    "ПРИЗ - ВТОРОЙ ШАР","ЗА РЯДЫ ДАЮТ БОНУС","СБЕЙ ТРИ СПУТНИКА","ПОТОМ БЕЙ В РОМБ","БЕРЕГИ ЩИТ",
    "ДЕРЖИ ПРОБЕЛ","A D ПО ОЧЕРЕДИ","ПРОБЕЛ - ТОРМОЗ","ПРОБЕЛ - ЗАТВОР","КЛАВИШИ 1 2 3 4"};
inline void banner(Screen& d,int y,const char* s,Ink c){
    int w=6*d.length(s)+12;int x=67-w/2;
    d.box(x,y,w,17,panel);d.box(x,y,2,17,c);d.box(x+w-2,y,2,17,c);d.center(y+5,s,ice);
}
inline void footer(Screen& d,const char* s,Ink c){
    d.box(0,225,W,15,dark);d.box(5,225,125,1,dim(c,11));d.center(230,s,c);
}
} // namespace flip
