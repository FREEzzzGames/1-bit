#pragma once
#include "Screen.h"
#include <stdlib.h>
#include <initializer_list>
namespace arcade {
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
enum Key:uint32_t {Left=1,Right=2,Up=4,Down=8,Fire=16,Exit=32,Info=64,Stats=128,
    Pause=256,Setup=512,Quieter=1024,Louder=2048,Mute=4096,Marathon=8192,Index=16384};
inline uint32_t keyFor(char c){
    if(c>='A'&&c<='Z')c+='a'-'A';
    switch(c){
      case ',':case '<':case 'a':return Left;
      case 'l':case 'd':return Right;
      case '9':case 'w':case 'e':case ';':return Up;
      case '0':case 's':case 'z':case '.':return Down;
      case ' ':case 'x':return Fire;
      case 'q':return Exit;
      case 'h':return Info;
      case 'r':return Stats;
      case 'p':return Pause;
      case 'o':return Setup;
      case 'k':case '-':return Quieter;
      case 'i':case '=':case '+':return Louder;
      case 'm':return Mute;
      case 'c':return Marathon;
      case 't':return Index;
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
inline uint32_t direction(int dx,int dy=0){
    return (dx<0?uint32_t(Left):dx>0?uint32_t(Right):0u)|(dy<0?uint32_t(Up):dy>0?uint32_t(Down):0u);
}
constexpr Ink black=rgb(4,6,16),navy=rgb(11,16,36),steel=rgb(32,42,68),dull=rgb(80,98,124),
    fog=rgb(169,188,216),lemon=rgb(255,235,118),coral=rgb(255,87,98),aqua=rgb(65,236,255),
    violet=rgb(180,126,255),leaf=rgb(156,247,73),tangerine=rgb(255,142,40),sea=rgb(18,73,112);
constexpr Ink colors[]={aqua,leaf,coral,gold,violet,mint,pink,tangerine,lemon};
struct Cabinet {
    const char* name;
    const char* genre;
    Ink color;
    const char* help[8];
};
constexpr int count=10;
constexpr Cabinet games[count]={
 {"ЭСКАДРА","ЗВЁЗДНЫЙ ШТУРМ",aqua,{"СБЕЙ ВСЮ ВОЛНУ","9/0 И ,/L  ПОЛЁТ","SPACE  ДЕРЖИ ДЛЯ ОГНЯ","ЛОВИ СИНИЕ КАПСУЛЫ","ДЛЯ ТРОЙНОГО ОГНЯ","КРАСНЫЕ ЛУЧИ ОПАСНЫ","КАЖДАЯ ТРЕТЬЯ ВОЛНА","ФЛАГМАН С ОХРАНОЙ"}},
 {"ЗМЕЙКА","ОХОТА ЗА ФРУКТАМИ",leaf,{"9/0  ВВЕРХ И ВНИЗ",",/L  ВЛЕВО И ВПРАВО","SPACE  УСКОРЕНИЕ","ЕШЬ КРАСНЫЕ ЯГОДЫ","ЗОЛОТЫЕ ДАЮТ БОЛЬШЕ","НЕ КАСАЙСЯ ХВОСТА","И СТЕН ЛАБИРИНТА","8 ЯГОД - НОВЫЙ САД"}},
 {"РИКОШЕТ","БЛОКИ И БОНУСЫ",coral,{",/L  ПЛАТФОРМА","SPACE  ЗАПУСТИ МЯЧ","ОЧИСТИ ВСЕ КИРПИЧИ","У КРАЯ УГОЛ ОСТРЕЕ","ЛОВИ БОНУСЫ","СИНИЙ  ШИРЕ РАКЕТКА","РОЗОВЫЙ  ТРИ МЯЧА","ЖЁЛТЫЙ  СКВОЗНОЙ УДАР"}},
 {"МОЗАИКА","ПАДАЮЩИЕ ФИГУРЫ",violet,{"СОБИРАЙ РЯДЫ БЕЗ ДЫР",",/L  СДВИГ","9  ПОВОРОТ","0  ОПУСТИТЬ БЫСТРЕЕ","SPACE  СБРОСИТЬ","СРАЗУ НЕСКОЛЬКО РЯДОВ","ДАЮТ БОЛЬШЕ ОЧКОВ","НЕ ЗАПОЛНЯЙ ВЕРХ"}},
 {"ПЕРЕПРАВА","ДОРОГА И РЕКА",mint,{"ДОЙДИ ДО ТРЁХ ПИРСОВ","9/0  ВВЕРХ И ВНИЗ",",/L  ВЛЕВО И ВПРАВО","ЖДИ РАЗРЫВА В ПОТОКЕ","ПЛЫВИ НА БРЁВНАХ","НЕ ДАЙ УНЕСТИ К КРАЮ","СВЕТЛЫЙ ПИРС СВОБОДЕН","ПОСЛЕ ТРЁХ НОВАЯ РЕКА"}},
 {"ЛАБИРИНТ","СБОР ЭНЕРГИИ",lemon,{"СОБЕРИ ВСЕ ОГНИ","9/0  ВВЕРХ И ВНИЗ",",/L  ВЛЕВО И ВПРАВО","ПОВОРОТ МОЖНО ЗАДАТЬ","ЗАРАНЕЕ НА ХОДУ","SPACE  ЗАМОРОЗКА","СИНИЕ ЯДРА ДАЮТ ЗАРЯД","ОБХОДИ ДРОНОВ"}},
 {"ДУЭЛЬ","НЕОНОВЫЙ ТЕННИС",pink,{",/L  РАКЕТКА","SPACE  ПОДАЧА","ДОСТИГНИ ПЯТИ ГОЛОВ","ПРОПУСК СТОИТ ЖИЗНИ","ДВИЖЕНИЕ МЕНЯЕТ УГОЛ","SPACE ПЕРЕД УДАРОМ","ДАЁТ МОЩНЫЙ СМЭШ","СЛЕДИ ЗА ШКАЛОЙ"}},
 {"ПРЫЖОК","ВЫШЕ ОБЛАКОВ",tangerine,{",/L  ПОЛЁТ ВБОК","ПРЫЖКИ АВТОМАТИЧЕСКИ","КРАЯ ЭКРАНА СВЯЗАНЫ","ПРУЖИНА ДАЁТ ТОЛЧОК","КРАСНЫЕ МОСТКИ ХРУПКИ","СИНИЕ ДВИЖУТСЯ","СОБИРАЙ ЗВЁЗДЫ","НЕ ПАДАЙ ЗА ЭКРАН"}},
 {"ТРАФИК","НОЧНОЕ ШОССЕ",aqua,{"9  ГАЗ    0  ТОРМОЗ",",/L  СМЕНА ПОЛОСЫ","ДЕРЖИ ДЛЯ ПЕРЕХОДА","ОБГОНЯЙ МАШИНЫ","СОБИРАЙ ЖЁЛТЫЕ МЕТКИ","ПРОЙДИ МИМО ВПЛОТНУЮ","ЗА БОНУС К СЧЁТУ","СКОРОСТЬ РАСТЁТ"}},
 {"БАСТИОН","ТАНКОВАЯ ОБОРОНА",gold,{"ЗАЩИТИ СИНИЙ РЕАКТОР","9/0 И ,/L  ХОД","SPACE  ДЕРЖИ ДЛЯ ОГНЯ","КИРПИЧ МОЖНО ПРОБИТЬ","СТАЛЬ НЕ РАЗРУШАЕТСЯ","ПРОТИВНИКИ АТАКУЮТ","С ТРЁХ НАПРАВЛЕНИЙ","ПОТЕРЯ БАЗЫ - ЖИЗНЬ"}}
};
enum Param {Skill,Soundtrack,Effects,Volume,Light,Particles};
constexpr int parameters=6;
constexpr int limits[]={3,4,2,9,4,2};
constexpr const char* labels[]={"СЛОЖНОСТЬ","МУЗЫКА","ЗВУКИ","ГРОМКОСТЬ","ЯРКОСТЬ","ИСКРЫ"};
constexpr const char* tunes[]={"НЕТ","ЧИП","СИНТ","НОЧЬ"};
constexpr const char* skills[]={"ЛЕГКО","НОРМА","ПРОФИ"};
constexpr const char* digits[]={"0","1","2","3","4","5","6","7","8"};
struct Record {
    uint32_t best=0,runs=0,level=0,seconds=0;
    uint64_t points=0;
    void put(int score,int wave,int time){
        ++runs;points+=score;seconds+=time;
        if(best<uint32_t(score))best=score;
        if(level<uint32_t(wave))level=wave;
    }
};
struct Settings {
    uint32_t version=0x41524301;
    uint8_t param[parameters]={1,1,1,4,2,1};
    uint8_t last=0;
    Record records[3][11];
    int get(int i)const{return param[i];}
    const char* value(int id)const{
        int v=get(id);
        switch(id){
            case Skill:return skills[v];
            case Soundtrack:return tunes[v];
            case Light:return digits[v+1];
            case Volume:return digits[v];
            default:return v?"ДА":"НЕТ";
        }
    }
    bool valid()const{
        if(version!=0x41524301||last>=count)return false;
        for(int j=0;j<parameters;++j)if(param[j]>=limits[j])return false;
        return true;
    }
};
static_assert(sizeof(Settings)<1024,"NVS record size");
inline void label(Screen& b,int x,int y,const char* s,Ink c){b.text(x-b.length(s)*6+1,y,s,c);}
inline void tile(Screen& b,int x,int y,int w,int h,Ink c,int bevel=2){
    b.box(x,y+bevel,w,h-2*bevel,c);
    for(int i=0;i<bevel;i++){
        int a=bevel-i;b.box(x+a,y+i,w-2*a,1,c);b.box(x+a,y+h-i-1,w-2*a,1,c);
    }
}
inline void glow(Screen& b,int x,int y,int r,Ink c){
    b.box(x-r,y,r*2+1,1,c);b.box(x,y-r,1,2*r+1,c);b.dot(x,y,ice);
}
inline void heart(Screen& b,int x,int y,Ink c){
    const int widths[]={0,7,7,5,3,1};
    b.box(x+1,y,2,1,c);b.box(x+4,y,2,1,c);
    for(int k=1;k<6;k++)b.box(x+3-widths[k]/2,y+k,widths[k],1,c);
    b.dot(x+1,y+1,ice);
}
inline void jewel(Screen& b,int x,int y,Ink c,int r=4){
    for(int j=-r;j<=r;j++){int a=r-abs(j);b.box(x-a,y+j,2*a+1,1,dim(c,j>0?19:31));}
    b.box(x-1,y-1,2,2,ice);
}
inline void bead(Screen& b,int x,int y,Ink c){
    b.disc(x,y,4,dim(c,9));b.disc(x,y,3,c);b.disc(x-1,y-1,1,ice);
}
inline void stars(Screen& b,int t,int pace=1){
    for(int i=0;i<78;i++){
        int x=(i*57+i*i*23)%135,y=15+mod(i*113+(t*pace/(2+i%4)),210);
        Ink c=dim(i%2?aqua:violet,8+(i*7+t/6)%18);
        if(i%19==0)glow(b,x,y,1,c);
        else b.dot(x,y,c);
    }
}
inline void bar(Screen& b,int x,int y,int w,int h,Ink c){
    tile(b,x,y,w,h,dim(c,14),1);tile(b,x,y,w,h-2,c,1);b.box(x+2,y+1,w-4,1,mix(c,ice,16));
}
} // namespace arcade
