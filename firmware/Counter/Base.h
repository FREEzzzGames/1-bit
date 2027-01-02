#pragma once
#include <stdint.h>
#include <stddef.h>

namespace bx {
constexpr int TICK=33, LOGIC_HZ=30;
using U=uint32_t;
using C=uint16_t;
using B=uint8_t;
template<class T> inline T small(T a,T b){return a<b?a:b;}
template<class T> inline T big(T a,T b){return a>b?a:b;}
template<class T> inline T limit(T x,T a,T b){return x<a?a:x>b?b:x;}
inline int mag(int i){return i<0?-i:i;}
inline float unit(float a){return limit(a,0.f,1.f);}
inline float ease(float t){t=unit(t);return t*t*(3-2*t);}
inline float root(float x){return __builtin_sqrtf(x);}
constexpr float PI_=3.14159265f;
inline float sn(float x){
 x-=int(x*(1.f/(2*PI_)))*(2*PI_);
 if(x>PI_)x-=2*PI_;
 if(x< -PI_)x+=2*PI_;
 if(x>PI_*.5f)x=PI_-x;
 if(x< -PI_*.5f)x=-PI_-x;
 float q=x*x;
 return x*(1.f+q*(-.1666661f+q*(.0083322f+q*(-.0001981f+q*.000002607f))));
}
inline float cs(float x){return sn(x+PI_*.5f);}
inline U roll(U& x){x^=x<<13;x^=x>>17;x^=x<<5;return x;}
inline void dec(int &v){if(v>0)--v;}
struct V{
 float x,y,z;
 V operator+(V a)const{return {x+a.x,y+a.y,z+a.z};}
 V operator-(V a)const{return {x-a.x,y-a.y,z-a.z};}
 V operator*(float f)const{return {x*f,y*f,z*f};}
 float dot(V b)const{return x*b.x+y*b.y+z*b.z;}
 float len()const{return root(dot(*this));}
 V norm()const{return *this*(1.f/big(len(),.0001f));}
 V side()const{return {-y,x,0};}
 V cross(V b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
 V yaw(float r)const{return *this*cs(r)+side()*sn(r);}
};
constexpr V Z={0,0,1},X={1,0,0},Y={0,1,0};
inline V mix(V a,V b,float t){return a+(b-a)*t;}
constexpr C rgb(int r,int g,int b){return C(((r&248)<<8)|((g&252)<<3)|(b>>3));}
constexpr C hex(U u){return rgb(u>>16,(u>>8)&255,u&255);}
constexpr C ink=hex(0x080c16),snow=hex(0xfaf8ec),gold=hex(0xffc442),red=hex(0xff4031),blue=hex(0x48cbff),grey=hex(0xadc2d4),mid=hex(0x233145);
struct Profile{
 const char* name;const char* style;const char* tip;
 int power,speed,gas,chin,reach; // centimetres and ratings
 U skin,hair,trunks,trim;
 int cut,beard,build,ai;
};
// Lead fighters, then the eight contenders from gym to world title.
static constexpr Profile roster[]={
 {"ВОЛК","УНИВЕРСАЛ","СВЯЖИ ДЖЕБ С ПРАВЫМ",6,7,7,6,0,0xce7e54,0x211c22,0x191f30,0xffcb52,1,2,0,0},
 {"РИФ","ТЯЖЕЛОВЕС","АППЕРКОТ ВБЛИЗИ",9,4,5,8,-3,0x87432d,0x141321,0xe53b24,0xffe6b3,0,1,3,1},
 {"ИСКРА","КОНТРАТАКА","УКЛОН И ЛЕВЫЙ ХУК",5,9,7,5,2,0xefa471,0x672c20,0xe7ebdf,0xfb3d25,3,0,-1,2},
 {"КИТ","ДАЛЬНИЙ БОЙ","ДЕРЖИ НА ДЖЕБЕ",5,6,9,6,6,0xb46542,0x191822,0x11666c,0x94f8ce,2,1,-1,3},
 {"ФИНЧ","НОВИЧОК","ИДЁТ ВПЕРЁД. ВСТРЕЧАЙ ДЖЕБОМ",4,4,5,4,0,0xeeb180,0x813927,0x2356ce,0xe7f4ff,3,0,0,0},
 {"МАРС","ПРЕССИНГ","ЛЮБИТ ХУК. ОТСТУПИ НА ШАГ",6,4,6,6,-3,0x814531,0x171323,0xffc333,0x191628,2,1,3,1},
 {"ЛИС","КОНТРАТАКА","БЬЁТ В ОТВЕТ. МЕНЯЙ УРОВЕНЬ",5,7,6,5,1,0xd18c60,0x2a1816,0x1d8b63,0xf5ebaf,1,2,-1,2},
 {"СТЕРХ","ДАЛЬНИЙ БОЙ","ПРОЙДИ ПОД ДЖЕБОМ И СБЛИЗЬСЯ",6,7,7,6,6,0xf0ad80,0xe9ae63,0xe7e6da,0x193776,4,0,-2,3},
 {"АСФАЛЬТ","ПАНЧЕР","ПРОМАХНУЛСЯ? ОТВЕТЬ В КОРПУС",9,5,6,8,-4,0x995436,0x1e1721,0x262b38,0xe53233,0,2,4,1},
 {"ПУЛЬС","ТЕМПОВИК","СБЕЙ ТЕМП УДАРАМИ В КОРПУС",7,9,8,7,0,0xbf7043,0x1c1517,0x7d2660,0xffd555,3,1,0,0},
 {"НОРД","КОНТРАТАКА","ОТКРОЙ БЛОК УДАРОМ СНИЗУ",8,8,8,8,3,0xe59466,0x402120,0x1f3848,0x44e7d0,4,2,1,2},
 {"КОРОНА","ЧЕМПИОН","ЛОВИ НА ЗАМАХЕ. БЕРЕГИ СИЛЫ",9,9,9,9,3,0x87412a,0x16141b,0x171728,0xf9bd33,1,1,2,4}
};
enum Sound{QUIET,CLICK,WHOOSH,PARRY,SMACK,CRACK,BELL,FALL};
enum Mode{CAREER,QUICK,TRAIN};
enum Page{HOME,SELECT,CAMP,INTRO,FIGHT,COUNT,RISE,CORNER,RESULT,PAUSE,MANUAL,SETTINGS,REPLAY};
enum Punch{NONE,JAB,CROSS,HOOK,UPPER};
struct Blow{int wind,back,cost,damage,range;};
static constexpr Blow attacks[]={{},{5,7,8,5,128},{8,10,15,10,131},{10,11,18,13,109},{11,13,21,16,98}};
struct Save{
 U tag=0x465a4302,seq=0;
 U volume=2,light=3,difficulty=1,cam=0,seconds=1,rounds=1;
 U hero=0,ongoing=0,stage=0,win=0,lost=0,tie=0,ko=0,defenses=0,stars=0;
 U train[4]={},hash=0;
 U sum()const{
  U v=2166136261u;auto p=reinterpret_cast<const B*>(this);
  for(unsigned i=0;i<offsetof(Save,hash);i++)v=(v^p[i])*16777619u;
  return v;
 }
 bool good()const{
  return tag==0x465a4302&&hero<4&&stage<=8&&ongoing<=1&&difficulty<=2&&cam<3&&
    seconds<=2&&rounds<=2&&volume<=4&&light<=4&&stars<=8&&
    train[0]<=4&&train[1]<=4&&train[2]<=4&&train[3]<=4&&sum()==hash;
 }
};
struct Input{
 U held=0,taps=0;
 static U mask(int k){
  if(k>='a'&&k<='z')return 1u<<(k-'a');
  return k==32?1u<<26:k==8?1u<<27:k==10?1u<<28:k==9?1u<<29:0;
 }
 bool tap(int k)const{return taps&mask(k);}
 bool down(int k)const{return (held|taps)&mask(k);}
};
struct Stats{int thrown=0,hits=0,body=0,damage=0,counters=0,blocks=0,downs=0,heavy=0;};
struct Man{
 V pos={};
 int id=0,power=0,speed=0,gas=0,chin=0;
 int life=100,energy=1000,cap=1000,shield=100,shock=0;
 int move=0,age=0,wind=0,recover=0,stagger=0,slip=0,parry=0,tired=0,inv=0;
 int combo=0,link=0,drops=0,down=0,low=0,guard=0,hit=0,cover=0,duck=0;
 int queue=0,queuedLow=0,ttl=0,counter=0,retreat=0;
 int foot=0,walk=0,tempo=0,side=0,open=0;
 Stats round={},all={};
 const Profile& card()const{return roster[id];}
 void setup(int index,const U *train){
  *this=Man{};id=index;auto &s=card();
  power=s.power;speed=s.speed;gas=s.gas;chin=s.chin;
  if(train){power+=train[0];speed+=train[1];gas+=train[2];chin+=train[3];}
 }
 void endMove(){move=age=wind=recover=0;}
 void clear(){endMove();guard=cover=slip=duck=link=stagger=hit=queue=ttl=walk=open=counter=0;}
 void order(int which,bool body){queue=which;queuedLow=body;ttl=9;}
};
struct Pose{
 V pos;int16_t foot;
 B id,move,age,wind,recover,low,cover,duck,slip,hit,down,walk,inv;
 void set(const Man& a){
  pos=a.pos;foot=a.foot;id=a.id;move=a.move;age=a.age;wind=a.wind;recover=a.recover;
  low=a.low;cover=a.cover;duck=a.duck;slip=a.slip;hit=a.hit;down=a.down;walk=a.walk;inv=a.inv;
 }
};
struct Frame{
 Pose f[2];U time;
 int fx,left,body,force;
};
} // bx
