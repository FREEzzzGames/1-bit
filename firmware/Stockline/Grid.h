#pragma once
#include "Common.h"

namespace stock {
constexpr int makes=10, drivers=makes*2, rounds=10;
enum Mode : uint8_t {Season, Single, Duel, Practice};
constexpr Ink sun=rgb(255,215,48),hot=rgb(255,57,38),acid=rgb(195,255,42),cyan=rgb(49,231,255);
struct Make {
    const char* name;
    Ink body, trim, stripe;
    uint8_t speed, power, grip, brake;
};
// Independent gearing, torque, tyre and brake ratings on a ten-point scale.
constexpr Make teams[makes]={
    {"FJORD",   rgb(9,94,252),ice,        rgb(2,31,104), 9,8,7,6},
    {"CHEVROX", rgb(255,184,8),rgb(23,24,33),ice,        10,7,6,7},
    {"TOYORA",  ice,         rgb(236,19,44),rgb(26,27,34),7,8,9,8},
    {"DODJE",   rgb(255,88,8),rgb(28,23,29),ice,          9,10,5,7},
    {"FERRATO", rgb(229,17,28),sun,        ice,            9,8,7,8},
    {"BWM",     rgb(215,232,248),rgb(1,99,225),hot,       7,7,9,10},
    {"MERZEDES",rgb(51,60,74),rgb(8,246,196),ice,         8,6,10,9},
    {"SUBARO",  rgb(19,40,189),sun,       rgb(49,147,255),6,9,10,8},
    {"LAMBORO", rgb(158,245,0),rgb(18,28,30),ice,         10,8,7,5},
    {"ASTON M", rgb(0,118,92),acid,       ice,            8,9,8,7}
};
struct Driver {
    const char* name;
    uint8_t no, tier, control, nerve, feel;
    Ink helmet,mark,detail;
};
// One entry per competitor. Tier also governs AI consistency and pace.
// Control affects steering response, nerve affects braking, feel limits tyre scrub.
constexpr Driver roster[drivers]={
    {"REX HALE",     7,2,8,8,7,  ice,hot,blue},
    {"ADA PIKE",    24,1,7,5,8,  rgb(254,85,155),ice,cyan},
    {"IVAN RUSH",    3,3,9,9,9,  sun,dark,hot},
    {"LUZ REYES",   81,0,6,6,5,  cyan,ice,red},
    {"REN AOKI",    16,2,9,7,8,  hot,ice,dark},
    {"MINA OSAKA",  56,1,6,8,7,  rgb(140,67,255),sun,ice},
    {"DAX REED",    45,1,7,9,5,  rgb(255,103,7),dark,ice},
    {"JAY FOX",     12,0,6,5,6,  acid,blue,ice},
    {"EVA ROSSI",   91,3,10,8,9, rgb(145,10,28),sun,ice},
    {"NICO VELA",   27,2,8,9,7,  mint,dark,hot},
    {"JAN WOLF",    63,2,7,8,9,  blue,ice,sun},
    {"MAX KERN",    10,0,5,7,6,  ice,rgb(118,54,238),acid},
    {"LINA BACH",   32,3,9,8,10, rgb(22,29,53),cyan,ice},
    {"LEO STAHL",   77,1,8,6,7,  frost,hot,dark},
    {"YUKI MORI",    5,0,7,5,6,  rgb(16,54,199),sun,ice},
    {"KAI ENDO",    88,2,8,7,10, sun,blue,hot},
    {"SOREN NYX",   99,3,8,10,9, acid,dark,rgb(255,47,135)},
    {"ZOE AMATI",   21,0,6,6,6,  rgb(227,26,93),ice,sun},
    {"FINN LAKE",    9,1,7,7,8,  rgb(1,129,103),acid,ice},
    {"SKYE CROSS",  40,3,9,9,10, rgb(54,27,137),pink,cyan}
};
constexpr const char* tiers[]={"НОВИЧОК","ЛЮБИТЕЛЬ","ПРОФИ","ЭЛИТА"};
constexpr const char* levels[]={"ЛЕГКО","НОРМА","СЛОЖНО","ЭКСПЕРТ"};
constexpr const char* modes[]={"ЧЕМПИОНАТ","БЫСТРАЯ ГОНКА","ДУЭЛЬ 1 НА 1","СВОБОДНЫЙ ЗАЕЗД"};
constexpr int award[drivers]={30,24,21,18,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1};
inline int teamOf(int pilot,int human,int chosen){
    // Swap seats with the first car of the selected team, keeping both line-ups complete.
    return pilot==human?chosen:pilot==chosen*2?human/2:pilot/2;
}
struct Record {uint32_t time=0;uint8_t team=0,driver=0;};
struct Cup {
    uint8_t active=0,done=0,pilot=0,team=0,level=1;
    uint16_t points[drivers]={};
    uint8_t wins[drivers]={},places[rounds]={};
    int teamFor(int id)const{return teamOf(id,pilot,team);}
    int value(int id,bool makers,bool countWins=false)const{
        if(!makers)return countWins?wins[id]:points[id];
        int total=0;
        for(int p=0;p<drivers;++p)if(teamFor(p)==id)total+=countWins?wins[p]:points[p];
        return total;
    }
    int standing(int id,bool makers)const{
        int pos=1,p=value(id,makers),w=value(id,makers,true);
        for(int i=0;i<(makers?makes:drivers);++i){
            int other=value(i,makers),v=value(i,makers,true);
            if(other>p||(other==p&&(v>w||(v==w&&i<id))))++pos;
        }
        return pos;
    }
    int at(int rank,bool makers)const{
        for(int i=0;i<(makers?makes:drivers);++i)if(standing(i,makers)==rank)return i;
        return 0;
    }
};
struct Settings {
    uint32_t version=0x53544c31;
    uint8_t pilot=0,team=0,rival=2,other=1,level=1,track=0;
    uint8_t volume=2,light=2,assist=1,led=1,laps=3;
    Cup cup;
    Record best[rounds];
    bool valid()const{
        if(version!=0x53544c31||pilot>=drivers||team>=makes||rival>=drivers||other>=makes||
           rival==pilot||level>3||track>=rounds||volume>4||light>3||assist>1||led>1||
           laps<1||laps>9||cup.team>=makes||cup.pilot>=drivers||cup.active>1||cup.done>rounds||cup.level>3)return false;
        int all=0,sum=0;
        for(int i=0;i<drivers;i++){all+=cup.points[i];sum+=award[i];}
        for(auto r:best)if(r.driver>=drivers||r.team>=makes)return false;
        return all==sum*cup.done;
    }
};
} // namespace stock
