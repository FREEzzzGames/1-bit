#pragma once
#include <stdint.h>
#include <stddef.h>

namespace air {
constexpr int TICK=25, LOGIC_HZ=40;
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
constexpr C ink=hex(0x081525),snow=hex(0xfff9ea),gold=hex(0xffca4e),red=hex(0xff503e),blue=hex(0x57f4ef),grey=hex(0xafcbd3),mid=hex(0x20364d),amber=hex(0xff773f);
constexpr float dt=.025f, rad=PI_/180, tau=2*PI_,cell=240.f, world=96*cell;
inline float ab(float a){return a<0?-a:a;}
inline float square(float x){return x*x;}
inline float angle(float n){while(n>PI_)n-=tau;while(n< -PI_)n+=tau;return n;}
inline float diff(float n){return n>world*.5f?n-world:n< -world*.5f?n+world:n;}
inline V delta(V a,V b){return {diff(a.x-b.x),diff(a.y-b.y),a.z-b.z};}
inline float wrap(float n){return n<0?n+world:n>=world?n-world:n;}
inline V flat(V v){return {v.x,v.y,0};}
inline U hash2(int x,int y){U a=U((x+192)%96)*1991137u+U((y+192)%96)*338881u+9845773u; a=(a^(a>>15))*2246822519u;return a^(a>>13);}
inline V nose(float a){return {sn(a),cs(a),0};}
inline float bearing(V v){
 float x=ab(v.x),y=ab(v.y),t=small(x,y)/big(.0001f,big(x,y));
 float a=t*(PI_*.25f+.273f*(1.f-t));if(x>y)a=PI_*.5f-a;
 if(v.y<0)a=PI_-a;
 return v.x<0?-a:a;
}
inline int deg(float a){return (int(a/rad+720.5f))%360;}
struct Axes {
 V right,fwd,up;
 void orient(float yaw,float pitch,float bank){
  V f=nose(yaw),r={f.y,-f.x,0};fwd=f*cs(pitch)+Z*sn(pitch);
  V top=Z*cs(pitch)-f*sn(pitch);right=r*cs(bank)-top*sn(bank);up=top*cs(bank)+r*sn(bank);
 }
 V local(float x,float y,float z)const{return right*x+fwd*y+up*z;}
 V to(V v)const{return {v.dot(right),v.dot(fwd),v.dot(up)};}
};
struct Plane{
 const char* name; const char* tag;
 // km/h, m/s, metres, model roll rate, model pitch load, span, length and paint
 int cruise,stall;
 float climb;
 int run,stop,rollRate;
 float load,span,len;
 C paint,stripe;
 float vmax()const{return cruise/3.6f;}
 float vs()const{return stall/3.6f;}
};
constexpr Plane planes[]={
 {"CESSNA SKYHAWK","УЧЕБНЫЙ",230,89,3.717f,293,175,71,3.3f,11,8.3f,hex(0xfaf8eb),hex(0xe82221)},
 {"CARAVAN EX","ГРУЗОВОЙ",343,113,6.483f,426,306,56,3,15.9f,12.7f,hex(0xffba24),hex(0x224365)},
 {"DIAMOND DA62","ДВА МОТОРА",333,126,5.2f,480,441,87,3.6f,14.55f,9.19f,hex(0xdff7ff),hex(0x1366ee)},
 {"PITTS S-2C","БИПЛАН",278,104,14.73f,169,229,182,6,6.10f,5.46f,hex(0xef3029),snow},
 {"EXTRA NG","ПИЛОТАЖ",374,104,18,245,273,236,10,8.30f,7.11f,hex(0xff5923),hex(0x143050)},
 {"L-39C ALBATROS","РЕАКТИВНЫЙ",700,143,22,480,600,139,7,9.46f,12.13f,hex(0x335080),hex(0xffcc37)}
};
constexpr int fleet=sizeof planes/sizeof(Plane);
struct Field{
 int x,y,z;
 const char* name;
 V origin()const{return {x*cell,y*cell,float(z)};}
};
constexpr Field airports[]={{46,18,19,"ЛАГУНА"},{46,49,28,"МАЯК"},{18,44,66,"ЗАПАД"},{71,28,112,"ВУЛКАН"},{78,69,32,"РИФ"},{32,78,156,"СЕВЕР"}};
constexpr int hubs=sizeof airports/sizeof(Field);
}
#include "Height.h"
namespace air {
inline int elev(int x,int y){return land[(y+192)%96][(x+192)%96];}
inline float floorZ(V v){
 float x=wrap(v.x)*(1.f/cell),y=wrap(v.y)*(1.f/cell);
 int i=int(x),j=int(y);float a=x-i,b=y-j;
 float h=elev(i,j),r=elev(i+1,j),u=elev(i,j+1),t=elev(i+1,j+1);
 return a>b?h+(r-h)*a+(t-r)*b:h+(t-u)*a+(u-h)*b;
}
inline int strip(V p,float w=38.f){
 for(int i=0;i<hubs;i++){V d=delta(p,airports[i].origin());if(ab(d.x)<=w&&ab(d.y)<=1050)return i;}
 return -1;
}
struct Marker{float x,y,z,r;
 V pos()const{return {cell*x,cell*y,z};}
};
enum Type{FREE,GATES,DEPART,LAND,ROLLS,LOOPS,SHOW,SURVEY,LOWPASS,DELIVER};
struct Mission{
 const char* name; const char* hint;
 Type kind;
 int plane,base,finish,par,n;
 const Marker* markers;
};
constexpr Marker first[]={{46,26,268,140},{46,29,268,125},{46,32,268,120},{46,35,338,115},{46,38,402,105}};
constexpr Marker course[]={{46,26,256,140},{46.8f,30,290,125},{47.5f,33,320,115},{46.6f,36,305,110},{45,39,275,115},{44.7f,42,235,105},{46,46,220,110}};
constexpr Marker ridge[]={{32,71,610,175},{32,75,660,155},{31,79,702,160},{31,83,730,160},{32,87,770,165},{34,90,760,175},{37,93,695,160},{41,95,595,150}};
constexpr Marker photos[]={{49,29,430,350},{50,37,572,370},{49,47,460,370}};
constexpr Marker skims[]={{46,27,64,59},{46,30,55,49},{46,33,119,51},{46,36,96,55},{46,39,58,50},{46,42,86,52}};
constexpr Mission jobs[]={
 {"СВОБОДНЫЙ ПОЛЁТ","ENTER В НЕБЕ / ПРОБЕЛ С ПОЛОСЫ",FREE,4,0,1,0,0,nullptr},
 {"ПЕРВЫЕ ВОРОТА","ПЯТЬ КОЛЕЦ / НАБЕРИ ВЫСОТУ В КОНЦЕ",GATES,0,0,1,64,5,first},
 {"РАЗБЕГ","I ТЯГА / W ВЗЛЁТ И НАБОР 80 М",DEPART,0,0,1,45,1,nullptr},
 {"ПРИЗЕМЛЕНИЕ","G ГЛИССАДА / ПРОБЕЛ ТОРМОЗ НА ВПП",LAND,0,1,1,70,1,nullptr},
 {"БОЧКА","F ПИЛОТАЖ / ДЕРЖИ D ПОЛНЫЙ ОБОРОТ",ROLLS,3,0,1,6,1,nullptr},
 {"МЁРТВАЯ ПЕТЛЯ","F ПИЛОТАЖ / УДЕРЖИВАЙ W ДО ОБОРОТА",LOOPS,4,0,1,12,1,nullptr},
 {"МОРСКОЙ СЛАЛОМ","ПРОЛЕТИ СЕМЬ ВОРОТ ПО ПОРЯДКУ",GATES,4,0,1,64,7,course},
 {"БРЕЮЩИЙ ПОЛЁТ","ТРИ СЕКУНДЫ НИЖЕ 35 М БЕЗ КАСАНИЯ",LOWPASS,3,0,1,10,1,nullptr},
 {"ПОЧТА НА МАЯК","ВЗЛЁТ И ПОСАДКА НА ВПП МАЯК",DELIVER,1,0,1,180,1,nullptr},
 {"АЭРОСЪЁМКА","В СФЕРЕ ЖМИ O ДЛЯ СНИМКА",SURVEY,2,0,1,166,3,photos},
 {"СЕВЕРНЫЙ ХРЕБЕТ","ВОСЕМЬ КОЛЕЦ НАД ГОРАМИ",GATES,5,5,1,65,8,ridge},
 {"ВОЗДУШНОЕ ШОУ","ТРИ РАЗНЫХ ТРЮКА ЗА ОДИН ВЫЛЕТ",SHOW,4,0,1,26,3,nullptr},
 {"МОРСКАЯ БРИТВА","ШЕСТЬ НИЗКИХ ВОРОТ НАД ВОДОЙ",GATES,3,0,1,60,6,skims},
};
constexpr int tasks=sizeof jobs/sizeof(Mission);
struct Input{
 U held,tap;
 static U mask(int key){
  if(key>='A'&&key<='Z')key+=32;
  if(key>='a'&&key<='z')return 1u<<(key-'a');
  return key==10||key==13?1u<<26:key==32?1u<<27:key==8||key==27?1u<<28:0;
 }
 bool down(int key)const{return (held&mask(key))!=0;}
 bool hit(int key)const{return (tap&mask(key))!=0;}
 int axis(int less,int more)const{return int(down(more))-int(down(less));}
 int edge(int less,int more)const{return int(hit(more))-int(hit(less));}
};
struct Log{
 U id=0x53535031,seq=0,plane=4,mission=0,light=0,wind=0,volume=2,cam=0,base=0;
 U tricks=0,visited=0,top=0,landings=0,best[tasks]={},stars[tasks]={},checksum=0;
 U sum()const{
  auto p=reinterpret_cast<const B*>(this);U s=0x72657331;
  for(size_t i=0;i<offsetof(Log,checksum);i++)s=(s^p[i])*16777619u;
  return s;
 }
 bool good()const{
  if(id!=0x53535031||plane>=fleet||mission>=tasks||light>=3||base>=hubs||wind>2||cam>1||volume>4||sum()!=checksum)return false;
  for(int j=0;j<tasks;j++)if(stars[j]>3||best[j]>36000000u)return false;
  return true;
 }
 int medals()const{int n=0;for(auto v:stars)n+=v;return n;}
};
static_assert(sizeof(Log)==offsetof(Log,checksum)+4,"stable record");
}
