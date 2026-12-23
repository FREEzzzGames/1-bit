#pragma once
#include "Screen.h"
#include <stdlib.h>
#include <initializer_list>
namespace rift {
inline int low(int a,int b){return a<b?a:b;}
inline int high(int a,int b){return a>b?a:b;}
inline int mod(int a,int b){return (a%b+b)%b;}
inline int towards(float amount,float band=1){return amount>band?1:amount<-band?-1:0;}
inline float squareF(float v){return v*v;}
inline float dist2(float x,float y){return x*x+y*y;}
inline float approach(float a,float b,float d){return a+bound(b-a,-d,d);}
struct Rng {
    uint32_t state=22981;
    uint32_t next(){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
    int pick(int n){return int((uint64_t(next())*n)>>32);}
    float noise(){return int(next()&65535)/32768.f-1.f;}
};
enum Key:uint32_t {
    Left=1,Right=2,Up=4,Down=8,Run=16,Jab=32,Strong=64,Knee=128,Boot=256,
    Guard=512,Grip=1024,Power=2048,First=4096,Second=8192,Exit=16384,Pause=32768,Help=65536,
    Mute=131072,SpaceKey=262144,Reset=524288,Bot=1048576
};
constexpr uint32_t buttonsMask=Jab|Strong|Knee|Boot|Grip|Power|First|Second;
inline uint32_t keyFor(char c){
    if(c>='A'&&c<='Z')c+='a'-'A';
    switch(c){
      case 'a':return Left;case 'd':return Right;case 'w':return Up;case 's':return Down;
      case 'e':return Run;case 'j':return Jab;case 'k':return Strong;case 'u':return Knee;case 'i':return Boot;
      case 'l':return Guard;case 'o':return Grip;case 'n':return Power;case 'y':return First;case 't':return Second;
      case 'q':return Exit;case 'p':return Pause;case 'h':return Help;case 'm':case '0':return Mute;
      case ' ':return SpaceKey;case 'r':return Reset;case 'c':return Bot;
    }return 0;
}
inline uint32_t localKey(char c,int player){
    if(c>='A'&&c<='Z')c+='a'-'A';
    if(c=='p'||c=='q'||c=='h'||c=='0')return keyFor(c);
    if(!player){
        switch(c){
          case 'w':case 'a':case 's':case 'd':case 'e':return keyFor(c);
          case 'f':return Jab;case 'g':return Strong;case 'r':return Knee;case 't':return Boot;
          case 'v':return Guard;case 'c':return Grip;case 'x':return Power;
        }
    }else{
        switch(c){
          case ';':return Up;case ',':return Left;case '.':return Down;case '/':return Right;case 'm':return Run;
          case 'j':case 'k':case 'u':case 'i':case 'o':case 'n':return keyFor(c);
          case 'l':return Guard;
        }
    }return 0;
}
struct Input{
    uint32_t held=0,tap=0;
    bool hit(uint32_t key)const{return (tap&key)!=0;}
    bool on(uint32_t key)const{return ((held|tap)&key)!=0;}
    int dx()const{return int(on(Right))-int(on(Left));}
    int dy()const{return int(on(Down))-int(on(Up));}
};
inline uint32_t walkKey(int d){return d<0?Left:Right;}
constexpr Ink ink=rgb(7,6,14),black=rgb(3,3,7),coal=rgb(24,22,32),steel=rgb(62,60,78),
    fog=rgb(181,182,196),amber=rgb(255,154,32),scarlet=rgb(241,39,47),cherry=rgb(125,12,32),
    cream=rgb(255,232,177),opal=rgb(75,227,255),lilac=rgb(177,111,255),jade=rgb(74,255,140);
enum Move {Idle,Straight,Heavy,QuickKick,Wheel,Body,Launcher,LowKick,Trip,AirJab,AirKick,Throw,
    Bolt,Drive,Arc,Warp,Faultline,Spiral,Reversal,Blast,Storm,CountMoves};
enum Height {Any,High,LowHit,Overhead,Hold};
struct Action {
    const char* name;
    int start,active,recover,range,height,force,stun,lift,push;
    Height lane;
    int length()const{return start+active+recover;}
};
constexpr Action moves[]={
 {"СТОЙКА",0,0,0,0,0,0,0,0,0,Any},
 {"ДЖЕБ",4,4,8,36,47,5,14,0,2,High},
 {"КРОСС",7,5,12,40,41,9,17,0,3,Any},
 {"ФРОНТ",6,5,11,45,34,7,16,0,3,Any},
 {"ВЕРТУШКА",11,6,18,53,51,14,19,3,5,High},
 {"В КОРПУС",5,4,9,33,24,5,12,0,2,Any},
 {"АППЕРКОТ",9,6,23,37,43,15,20,7,2,Any},
 {"ПО ГОЛЕНИ",6,5,11,40,12,6,14,0,2,LowHit},
 {"ПОДСЕЧКА",10,6,19,49,6,11,16,2,3,LowHit},
 {"СВЕРХУ",4,10,9,35,29,8,17,0,2,Overhead},
 {"В ПОЛЁТЕ",6,12,12,47,18,11,18,0,3,Overhead},
 {"БРОСОК",5,3,24,26,34,15,24,5,5,Hold},
 {"ИМПУЛЬС",13,1,25,0,34,11,19,0,3,Any},
 {"ТАРАН",8,15,18,32,31,14,19,3,4,Any},
 {"ВЗЛЁТ",7,10,20,36,44,13,22,7,3,Any},
 {"СДВИГ",14,6,20,42,38,12,20,0,3,Overhead},
 {"РАЗЛОМ",17,4,21,0,6,11,18,3,3,LowHit},
 {"ВИХРЬ",9,16,19,47,36,6,15,0,2,Any},
 {"ОТПОР",2,18,19,34,37,15,20,4,4,Any},
 {"СФЕРА",16,1,26,0,43,13,18,3,3,High},
 {"ПРЕДЕЛ",11,18,30,44,36,10,21,0,2,Any}
};
struct Character{
    const char* name;const char* style;const char* spec1;const char* spec2;const char* finalName;
    Ink color,light,skin,hair;
    int strength,speed,armor,span;
    Move one,two;
};
constexpr Ink tanSkin=rgb(216,141,96),pale=rgb(248,191,148),brown=rgb(158,87,56);
constexpr Character cast[]={
 {"БРИК","БОКС","ПОРШЕНЬ","ПЕРЕХВАТ","КРАСНЫЙ ГОНГ",scarlet,amber,brown,rgb(48,26,27),9,7,8,1,Drive,Reversal},
 {"ЛИРА","ГРОЗА","РАЗРЯД","ЗЕНИТ","НЕБОПАД",rgb(33,136,250),opal,pale,rgb(107,220,239),8,10,6,1,Bolt,Arc},
 {"ГОРН","КУЗНЯ","МАГМА","ПЕЧЬ","ПЕРЕПЛАВКА",rgb(180,51,20),rgb(255,193,65),rgb(104,75,63),rgb(49,43,44),10,5,10,3,Faultline,Drive},
 {"МОРРА","ТЕНИ","ЗАТМЕНИЕ","ИЗНАНКА","БЕЛАЯ НОЧЬ",rgb(156,44,135),pink,rgb(218,161,182),ice,7,9,6,0,Blast,Warp},
 {"КЕССОН","ГЛУБИНА","ПРИЛИВ","ДАВЛЕНИЕ","ВОРОНКА",rgb(207,122,61),mint,rgb(123,75,42),rgb(38,60,64),9,5,10,3,Bolt,Faultline},
 {"ВЕГА","ОРБИТА","ГИРОСКОП","КОМЕТА","СВЕРХНОВАЯ",rgb(251,170,25),rgb(255,245,126),tanSkin,rgb(59,29,53),7,9,7,1,Spiral,Blast},
 {"БАРХАН","ПЕСОК","ДЮНА","СМЕРЧ","БУРАЯ БУРЯ",rgb(191,115,48),cream,tanSkin,rgb(64,34,24),8,7,8,2,Warp,Spiral},
 {"НИКС","УЛИЦА","РЕЗОНАНС","ОТРАЖЕНИЕ","ДИКИЙ РИТМ",rgb(149,66,249),rgb(251,111,255),brown,rgb(235,58,150),8,10,7,1,Arc,Reversal},
 {"КОРЕНЬ","ЛЕС","ШИПЫ","ВЕТОЛОМ","ПРОРАСТАНИЕ",rgb(64,144,74),rgb(189,255,61),rgb(142,92,55),rgb(42,95,46),10,5,9,4,Faultline,Arc},
 {"КВАРЦ","КРИСТАЛЛ","ПРИЗМА","ФАЗА","РАССЕЧЕНИЕ",rgb(167,211,240),rgb(89,250,255),rgb(108,150,179),rgb(45,76,108),8,8,7,2,Blast,Warp},
 {"РУНА","СЕВЕР","НАТИСК","ПОЛЯРИС","СИЯНИЕ",rgb(33,145,145),ice,pale,rgb(241,191,111),8,8,8,1,Drive,Bolt},
 {"АРХОНТ","БЕЗДНА","СВОД","СПЕКТР","НОЛЬ",rgb(107,64,175),gold,rgb(136,113,179),ink,10,7,10,4,Spiral,Warp}
};
constexpr int heroes=12,stages=6;
constexpr const char* arenaName[]={"ЛИТЕЙНАЯ","ШТОРМ","ХРАМ СОЛНЦА","НЕОН","ГЛУБИНА","ЗАТМЕНИЕ"};
constexpr const char* difficulties[]={"ЛЁГКИЙ","СРЕДНИЙ","СЛОЖНЫЙ","МАСТЕР"};
enum Mode{Ladder,Duel,Survival,Versus,Training};
constexpr const char* modes[]={"ЛЕСТНИЦА","ОДИНОЧНЫЙ БОЙ","ВЫЖИВАНИЕ","НА ДВОИХ","ТРЕНИРОВКА","НАСТРОЙКИ","СТАТИСТИКА"};
enum Param{Level,Target,Clock,Music,Volume,VoiceOn,Light,Shake,Sparks};
constexpr int parameters=9;
constexpr int limits[]={4,3,4,4,9,2,4,2,2};
constexpr int durations[]={30,45,60,90};
constexpr const char* tracks[]={"НЕТ","ПУЛЬС","СТАЛЬ","ТЕНИ"};
constexpr const char* options[]={"СЛОЖНОСТЬ","ДО ПОБЕД","ТАЙМЕР","МУЗЫКА","ГРОМКОСТЬ","ДИКТОР","ЯРКОСТЬ","ВСТРЯСКА","ИСКРЫ"};
struct Record{uint32_t wins=0,losses=0,finishes=0,best=0;};
struct Trail{
    uint8_t live=0,hero=0,tier=0,level=0,target=0,clock=0,order[7]={};
    uint32_t points=0,fails=0;
    bool valid()const{
        if(!live)return true;
        if(live!=1||hero>=heroes||tier>=7||level>=4||target>=3||clock>=4||order[6]!=11)return false;
        int seen=0;for(int j=0;j<6;j++){int c=order[j];if(c>=11||c==hero||(seen&(1<<c)))return false;seen|=1<<c;}
        return true;
    }
};
struct Settings{
    uint32_t version=0x52494601;
    uint8_t param[parameters]={1,1,2,1,4,1,2,1,1},last=0;
    Record stats[heroes];
    uint32_t clears=0,survived=0,topScore=0;
    Trail save;
    int get(int i)const{return param[i];}
    bool valid()const{
        if(version!=0x52494601||last>=heroes||!save.valid())return false;
        for(int i=0;i<parameters;i++)if(param[i]>=limits[i])return false;
        return true;
    }
};
} // namespace rift
