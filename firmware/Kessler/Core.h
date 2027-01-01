#pragma once
#include <stdint.h>
#include <stddef.h>

namespace ks {
constexpr int W=240,H=135, EN=46, FX=100, SH=36, TICK=33;
template<class T> inline T lo(T a,T b){return a<b?a:b;}
template<class T> inline T hi(T a,T b){return a>b?a:b;}
template<class T> inline T lim(T a,T b,T c){return hi(b,lo(a,c));}
inline float mag(float x,float y){return __builtin_sqrtf(x*x+y*y);}
inline float sqDistance(float a){return a*a;}
inline float ab(float a){return a<0?-a:a;}
inline int sy(int j){return j==0||j==4?125:123;}
inline int sx(int j){return 26+47*j;}
inline float wavelet(int t){
 int p=(t&1023);float f=(p&511)/256.0f-1;return (p<512?1.f:-1.f)*(1.f-f*f);
}
enum Mode{CAMPAIGN,ENDLESS,HARDCORE,SANDBOX};
enum Weapon{LASER,GATLING,PLASMA,RAIL,MISSILE,TESLA,CRYO,VORTEX,TRACTOR,SHIELD,COOLER,REACTOR};
enum Sound{QUIET,CLICK,BEAM,BULLET,ARC,ROCKET,BOOM,GET,ALERT,HIT,BLAST,CLEAR,DEAD};
constexpr const char* modes[]={"КАМПАНИЯ","БЕСКОНЕЧНАЯ","ХАРДКОР","ПЕСОЧНИЦА"};
constexpr const char* bosses[]={"TITAN","SWARM","ICARUS","LEVIATHAN","KESSLER"};
constexpr const char* pattern[]={"ПОТОК ОБЛОМКОВ","РОЙ ДРОНОВ","КАМЕННЫЙ ДОЖДЬ","ГОРЮЧИЙ ГРУЗ","СПУТНИКИ","ПЕРЕКРЁСТНЫЙ ОГОНЬ"};
constexpr const char* routing[]={"БАЛАНС","ФОРСАЖ","ОХЛАЖДЕНИЕ"};
struct Spec{const char*name,*desc; int cost,power,range,damage,delay,heat;};
constexpr Spec spec[]={
 {"ЛАЗЕР","ЛУЧ ИСПАРЯЕТ МЕЛКИЕ ОСКОЛКИ",85,29,133,6,5,47},
 {"ПУЛЕМЁТ","ЧАСТЫЕ ОЧЕРЕДИ В БЛИЖНЕЙ ЗОНЕ",65,19,100,6,4,43},
 {"ПЛАЗМА","ВЗРЫВ В РАДИУСЕ 25 ПИКСЕЛЕЙ",115,38,132,34,32,280},
 {"РЕЛЬСОТРОН","ПРОБИВАЕТ ЦЕЛИ ПО ПРЯМОЙ",145,43,196,57,39,350},
 {"РАКЕТЫ","САМОНАВЕДЕНИЕ И ВЗРЫВ",125,36,212,27,23,172},
 {"ТЕСЛА","ЦЕПНАЯ МОЛНИЯ ПО ГРУППЕ",110,33,106,17,19,165},
 {"КРИОПУШКА","ЗАМЕДЛЯЕТ ЦЕЛЬ И СОСЕДЕЙ",80,24,121,10,16,53},
 {"ГРАВИЛОВУШКА","СТЯГИВАЕТ ГРУППУ В ОДНУ ТОЧКУ",105,32,145,10,24,108},
 {"ЗАХВАТ","ПЕРЕРАБОТКА МЕЛОЧИ В МЕТАЛЛ",90,22,126,17,17,41},
 {"КУПОЛ","ОТРАЖАЕТ УДАРЫ РЯДОМ С СОБОЙ",105,28,58,0,0,0},
 {"РАДИАТОР","ОХЛАЖДАЕТ И УСКОРЯЕТ СОСЕДЕЙ",80,12,0,0,0,0},
 {"РЕАКТОР","ДАЁТ МОЩНОСТЬ И УСИЛИВАЕТ ЗАЛП",95,-68,0,0,0,0}};
struct Tower{
 int type=-1,level=1,branch=0,cost=0,cool=0,shield=0,regen=0,aim=0,kick=0;
 int price()const{return type<0?0:spec[type].cost*(level+2)/4+level*14;}
 int power()const{return type==REACTOR?-68-(level-1)*23-12*(branch==1):type<0?0:spec[type].power+3*(level-1)-5*(branch==2);}
 int range()const{return type<0?0:spec[type].range+(level-1)*4+(branch==2?10:0);}
 int capacity()const{return 1+level+(branch==1);}
};
struct Body{
 float x,y,vx,vy,hp,full,r;
 int art,id,chill,hit,age,spin,phase,wind,markX;
 bool boss()const{return art>=24&&art<=29;}
 bool live()const{return id!=0;}
};
struct Bullet{float x,y,vx,vy,damage;int type,ttl,lock,from;};
struct Fx{float x,y,vx,vy;int kind,life,total;};
struct Progress{
 int wave=1,mode=0,hp=100,cash=155,points=0,kills=0;
 uint32_t seed=17;
 Tower t[5];
};
struct Save{
 uint32_t magic=0x4B533104,seq=0;
 int high[4]={},best[4]={},volume=3,bright=3;
 bool validRun=false;
 Progress run;
 uint32_t hash=0;
 uint32_t sum()const{
  auto p=(const uint8_t*)this; uint32_t v=2166136261u;
  for(size_t i=0;i<offsetof(Save,hash);i++)v=(v^p[i])*16777619u;
  return v;
 }
 bool good()const{return magic==0x4B533104&&hash==sum()&&run.wave>0&&run.mode>=0&&run.mode<=3;}
};
struct World:Progress{
 Body e[EN]={};Bullet shots[SH]={};Fx fx[FX]={};
 int serial=0,frame=0,cursor=0,heat=0,hot=0,power=0,grid=0,focus=0,pulse=0,ring=0,lock=0;
 int waveKills=0,startHp=0,spawns=0,delay=0,alarm=0,shake=0,flash=0,combo=0,streak=0;
 int payout=0,lance=0,timer=0,snd=0,chainBest=0;
 uint32_t dice=0,visual=555;
 float buff=1;
 static uint32_t next(uint32_t &v){v^=v<<13;v^=v>>17;v^=v<<5;return v;}
 int rng(int n){return next(dice)%n;}
 int rnd(int n){return next(visual)%n;}
 void sound(int s){snd=hi(snd,s);}
 int difficulty()const{return lo(wave,95);}
 bool raid()const{return wave%10==0;}
 int bossNo()const{return (wave/10+4)%5;}
 int patternNo()const{return (wave*5+wave/5+1)%6;}
 const char* label()const{return raid()?bosses[bossNo()]:pattern[patternNo()];}
 int funds(int c){if(mode==SANDBOX)return 1;if(cash<c)return 0;cash-=c;return 1;}
 void economy(){
  grid=165;power=0;buff=1;
  for(auto &a:t)if(a.type>=0){
   if(a.type==REACTOR){grid-=a.power();buff+=.09f+.035f*a.level;}
   else power+=a.power();
  }
 }
 bool build(int j,int type){
  if(t[j].type!=-1||!funds(spec[type].cost))return false;
  auto &a=t[j];a=Tower{};a.type=type;a.cost=spec[type].cost;a.shield=a.capacity();economy();return true;
 }
 bool upgrade(int j,int path){
  auto &a=t[j];int p=a.price();
  if(a.type<0||a.level>=5||!funds(p))return false;
  a.cost+=p;if(++a.level==3)a.branch=path;
  a.shield=a.capacity();economy();return true;
 }
 int resale(int j)const{return t[j].cost*3/4;}
 void sell(int j){if(mode!=SANDBOX)cash+=resale(j);t[j]=Tower{};economy();}
 void fresh(int m,uint32_t s){
  Progress p;static_cast<Progress&>(*this)=p;
  mode=m;seed=s|1;cash=9999;build(2,LASER);cash=m==SANDBOX?9999:m==HARDCORE?135:165;
  focus=0;reset();
 }
 void reset(){
  for(auto &a:t){a.cool=a.kick=a.regen=0;a.shield=a.capacity();a.aim=0;}
  for(auto &z:e)z.id=0;
  for(auto &s:shots)s.ttl=0;
  for(auto &v:fx)v.life=0;
  heat=hot=pulse=lance=ring=alarm=shake=flash=timer=lock=frame=serial=0;
  streak=combo=waveKills=chainBest=0;economy();
 }
 void launch(){
  reset();startHp=hp;dice=(seed^uint32_t(wave)*0xa3b1397du)|1u;
  delay=3;spawns=raid()?1:8+difficulty()*3/4+wave%4;
 }
 int live()const{int n=0;for(auto &z:e)n+=z.live();return n;}
 Body* find(int id){if(id)for(auto &z:e)if(z.id==id)return &z;return nullptr;}
 void mark(int step){
  int now=-1;
  for(int i=0;i<EN;i++)if(e[i].id&&e[i].id==lock)now=i;
  if(now<0)now=step>0?EN-1:0;
  for(int i=1;i<=EN;i++){int j=(now+step*i+EN)%EN;if(e[j].live()){lock=e[j].id;return;}}
  lock=0;
 }
 void addfx(int kind,float x,float y,float a,float b,int time){
  fx[cursor]={x,y,a,b,kind,time,time};cursor=(cursor+1)%FX;
 }
 void burst(float x,float y,int amount,int kind=52){
  addfx(kind,x,y,0,0,13);
  // Sequence random draws explicitly so Clang and GCC agree on every spark.
  for(int k=0;k<amount;k++){
   int ttl=6+rnd(11);
   float vy=(rnd(61)-30)*.074f;
   float vx=(rnd(61)-30)*.074f;
   addfx(-1,x,y,vx,vy,ttl);
  }
 }
 Body* spawn(int sprite,float x,float y,float vx,float vy,float strength=1.f){
  static const int base[]={9,13,21,14,54,49,22,30,18,14,47,63};
  static const int radii[]={4,7,7,6,15,12,8,7,7,6,11,13};
  for(auto &z:e)if(!z.live()){
   z=Body{};z.id=++serial;z.art=sprite;z.x=x;z.y=y;z.vx=vx;z.vy=vy;z.spin=rng(250);
   z.r=sprite<24?radii[sprite-12]:sprite<=29?21:7;
   int d=difficulty();
   float hp0=sprite<24?base[sprite-12]:sprite<=29?960+80*d:18;
   float f=sprite>=24&&sprite<=29?1.f: 1.12f+.06f*d+.00153f*d*d;
   z.hp=z.full=hp0*f*strength*(mode==HARDCORE?1.27f:1.f);
   return &z;
  }return nullptr;
 }
 void scatter(int a,float x,float y,float dx,float scale=.65f){
  spawn(a,lim(x+dx*10,8.f,232.f),hi(12.f,y-1),dx,-.1f+.01f*rng(17),scale);
 }
 void incoming(){
  int d=difficulty(),p=patternNo();
  if(raid()){spawn(24+bossNo(),120,-18,0,.4f);sound(ALERT);return;}
  static const int mix[6][8]={{12,16,13,17,12,15,14,18},{20,16,20,20,12,13,20,14},{21,22,12,21,22,21,13,22},
   {18,19,12,23,18,14,17,19},{16,15,16,13,16,14,23,18},{17,20,22,17,12,23,20,21}};
  int a=mix[p][rng(8)];
  if(wave==1)a=spawns==9?16:spawns==4?17:spawns%2?12:13;
  float x=17+rng(206),dy=.64f+.012f*d+.025f*rng(9);
  if(p==5)x=(spawns%2?20:220)+rng(21)-10;
  float dest=p==5?240-x:34+rng(173);
  if(a==20||a==21)dy*=1.33f;
  if(a==16||a==22||a==23)dy*=.82f;
  spawn(a,x,-5,(dest-x)*dy/126,dy);
 }
 void shock(){
  if(pulse)return;
  pulse=315;ring=17;heat=hi(0,heat-2600);hot=0;shake=3;
  for(auto &z:e)if(z.live()){
   if(!z.boss()){z.vy=lo(-.42f,-z.vy*.72f);z.y=hi(5.f,z.y-6);}
   z.chill=hi(55,z.chill);z.hit=4;
   if(z.boss())z.wind=0;
  }
  sound(BLAST);
 }

 void hurt(int x,int damage){
  for(int j=0;j<5;j++)if(t[j].type==SHIELD&&t[j].shield>0&&ab(sx(j)-x)<=t[j].range()){
   --t[j].shield;t[j].regen=0;addfx(51,x,103,0,0,12);sound(ARC);return;
  }
  hp=hi(0,hp-damage);if(mode==SANDBOX)hp=hi(1,hp);alarm=11;shake=6;streak=0;burst(x,113,9);sound(HIT);
 }
 void strike(Body&z,float damage,int type){
  if(!z.live())return;
  if(type==GATLING&&(z.boss()||z.r>9))damage*=z.chill?.82f:.43f;
  if(type==RAIL&&z.r>9)damage*=1.24f;
  z.hit=3;z.hp-=damage;
  int a=z.art;float x=z.x,y=z.y;
  if(z.boss()&&z.phase==0&&z.hp<=z.full*.52f){
   z.phase=1;z.wind=0;shake=7;flash=5;
   int part=30+(a-24)*2;
   scatter(part,x-15,y,-.68f);scatter(part+1,x+15,y,.68f);
   if(a==28){z.art=29;scatter(40,x-7,y,.25f);}
   burst(x-12,y,12);sound(BLAST);
  }
  if(z.hp>0)return;
  bool boss=z.boss(),clean=type==TRACTOR;
  if(z.id==lock)lock=0;
  z.id=0;++kills;++waveKills;++streak;chainBest=hi(chainBest,streak);combo=38;
  int pay=boss?44:1+(a==16||a==17||a==23?2:0);
  if(clean)pay+=4;
  if(mode!=SANDBOX)cash=lo(99999,cash+pay);
  points+=pay*10+lo(12,streak)*5+(boss?1000:0);
  if(boss){
   flash=9;shake=10;
   for(int i=0;i<5;i++){
    int dy=rnd(31)-15;
    int dx=rnd(41)-20;
    burst(x+dx,y+dy,6);
   }
   if(a==29)scatter(41,x,y,.3f);
   sound(BLAST);
  }else if(clean){addfx(50,x,y,0,0,8);sound(GET);}
  else{
   burst(x,y,a==12||a>=30?3:7);
   sound(BOOM);
   if(a==16||a==23||a==22||a==17){
    scatter(a==16?13:a==17?14:12,x,y,-.62f);
    scatter(a==16?15:12,x,y,.62f);
   }
   if(a==19){heat=lo(10000,heat+950);if(heat==10000)hot=40;}
   if(a==18){
    shake=4;int end=serial;
    for(auto &b:e)if(b.live()&&b.id<=end&&sqDistance(b.x-x)+sqDistance(b.y-y)<1000){
     b.vx+=b.x<x?-.48f:.48f;
     if(b.art!=18)strike(b,35+wave,PLASMA);
     else b.hp=hi(1.f,b.hp-25);
    }
   }
  }
 }
 void blast(float x,float y,float rad,float dmg,int type,int direct=0){
  int end=serial;
  for(auto &b:e)if(b.live()&&b.id<=end){
   float d=mag(b.x-x,b.y-y);
   if(d<rad+b.r||direct==b.id){
    if(type==CRYO)b.chill=83;
    if(type==VORTEX&&!b.boss()){b.vx+=(x-b.x)*.047f;b.vy+=(y-b.y)*.038f-.17f;b.chill=46;}
    strike(b,dmg*((direct==b.id||d<rad*.36f)?1.f:.64f),type);
   }
  }
 }
 void bossStep(Body&z){
  int n=z.art-24;if(n==5)n=4;
  float rate=z.chill?.58f:1.f;
  z.x+=((120+wavelet(z.age*(n==1?4:3))*71)-z.x)*.052f*rate;
  if(z.y<56)z.y+=.64f;else z.y+=wavelet(z.age*6)*.17f;
  if(z.age<110)return;
  int period=(n==1?84:110)-19*z.phase;
  if(z.wind&&!--z.wind){
   addfx(-4,z.x,z.y,z.markX,114,10);
   hurt(z.markX,mode==HARDCORE?14:9);
  }
  if(z.age%period==0){
   if(n==0||n==2||n==4){
    z.markX=sx(rng(5));z.wind=44;
    if(n==2){heat=lo(10000,heat+700);if(heat==10000)hot=40;}
   }
   if(n==0)scatter(31,z.x,z.y,.35f);
   if(n==1||n==4){scatter(32,z.x-12,z.y,-.68f);scatter(32,z.x+12,z.y,.68f);}
   if(n==2)scatter(34,z.x,z.y,z.age&1?.65f:-.65f);
   if(n==3){scatter(36,z.x-12,z.y,-.5f,1.28f);scatter(37,z.x+12,z.y,.5f);scatter(21,z.x,z.y,.1f);}
   if(n==4&&z.phase)scatter(38,z.x,z.y,.1f);
  }
 }
 void bodies(){
  const int bound=serial;
  for(int i=0;i<EN;i++){
   Body &z=e[i];if(!z.live()||z.id>bound)continue;
   ++z.age;if(z.chill)--z.chill;if(z.hit)--z.hit;
   if(z.boss()){bossStep(z);continue;}
   float m=z.chill?.42f:1.f;
   if(z.art==20||z.art==32)z.vx+=wavelet(z.age*14+z.spin)*.085f;
   if(z.vy<.56f)z.vy+=.038f;
   z.vx=lim(z.vx,-2.25f,2.25f);z.vy=lim(z.vy,-1.6f,2.2f);
   z.x+=z.vx*m;z.y+=z.vy*m;
   if(z.y<-13){z.y=-13;z.vy=.6f;}
   if(z.x<z.r||z.x>239-z.r){z.x=lim(z.x,z.r,239-z.r);z.vx=z.x<100?ab(z.vx):-ab(z.vx);}
   if(z.y+z.r*.53f>=114){
    int dmg=4+int(z.r*.8f)+(z.art==18?6:0);
    hurt(int(z.x),dmg+(mode==HARDCORE?4:0));if(z.id==lock)lock=0;z.id=0;continue;
   }
   if(z.age<11||z.y<7)continue;
   for(int k=0;k<i;k++){
    Body &b=e[k];if(!b.live()||b.boss()||b.age<11)continue;
    float dx=z.x-b.x,dy=z.y-b.y,rad=.7f*(z.r+b.r);
    if(ab(dx)>rad||ab(dy)>rad)continue;
    float d=mag(dx,dy);if(d>=rad||d<.01f)continue;
    dx/=d;dy/=d;
    float p=(z.vx-b.vx)*dx+(z.vy-b.vy)*dy;
    if(p>=0)continue;
    float amt=p*1.55f/(z.r+b.r);
    z.vx-=amt*dx*b.r;z.vy-=amt*dy*b.r;b.vx+=amt*dx*z.r;b.vy+=amt*dy*z.r;
    if(p<-1.2f){addfx(-1,z.x,z.y,1,-1,6);z.hp=hi(1.f,z.hp-4);b.hp=hi(1.f,b.hp-4);}
   }
  }
 }
 Body* target(float x,float y,int range,int type){
  Body *best=nullptr;float merit=-1e6f;
  for(auto &z:e)if(z.live()&&z.y>=12){
   float d=mag(z.x-x,z.y-y);
   if(d>range+z.r)continue;
   if(type==TRACTOR&&(z.boss()||z.r>8))continue;
   if(z.id==lock)return &z;
   float m=z.y+z.vy*16-d*.18f+(z.boss()?24:0);
   if(z.chill)m-=type==CRYO?56:12;
   if(type==RAIL||type==MISSILE)m+=lo(42.f,z.hp*.26f);
   if(type==VORTEX||type==PLASMA||type==TESLA){
    for(auto &other:e)if(other.live()&&ab(other.x-z.x)<29&&ab(other.y-z.y)<25)m+=12;
   }
   if(m>merit){merit=m;best=&z;}
  }return best;
 }
 void fire(int j,Body &z,float damage){
  Tower &a=t[j];int kind=a.type;
  float x=sx(j),y=sy(j)-11,tx=z.x,ty=z.y;
  float dx=tx-x,dy=ty-y,d=hi(1.f,mag(dx,dy));dx/=d;dy/=d;a.aim=tx<x?-1:1;
  x+=a.aim*5;y-=2;
  a.kick=3;
  if(kind==PLASMA||kind==MISSILE||kind==GATLING||kind==CRYO){
   for(auto &s:shots)if(!s.ttl){
    float speed=kind==MISSILE?3.9f:kind==GATLING?8:5.8f;
    s={x,y,speed*dx,speed*dy,damage,kind,65,z.id,j};
    if(kind==MISSILE){s.vx=dx*1.5f;s.vy=-4.f;}
    sound(kind==MISSILE?ROCKET:BULLET);return;
   }
   return;
  }
  if(kind==RAIL){
   float endX=x+dx*255,endY=y+dy*255;int end=serial;
   addfx(-3,x,y,endX,endY,5);sound(ROCKET);
   for(auto &b:e)if(b.live()&&b.id<=end&&b.y>=0&&(&b==&z||ab((b.x-x)*dy-(b.y-y)*dx)<b.r+3))strike(b,damage,kind);
  }else if(kind==TESLA){
   sound(ARC);int ids[6]={};Body *p=&z;int end=serial;
   for(int i=0;p&&i<3+a.level/2;i++){
    tx=p->x;ty=p->y;ids[i]=p->id;addfx(-5,x,y,tx,ty,5);
    strike(*p,damage,kind);damage*=.83f;p=nullptr;x=tx;y=ty;float best=54;
    for(auto &b:e)if(b.live()&&b.id<=end){
     bool used=false;for(int id:ids)if(b.id==id)used=true;
     float distance=mag(x-b.x,y-b.y);
     if(!used&&distance<best){best=distance;p=&b;}
    }
   }
  }else if(kind==VORTEX){sound(ARC);addfx(49,tx,ty,0,0,18);blast(tx,ty,45,damage,kind,z.id);}
  else{
   sound(BEAM);addfx(kind==TRACTOR?-6:-2,x,y,tx,ty,kind==TRACTOR?7:4);
   if(kind==TRACTOR){z.vy*=.48f;z.chill=28;}
   strike(z,damage,kind);
  }
 }
 int orbitalStrike(){
  if(lance)return 1;
  Body *z=find(lock);if(!z)z=target(120,122,250,RAIL);
  if(!z||z->y<7)return 2;
  if(!funds(65))return 3;
  float x=z->x,y=z->y;
  lance=365;shake=7;flash=5;int id=z->id;
  addfx(-8,x,y,0,0,13);burst(x,y,16);sound(BLAST);
  blast(x,y,33,160+10*difficulty(),PLASMA,id);return 0;
 }
 void bullets(){
  for(auto &s:shots)if(s.ttl){
   Body *b=find(s.lock);
   if(!b&&s.type==MISSILE){b=target(s.x,s.y,230,MISSILE);if(b)s.lock=b->id;}
   if(b){
    float dx=b->x-s.x,dy=b->y-s.y,d=hi(1.f,mag(dx,dy));
    float speed=s.type==MISSILE?4.6f:s.type==GATLING?8:5.8f;
    float k=s.type==MISSILE&&d>21?.29f:1.f;
    s.vx+=(dx/d*speed-s.vx)*k;s.vy+=(dy/d*speed-s.vy)*k;
   }
   s.x+=s.vx;s.y+=s.vy;--s.ttl;
   if(s.type==MISSILE&&frame%2==0)addfx(-7,s.x,s.y,-s.vx*.12f,-s.vy*.12f,12);
   if(s.x<-5||s.x>245||s.y<-10||s.y>135){s.ttl=0;continue;}
   for(auto &v:e)if(v.live()&&sqDistance(s.x-v.x)+sqDistance(s.y-v.y)<=sqDistance(v.r+2)){
    s.ttl=0;
    if(s.type==GATLING)strike(v,s.damage,s.type);
    else{
     bool cold=s.type==CRYO;
     if(cold)addfx(48,s.x,s.y,0,0,10);else burst(s.x,s.y,4);
     blast(s.x,s.y,s.type==PLASMA?25:17,s.damage,s.type,v.id);
    }break;
   }
  }
 }
 void towers(){
  int cool=48+(focus==2?93:0);int extra[5]={};
  for(int i=0;i<5;++i){
   auto &a=t[i];
   if(a.type==COOLER){
    cool+=52+15*a.level+(a.branch==1?24:0);
    if(i>0)extra[i-1]+=18+(a.branch==2?7:0);
    if(i<4)extra[i+1]+=18+(a.branch==2?7:0);
   }else if(a.type==SHIELD&&a.shield<a.capacity()&&++a.regen>=hi(52,235-25*a.level-(a.branch==2?42:0))){
    ++a.shield;a.regen=0;
   }
  }
  heat=hi(0,heat-cool);
  if(hot){--hot;heat=hi(0,heat-130);return;}
  for(int j=0;j<5;++j){
   auto &a=t[j];int k=a.type;if(k<0||k>=SHIELD)continue;
   if(a.kick)--a.kick;
   if(a.cool>0&&--a.cool>0)continue;
   Body *z=target(sx(j),sy(j)-11,a.range(),k);if(!z)continue;
   auto &s=spec[k];
   float delayMult=(power>grid?float(power)/grid:1.f)*(focus==1?.8f:focus==2?1.27f:1.f);
   delayMult*=100.f/(100+extra[j]+(a.branch==2?21:0));
   float dmg=s.damage*(1.f+.35f*(a.level-1)+(a.branch==1?.55f:0.f))*buff*(focus==1?1.15f:1.f);
   fire(j,*z,dmg);
   a.cool=hi(1,int(s.delay*delayMult+.5f));
   heat+=s.heat*(focus==1?2:1)*(a.branch==2?75:100)/100;
   if(heat>=10000){heat=10000;hot=40;sound(ALERT);break;}
  }
 }
 int step(){
  ++frame;if(lance)--lance;if(pulse)--pulse;if(ring)--ring;if(flash)--flash;if(alarm)--alarm;if(shake)--shake;
  if(combo&&!--combo)streak=0;
  for(auto &v:fx)if(v.life){
   if(v.kind==-1||v.kind==-7){v.x+=v.vx;v.y+=v.vy;v.vx*=.93f;v.vy*=.93f;}
   --v.life;
  }
  if(spawns&&--delay<=0){incoming();--spawns;delay=spawns%(3+difficulty()/16)==0 ? 50+rng(15) : 4+rng(7);}
  bodies();if(hp<=0){sound(DEAD);return -1;}
  towers();bullets();
  if(!spawns&&!live()){
   if(++timer>21){
    payout=22+wave/6+(hp==startHp?11:0)+(raid()?60:0);
    if(mode!=SANDBOX)cash=lo(99999,cash+payout);
    points+=payout*2; sound(CLEAR);return 1;
   }
  }
  return 0;
 }
};
}

