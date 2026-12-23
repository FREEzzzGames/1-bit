#pragma once
#include "Screen.h"
#include <stdlib.h>
#include <initializer_list>
namespace trio {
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
enum Key:uint32_t {Left=1,Right=2,Up=4,Down=8,Run=16,Pass=32,Shot=64,Lead=128,Skill=256,Exit=512,Pause=1024,Help=2048,Team=4096,Mute=8192,Next=16384};
inline uint32_t keyFor(char c){
    if(c>='A'&&c<='Z')c+='a'-'A';
    switch(c){
      case 'a':return Left;case 'd':return Right;case 'w':return Up;case 's':return Down;
      case 'e':case 'f':return Run;
      case 'j':case ' ':return Pass;case 'k':return Shot;case 'l':return Lead;case 'i':return Skill;
      case 'q':return Exit;case 'p':return Pause;case 'h':return Help;case 't':return Team;
      case 'm':return Mute;case 'n':return Next;
    }return 0;
}
struct Input{
    uint32_t held=0,tap=0;
    bool hit(uint32_t key)const{return (tap&key)!=0;}
    bool on(uint32_t key)const{return ((held|tap)&key)!=0;}
    int dx()const{return int(on(Right))-int(on(Left));}
    int dy()const{return int(on(Down))-int(on(Up));}
    V dir()const{return V{float(dx()),float(dy())}.unit();}
};
constexpr Ink ink=rgb(7,11,26), navy=rgb(18,26,48),steel=rgb(41,54,81),fog=rgb(172,192,209),
  lime=rgb(203,255,43), orange=rgb(255,111,45), lavender=rgb(151,118,255),sky=rgb(67,207,255),
  lemon=rgb(255,222,36),scarlet=rgb(255,53,68),grape=rgb(118,62,230),aqua=rgb(44,245,209);
struct Club{const char* name;const char* tag;const char* city;Ink kit,trim;int tactic;};
enum Plan {Flow,Press,Counter};
constexpr Club clubs[]={
 {"ИСКРА","ИСК","КИЕВ",lemon,rgb(31,67,179),Flow},
 {"РИФ","РИФ","ЛИССАБОН",rgb(29,183,255),ink,Counter},
 {"ВУЛКАН","ВУЛ","НЕАПОЛЬ",scarlet,ice,Press},
 {"ПУЛЬС","ПУЛ","БЕРЛИН",rgb(229,78,221),ink,Flow},
 {"МЕТЕОР","МЕТ","РОТТЕРДАМ",rgb(255,132,22),ink,Press},
 {"ИНЕЙ","ИНЕ","РЕЙКЬЯВИК",ice,rgb(65,118,214),Counter},
 {"ПОЛЮС","ПОЛ","СТОКГОЛЬМ",rgb(57,49,133),lime,Flow},
 {"ЯГУАР","ЯГУ","ПОРТУ",rgb(70,255,168),rgb(14,32,49),Counter}};
constexpr const char* plans[]={"БАЛАНС","ПРЕССИНГ","КОНТРАТАКА"};
constexpr const char* roles[]={"ВРАТАРЬ","ЗАЩИТНИК","ФОРВАРД","УНИВЕРСАЛ","ВИНГЕР"};
struct Pro {
    const char* first;const char* name;
    int no,pace,shot,pass,craft,def,engine,skin,hair;
    int overall()const{return no==1?(pace+pass+craft+3*def)/6:(pace+shot+pass+craft+def+engine)/6;}
};
// Original squads. For keepers the fifth attribute is reflexes.
constexpr Pro roster[]={
 {"ЛЕВ","КРАВЕЦ",1,77,59,86,80,87,82,1,3},{"ЯР","БОНДАР",4,79,71,91,78,90,88,0,1},
 {"МИРОН","СОКОЛ",9,91,94,75,84,55,80,1,4},{"ДАН","ЛИТВИН",8,81,76,94,90,71,81,0,0},{"ИЛЬЯ","ВЕТЕР",17,98,79,72,88,58,87,2,2},
 {"РУЙ","БРАГА",1,83,56,81,81,90,86,2,0},{"ЭДУ","МОРА",5,83,64,78,79,95,89,3,2},
 {"ЛУКА","РЕЙС",11,96,83,77,92,55,85,1,5},{"ВИТО","СИЛВА",14,78,89,82,84,75,85,2,1},{"НУНУ","МАТУШ",7,94,76,89,86,58,90,3,4},
 {"ЭНЦО","НЕРИ",1,76,65,84,86,86,71,1,0},{"ЛИНО","КОНТИ",3,74,78,77,74,94,96,2,5},
 {"МАРКО","РОККА",10,84,98,75,86,65,86,1,2},{"ТИТО","ВИТАЛЕ",16,75,80,90,90,77,89,0,3},{"ДАРИО","СТЕЛЛА",19,92,85,80,79,70,95,2,1},
 {"ОТТО","ЛЕНЦ",1,81,58,90,83,82,84,0,3},{"НИК","КЕЛЬ",6,74,73,96,83,84,89,1,2},
 {"ЯН","ФАЛЬК",9,86,88,93,91,60,78,0,1},{"АМАР","ИДРИС",15,85,82,85,77,85,84,3,5},{"МИКА","ВОЛЬФ",7,97,77,79,93,62,81,1,4},
 {"БАС","ДЕ ВИТ",1,84,60,78,79,90,84,0,1},{"ЛЕОН","ДЕ ЙОНГ",2,88,72,82,76,86,97,1,3},
 {"СЕМ","ФОС",14,92,89,74,85,72,96,2,4},{"ИВАН","КАЯ",8,81,81,87,82,78,93,3,0},{"ТЕО","БЛОМ",12,95,87,80,86,61,83,0,2},
 {"АРИ","БЕРГ",1,70,53,74,87,98,81,0,3},{"ЙОН","СКАР",5,69,76,80,77,97,92,0,1},
 {"КАРИ","ХОЛЬМ",9,90,96,76,76,64,85,1,5},{"ОСКАР","ФРОСТ",13,81,74,91,86,81,89,0,4},{"ХАКОН","РИФТ",21,91,80,87,79,67,94,2,0},
 {"НОЭЛЬ","ЛУНД",1,79,56,96,89,85,80,1,4},{"АРВИД","НИЛЬС",6,75,74,95,86,89,82,0,3},
 {"АЛИ","ЗЕЙН",10,84,88,94,98,56,79,2,2},{"ИСАК","СВЕН",18,81,78,91,89,77,90,3,1},{"ЛИАМ","ВИК",11,91,82,87,91,65,84,0,5},
 {"БЕНТО","ЛОБО",1,91,66,84,88,85,80,2,2},{"ИВО","ЛИМА",4,87,75,81,88,85,80,3,0},
 {"КАЙ","ЛУШ",7,95,87,77,99,53,75,2,4},{"ЖУАН","ПИНТО",8,83,83,89,87,78,81,1,5},{"МАРУ","СОЗА",22,99,81,73,94,57,90,3,1}
};
static_assert(sizeof(roster)/sizeof(Pro)==40,"Eight squads of five");
inline int clubRate(int c){
    int n=0;for(int i=0;i<5;i++)n+=roster[c*5+i].overall();return n/5;
}
enum Mode{Friendly,League,Cup};
constexpr const char* modes[]={"БЫСТРЫЙ МАТЧ","ЛИГА","КУБОК"};
enum Param{Level,Duration,Arena,Soundtrack,Volume,Light,Replays};
constexpr int parameters=7;
constexpr int limits[]={3,4,3,4,9,4,2};
constexpr int seconds[]={30,45,60,90};
constexpr const char* labels[]={"СОПЕРНИК","ТАЙМ","ПОЛЕ","МУЗЫКА","ГРОМКОСТЬ","ЯРКОСТЬ","ПОВТОР ГОЛА"};
constexpr const char* levels[]={"НОВИЧОК","МАСТЕР","ПРОФИ"};
constexpr const char* arenas[]={"ГАЗОН","ЗАЛ","ЗАКАТ"};
constexpr const char* music[]={"НЕТ","ДРАЙВ","РИТМ","НОЧЬ"};
struct Row {
    uint8_t w=0,d=0,l=0;uint16_t gf=0,ga=0;
    int pts()const{return 3*w+d;}
    int gd()const{return gf-ga;}
    int played()const{return w+d+l;}
    void add(int a,int b){gf+=a;ga+=b;w+=a>b;d+=a==b;l+=a<b;}
};
struct Result{uint8_t a=0,b=0,x=0,y=0,win=0;};
struct Season {
    uint8_t live=0,club=0,round=0,level=1,dur=1,order[8]={};
    Row table[8];
    uint16_t goals[40]={},assists[40]={};
    Result games[14][4];
    int champion=0;
    bool done(Mode m)const{return round>=(m==Cup?3:14);}
    bool valid(Mode m)const{
        if(!live)return true;
        if(live!=1||club>=8||level>2||dur>=4||round>(m==Cup?3:14)||unsigned(champion)>7)return false;
        int seen=0;
        for(auto c:order){if(c>7)return false;seen|=1<<c;}
        for(auto& set:games)for(auto& r:set)if(r.a>=8||r.b>=8||r.win>=8)return false;
        return seen==255;
    }
};
struct Settings {
    uint32_t magic=0x33545201;
    uint8_t param[parameters]={1,1,0,1,4,2,1};
    uint8_t last=0,plan=0,starters[8][2]={{1,2},{1,2},{1,2},{1,2},{1,2},{1,2},{1,2},{1,2}};
    uint32_t played=0,won=0,draws=0,goals=0,against=0,leagues=0,cups=0;
    Season league,cup;
    int get(int i)const{return param[i];}
    Season& season(Mode m){return m==Cup?cup:league;}
    const Season& season(Mode m)const{return m==Cup?cup:league;}
    bool valid()const{
        if(magic!=0x33545201||last>=8||plan>=3)return false;
        for(int i=0;i<parameters;i++)if(param[i]>=limits[i])return false;
        for(auto& s:starters)if(!s[0]||!s[1]||s[0]>4||s[1]>4||s[0]==s[1])return false;
        return league.valid(League)&&cup.valid(Cup);
    }
};
static_assert(sizeof(Settings)<2048,"NVS space");
} // namespace trio
