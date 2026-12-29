#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <type_traits>
namespace aq {
constexpr int MAX_FISH=14, MAX_D=18, TYPES=12, OBJECTS=20, PARTICLES=32;
inline int low(int a,int b){return a<b?a:b;}
inline int high(int a,int b){return a>b?a:b;}
inline int clip(int a,int p,int q){return low(q,high(p,a));}
inline float clampf(float a,float p,float q){return a<p?p:a>q?q:a;}
inline float squareF(float x){return x*x;}
constexpr const char* species[]={"ЗОЛОТАЯ РЫБКА","СКАЛЯРИЯ","НЕОН","ПЕТУШОК","ДИСКУС","ГУППИ","РЫБА-КЛОУН","ЖЁЛТАЯ ЗЕБРАСОМА","СИНИЙ ХИРУРГ","БАРБУС","ГУРАМИ","КОРИДОРАС"};
constexpr const char* objects[]={"МИНИ-ЗАМОК","АМФОРА","ГРЕБЕШОК","ЖЕМЧУЖИНА","РАКОВИНА","ГРОТ","ФРЕГАТ","СУНДУК","ПАГОДА","АНТИЧНЫЙ ХРАМ","МОРСКАЯ ЗВЕЗДА","КОРЯГА","КРАСНЫЙ КОРАЛЛ","СИРЕНЕВЫЙ КОРАЛЛ","МАРИМО","КРАСНЫЙ ЛОТОС","ВАЛЛИСНЕРИЯ","ЭЛОДЕЯ","БУРАЯ ВОДОРОСЛЬ","АЭРАТОР"};
constexpr const char* habitats[]={"ИЗУМРУДНАЯ БУХТА","КОРАЛЛОВЫЙ РИФ","АМАЗОНИЯ"};
constexpr const char* energy[]={"ОБЫЧНЫЙ","ЭКО","МАКС. ЭКО"};
constexpr const char* lights[]={"ДЕНЬ","ЗАКАТ","НОЧЬ","ЦИКЛ"};
constexpr const char* sizes[]={"МАЛЫЙ","СРЕДНИЙ","КРУПНЫЙ"};
constexpr int widths[]={45,34,23,45,34,30,36,38,40,28,35,35};
constexpr int heights[]={26,37,10,27,29,16,19,23,20,15,20,17};
constexpr float pace[]={12,10,22,10,10,19,17,14,18,21,13,12};
inline bool schools(int n){return n==2||n==5||n==9;}
inline int lengthAt(int k,int size){return widths[k]*(size==0?76:size==1?100:122)/100;}
struct Resident{
 uint8_t kind,size,x,y,full,left;
 uint16_t bites;
};
struct Decoration{uint8_t kind,x,y,size,flip;};
struct Tank {
 uint32_t meals,consumed,seconds;
 uint8_t number,decor,light,flakes;
 Resident fish[MAX_FISH];
 Decoration prop[MAX_D];
 void add(int k,int s,int x,int y,bool left){
  if(number<MAX_FISH)fish[number++]={uint8_t(k),uint8_t(s),uint8_t(x),uint8_t(y),32,uint8_t(left),0};
 }
 void place(int k,int x,int y,int size=1,bool flip=false){
  if(decor<MAX_D)prop[decor++]={uint8_t(k),uint8_t(x),uint8_t(y),uint8_t(size),uint8_t(flip)};
 }
 void init(int id){
  memset(this,0,sizeof *this);
  if(id==0){
   add(0,2,43,76,0);add(1,1,95,126,1);
   add(2,1,80,40,0);add(2,0,56,35,0);add(2,0,71,51,0);add(5,1,38,137,0);add(11,1,75,204,1);
   place(0,42,214,1);place(16,12,216,1);place(17,117,220,1,1);place(2,84,229);place(14,19,229,0);place(19,100,213);
  }else if(id==1){
   add(6,2,84,80,1);add(6,0,99,104,1);add(7,1,42,140,0);add(8,2,46,43,0);
   place(6,84,214);place(12,21,213);place(13,119,223);place(10,55,230,0);place(4,26,226,0);
   place(19,40,217);
  }else{
   add(4,2,49,93,0);add(10,1,89,145,1);add(9,1,102,50,1);add(9,0,74,40,1);
   add(9,0,71,62,1);add(11,1,44,205,0);
   place(18,119,213,2);place(8,85,217,1);place(15,13,222,1);place(1,31,230);place(3,109,228,0);place(19,48,210);
  }
 }
 bool valid()const{
  if(number>MAX_FISH||decor>MAX_D||light>3||flakes>1)return false;
  for(int i=0;i<number;i++){const auto&f=fish[i];
   if(f.kind>=TYPES||f.size>2||f.x>=135||f.y>=240||f.full>100||f.left>1)return false;
  }
  for(int i=0;i<decor;i++){const auto&p=prop[i];
   if(p.kind>=OBJECTS||p.size>2||p.x>=135||p.y<181||p.y>236||p.flip>1)return false;
  }
  return true;
 }
};
struct State{
 Tank tanks[3];
 uint8_t slot,mode,idle,brightness,air,details;
 void init(){
  memset(this,0,sizeof *this);brightness=4;idle=1;air=1;details=1;
  for(int i=0;i<3;i++)tanks[i].init(i);
 }
 bool valid()const{
  if(slot>2||mode>2||idle>2||brightness>5||air>1||details>1)return false;
  for(auto&t:tanks)if(!t.valid())return false;
  return true;
 }
};
static_assert(sizeof(State)<1024&&std::is_trivial<State>::value,"save size");
struct Swimmer{
 float x,y,vx,vy,goalX,goalY,phase,turn,tilt;
 int timer,cool,layer;
 bool left;
};
struct Food{
 float x,y,speed;
 int age;
};
struct Ripple{float x,y;int ms;};
struct Life{
 State state{};
 Swimmer body[MAX_FISH]{};
 Food flakes[PARTICLES]{};
 Ripple rip[8]{};
 int ripIndex=0,feedX=67,feedDelay=0;
 uint32_t randomState=0xa735561b;
 int partial=0;
 uint32_t tick=0;
 Tank& tank(){return state.tanks[state.slot];}
 const Tank& tank()const{return state.tanks[state.slot];}
 int pick(int n){
  randomState^=randomState<<13;randomState^=randomState>>17;randomState^=randomState<<5;
  return randomState%uint32_t(n);
 }
 void swimTo(int i){
  auto&b=body[i];int k=tank().fish[i].kind;
  b.goalX=17+pick(102);b.goalY=30+pick(137);b.timer=1800+pick(3900);
  if(k==11)b.goalY=190+pick(32);
  if(k==2||k==5)b.goalY=24+pick(90);
  if(k==1||k==4)b.goalY=65+pick(100);
 }
 void spawn(int i){
  auto&f=tank().fish[i];auto&b=body[i];b={};
  b.x=f.x;b.y=f.y;b.left=f.left;b.vx=(f.left?-1:1)*pace[f.kind]*.7f;
  b.phase=pick(1200)*.01f;b.layer=f.size;swimTo(i);
  b.goalX=b.left?22:113;b.goalY=b.y;b.timer=1800+pick(2000);
 }
 void resume(){
  for(int i=0;i<tank().number;i++)spawn(i);
  for(auto&f:flakes)f={};
  for(auto&r:rip)r={};
  feedDelay=0;partial=0;tick=tank().seconds*1000u;
 }
 void start(){state.init();resume();}
 void removeFish(int i){
  auto&t=tank();if(i<0||i>=t.number)return;
  for(int j=i+1;j<t.number;j++){t.fish[j-1]=t.fish[j];body[j-1]=body[j];}
  t.number--;
 }
 void removeProp(int i){
  auto&t=tank();if(i<0||i>=t.decor)return;
  for(int j=i+1;j<t.decor;j++)t.prop[j-1]=t.prop[j];
  t.decor--;
 }
 void ripple(float x,float y){rip[ripIndex]={x,y,410};ripIndex=(ripIndex+1)%8;}
 int grains()const{int n=0;for(auto&f:flakes)n+=f.age>0;return n;}
 const char* feed(){
  auto&t=tank();if(!t.number)return "ДОБАВЬ РЫБОК";
  if(feedDelay>0||grains()>18)return "ПОДОЖДИ НЕМНОГО";
  int hungry=0;for(int i=0;i<t.number;i++)hungry+=t.fish[i].full<94;
  if(!hungry)return "ВСЕ СЫТЫ";
  int n=clip(hungry+1,3,10);
  for(auto&g:flakes)if(!g.age&&n){
   g.x=clip(feedX+pick(25)-12,5,129);g.y=-pick(13);
   g.speed=(t.flakes?20:8)+pick(8);g.age=1;if(!--n)break;
  }
  feedDelay=1450;t.meals++;ripple(feedX,4);return nullptr;
 }
 // Fixed 25 ms integration step. Display cadence has no effect on motion.
 void step(){
  constexpr int ms=25;constexpr float dt=.025f;
  tick+=ms;auto&t=tank();
  if(tick%1000<ms){t.seconds++;
   if(t.seconds%16==0)for(int i=0;i<t.number;i++)if(t.fish[i].full)t.fish[i].full--;
  }
  if(feedDelay>0)feedDelay-=ms;
  for(auto&r:rip)if(r.ms>0)r.ms-=ms;
  for(int j=0;j<PARTICLES;j++){
   auto&g=flakes[j];if(!g.age)continue;
   g.age+=ms;float bottom=216+(j%8);
   if(g.y<bottom){
    g.y+=g.speed*dt;g.x=clampf(g.x+.12f*sinf(.0021f*tick+j*2.7f),5,129);
   }
   if(g.age>34000)g.age=0;
  }
  for(int i=0;i<t.number;i++){
   auto&b=body[i];auto&f=t.fish[i];int k=f.kind;
   b.timer-=ms;if(b.timer<=0)swimTo(i);
   if(b.cool>0)b.cool-=ms;
   float x=b.goalX,y=b.goalY,speed=pace[k],space=lengthAt(k,f.size)*.41f;
   int target=-1;float minD=100000.f;
   if(b.cool<=0&&f.full<94){
    for(int j=0;j<PARTICLES;j++){
     auto&g=flakes[j];if(!g.age||g.y<0||(k==11&&g.y<130))continue;
     float d=squareF(g.x-b.x)+squareF(g.y-b.y);
     if(d<minD){minD=d;target=j;}
    }
   }
   float current=sinf(float(tick%60000)*.0011f+i*1.73f);
   float sx=0,sy=0,alignment=0,groupX=0,groupY=0;int mates=0;
   for(int j=0;j<t.number;j++)if(j!=i){
    auto&o=body[j];float dx=b.x-o.x,dy=b.y-o.y;
    float d=dx*dx+dy*dy*1.8f;
    if(schools(k)&&k==t.fish[j].kind){groupX+=o.x;groupY+=o.y;alignment+=o.vx;mates++;}
    float gap=space+.38f*lengthAt(t.fish[j].kind,t.fish[j].size);
    if(d<gap*gap){
     float strength=(1-d/(gap*gap))*(b.layer==o.layer?2.7f:1.55f);
     sx+=dx*strength;sy+=(dy==0?(i>j?3:-3):dy)*strength;
    }
   }
   if(mates&&target<0){
    x=x*.46f+(groupX+alignment*1.5f)*.54f/mates;
    y=y*.36f+(groupY/mates+(i%3-1)*13)*.64f;
   }
   if(target>=0){
    auto&g=flakes[target];
    float mouth=b.x+(b.left?-1:1)*space;
    if((squareF(g.x-mouth)+squareF(g.y-b.y)<48&&b.turn<=0)||minD<42){
     ripple(g.x,g.y);g.age=0;f.full=low(100,f.full+18);if(f.bites<65535)f.bites++;
     t.consumed++;b.cool=800+pick(550);target=-1;swimTo(i);x=b.goalX;y=b.goalY;
    }else{
     float dir=g.x>b.x?1.f:-1.f;
     float gain=clampf(fabsf(g.x-b.x)/(space+1),0,1);
     x=g.x-dir*space*.68f*gain;y=g.y+1;
     speed=speed*1.28f+22;sx*=.19f;sy*=.19f;
    }
   }
   if(target<0) y+=current*6;
   float dx=x-b.x,dy=y-b.y;
   float len=sqrtf(dx*dx+dy*dy)+.01f;
   float v=clampf(len/(target>=0?7.f:20.f),.13f,1.f)*speed;
   float vx=v*dx/len+sx,vy=v*dy/len+sy;
   float edge=space+3;
   if(target<0){
    if(b.x<edge)vx+=(edge-b.x)*3;
    if(b.x>134-edge)vx-=(b.x-134+edge)*3;
    if(len<5)b.timer=low(b.timer,600);
   }
   float accel=target>=0?.12f:.047f;
   b.vx+=accel*(vx-b.vx);b.vy+=accel*(vy-b.vy);
   b.x=clampf(b.x+b.vx*dt,6,128);b.y=clampf(b.y+b.vy*dt,8,224);
   if(b.turn>0){
    b.turn-=dt;if(b.turn<=0){b.left=!b.left;b.turn=0;}
   }else if((b.left&&b.vx>3)||(!b.left&&b.vx<-3))b.turn=.42f;
   b.phase+=dt*(5+clampf(fabsf(b.vx)+fabsf(b.vy)*.64f,0,48)*.35f);
   if(b.phase>=12)b.phase-=12;
   b.tilt+=.11f*(clampf(b.vy/(fabsf(b.vx)+15),-.49f,.49f)-b.tilt);
   f.left=b.left;f.x=int(b.x+.5f);f.y=int(b.y+.5f);
  }
 }
 void advance(int ms){
  partial+=ms;
  while(partial>=25){step();partial-=25;}
 }
};
} // namespace aq
