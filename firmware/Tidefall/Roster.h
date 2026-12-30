#pragma once
#include <stdint.h>
#include <math.h>

namespace tide {
using Color = uint32_t;
constexpr int hz = 25;
constexpr int sec(int s) { return s * hz; }
constexpr int tickMs = 1000 / hz;
template<class T> constexpr T smaller(T a,T b) { return a < b ? a : b; }
template<class T> constexpr T larger(T a,T b) { return a > b ? a : b; }
template<class T> constexpr T bound(T a,T lo,T hi) { return smaller(larger(a,lo),hi); }
inline void dec(int &n) { if (n>0) --n; }
struct Point {
    float x=0, y=0;
    Point operator+(Point b) const { return {x+b.x,y+b.y}; }
    Point operator-(Point b) const { return {x-b.x,y-b.y}; }
    Point operator*(float v) const { return {x*v,y*v}; }
    float lengthSquared() const { return x*x+y*y; }
    float norm() const { return sqrtf(lengthSquared()); }
    Point unit() const { float l=norm(); return l>0.001f ? *this*(1.f/l) : Point{}; }
};
inline bool near(Point a,Point b,int r) { return (a-b).lengthSquared() <= r*r; }
inline int dir(int side) { return 1-2*side; }
inline Point base(int side) { return {-392.f*dir(side),0}; }
inline Point lanePoint(int lane,float x) {
    return {x,(lane-1)*bound((390.f-fabsf(x))*1.1f,0.f,132.f)};
}
inline Point onMap(Point p) {
    return {bound(p.x,-419.f,419.f), bound(p.y,-158.f,158.f)};
}
inline Point approach(Point p,Point goal,float step) {
    Point d=goal-p;
    return d.lengthSquared()<=step*step ? goal : p+d.unit()*step;
}
constexpr Color ink=0x070c19, paper=0xfff9e4, dim=0xa7bdd1, navy=0x141c32, edge=0x354968;
constexpr Color cyan=0x4ce4fb, coral=0xff5469, amber=0xffcb58, lime=0x75f79c, lilac=0xc58bff;
constexpr Color teamColor(int t) { return t==0 ? cyan : (t==1 ? coral : amber); }
constexpr Color blend(Color a,Color b,int weight) {
    return ((((a&0xff00ff)*(256-weight)+(b&0xff00ff)*weight)>>8)&0xff00ff) |
        ((((a&0x00ff00)*(256-weight)+(b&0x00ff00)*weight)>>8)&0x00ff00);
}
enum Identity { Thorn, Rune, Bran, Sai, Iris, Neva, Volt, Aira, Sola, Moss, Veya, Kest };
struct Skill {
    int cooldown, reach;
    const char *description;
};
struct Hero {
    const char *name;
    Color hue;
    int health, power, range, speed, delay;
    const char *passive;
    Skill skill[3];
};
const char *const roles[]={"ВЕРХ / ТАНК И БОЕЦ","ЦЕНТР / МАГ","НИЗ / ЛУЧНИК"};
const char *const tiers[]={"ЛЕГКО","НОРМА","МАСТЕР"};
constexpr Hero roster[]={
    {"ТОРН",0xffad48,1200,53,24,46,19,"ЩИТ ЗА 4 ПОЛУЧЕННЫХ УДАРА",
        {{6,52,"РЫВОК И ОГЛУШЕНИЕ"},{10,44,"ОТРАЖЕНИЕ УРОНА НА 3 С"},
         {24,44,"СТЯЖКА И СТАН ВОКРУГ"}}},
    {"РУНА",0xff537c,990,60,24,51,15,"КАЖДЫЙ 3-Й УДАР ЛЕЧИТ",
        {{4,33,"КРУГОВОЙ УДАР ДВУМЯ МЕЧАМИ"},{7,55,"ПРОСКОК ЧЕРЕЗ ВРАГА"},
         {22,36,"ВИХРЬ КЛИНКОВ И ЛЕЧЕНИЕ"}}},
    {"БРАН",0x79dce9,1290,55,25,43,21,"НИЖЕ 40% ЖИЗНИ УРОН ПО ТЕБЕ -25%",
        {{6,56,"ВОЛНА МОЛОТА С ЗАМЕДЛЕНИЕМ"},{9,59,"ПРЫЖОК И УДАР ПРИ ПОСАДКЕ"},
         {26,60,"БОЛЬШОЙ ЩИТ СОЮЗНИКАМ РЯДОМ"}}},
    {"САЙ",0xe472ff,1020,63,23,50,16,"ДОБИВАНИЕ СОКРАЩАЕТ ОТКАТЫ",
        {{7,66,"ГАРПУН ПРИТЯГИВАЕТ ЦЕЛЬ"},{9,41,"ЯРОСТ И ВАМПИРИЗМ НА 4 С"},
         {21,32,"КАЗНЬ ПО РАНЕНОЙ ЦЕЛИ"}}},
    {"ИРИС",0xff6a35,790,45,57,47,19,"ЗАКЛИНАНИЯ ПОДЖИГАЮТ НА 3 С",
        {{4,79,"ВЗРЫВНОЙ ОГНЕННЫЙ ШАР"},{7,70,"ОГНЕННАЯ ЛОВУШКА СО СТАНОМ"},
         {23,81,"МЕТЕОРИТНЫЙ ДОЖДЬ"}}},
    {"НЕВА",0x65eaff,835,43,58,47,19,"КАЖДЫЙ 3-Й УДАР СКОВЫВАЕТ",
        {{5,83,"СКВОЗНОЕ ЛЕДЯНОЕ КОПЬЁ"},{8,47,"СКАЧОК И ЛЁД НА СТАРТЕ"},
         {24,75,"СНЕЖНАЯ БУРЯ И ЗАМОРОЗКА"}}},
    {"ВОЛЬТ",0xffec6a,770,48,57,48,18,"РАЗ В 3 УДАРА МОЛНИЯ ПО СОСЕДУ",
        {{5,67,"ЦЕПНАЯ МОЛНИЯ НА 4 ЦЕЛИ"},{8,60,"СКАЧОК С РАЗРЯДОМ"},
         {24,83,"ГРОМ ПО ВСЕМ ВРАГАМ ВОКРУГ"}}},
    {"ЭЙРА",0xb293ff,855,44,55,47,18,"УСКОРЕНИЕ ПОСЛЕ ЗАКЛИНАНИЯ",
        {{5,76,"СФЕРА С ПОХИЩЕНИЕМ ЖИЗНИ"},{9,60,"КУПОЛ ИСЦЕЛЕНИЯ И ЗАЩИТЫ"},
         {25,76,"ВОРОНКА СТЯГИВАЕТ ВРАГОВ"}}},
    {"СОЛА",0xffd062,815,59,64,49,16,"ТРОЙНОЙ РИТМ / КРИТ НА 3-М",
        {{5,83,"ВЕЕР ИЗ ТРЁХ СТРЕЛ"},{8,52,"ОТСКОК И СИЛЬНЫЙ ВЫСТРЕЛ"},
         {22,115,"СКВОЗНАЯ СОЛНЕЧНАЯ СТРЕЛА"}}},
    {"МОХ",0x94ec4f,850,52,61,48,17,"СТРЕЛЫ ОТРАВЛЯЮТ НА 3 С",
        {{5,72,"ДЕТОНАЦИЯ ЯДА НА ЦЕЛИ"},{8,68,"КАПКАН С ОБЕЗДВИЖИВАНИЕМ"},
         {24,77,"ЯДОВИТОЕ ОБЛАКО"}}},
    {"ВЕЯ",0x3cf2ba,775,49,59,54,14,"СЕРИЯ УДАРОВ РАЗГОНЯЕТ СТРЕЛЬБУ",
        {{4,76,"ДВОЙНОЙ ВЫСТРЕЛ"},{7,60,"ПЕРЕКАТ И СБРОС ПАУЗЫ АТАКИ"},
         {23,76,"ЛИВЕНЬ СТРЕЛ НА ХОДУ"}}},
    {"КЕСТ",0xd99966,800,73,71,45,22,"УРОН ВЫШЕ НА ДАЛЬНЕЙ ДИСТАНЦИИ",
        {{5,96,"ПРОБИВАЮЩАЯ СТРЕЛА И ОКОВЫ"},{9,58,"ОТБРАСЫВАЮЩИЙ ВЫСТРЕЛ"},
         {26,115,"ПРИЦЕЛЬНЫЙ УДАР ПО РАНЕНОМУ"}}}
};
static_assert(sizeof(roster)/sizeof(Hero)==12,"four heroes per lane");
struct Item {
    const char *name, *bonus;
    int cost;
};
constexpr Item market[]={
    {"КЛИНОК","СИЛА +18%",250},{"ЛАТЫ","ЗДОРОВЬЕ +240",230},
    {"САПОГИ","ХОД +7",180},{"СФЕРА","ОТКАТ -12%",220},
    {"ЛУК","СКОРОСТЬ АТАКИ +18%",240},{"КЛЫК","ВАМПИРИЗМ +10%",270}
};
constexpr int builds[3][6]={{1,0,2,1,3,5},{0,3,2,0,3,1},{0,4,2,5,4,0}};
}

