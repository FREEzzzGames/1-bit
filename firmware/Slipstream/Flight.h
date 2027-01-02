#pragma once
#include "World.h"
namespace air {
enum Screen{HOME,AIR,MAP,PAUSED,BOOK,END};
enum Event{QUIET,CLICK,CHIME,TOUCH,WIN,CRASH,SHUTTER};
enum Stunt{BARREL,LOOP,INVERT,KNIFE,SKIM};
constexpr const char* moves[]={"БОЧКА","ПЕТЛЯ","НА СПИНЕ","НА НОЖЕ","БРЕЮЩИЙ"};
inline int bits(U m){int n=0;while(m){m&=m-1;n++;}return n;}
inline float approach(float a,float b,float k){return a+limit(b-a,-k,k);}
struct Flight {
 V p={},trail[46]={};
 float yaw=0,pitch=0,bank=0,speed=0,throttle=0,climb=0,agl=0,load=1;
 float spin=0,arc=0,dist=0;
 int holds[3]={},trailHead=0,trailN=0,chain=0,timeout=0,gate=0,score=0,mask=0;
 int nav=1,on=-1,touch=-1,frames=0,ms=0,stars=0;
 bool glide=false,acro=false,stall=false,ground=false,smoke=false,win=false,simple=false,brake=false,departed=false;
 const char* msg="";const char* reason="";
 int notice=0;
 V heading()const{return nose(yaw)*cs(pitch)+Z*sn(pitch);}
};
struct Sim {
 Log log; Flight f;
 Screen page=HOME,prev=HOME;
 int age=0,book=0,sound=0,saveIn=0;
 bool dirty=false,saveError=false,groundStart=false;
 const Plane& plane()const{return planes[log.plane];}
 const Mission& job()const{return jobs[log.mission];}
 void change(int ticks=32){dirty=true;saveIn=ticks;}
 void say(const char*s,int n=64,int fx=CHIME){f.msg=s;f.notice=n;sound=fx;}
 void setPage(Screen s){page=s;age=0;}
 void start(bool runway=false){
  groundStart=runway;
  const Mission& m=job();const Plane& a=plane();f=Flight{};
  V org=airports[m.kind==FREE?log.base:m.base].origin();f.p=org+Y*1200+Z*366;
  f.nav=m.kind==FREE?(log.base+1)%hubs:m.finish;f.throttle=.84f;f.speed=a.vmax()*.87f;
  if(m.kind==FREE&&log.base!=0)f.p.z+=240;
  if(m.kind==FREE&&log.base==0){f.p.x-=230;f.p.z+=100;f.yaw=.125f;}
  if(m.kind==GATES){
   f.p=m.markers[0].pos()-Y*(log.mission==10?1150.f:800.f);f.throttle=1;f.speed=a.vmax();
  }else if(m.kind==SURVEY){f.p.z=430;f.yaw=bearing(delta(m.markers[0].pos(),f.p));}
  else if(m.kind==LAND){
   f.p=org-Y*2070+Z*65;f.speed=1.36f*a.vs();
   f.throttle=unit((f.speed/a.vmax()-.11f)/.89f);f.pitch=-.042f;
  }else if(m.kind==DEPART||m.kind==DELIVER||(m.kind==FREE&&runway)){
   f.ground=true;f.on=m.kind==FREE?log.base:m.base;f.p=org-Y*910;
   f.throttle=f.speed=0;
  }else if(m.kind==LOWPASS){f.p={46*cell,25.9f*cell,61};}
  if(m.kind==ROLLS||m.kind==LOOPS||m.kind==SHOW){f.throttle=1;f.speed=a.vmax()*.98f;f.smoke=true;}
  f.agl=f.p.z-floorZ(f.p);
  setPage(AIR);sound=CLICK;change();
 }
 void result(bool success,const char* why){
  if(page!=AIR)return;
  f.win=success;f.reason=why;
  f.ms=big(1,f.frames)*TICK;
  if(success&&log.mission){
   int id=log.mission;
   int ref=job().par*1000;
   // Timed medals scale to the chosen aircraft for distance races.
   if(job().kind==GATES||job().kind==DELIVER||job().kind==SURVEY)
    ref=ref*planes[job().plane].cruise/plane().cruise;
   f.stars=1+(f.ms<=ref*3/2)+(f.ms<=ref);
   log.stars[id]=big(log.stars[id],U(f.stars));
   if(!log.best[id]||U(f.ms)<log.best[id])log.best[id]=f.ms;
  }
  if(f.score>int(log.top))log.top=f.score;
  setPage(END);sound=success?WIN:CRASH;change(0);
 }
 V wind()const{
  if(!log.wind||f.ground)return {};
  float t=f.frames*dt,mag=log.wind==2?7.f:3.f;
  return {mag*(.72f+.29f*sn(t*.33f)),mag*.48f,log.wind==2?1.6f*sn(t*1.78f):0};
 }
 bool objective()const{
  return job().n&&job().markers&&f.gate<job().n;
 }
 V target()const{
  if(objective())return job().markers[f.gate].pos();
  return airports[f.nav].origin();
 }
 V gateDir(int i)const{
  const auto* m=job().markers;
  return i?flat(delta(m[i].pos(),m[i-1].pos())).norm():Y;
 }
 void add(int v){
  f.score=small(9999999,f.score+v);
  if(U(f.score)>log.top){log.top=f.score;change(180);}
 }
 void stunt(int i){
  if(f.stall||f.ground||page!=AIR)return;
  f.mask|=1<<i;
  if(!(log.tricks&(1u<<i))){log.tricks|=1u<<i;change();}
  f.chain=small(5,f.chain+1);f.timeout=LOGIC_HZ*7;add((i==LOOP?350:i==BARREL?200:250)*f.chain);
  say(moves[i],52);
  Type k=job().kind;
  if((k==ROLLS&&i==BARREL)||(k==LOOPS&&i==LOOP)||(k==LOWPASS&&i==SKIM)
    ||(k==SHOW&&bits(f.mask)>=3))result(true,"ФИГУРА ВЫПОЛНЕНА");
 }
 void count(float &a,float turn,int i){
  if(turn*a<0)a=0;
  a+=turn;if(ab(a)>=tau-.035f){a=0;stunt(i);}
 }
 void record(float dr,float dp){
  if(f.acro&&!f.stall){
   if(ab(sn(f.pitch))<.55f&&cs(f.pitch)>0)count(f.spin,dr,BARREL);else f.spin=0;
   if(ab(f.bank)<.52f)count(f.arc,dp,LOOP);else f.arc=0;
  }else f.arc=f.spin=0;
  bool level=ab(f.pitch)<.24f&&!f.stall;
  bool ok[]={level&&ab(f.bank)>2.79f,level&&ab(cs(f.bank))<.28f,level&&f.agl<=35&&f.agl>1.8f&&f.speed>plane().vs()*1.14f&&ab(f.bank)<.9f};
  for(int i=0;i<3;i++){
   if(!ok[i])f.holds[i]=0;
   else if(f.holds[i]>=0&&++f.holds[i]>=(i==2?3:2)*LOGIC_HZ){stunt(i+2);f.holds[i]=-1;}
  }
 }
 void progress(V last,Input in){
  if(job().kind==DEPART&&f.agl>=80){result(true,"ВЫСОТА НАБРАНА");return;}
  if(!objective())return;
  const Marker& g=job().markers[f.gate];V rel=delta(f.p,g.pos());bool hit=false;
  if(job().kind==SURVEY){
   if(!in.hit('o'))return;
   if(rel.len()>g.r){say("БЛИЖЕ К ЦЕЛИ",45,CLICK);return;}
   hit=true;
  }else{
   V d=gateDir(f.gate),prev=delta(last,g.pos());
   float a=prev.dot(d),b=rel.dot(d);
   if(ab(b-a)<30&&((a<0&&b>=0)||(a>0&&b<=0))){
    V cross=mix(prev,rel,a/(a-b));hit=cross.len()<=g.r;
    if(!hit&&cross.len()<800)say("МИМО / ВЕРНИСЬ",48,CLICK);
   }
  }
  if(hit){
   f.gate++;add(100);
   if(f.gate==job().n)result(true,job().kind==SURVEY?"СНИМКИ ПОЛУЧЕНЫ":"МАРШРУТ ПРОЙДЕН");
   else if(job().kind==SURVEY)say("СНИМОК",34,SHUTTER);
   else say("ТОЧНО",20);
  }
 }
 void contact(int id){
  float headingError=ab(sn(f.yaw));
  if(id<0){result(false,floorZ(f.p)<1?"КАСАНИЕ ВОДЫ":"СТОЛКНОВЕНИЕ С ЗЕМЛЁЙ");return;}
  if(f.climb< -5.3f){result(false,"ЖЁСТКАЯ ПОСАДКА");return;}
  if(ab(f.bank)>.31f||ab(f.pitch)>.24f||headingError>.27f){
   result(false,"КРЕН ИЛИ КУРС ВНЕ ДОПУСКА");return;
  }
  if(f.speed>plane().vs()*1.85f||f.stall){result(false,"СКОРОСТЬ ВНЕ ДОПУСКА");return;}
  f.touch=id;f.on=id;f.p.z=airports[id].z;f.ground=true;f.acro=false;f.glide=false;
  f.bank=f.pitch=f.throttle=f.climb=f.agl=0;
  f.yaw=cs(f.yaw)>=0?0:PI_;f.arc=f.spin=0;for(auto& i:f.holds)i=0;
  if(f.departed||f.frames>3*LOGIC_HZ){
   log.landings++;log.visited|=1u<<id;add(350);change(8);
  }
  say("КАСАНИЕ / ПРОБЕЛ ТОРМОЗ",64,TOUCH);
 }
 void fly(Input in){
  if(in.hit(8)||in.hit('p')){setPage(PAUSED);return;}
  if(in.hit('m')){setPage(MAP);return;}
  if(in.hit('c')){log.cam^=1;change();}
  if(in.hit('b'))f.simple=!f.simple;
  if(in.hit('t')){f.smoke=!f.smoke;f.trailN=0;}
  if(in.hit('n')&&job().kind==FREE){f.nav=(f.nav+1)%hubs;say(airports[f.nav].name,48,CLICK);}
  if(in.hit('f')&&!f.ground){
   if(log.plane<3)say("ПИЛОТАЖ / PITTS EXTRA L-39",68,CLICK);
   else{f.acro=!f.acro;say(f.acro?"ПИЛОТАЖ":"СТАБИЛИЗАЦИЯ",32,CLICK);}
  }
  if(in.down('x')){f.acro=false;}
  if(in.hit('g')&&!f.ground&&!f.acro){
   V to=delta(airports[f.nav].origin(),f.p);
   float range=to.y*cs(f.yaw);
   if(f.glide)f.glide=false;
   else if(ab(to.x)<240&&ab(sn(f.yaw))<.32f&&range>650&&range<3600&&
           f.speed<plane().vs()*2.9f&&-to.z<range*.13f)f.glide=true;
   else say("G / НА ОСИ ВПП ДО 3.6 КМ",56,CLICK);
  }
  if(in.down('x')||in.down('w')||in.down('s')||in.down('a')||in.down('d')||f.acro)f.glide=false;
  if(f.notice>0)--f.notice;
  if(f.timeout>0&&!--f.timeout)f.chain=0;
  const Plane &a=plane();float vs=a.vs(),vmax=a.vmax();
  f.throttle=unit(f.throttle+in.axis('k','i')*dt*.52f);
  f.brake=in.down(' ');f.frames++;V last=f.p;
  float rollIn=in.axis('a','d'),yawIn=in.axis('q','e'),pitchIn=in.axis('s','w');
  if(f.ground){
   float rot=vs*1.18f;
   float thrust=rot*rot/(2*a.run);
   float brake=vs*vs*.86f/a.stop;
   float acc=f.brake?-brake-.45f:thrust*f.throttle-.32f*(1.f-f.throttle);
   f.speed=limit(f.speed+dt*acc,0.f,.85f*vmax);
   f.yaw=angle(f.yaw+limit(yawIn+rollIn,-1.f,1.f)*dt*unit(f.speed*.2f)*.49f);
   f.p=f.p+nose(f.yaw)*(f.speed*dt);
   if(f.speed>=rot&&pitchIn>0&&!f.brake){
    f.ground=false;f.pitch=.086f;f.p.z+=.4f;f.agl=.4f;f.departed=true;f.touch=f.on=-1;
    say("В ОТРЫВЕ",38,TOUCH);
   }else if(strip(f.p)<0){result(false,"СХОД С ПОЛОСЫ");return;}
   else if(f.speed<1.6f&&f.touch>=0&&f.touch==job().finish&&(job().kind==LAND||job().kind==DELIVER)){
    result(true,"ПОСАДКА ВЫПОЛНЕНА");return;
   }
  }else{
   float df=0,db=0;
   float authority=unit((f.speed/vs-.69f)*1.95f);
   float recovery=in.down('x')?2.45f:1;
   if(f.acro){
    db=rollIn*a.rollRate*rad*dt*authority;
    // Load available for a loop scales with speed, with gravity opposing the pull at the bottom.
    float maxG=small(a.load,square(f.speed/vs)*1.12f);
    float g=pitchIn>0?maxG:small(maxG,4.1f);
    df=pitchIn*limit((g-(pitchIn>0?1.f:-1.f)*cs(f.pitch))*9.81f/big(f.speed,18.f),.13f,1.52f)*dt*authority;
    f.bank=angle(f.bank+db);f.pitch=angle(f.pitch+df);
   }else{
    float b=rollIn*1.05f;
    float p=pitchIn*(pitchIn>0?(log.plane>=3?.49f:.295f):.33f);
    // Convert inverted flight paths to the nearest standard reference before levelling.
    if(ab(f.pitch)>PI_*.5f){
     f.pitch=angle(PI_-f.pitch);f.yaw=angle(f.yaw+PI_);f.bank=angle(f.bank+PI_);
    }
    if(f.speed<1.41f*vs)p=small(p,(a.climb+big(0.f,f.speed-1.16f*vs)*.54f)/big(f.speed,12.f));
    if(in.down('x'))p=b=0;
    f.bank=approach(f.bank,b,dt*rad*a.rollRate*recovery);
    if(f.glide){
     V d=delta(airports[f.nav].origin(),f.p);
     float dir=cs(f.yaw)>0?1.f:-1.f;
     float range=big(20.f,d.y*dir-580);
     float aim=limit((d.x*.21f-wind().x)/big(f.speed,1.f),-.25f,.25f);
     f.yaw=angle((dir>0?0:PI_)+dir*aim);
     yawIn=0;
     f.throttle=unit((1.32f*vs/vmax-.11f)/.89f);
     p=limit((d.z-1.6f)/range-wind().z/big(f.speed,1.f),-4.35f/big(f.speed,1.f),.06f);
     if(-d.z<3.f)p=(-1.75f-wind().z)/big(f.speed,1.f);
    }
    float rate=log.plane>=3?.68f:.43f;
    f.pitch=approach(f.pitch,p,dt*rate*recovery);
   }
   float yawRate=yawIn*(log.plane==5?.20f:.29f);
   if(!f.acro)yawRate+=9.81f*sn(f.bank)/big(.46f,cs(f.bank))/big(f.speed,vs);
   f.yaw=angle(f.yaw+yawRate*dt*authority);
   float vTarget=vmax*(.11f+.89f*f.throttle);
   float drag=(vTarget-f.speed)*.155f;
   float maxPower=a.climb*9.81f/big(f.speed,vs);
   float engine=limit(drag,-(log.plane==5?7.f:4.f),maxPower+.24f*unit((1.45f*vs-f.speed)/vs));
   float resistance=(f.brake?5.8f:0.f)+.31f*ab(sn(f.bank))+(f.acro?ab(df)*9.f:0);
   f.speed=limit(f.speed+dt*(engine-9.81f*sn(f.pitch)-resistance),vs*.58f,vmax*1.35f);
   f.load=f.acro?cs(f.pitch)+df/dt*f.speed/9.81f:1/big(.36f,cs(f.bank));
   float vStall=vs*(f.acro?1.f:root(f.load));
   f.stall=f.speed<vStall*(f.stall?1.09f:1.f);
   if(f.stall){
    f.acro=false;f.pitch=approach(f.pitch,-.39f,dt*1.35f);
    f.bank=approach(f.bank,.13f*sn(.076f*f.frames),dt*1.7f);
   }
   V vel=f.heading()*f.speed+wind();
   if(f.stall)vel.z-=big(0.f,1.1f-f.speed/vs)*24.f;
   f.climb=vel.z;
   f.p=f.p+vel*dt;
   f.p.z=small(7800.f,f.p.z);
   if(f.p.z>=7800.f){f.pitch=0;f.acro=false;f.climb=0;}
   f.agl=f.p.z-floorZ(f.p);
   if(f.agl<=0){contact(strip(f.p));if(page!=AIR)return;}
   else{record(db,df);if(page!=AIR)return;}
  }
  f.dist+=f.speed*dt;
  f.p.x=wrap(f.p.x);f.p.y=wrap(f.p.y);
  if(f.smoke&&f.frames%3==0){
   f.trailHead=(f.trailHead+1)%46;f.trail[f.trailHead]=f.p;f.trailN=small(46,f.trailN+1);
  }
  progress(last,in);
 }
 void tick(Input in){
  age=(age+1)%3600000;if(saveIn>0)saveIn--;
  if(in.hit('v')){log.volume=(log.volume+1)%5;change();sound=CLICK;if(page==AIR)say(log.volume?"ЗВУК ВКЛ":"ЗВУК ВЫКЛ",36,CLICK);}
  if(in.hit('h')&&page!=BOOK){prev=page;book=0;setPage(BOOK);return;}
  bool enter=in.hit(10),back=in.hit(8)||in.hit('p');
  int side=in.edge('a','d'),vertical=in.edge('w','s');
  if(page==HOME){
   if(vertical){log.mission=(int(log.mission)+tasks+vertical)%tasks;log.plane=job().plane;}
   if(side){
    bool sport=job().kind==ROLLS||job().kind==LOOPS||job().kind==SHOW;
    int startPlane=sport?3:0;
    log.plane=startPlane+(int(log.plane)-startPlane+fleet-startPlane+side)%(fleet-startPlane);
   }
   if(in.hit('n')&&job().kind==FREE)log.base=(log.base+1)%hubs;
   if(in.hit('q'))log.light=(log.light+1)%3;
   if(in.hit('e'))log.wind=(log.wind+1)%3;
   if(enter||in.hit(32)){start(in.hit(32));return;}
   if(in.tap){sound=CLICK;change();}
  }else if(page==AIR)fly(in);
  else if(page==MAP){
   if(enter||back||in.hit('m'))setPage(AIR);
   else if(job().kind==FREE&&(side||in.hit('n')))f.nav=(f.nav+hubs+(side?side:1))%hubs;
  }else if(page==PAUSED){
   if(in.hit('r'))start(groundStart);
   else if(in.hit('z')){setPage(HOME);change(0);}
   else if(enter||back)setPage(AIR);
  }else if(page==END){
   if(enter||in.hit('r'))start(groundStart);
   else if(back||in.hit('z'))setPage(HOME);
   else if(f.win&&in.hit('n')){log.mission=(log.mission+1)%tasks;log.plane=job().plane;change();setPage(HOME);}
  }else if(page==BOOK){
   if(back||in.hit('h')||enter)setPage(prev);
   else if(side||vertical)book=(book+5+(side?side:vertical))%5;
  }
 }
};
}
