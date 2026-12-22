#pragma once
#include "Screen.h"
#include <initializer_list>
#include <stdlib.h>

namespace dice {
constexpr Ink abyss=rgb(7,8,18),plate=rgb(22,24,44),lineInk=rgb(47,51,79),
    plain=rgb(187,193,215),mist=rgb(136,144,177),lemon=rgb(255,215,75),
    coral=rgb(255,79,98),aqua=rgb(36,240,219),purple=rgb(153,112,255);
constexpr Ink colors[]={aqua,coral,lemon,rgb(103,159,255),rgb(207,133,255),ice};
constexpr const char* palette[]={"МЯТА","РУБИН","ЯНТАРЬ","САПФИР","АМЕТИСТ","СНЕГ"};
inline int wrap(int k,int n){return (k%n+n)%n;}
inline int minI(int a,int b){return a<b?a:b;}
inline int maxI(int a,int b){return a>b?a:b;}
inline int rnd(float f){return int(f+(f<0?-.5f:.5f));}
inline int bits(int x){int n=0;for(;x;x&=x-1)++n;return n;}
enum Key:uint32_t {
    Left=1,Right=2,Up=4,Down=8,Fire=16,AcceptKey=32,Exit=64,Help=128,
    Sound=256,Light=512,Stats=1024,Edit=2048,Change=4096,Tab=8192,New=16384,
    Plus=32768,Minus=65536,Clear=131072,Speed=262144,SaveKey=524288,Num1=1048576
};
constexpr uint32_t press=Fire|AcceptKey;
inline uint32_t keyFor(char c){
    if(c>='A'&&c<='Z')c+='a'-'A';
    if(c>='1'&&c<='8')return Num1<<(c-'1');
    switch(c){
        case '9':case 'w':return Up;
        case '0':case 's':return Down;
        case 'a':case ',':case '<':return Left;
        case 'd':case 'l':return Right;
        case ' ':return Fire;
        case 'q':return Exit;
        case 'h':return Help;
        case 'm':return Sound;
        case 'b':return Light;
        case 't':return Stats;
        case 'e':return Edit;
        case 'c':return Change;
        case 'g':return Tab;
        case 'n':return New;
        case '=':case '+':case 'i':return Plus;
        case '-':case 'k':return Minus;
        case 'x':return Clear;
        case 'v':return Speed;
        case 'f':return SaveKey;
    }
    return 0;
}
struct Input {
    uint32_t held=0,tap=0;bool shake=false;
    bool hit(uint32_t key)const{return (tap&key)!=0;}
    bool on(uint32_t key)const{return ((held|tap)&key)!=0;}
    int dx()const{return int(on(Right))-int(on(Left));}
    int dy()const{return int(on(Down))-int(on(Up));}
    int digit()const{
        for(int i=0;i<8;i++)if(hit(Num1<<i))return i+1;
        return 0;
    }
};
// Device rolls draw fresh words from esp_random. Simulations and cosmetic
// effects use a repeatable, independent stream. Reject the incomplete bucket.
struct Rng {
    uint32_t state=1337;
    uint32_t (*source)()=nullptr;
    uint32_t next(){
        if(source)return source();
        state+=0x9e3779b9u;
        uint32_t x=state;
        x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);
    }
    int pick(int n){
        uint32_t m=uint32_t(n),lo=(0u-m)%m,x;
        do{x=next();}while(x<lo);
        return int(x%m);
    }
    float noise(){return int(next()&65535)/32768.f-1.f;}
};
struct Shake {
    float x=0,y=0,z=1;
    int warm=15,window=0,lock=0,calm=0;
    bool read(float a,float b,float c,int power){
        if(!isfinite(a)||!isfinite(b)||!isfinite(c)||!power)return false;
        float dx=a-x,dy=b-y,dz=c-z;
        x=a;y=b;z=c;
        float change=dx*dx+dy*dy+dz*dz;
        if(warm){--warm;return false;}
        if(lock){--lock;window=0;calm=0;return false;}
        if(change<.05f)calm=minI(10,calm+1);
        if(window)--window;
        float threshold=power==1?1.08f:.48f;
        if(change>threshold&&calm>=6){
            if(window){lock=65;window=calm=0;return true;}
            window=16;
        }
        return false;
    }
};
enum Timbre {Knock,Tock,Chime,Chips};
struct Note {Timbre kind;int pitch,channel;};
struct Session {
    int flash=0,nNotes=0;
    Ink a=aqua,led=aqua;
    Note notes[8];
    void sound(Timbre kind,int hz,int channel=5,Ink c=aqua){
        led=c;flash=9;
        for(int i=0;i<nNotes;++i)if(notes[i].channel==channel){notes[i]={kind,hz,channel};return;}
        if(nNotes<8)notes[nNotes++]={kind,hz,channel};
    }
};
} // namespace dice
