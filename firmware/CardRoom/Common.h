#pragma once
#include "Screen.h"
#include <initializer_list>
#include <stdlib.h>
namespace room {
inline int low(int a,int b){return a<b?a:b;}
inline int high(int a,int b){return a>b?a:b;}
inline int wrap(int k,int n){return (k%n+n)%n;}
inline float sat(float x){return bound(x,0.f,1.f);}
inline float smooth(float x){x=sat(x);return x*x*(3-2*x);}
struct Rng {
    uint32_t state=22981;
    uint32_t next(){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
    int pick(int n){return int((uint64_t(next())*n)>>32);}
    float noise(){return int(next()&65535)/32768.f-1.f;}
};
enum Key:uint32_t {Left=1,Right=2,Up=4,Down=8,Fire=16,Exit=32,Info=64,Stats=128,
    History=256,Setup=512,Quieter=1024,Louder=2048,Mute=4096,Speed=8192,
    Switch=16384,Export=32768,Guide=65536,Rank=131072,Num1=262144,AutoSet=33554432};
inline uint32_t keyFor(char c){
    if(c>='A'&&c<='Z')c+='a'-'A';
    if(c>='1'&&c<='7')return uint32_t(Num1)<<(c-'1');
    if(c=='b')return AutoSet;
    switch(c){
      case ',':case '<':case 'a':return Left;
      case 'l':case 'd':return Right;
      case '9':case 'w':return Up;
      case '0':case 's':return Down;
      case ' ':return Fire;
      case 'q':return Exit;
      case 'h':return Info;
      case 't':return Stats;
      case 'j':return History;
      case 'p':return Setup;
      case 'k':case '-':return Quieter;
      case 'i':case '=':case '+':return Louder;
      case 'm':return Mute;
      case 'f':return Speed;
      case 'x':return Switch;
      case 'e':return Export;
      case 'g':return Guide;
      case 'r':return Rank;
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
enum Page {Hall,Play,Data,Log,Ranking,Rules,Options,Manual,Refill,Concede};
constexpr int machineCount=10,initialBank=10000,stakeCount=6;
constexpr int stakes[]={20,40,60,100,200,500};
enum TableId {BlackJack,Banco,Texas,Draw,Trio,Stud,Pai,War,Dog,Dragon};
struct Table {
    const char* name;
    const char* headline;
    const char* blurb;
    Ink accent,night;
    int decks;
    uint8_t sample[3];
};
constexpr Table games[]={
 {"БЛЭКДЖЕК","ДО 21 ОЧКА","УДВОЕНИЕ И СПЛИТ",rgb(97,249,177),rgb(7,74,57),6,{24,12,23}},
 {"БАККАРА","ПУНТО БАНКО","ИГРОК, БАНК ИЛИ НИЧЬЯ",rgb(104,207,255),rgb(12,56,110),8,{38,20,7}},
 {"ХОЛДЕМ","ТЕХАССКИЙ ПОКЕР","ОДИН НА ОДИН С БОТОМ",rgb(254,193,78),rgb(95,49,12),1,{11,25,38}},
 {"ВИДЕОПОКЕР","ОБМЕН ПЯТИ КАРТ","ПАРА ВАЛЕТОВ И ВЫШЕ",rgb(243,137,231),rgb(95,25,83),1,{22,23,24}},
 {"ТРИ КАРТЫ","ТРЁХКАРТОЧНЫЙ ПОКЕР","ДИЛЕР ИГРАЕТ ОТ ДАМЫ",rgb(190,157,255),rgb(62,34,111),1,{2,3,4}},
 {"КАРИБСКИЙ","ПОКЕР ПРОТИВ ДИЛЕРА","ОДНА КАРТА ОТКРЫТА",rgb(72,239,237),rgb(3,76,88),1,{50,12,25}},
 {"ПАЙ-ГОУ","ДВЕ РУКИ И ДЖОКЕР","РАЗДЕЛИ СЕМЬ КАРТ",rgb(245,155,78),rgb(115,43,20),1,{31,52,5}},
 {"ВОЙНА","ДУЭЛЬ КАРТ","ПРИ РАВЕНСТВЕ РЕВАНШ",rgb(255,118,123),rgb(95,23,37),6,{23,11,37}},
 {"КРАСНЫЙ ПЁС","МЕЖДУ ДВУМЯ","ТРЕТЬЯ КАРТА РЕШАЕТ",rgb(255,110,156),rgb(101,20,57),6,{40,18,8}},
 {"ДРАКОН И ТИГР","СТАРШАЯ КАРТА","ТУЗ МЛАДШЕ ДВОЙКИ",rgb(192,244,106),rgb(39,81,39),8,{7,24,46}}
};
inline int countBits(uint32_t bits){return __builtin_popcount(bits);}
inline int numKey(uint32_t tap){for(int i=0;i<7;i++)if(tap&(uint32_t(Num1)<<i))return i;return -1;}
} // namespace room
