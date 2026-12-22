#pragma once
#include "Screen.h"
#include <initializer_list>
#include <stdlib.h>

namespace sonar {
constexpr Ink voidSea=rgb(2,7,13),abyss=rgb(4,16,24),bluegray=rgb(39,70,83),
    ledge=rgb(11,34,44),fog=rgb(146,177,185),signal=rgb(49,239,204),
    cyan=rgb(88,209,249),warning=rgb(255,176,62),alarm=rgb(255,63,61),
    milk=rgb(219,241,239);
inline int mini(int a,int b){return a<b?a:b;}
inline int maxi(int a,int b){return a>b?a:b;}
inline int wrap(int k,int n){return (k%n+n)%n;}
inline int rounded(float f){return int(f+(f<0?-.5f:.5f));}
inline float smooth(float u){return u*u*(3.f-2.f*u);}
struct Rng {
    uint32_t state=28701;
    uint32_t next(){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
    int pick(int n){return int(next()%n);}
    float noise(){return int(next()&65535)/32768.f-1.f;}
};
enum Key:uint32_t {
    Left=1,Right=2,Up=4,Down=8,Fire=16,AcceptKey=32,Exit=64,Pause=128,
    Light=256,Help=512,Reverse=1024,Quieter=2048,Louder=4096,
    Remix=8192,Example=16384,Mute=32768
};
constexpr uint32_t press=Fire|AcceptKey;
inline uint32_t keyFor(char c){
    if(c>='A'&&c<='Z')c+='a'-'A';
    switch(c){
        case '9':case 'w':return Up;
        case '0':case 's':return Down;
        case ',':case '<':case 'a':return Left;
        case 'l':case 'd':return Right;
        case ' ':return Fire;
        case 'e':return AcceptKey;
        case 'q':return Exit;
        case 'h':return Help;
        case 'p':return Pause;
        case 'b':return Light;
        case 'r':return Reverse;
        case 'k':case '-':return Quieter;
        case 'i':case '=':case '+':return Louder;
        case 't':return Remix;
        case 'x':return Example;
        case 'm':return Mute;
    }
    return 0;
}
struct Input{
    uint32_t held=0,tap=0;
    bool hit(uint32_t key)const{return (tap&key)!=0;}
    bool on(uint32_t key)const{return ((held|tap)&key)!=0;}
    int dx()const{return int(on(Right))-int(on(Left));}
    int dy()const{return int(on(Down))-int(on(Up));}
};
enum Voice {Echo,Sender,Buoy,Motor,Impact,Bell,ReturnTone};
struct Note { Voice kind; int pitch,channel; };
struct Bus {
    bool cut=false;
    int nNotes=0;
    Note notes[8];
    void clear(){cut=true;nNotes=0;}
    void emit(Voice kind,int freq,int ch){
        for(int i=0;i<nNotes;++i)if(notes[i].channel==ch){notes[i]={kind,freq,ch};return;}
        if(nNotes<8)notes[nNotes++]={kind,freq,ch};
    }
};
constexpr const char* compass[]={"СЕВЕР","ВОСТОК","ЮГ","ЗАПАД"};
constexpr const char* cardinal[]={"С","В","Ю","З"};
} // namespace sonar
