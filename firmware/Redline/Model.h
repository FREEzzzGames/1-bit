#pragma once
#include <cmath>
#include <stdint.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "Cars.h"
namespace rl {
inline int low(int a,int b){return a<b?a:b;}
inline int high(int a,int b){return a>b?a:b;}
inline int clip(int a,int a0,int a1){return low(a1,high(a0,a));}
inline float clampf(float a,float a0,float a1){return a<a0?a0:a>a1?a1:a;}
inline float unit(float a){return clampf(a,0,1);}
inline float approach(float a,float b,float step){return a+clampf(b-a,-step,step);}
inline int nearint(float a){return int(a+0.5f);}
inline int cycle(int i,int n){return (i%n+n)%n;}
enum Opt { FACE,TONE,THEME,NUMERALS,POINTER,LEDS,INFO,UNITS,LIGHT,
 VOICE,EXHAUST,INDUCT,GEARNOISE,CRACKLE,WIND,VOLUME,
 BOX,ROAD,HILL,ASSIST,GAS,COUNT };
constexpr uint8_t sizes[COUNT]={73,13,3,5,5,3,5,2,10, 6,6,6,6,6,6,11, 2,4,9,2,3};
struct Options {
 uint8_t car=53;
 uint8_t s[COUNT]={0,0,0,0,0,1,0,0,7, 0,3,3,2,2,2,6, 0,0,4,1,1};
 // Overrides travel with the selected car, other settings apply to the garage.
 uint8_t setup[countCars][3]={};
 uint8_t fav[countCars]={};
 uint16_t best[countCars]={},top[countCars]={},quarter[countCars]={};
 bool valid()const{
  if(car>=countCars)return false;
  for(int j=0;j<COUNT;j++)if(s[j]>=sizes[j])return false;
  for(int i=0;i<countCars;i++)if(setup[i][0]>=sizes[FACE]||setup[i][1]>=sizes[TONE]||setup[i][2]>=sizes[VOICE]||fav[i]>1)return false;
  return true;
 }
 void select(int i){
  car=cycle(i,countCars);s[FACE]=setup[car][0];s[TONE]=setup[car][1];s[VOICE]=setup[car][2];
 }
 void adjust(int j,int d){
  if(j==VOLUME||j==LIGHT||j==HILL)s[j]=clip(s[j]+d,0,sizes[j]-1);
  else s[j]=cycle(s[j]+d,sizes[j]);
  setup[car][0]=s[FACE];setup[car][1]=s[TONE];setup[car][2]=s[VOICE];
 }
};
struct Input {bool gas=false,brake=false,hand=false,horn=false,half=false;};
struct Bench {
 int ticks=0,zero=0,hundred=0,two=0,quarter=0,trap=0,peak=0,braked=0;
 float meters=0,stopping=0;bool running=false,measuring=false;
 void step(float old,float speed,Input u,int gear){
  if(speed<.01f){running=false;if(measuring){braked=nearint(stopping*10);measuring=false;}}
  if(!running&&old<.01f&&gear>0&&u.gas&&!u.brake&&!u.hand){
   int b=braked,p=peak;*this=Bench{};braked=b;peak=p;running=true;
  }
  peak=high(peak,nearint(speed));
  float d=(old+speed)/720;
  if(running){
   if(ticks<359999)ticks++;
   meters+=d;
   if(!zero&&speed>=100){zero=ticks;hundred=ticks;}
   if(hundred&&!two&&speed>=200)two=ticks-hundred;
   if(!quarter&&meters>=402.336f){quarter=ticks;trap=nearint(speed);}
  }
  if(old>=100&&speed<100&&u.brake){measuring=true;stopping=0;}
  if(measuring){
   stopping+=d;
   if(!u.brake&&speed>1)measuring=false;
  }
 }
};
struct Drive {
 int index=0,gear=1,crank=0,shift=0,hold=0,cut=0,blow=0,pop=0,blink=0,lock=0;
 bool ignition=true,tc=false,absLamp=false;
 float roll[11]={},rpm=0,speed=0,acc=0,throttle=0,pedal=0,brake=0,boost=0,load=0,slip=0;
 float coolant=26,oil=23,discs=27,fuel=1,distance=0,torque=0,power=0,trim=1,seconds=0;
 Bench lap;
 const Car& spec()const{return cars[index];}
 void reset(int i,float tune=1){
  *this=Drive{};index=i;const Car& c=spec();trim=tune;rpm=c.idle();
  if(!c.first){
   Ratios r=gearbox(c.id);
   for(int g=1;g<=c.gears;g++)roll[g]=r.wheel*.18849556f/(r.ratio[g-1]*(g>4&&r.split>0?r.split:r.diff));
  }else{
   float end=c.vmax*(c.gears>=9?1.57f:c.gears==8?1.39f:c.gears==7?1.26f:1.13f);
   float spread=logf(end/c.first);
   for(int g=1;g<=c.gears;g++){
    float q=float(g-1)/(c.gears-1);
    roll[g]=c.first*1000.f/c.limit*expf(spread*q*(1+.58f*(1-q)));
   }
  }
  roll[0]=roll[1]*.86f;
 }
 float linked(int g)const{return g==0?0:speed*1000.f/roll[g<0?0:g];}
 bool change(int g){
  const Car& c=spec();
  if(g>c.gears||g< -1||g==gear||shift||((g==-1||gear<0)&&speed>1&&g!=0)||
     (g!=0&&linked(g)>c.limit*.994f))return false;
  if(g!=0&&gear!=0&&speed>1){
   shift=c.gears<=5?30:c.gears==6?21:c.ps>450?8:13;
   if(g>gear&&throttle>.5f){pop=8;blow=c.turbo()?18:0;}
   if(g<gear&&ignition)rpm=fmaxf(rpm,linked(g));
  }
  gear=g;hold=50;return true;
 }
 void start(){
  if(!ignition&&fuel>0){crank=42+spec().id%17;ignition=true;gear=1;rpm=0;}
  else if(ignition){ignition=false;crank=0;gear=0;cut=0;}
 }
 float curve(float r)const{
  auto&c=spec();
  float q=unit(r/c.peak);
  float out=c.nm*(1.f-(1-q)*(1-q)*(c.turbo()?.58f:.44f));
  float highRev=unit((r/c.limit-.85f)*6.67f);
  return fminf(out,c.ps*7023.5f/fmaxf(500,r))*(1-.065f*highRev*highRev);
 }
 // Fixed 10 ms step. Speed is unsigned km/h. Direction is encoded in the gear.
 void tick(const Options&o,Input u){
  const auto& c=spec();const auto*s=o.s;
  seconds+=.01f;
  if(shift)--shift;
  if(hold)--hold;
  if(cut)--cut;
  if(blow)--blow;
  if(pop)--pop;
  if(lock)--lock;
  if(crank){--crank;if(!crank)rpm=c.idle()+585;}
  float target=u.gas?(u.half?.42f:1.f):0.f;
  pedal=approach(pedal,target,s[GAS]==0?.024f:s[GAS]==1?.064f:.17f);
  brake=approach(brake,u.brake?1.f:0.f,.122f);
  bool running=ignition&&!crank;
  float idle=c.idle();
  float prev=throttle;
  throttle=running?pedal:0;
  if(prev>.28f&&throttle<=.28f&&rpm>c.limit*.52f){blow=c.turbo()?23:0;pop=15;}
  if(!s[BOX]&&running&&gear>0&&!shift&&!hold){
   float next=linked(gear+1<=c.gears?gear+1:gear);
   float threshold=c.limit*(.47f+.493f*throttle);
   if(gear<c.gears&&linked(gear)>threshold&&throttle>.06f&&next>idle*1.25f)change(gear+1);
   else if(gear>1&&linked(gear)<c.limit*(.18f+.32f*throttle)&&linked(gear-1)<c.limit*.89f)change(gear-1);
  }
  float roadRPM=linked(gear);
  float launch=idle+throttle*(c.limit*(c.turbo()?.48f:.54f)-idle);
  float goal=gear?fmaxf(roadRPM,launch*(gear==1||gear<0?1:.44f)):idle+throttle*(c.limit*1.035f-idle);
  if(gear>1)goal=fmaxf(goal,idle);
  if(!running)goal=crank?225:0;
  if(shift&&running)goal=fmaxf(roadRPM,idle);
  if(cut&&running)goal=fminf(goal,c.limit*.953f);
  if(gear&&running&&roadRPM>rpm&&roadRPM>launch&&!shift&&!cut)rpm=roadRPM;
  else rpm=approach(rpm,goal,!running?76:shift?240:gear==0?(goal>rpm?96:62):goal>rpm?260:102);
  if(running&&rpm>=c.limit&&!cut){cut=8;pop=5;rpm=c.limit;}
  rpm=clampf(rpm,0,c.limit*1.006f);
  load=running&&!shift&&!cut?throttle:0;
  float spool=unit((rpm-900)/(c.limit*.33f));
  boost+=((c.turbo()?spool*load:0)-boost)*(load>boost?.054f:.125f);
  torque=curve(rpm)*load*(c.turbo()?(.76f+.24f*boost):1);
  power=torque*rpm/7023.5f;
  float drive=gear?torque*376.991f/roll[gear<0?0:gear]*.89f*(trim+(1-trim)*unit((speed-100)/64))/c.kg:0;
  float mu=s[ROAD]==1?.67f:s[ROAD]==2?.35f:s[ROAD]==3?.17f:1;
  float grip=(c.axles==1?6.06f:c.axles==4?13.55f:11.0f)*mu;
  slip=unit(drive/grip-1);
  tc=slip>.02f&&s[ASSIST];
  if(slip>0&&!s[ASSIST]){
   rpm=approach(rpm,c.limit*.995f,slip*305);grip*=1-.32f*slip;
  }
  float v=speed/3.6f,grade=(int(s[HILL])-4)*.1962f*(gear<0?-1:1);
  float coast=.115f+.5f*1.205f*(c.motor==D4?.607f:c.motor==W12?.80f:c.motor==W16?.695f:c.kg>2000?.86f:c.ps>600?.73f:.64f)*v*v/c.kg;
  if(gear&&running&&roadRPM>idle)coast+=(1-throttle)*(.18f+1.24f*roadRPM/c.limit);
  float fade=1-.5f*unit((discs-490)/360);
  float requested=(brake*12.6f*fade+(u.hand?4.8f:0));
  float tire=(c.ps>400?11.8f:10.1f)*mu;
  absLamp=s[ASSIST]&&speed>6&&requested>tire;
  float braking=fminf(requested,tire);
  if(!s[ASSIST]&&requested>tire)braking*=.74f;
  float old=speed;
  float a=fminf(drive,grip)-braking-coast-grade;
  if((u.hand||u.brake)&&speed<.1f)a=fminf(0,a);
  float vmax=gear<0?44.f:c.vmax;
  if(gear)vmax=fminf(vmax,roll[gear<0?0:gear]*c.limit*.001f);
  speed=clampf(speed+.036f*a,0,fmaxf(old,vmax));
  acc+=( (speed-old)/.036f-acc)*.19f;
  if(speed>=vmax-.1f&&a>0&&gear)load*=.58f;
  distance+=(speed+old)/720.f;
  if(running){
   float litersHour=.22f+c.dl*.022f+power*(c.motor==D4?.189f:.239f);
   fuel=fmaxf(0,fuel-litersHour/(360000.f*(39+c.dl*.52f)));
   if(fuel<=0)start();
  }
  coolant+=((running?88+load*10:24)-coolant)*.00034f;
  oil+=((running?92+load*26:24)-oil)*.00018f;
  discs=clampf(discs+braking*v*.0036f-(discs-25)*(.00024f+v*.000007f),25,940);
  lap.step(old,speed,u,gear);
 }
};
} 
