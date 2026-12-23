#pragma once
#include "Screen.h"
#include <initializer_list>
#include <stdlib.h>
namespace reel {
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
    Switch=16384,Export=32768,Guide=65536,Rank=131072};
inline uint32_t keyFor(char c){
    if(c>='A'&&c<='Z')c+='a'-'A';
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
enum Page {Hall,Play,Data,Log,Ranking,Rules,Options,Manual,Refill};
enum Mark {Cherry,Lemon,Plum,Melon,Bell,Bar,Seven,Hex,Facet,Heart,Star,Horse,Clover,Wheel,
  Cloud,Rain,Tornado,Sun,Moon,Flame,Bolt,
  Boot,Cactus,Hat,Skull,Spur,Badge,Duel,
  Bean,Gummy,Donut,Candy,Pop,Swirl,Cupcake,
  Fish,Jelly,Coral,Shell,Crab,Turtle,Pearl,Anchor,
  Orb,Cross,Arrow,Box,Chip,Pixel,
  Fir,Snow,Cliff,Tent,Fox,Paw,Aurora,
  Leaf,Jar,Snake,Pyramid,Eye,Beetle,Seal};
constexpr int machineCount=10,initialBank=10000,stakeCount=6;
constexpr int stakes[]={10,20,50,100,200,500};
struct Machine {
    const char* name;
    const char* mode;
    const char* blurb;
    Ink accent,night;
    int w,h,n;
    Mark icons[8];
    int prize[8];  // in tenths of a single stake
};
constexpr Machine games[]={
 {"СЕМЁРКИ","1 ЛИНИЯ","ВИШНИ И ТРИ СЕМЁРКИ",rgb(255,66,92),rgb(86,12,44),3,3,7,
    {Cherry,Lemon,Plum,Melon,Bell,Bar,Seven},{60,90,120,160,210,300,777}},
 {"ПРИЗМА","3 ЛИНИИ","АЛМАЗ УДВАИВАЕТ",rgb(73,228,255),rgb(13,40,98),3,3,7,
    {Hex,Orb,Heart,Box,Star,Bell,Facet},{20,25,32,40,55,75,500}},
 {"КАРУСЕЛЬ","5 ЛИНИЙ","КРУТИ КОЛЕСО",rgb(255,193,51),rgb(101,39,12),3,3,7,
    {Lemon,Cherry,Clover,Bell,Star,Horse,Wheel},{30,35,45,60,80,110,0}},
 {"ГРОЗА","РОССЫПЬ","МОЛНИИ И БОНУС-ХОДЫ",rgb(151,168,255),rgb(57,24,112),4,4,8,
    {Cloud,Rain,Tornado,Moon,Sun,Star,Flame,Bolt},{6,7,9,10,12,14,16,0}},
 {"КАНЬОН","ДУЭЛЬ","ЦЕЛЫЙ ДИКИЙ БАРАБАН",rgb(255,136,54),rgb(87,31,16),5,3,7,
    {Boot,Cactus,Hat,Skull,Spur,Badge,Duel},{10,12,15,17,20,26,0}},
 {"МАРМЕЛАД","КАСКАДЫ","ОСЫПАНИЕ И РОСТ X",rgb(255,108,193),rgb(100,14,84),4,4,7,
    {Bean,Gummy,Donut,Candy,Pop,Swirl,Cupcake},{2,3,3,4,5,6,6}},
 {"ЛАГУНА","СБОР","ОХОТА ЗА ЖЕМЧУГОМ",rgb(45,241,199),rgb(6,68,85),5,3,8,
    {Fish,Jelly,Coral,Shell,Crab,Turtle,Pearl,Anchor},{20,25,30,38,47,60,0,0}},
 {"ПИКСЕЛЬ","ГРУППЫ","ЗАРЯЖЕННЫЕ КЛЕТКИ",rgb(195,126,255),rgb(55,20,110),5,5,6,
    {Orb,Cross,Arrow,Box,Chip,Pixel},{4,5,7,8,9,11}},
 {"СЕВЕР","81 ПУТЬ","СТОПКИ И СИЯНИЕ",rgb(150,244,255),rgb(12,61,97),4,3,7,
    {Fir,Snow,Cliff,Tent,Fox,Paw,Aurora},{3,4,6,8,9,12,0}},
 {"РЕЛИКТ","ЗАМОК","ТРИ ПЕЧАТИ И ПОВТОРЫ",rgb(230,232,64),rgb(37,71,41),4,3,7,
    {Leaf,Jar,Snake,Pyramid,Eye,Beetle,Seal},{20,25,35,45,57,70,0}}
};
constexpr int wheels[]={20,10,70,30,100,20,50,500};
inline int cell(int x,int y){return x*5+y;}
inline uint32_t cellBit(int p){return 1u<<p;}
inline int popCount(uint32_t mask){return __builtin_popcount(mask);}
inline int digit(int mask){return __builtin_ctz(unsigned(mask));}
} // namespace reel
