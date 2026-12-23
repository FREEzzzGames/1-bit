#pragma once
#include "Screen.h"
#include "Bank.h"
#include <initializer_list>
namespace summit {
inline int low(int a,int b){return a<b?a:b;}
inline int high(int a,int b){return a>b?a:b;}
inline int wrap(int k,int n){return (k%n+n)%n;}
struct Rng {
    uint32_t state=211;
    uint32_t next(){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
    int pick(int n){return int((uint64_t(next())*n)>>32);}
    float noise(){return int(next()&65535)/32768.f-1.f;}
};
enum Key:uint32_t {
    Left=1,Right=2,Up=4,Down=8,Fire=16,Exit=32,Pause=64,GuideKey=128,
    PickA=256,PickB=512,PickC=1024,PickD=2048,
    Half=4096,Vote=8192,Call=16384,Cash=32768,Table=65536,
    Quieter=131072,Louder=262144,Mute=524288,Bright=1048576
};
inline uint32_t keyFor(char c){
    if(c>='A'&&c<='Z')c+='a'-'A';
    switch(c){
        case '9':case 'w':return Up;
        case '0':case 's':return Down;
        case ',':case '<':return Left;
        case 'l':return Right;
        case ' ':case 'e':return Fire;
        case 'q':return Exit;
        case 'h':return GuideKey;
        case 'p':return Pause;
        case 'a':return PickA;
        case 'b':return PickB;
        case 'c':return PickC;
        case 'd':return PickD;
        case '1':return Half;
        case '2':return Vote;
        case '3':return Call;
        case 'x':return Cash;
        case 't':return Table;
        case 'k':case '-':return Quieter;
        case 'i':case '=':case '+':return Louder;
        case 'm':return Mute;
        case 'v':return Bright;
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
enum Page {Home,Rules,Options,Records,Manual,Ask,Confirm,Pending,Feedback,Poll,Phone,Ladder,Paused,Withdraw,Results,Review};
enum Outcome {NoResult,Win,Wrong,Timeout,Take,Exercise};
constexpr int amounts[]={0,100,200,300,500,1000,2000,4000,8000,16000,32000,64000,125000,250000,500000,1000000};
constexpr const char* money[]={"0","100","200","300","500","1 000","2 000","4 000","8 000","16 000","32 000","64 000","125 000","250 000","500 000","1 000 000"};
constexpr int tiers[][16]={
    {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},
    {0,2,4,5,6,8,10,11,13,14,15},
    {0,5,8,10,13,15}
};
constexpr int lengths[]={15,10,5},clocks[]={0,10,15,20,30,45,60,90};
constexpr const char* letters[]={"A","B","C","D"};
constexpr const char* menuMusic[]={"НЕТ","ОРБИТА","ПУЛЬС","СВЕТ"};
constexpr const char* levels[]={"РОСТ","ЛЕГКО","НОРМА","ЭКСПЕРТ"};
constexpr const char* schemes[]={"ЗОЛОТО","ЛЁД","АЛЫЙ","ЛАЙМ"};
constexpr const char* modes[]={"КУБОК","ТРЕНИРОВКА"};
constexpr const char* safety[]={"БЕЗ","ОДИН","ДВА"};
constexpr const char* onOff[]={"НЕТ","ДА"};
constexpr const char* steps[]={"15","10","5"};
constexpr const char* timerText[]={"БЕЗ","10 С","15 С","20 С","30 С","45 С","60 С","90 С"};
constexpr const char* hintModes[]={"НЕТ","ОБЫЧНО","ТОЧНО"};
constexpr int ruleCount=7,optionCount=7;
constexpr const char* ruleNames[]={"РЕЖИМ","ВОПРОСЫ","ТЕМА","УРОВЕНЬ","ТАЙМЕР","ПОРОГИ","СОВЕТЫ"};
constexpr const char* optNames[]={"ОТВЕТ","МУЗЫКА","ЭФФЕКТЫ","ГРОМКОСТЬ","ЯРКОСТЬ","ЦВЕТ","АНИМАЦИЯ"};
constexpr const char* confirmStyle[]={"СРАЗУ","ДВА ШАГА"};
constexpr const char* numbers[]={"0","1","2","3","4","5","6","7","8"};
constexpr int cycles[]={2,3,nTopics+1,4,8,3,3,2,4,2,9,4,4,2};
enum Param {Mode,Size,Topic,Skill,Clock,Steps,Hints,Check,Music,Fx,Vol,Light,Theme,Motion};
struct Settings {
    uint32_t version=0x46534d01;
    uint8_t param[ruleCount+optionCount]={0,0,0,0,0,2,1,1,1,1,4,2,0,1};
    uint16_t best[3]={}; // prize ladder indices
    uint32_t games=0,wins=0,streak=0,personal=0,seen[nTopics]={},right[nTopics]={};
    uint8_t history[(count+7)/8]={};
    int get(int index)const{return param[index];}
    bool valid()const{
        if(version!=0x46534d01||streak>personal||wins>games)return false;
        for(int i=0;i<ruleCount+optionCount;i++)if(param[i]>=cycles[i])return false;
        for(int i=0;i<nTopics;i++)if(right[i]>seen[i])return false;
        for(auto v:best)if(v>15)return false;
        return true;
    }
    const char* value(int i)const{
        int v=get(i);
        switch(i){
            case Mode:return modes[v];
            case Size:return steps[v];
            case Topic:return v?topics[v-1]:"ВСЕ";
            case Skill:return levels[v];
            case Clock:return timerText[v];
            case Steps:return safety[v];
            case Hints:return hintModes[v];
            case Check:return confirmStyle[v];
            case Music:return menuMusic[v];
            case Vol:return numbers[v];
            case Light:return numbers[v+1];
            case Theme:return schemes[v];
            default:return onOff[v];
        }
    }
    bool used(int i)const{return history[i>>3]&(1u<<(i&7));}
    void mark(int i){history[i>>3]|=1u<<(i&7);}
    void clear(int i){history[i>>3]&=~(1u<<(i&7));}
};
} // namespace summit
