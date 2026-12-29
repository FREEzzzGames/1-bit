#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <type_traits>

// Everything in World is deterministic. No clock, filesystem or LCD calls here.
namespace gen {
inline int low(int a,int b){return a<b?a:b;}
inline int high(int a,int b){return a>b?a:b;}
inline int clip(int n,int a,int b){return low(b,high(a,n));}
inline int squareInt(int x){return x*x;}
inline int dist(int x,int y,int u,int v){return squareInt(x-u)+squareInt(y-v);}
inline uint32_t mix32(uint32_t n){
 n^=n>>16;n*=0x7feb352dU;n^=n>>15;n*=0x846ca68bU;return n^(n>>16);
}
inline uint32_t noise(int x,int y,uint32_t seed){
 return mix32(uint32_t(x)*73856093U+uint32_t(y)*19349663U+seed);
}
constexpr int N=128, NC=64, NK=12, NH=192;
enum Tile : uint8_t { DEEP, SEA, REEF, STREAM, BEACH, GRASS, WOOD, ROCK, PEAK, SAND, ICE, CRATER, ASH, ORE, NTILE };
enum Action : uint8_t { SETTLE, FOREST, LAKE, RICH, RAIN, CURE, LEARN, TRUCE, METEOR, QUAKE, FLOOD, VOLCANO, DROUGHT, PLAGUE, BOLT, FIRE, NACTION };
enum Event : uint8_t { BIRTH, CITY, ERA, WAR, WON, PACT, PEACE, REVOLT, CROWN, FALL, LOST, FLIGHT, DIVINE, HAZARD, MIGRATE, NEVENT };
enum Career : uint8_t { FARMER, BUILDER, MINER, SCHOLAR, GUARD, MERCHANT, NJOB };
static const char* const countries[NK]={"АРДЕН","ВЕСТА","РИФТ","НОРД","ЭДЕН","ЮНА","ТАЛАС","ОМБРА","ОРИС","ФЬОРД","ЭНКИ","АЛЬБА"};
static const char* const towns[NC]={
 "ЛИРА","ГРАНЬ","СОЛИС","ЭЙР","ТЭРА","ИСТОК","ПИРС","РИМ","ВАЛЬД","ЛАДА","АРКО","ХОЛМ","АРКА","ЮГ","ЭРИН","ХЕЛЬМ",
 "СИЯНИЕ","ЛЮКС","ОПАЛ","ШТОРМ","ОСЛО","МАЯК","НЕМАН","ИРИС","АСТРА","СОН","ДЕЛЬТА","РУНА","КРАЙ","КЛЁН","СЕВЕР","ЯНТАРЬ",
 "ЗАЛИВ","ЗАРЯ","АЛЫЙ","УТЁС","ВОЛНА","ПОЛИС","ОЗЕРО","ДОМ","ЛУНА","ЕЛЬ","ФОРТ","НОВА","ПЕСКИ","УСТЬЕ","ГРОМ","ПОЛЕ",
 "ЛУЧ","ТАЙГА","ПЛЁС","ВЕТЕР","ПОРТ","БОР","ЛОТОС","ТУМАН","НОЧЬ","ДЮНА","РЕКА","КОСА","КЕДР","РИФ","САД","СТЕПЬ"};
static const char* const names[]={"ЯН","ЛЕЯ","ЭВА","ОРИН","ЛЕВ","АННА","ИЛЬЯ","ЭРИК","МИЯ","АДАМ","АНЯ","ЛИС","КИРА","СОФИ","МАРК","ЛУКА","ЛЕО","НИКА","ТЕО","ГЛЕБ","ЯНА","ЕЛЕНА","ЭММА","СЭМ","АЛЕКС","ДАРА","ЛИЯ","ЙОН","ЗОЯ","КАРЛ","КИМ","МАРИЯ"};
static const char* const ages[]={"КАМЕНЬ","БРОНЗА","ЖЕЛЕЗО","СРЕДНЕВЕКОВЬЕ","РЕНЕССАНС","ИНДУСТРИЯ","ЭЛЕКТРИЧЕСТВО","КОСМОС"};
static const char* const jobs[]={"ФЕРМЕР","СТРОИТЕЛЬ","ШАХТЁР","УЧЁНЫЙ","СТРАЖ","КУПЕЦ"};
static const char* const seasons[]={"ВЕСНА","ЛЕТО","ОСЕНЬ","ЗИМА"};
static const char* const powers[]={"ПОСЕЛЕНИЕ","ЛЕС","ОЗЕРО","ЗАЛЕЖИ РУДЫ","ДОЖДЬ","ИСЦЕЛЕНИЕ","ЗНАНИЯ","ПЕРЕМИРИЕ","МЕТЕОРИТ","ЗЕМЛЕТРЯСЕНИЕ","НАВОДНЕНИЕ","ИЗВЕРЖЕНИЕ","ЗАСУХА","ЭПИДЕМИЯ","МОЛНИЯ","ПОЖАР"};
static const char* const tileNames[]={"ОКЕАН","МОРЕ","ОТМЕЛЬ","РЕКА","БЕРЕГ","ЛУГ","ЛЕС","ГОРЫ","ВЕРШИНА","ПУСТЫНЯ","ТУНДРА","ВУЛКАН","ПЕПЕЛ","РУДА"};
static const char* const events[]={"НОВАЯ ДЕРЖАВА","ОСНОВАН ГОРОД","НОВАЯ ЭПОХА","ВОЙНА","ЗАХВАТ ГОРОДА","ТОРГОВЫЙ СОЮЗ","МИРНЫЙ ДОГОВОР","ВОССТАНИЕ","НОВЫЙ ПРАВИТЕЛЬ","КРАХ ДЕРЖАВЫ","ГОРОД ПОГИБ","ПОЛЁТ К ЗВЁЗДАМ","ВМЕШАТЕЛЬСТВО","КАТАСТРОФА","ПЕРЕСЕЛЕНИЕ"};
inline bool land(int t){return t>=BEACH;}
inline bool habitable(int t){return t==GRASS||t==BEACH||t==WOOD||t==SAND||t==ORE||t==ICE;}
struct Person {
 uint8_t name,age,hp,hunger,mind,rage,job,parent;
 uint16_t generation;
};
struct City {
 uint32_t founded;
 uint16_t pop,food,wood,ore;
 uint8_t x,y,k,homes,mood,hazard,duration,fertility,trees,mines,port,shield;
 Person people[4];
};
struct State {
 uint32_t since;
 uint16_t science,treasury;
 uint8_t era,ruler,term,drive,faith,crown,capital,launched;
};
struct Note {
 uint32_t year;
 uint8_t type,a,b,x,y;
 // a: state. b: town, state, era, ruler, or power, depending on type.
 const char* detail()const{
  switch(type){
   case WAR: case PACT: case PEACE: return countries[b%NK];
   case ERA: return ages[b%8];
   case CROWN:return names[b%32];
   case DIVINE:case HAZARD:return powers[b%NACTION];
   default:return towns[b%NC];
  }
 }
 const char* who()const{return a<NK?countries[a]:"МИР";}
};
struct World {
 uint32_t seed,rng,tick,totalNotes,wars,founded,disasters;
 uint8_t map[N][N];
 City city[NC];
 State nation[NK];
 // Positive seasons = trade alliance. Negative = active war.
 int8_t ties[NK][NK];
 Note notes[NH];
 uint8_t ncity[NK];
 int year()const{return int(tick/4)+1;}
 int season()const{return tick%4;}
 int rnd(int n){
  rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;
  return int(rng%uint32_t(n));
 }
 int at(int x,int y)const{return (unsigned)x<N&&(unsigned)y<N?map[y][x]:int(DEEP);}
 int population(int k=-1)const{
  int p=0;for(auto&c:city)if(c.pop&&(k<0||c.k==k))p+=c.pop;return p;
 }
 int count()const{int n=0;for(auto m:ncity)n+=m;return n;}
 int realms()const{int n=0;for(auto m:ncity)n+=m>0;return n;}
 int nearest(int x,int y,int radius=200,int k=-1,int skip=-1)const{
  int best=-1,d=squareInt(radius)+1;
  for(int i=0;i<NC;i++){auto&c=city[i];if(c.pop&&i!=skip&&(k<0||c.k==k)){
   int r=dist(x,y,c.x,c.y);if(r<d){best=i;d=r;}
  }}return best;
 }
 int freeTown()const{for(int i=0;i<NC;i++)if(!city[i].pop)return i;return -1;}
 int freeNation()const{for(int i=0;i<NK;i++)if(!ncity[i])return i;return -1;}
 int enemy(int k)const{for(int i=0;i<NK;i++)if(ties[k][i]<0)return i;return -1;}
 int ally(int k)const{for(int i=0;i<NK;i++)if(ties[k][i]>0)return i;return -1;}
 void relate(int a,int b,int n){ties[a][b]=ties[b][a]=int8_t(n);}
 const Note& history(int back)const{return notes[(totalNotes-1-uint32_t(back))%NH];}
 void record(int type,int k,int b,int x,int y){
  auto&r=notes[totalNotes++%NH];r.year=year();r.type=type;r.a=k<0?255:k;r.b=b;r.x=x;r.y=y;
 }
 void news(int type,int k,int b,int i){record(type,k,b,city[i].x,city[i].y);}
 int smooth(int x,int y,int scale,uint32_t salt)const{
  int u=x/scale,v=y/scale,a=x%scale,b=y%scale;
  auto h=[&](int i,int j){return int(noise(i,j,seed+salt)&255)-128;};
  return ((h(u,v)*(scale-a)+h(u+1,v)*a)*(scale-b)+(h(u,v+1)*(scale-a)+h(u+1,v+1)*a)*b)/(scale*scale);
 }
 void terrain(){
  for(int y=0;y<N;y++)for(int x=0;x<N;x++){
   int h=71-(squareInt(x-64)+squareInt(y-64))/37+smooth(x+8,y+7,24,247)+smooth(x,y,10,7)*2/3+smooth(x,y,4,375)/3+smooth(x,y,2,37)/8;
   h=low(h,low(low(x,y),low(127-x,127-y))*9-43);
   int f=smooth(x,y,9,92)+smooth(x,y,4,192)/2;
   int t=h<-27?DEEP:h<-11?SEA:h<0?REEF:h<10?BEACH:h>163?PEAK:h>119?ROCK:
     abs(y-64)>43+f/14?ICE:abs(y-64)<21&&f<-25?SAND:f>5?WOOD:GRASS;
   if(t==ROCK&&rnd(13)==0)t=ORE;
   map[y][x]=t;
  }
  // Carve winding streams towards the nearest shore.
  for(int river=0;river<10;river++){
   int x=20+rnd(88),y=20+rnd(88);
   if(!land(at(x,y)))continue;
   int dx=abs(x-64)>abs(y-64)?(x<64?-1:1):0,dy=dx?0:(y<64?-1:1);
   for(int n=0;n<68&&land(at(x,y));n++){
    map[y][x]=STREAM;x+=dx;y+=dy;
    if(land(at(x,y))&&rnd(3)==0){map[y][x]=STREAM;if(dx)y+=rnd(3)-1;else x+=rnd(3)-1;}
   }
  }
 }
 void survey(City&c){
  int food=0,w=0,m=0,p=0;
  for(int y=-3;y<=3;y++)for(int x=-3;x<=3;x++){
   int t=at(c.x+x,c.y+y);
   food+=t==GRASS?3:t==WOOD||t==STREAM?2:t==ASH||t==CRATER?0:1;
   w+=t==WOOD;m+=t==ORE?5:t==ROCK||t==PEAK;p+=!land(t);
  }
  c.fertility=food;c.trees=w;c.mines=m;c.port=p;
 }
 void person(Person&p,bool first){
  uint8_t parent=p.name;int mind=p.mind,rage=p.rage;
  p.name=rnd(32);p.age=first?15+rnd(39):0;p.hp=100;p.hunger=0;
  p.mind=first?20+rnd(81):clip(mind+rnd(31)-15,10,100);
  p.rage=first?rnd(101):clip(rage+rnd(31)-15,0,100);
  p.job=p.rage>78?GUARD:p.mind>83?SCHOLAR:rnd(NJOB);
  p.parent=first?255:parent;p.generation=first?1:low(65535,int(p.generation)+1);
 }
 void ruler(int k,bool first){
  auto&s=nation[k];auto&c=city[s.capital];
  int chosen=0,score=-1;
  for(int i=0;i<4;i++){auto&p=c.people[i];int v=p.mind+(p.age>=16?100:0)+rnd(50);
   if(v>score){score=v;chosen=i;}}
  auto&p=c.people[chosen];s.ruler=p.name;s.term=10+rnd(23);s.drive=p.rage;s.crown++;
  if(!first)news(CROWN,k,s.ruler,s.capital);
 }
 void establish(int k,int i,int era){
  auto&s=nation[k];s={};s.since=year();s.capital=i;s.era=era;s.faith=rnd(4);
  for(int j=0;j<NK;j++)relate(k,j,0);
  ncity[k]=1;city[i].k=k;ruler(k,true);news(BIRTH,k,i,i);
 }
 int build(int x,int y,int k,int population0){
  int i=freeTown();if(i<0||!habitable(at(x,y))||nearest(x,y,5)>=0)return -1;
  auto&c=city[i];c={};c.x=x;c.y=y;c.k=k;c.pop=population0;c.founded=year();
  c.homes=3;c.food=140;c.wood=12;c.mood=85;c.shield=6;
  for(auto&p:c.people)person(p,true);
  survey(c);
  if(!ncity[k])establish(k,i,0);else ncity[k]++;
  news(CITY,k,i,i);founded++;return i;
 }
 void init(uint32_t key){
  memset(this,0,sizeof(*this));rng=seed=key?key:1;terrain();
  // First settlement close to centre and to fresh water.
  for(int k=0;k<6;k++){
   for(int j=0;j<1200;j++){
    int r=k||j>180?55:16,x=64-r+rnd(r*2),y=64-r+rnd(r*2);
    if(at(x,y)!=GRASS&&at(x,y)!=WOOD)continue;
    if(nearest(x,y,j<400?22:10)>=0)continue;
    if(!k&&j<100){City temp{};temp.x=x;temp.y=y;survey(temp);if(temp.port<2)continue;}
    if(build(x,y,k,55+rnd(50))>=0)break;
   }
  }
  if(!city[0].pop){map[64][64]=GRASS;build(64,64,0,80);}
 }
 void detach(int i){
  int k=city[i].k;auto&s=nation[k];
  if(--ncity[k]==0){
   news(FALL,k,i,i);for(int j=0;j<NK;j++)relate(k,j,0);
  }else if(s.capital==i){
   s.capital=nearest(city[i].x,city[i].y,200,k,i);ruler(k,false);
  }
 }
 void lose(int i,int amount){
  auto&c=city[i];if(amount<=0||!c.pop)return;
  if(amount<c.pop){c.pop-=amount;return;}
  news(LOST,c.k,i,i);detach(i);c.pop=0;
 }
 void disaster(int a,int x,int y,bool god){
  int near=nearest(x,y,9);int k=near<0?-1:city[near].k;
  record(god?DIVINE:HAZARD,k,a,x,y);
  if(a>=METEOR)disasters++;
  int radius=a==BOLT?2:a==LAKE?3:a==METEOR?5:7;
  for(int v=high(0,y-radius);v<=low(N-1,y+radius);v++)
  for(int u=high(0,x-radius);u<=low(N-1,x+radius);u++){
   int d=dist(u,v,x,y);if(d>squareInt(radius))continue;auto&t=map[v][u];
   if(a==LAKE||(a==FLOOD&&d<6)){t=REEF;continue;}
   if(!land(t))continue;
   if(a==FOREST&&rnd(4))t=WOOD;
   if(a==RICH&&d<10)t=ORE;
   if(a==RAIN&&(t==ASH||t==SAND))t=GRASS;
   if(a==DROUGHT&&(t==GRASS||t==WOOD)&&rnd(3))t=SAND;
   if(a==METEOR&&d<15)t=d<5?REEF:ASH;
   if(a==VOLCANO&&d<10)t=d<3?CRATER:ASH;
   if(a==FIRE&&t==WOOD)t=ASH;
   if(a==BOLT&&d==0)t=ASH;
  }
  for(int i=0;i<NC;i++){
   auto&c=city[i];if(!c.pop)continue;int d=dist(c.x,c.y,x,y);
   if(d<=squareInt(radius+5))survey(c);
   if(d>squareInt(radius))continue;
   if(!land(at(c.x,c.y))){lose(i,c.pop);continue;}
   if(a==RAIN){c.food=low(60000,c.food+170);c.duration=4;c.hazard=RAIN;}
   if(a==CURE){c.duration=0;c.mood=100;c.shield=14;for(auto&p:c.people){p.hp=100;p.hunger=0;}}
   if(a==RICH)c.ore=low(60000,c.ore+120);
   if(a<METEOR)continue;
   c.duration=a==PLAGUE||a==DROUGHT?12:6;c.hazard=a;
   c.mood=high(0,c.mood-28);c.food/=2;
   if(a!=PLAGUE&&a!=DROUGHT)c.homes=high(1,c.homes*2/3);
   int damage=a==METEOR?90:a==QUAKE||a==VOLCANO?43:a==DROUGHT?4:a==BOLT?9:23;
   if(c.shield)damage/=2;
   lose(i,high(1,c.pop*damage/100));
  }
 }
 int threshold(int k)const{return 150+nation[k].era*116;}
 void advance(int k){
  auto&s=nation[k];if(s.era<7){
   s.era++;s.science=0;news(ERA,k,s.era,s.capital);
  }else if(!s.launched){s.launched=1;news(FLIGHT,k,s.capital,s.capital);}
 }
 const char* invoke(int a,int x,int y){
  int i=nearest(x,y,7),k=i<0?-1:city[i].k;
  if(a==SETTLE){
   if(!habitable(at(x,y)))return "НУЖНА СУША";
   if(freeTown()<0)return "ЛИМИТ ГОРОДОВ";
   if(nearest(x,y,5)>=0)return "СЛИШКОМ БЛИЗКО";
   int f=freeNation();if(f<0)f=city[nearest(x,y)].k;
   build(x,y,f,72);return nullptr;
  }
  if(a==TRUCE||a==LEARN||a==CURE){
   if(i<0)return "ВЫБЕРИ ГОРОД";
   if(a==TRUCE){
    if(enemy(k)<0)return "УЖЕ МИР";
    for(int j=0;j<NK;j++)if(ties[k][j]<0){relate(k,j,24);news(PEACE,k,j,i);}
    return nullptr;
   }
   if(a==LEARN){
    if(nation[k].launched)return "ПРЕДЕЛ НАУКИ";
    advance(k);return nullptr;
   }
  }
  if(!land(at(x,y))&&a!=LAKE&&a!=CURE)return "НУЖНА СУША";
  disaster(a,x,y,true);return nullptr;
 }
 void expand(int i){
  auto&c=city[i];int k=c.k;
  if(c.pop<135||c.homes<5||c.wood<24||c.food<65||freeTown()<0)return;
  for(int j=0;j<20;j++){
   int r=c.port&&nation[k].era>=4?30:14;
   int x=c.x-r+rnd(2*r+1),y=c.y-r+rnd(2*r+1);
   if(!habitable(at(x,y))||nearest(x,y,8)>=0)continue;
   if(nation[k].era<4&&!land(at((x+c.x)/2,(y+c.y)/2)))continue;
   int n=low(160,c.pop/3);
   if(build(x,y,k,n)>=0){c.pop-=n;c.wood-=24;c.food-=60;break;}
  }
 }
 void economy(int i){
  auto&c=city[i];int k=c.k;auto&s=nation[k];
  int work[NJOB]={};
  for(auto&p:c.people)if(p.age>=14&&p.hp>20)work[p.job]+=1+p.mind/45;
  bool war=enemy(k)>=0,trade=ally(k)>=0;
  bool dry=c.duration&&c.hazard==DROUGHT,ill=c.duration&&c.hazard==PLAGUE;
  int level=s.era;
  int prod=(c.fertility+35+work[FARMER]*12+c.port)/6+level*3;
  prod+=trade?9+work[MERCHANT]:0;prod+=s.faith==0?4:0;
  if(season()==2)prod=prod*3/2;
  if(season()==3)prod/=3;
  if(dry)prod/=4;
  if(c.duration&&c.hazard==RAIN)prod+=17;
  int unit=20+level*level*18;
  int cost=6+c.pop/unit+(war?6:0);
  bool hungry=int(c.food)+prod<cost;
  c.food=clip(c.food+prod-cost,0,350+level*70);
  c.wood=low(1600,c.wood+2+c.trees/4+work[BUILDER]);
  c.ore=low(1600,c.ore+1+c.mines/2+work[MINER]+(trade?2:0));
  int ageLimit=53+level*4;
  for(auto&p:c.people){
   p.hunger=clip(p.hunger+(hungry?18:-12),0,100);
   p.hp=clip(p.hp+(p.hunger>40?-10:3)-(ill?10:0)-(war&&p.job==GUARD?5:0),0,100);
   if(season()==0){
    p.age++;
    if(p.age>=14&&p.age<60){
     if(p.hunger>25)p.job=FARMER;
     else if(war&&p.rage>55)p.job=GUARD;
     else if(trade&&p.mind>55&&rnd(5)==0)p.job=MERCHANT;
     else if(p.mind>75&&rnd(6)==0)p.job=SCHOLAR;
    }
   }
   if(!p.hp||(p.age>=ageLimit&&rnd(35)==0)||p.age>=99)person(p,false);
  }
  int target=87-(war?24:0)-(ill?28:0)-(hungry?55:0)+(trade?9:0)+(s.faith==1?5:0);
  c.mood=clip(c.mood+clip(target-c.mood,-8,3),0,100);
  if(c.shield)c.shield--;
  if(c.duration)c.duration--;
  if(c.homes<12+level*8&&c.wood>30&&c.ore>7&&c.pop>c.homes*(14+level*10)){
   c.wood-=25;c.ore-=6;c.homes++;
  }
  int capacity=c.homes*(42+level*level*18);
  if(hungry||ill){
   int loss=high(1,c.pop/(ill?18:32));
   int refuge=nearest(c.x,c.y,38,k,i);
   if(refuge>=0&&loss>1){
    auto&r=city[refuge];r.pop=low(60000,r.pop+loss/2);
    if(season()==2&&rnd(6)==0)news(MIGRATE,k,refuge,refuge);
   }
   lose(i,loss);if(!c.pop)return;
  }else if(c.pop<capacity){
   int add=1+c.pop/(war?240:65)+rnd(3);
   c.pop=low(60000,low(capacity,c.pop+add));
  }
  if(season()!=0)return;
  int tax=c.pop/400+2+work[MERCHANT]+(trade?4:0);
  s.treasury=clip(int(s.treasury)+tax-(war?8:0),0,60000);
  if(!s.launched){
   int study=2+work[SCHOLAR]+(s.faith==2?2:0)+(trade?2:0)+(c.ore>=15?1:0);
   if(c.ore>=15)c.ore-=4;
   if(war)study=high(1,study/2);
   s.science+=study;
   if(s.science>=threshold(k)*high(1,(ncity[k]+1)/2))advance(k);
  }
  if(ncity[k]>1&&s.capital!=i&&freeNation()>=0&&
     ((c.mood<55&&rnd(9)==0)||rnd(1200)==0)){
   int f=freeNation();detach(i);establish(f,i,high(0,level-1));
   c.mood=90;relate(f,k,-16);wars++;news(REVOLT,f,i,i);return;
  }
  if(!war&&rnd(level>=5?70:17)==0)expand(i);
 }
 int force(int i){
  auto&c=city[i];auto&s=nation[c.k];
  int v=22+s.era*8+c.mood/3+low(40,c.pop/40)+low(15,s.treasury/45)+(s.faith==3?7:0);
  for(auto&p:c.people)if(p.job==GUARD&&p.age>=14)v+=p.hp/12;
  return v+rnd(78);
 }
 void combat(int a,int b){
  int i=nation[a].capital;
  int j=nearest(city[i].x,city[i].y,200,b);
  i=nearest(city[j].x,city[j].y,200,a);
  if(force(i)<force(j)){int t=i;i=j;j=t;t=a;a=b;b=t;}
  auto&c=city[j];auto&w=city[i];
  lose(i,w.pop/24);lose(j,c.pop/7);c.mood=high(0,c.mood-15);
  if(c.shield||w.pop<45||rnd(100)>(ncity[b]==1?29:64)){
   news(PEACE,a,b,i);return;
  }
  detach(j);c.k=a;ncity[a]++;c.shield=16;c.mood=39;
  news(WON,a,j,j);
 }
 void diplomacy(){
  for(int a=0;a<NK;a++)if(ncity[a]){
   auto&s=nation[a];
   if(season()==0&&!--s.term)ruler(a,false);
   for(int b=a+1;b<NK&&ncity[a];b++)if(ties[a][b]){
    int v=ties[a][b];relate(a,b,v+(v>0?-1:1));
    if(v==-1)combat(a,b);
    else if(v>0&&season()==2){
     auto&u=city[nation[a].capital];auto&w=city[nation[b].capital];
     int food=(int(u.food)-w.food)/4,ore=(int(u.ore)-w.ore)/5;
     u.food-=food;w.food+=food;u.ore-=ore;w.ore+=ore;
    }
   }
   if(!ncity[a]||season()!=1||rnd(9)!=0)continue;
   auto&c=city[s.capital];
   int best=-1,score=100000;
   for(int b=0;b<NK;b++)if(ncity[b]&&b!=a&&!ties[a][b]){
    auto&t=city[nation[b].capital];int r=dist(c.x,c.y,t.x,t.y)+rnd(1700);
    if(r<score){score=r;best=b;}
   }
   if(best<0)continue;
   bool hostile=enemy(a)<0&&enemy(best)<0&&rnd(100)<(18+s.drive/2+(c.ore<30?18:0)+(s.faith!=nation[best].faith?10:0));
   if(hostile){wars++;relate(a,best,-12-rnd(21));news(WAR,a,best,s.capital);}
   else{relate(a,best,32+rnd(65));news(PACT,a,best,s.capital);}
  }
 }
 void step(){
  tick++;
  for(int i=0;i<NC;i++)if(city[i].pop) economy(i);
  diplomacy();
  if(season()==2&&rnd(count()>48?4:8)==0){
   int i=nearest(rnd(N),rnd(N));if(i>=0){
    int a=METEOR+rnd(8);auto&c=city[i];
    int x=clip(c.x+rnd(9)-4,0,127),y=clip(c.y+rnd(9)-4,0,127);
    if(count()>1||a>VOLCANO){
     if(count()>48&&a<=QUAKE){x=c.x;y=c.y;a=METEOR;}
     disaster(a,x,y,false);
    }
   }
  }
  for(int j=0;j<18;j++){
   auto&t=map[rnd(N)][rnd(N)];if(t==ASH)t=GRASS;
  }
 }
 bool valid()const{
  if(!seed||!rng||tick>2000000000U||totalNotes>4000000000U)return false;
  for(auto&row:map)for(auto t:row)if(t>=NTILE)return false;
  int counts[NK]={};
  for(auto&c:city)if(c.pop){
   if(c.k>=NK||c.x>=N||c.y>=N||c.hazard>=NACTION||!land(at(c.x,c.y))||c.pop>60000)return false;
   counts[c.k]++;
   for(auto&p:c.people)if(p.name>=32||p.job>=NJOB||(p.parent!=255&&p.parent>=32))return false;
  }
  for(int k=0;k<NK;k++){
   if(ncity[k]!=counts[k])return false;
   auto&s=nation[k];
   if(ncity[k]&&(s.capital>=NC||!city[s.capital].pop||city[s.capital].k!=k||s.era>7||s.ruler>=32||!s.term||s.faith>3))return false;
   for(int j=0;j<NK;j++)if(ties[k][j]&&(j==k||ties[k][j]!=ties[j][k]||!ncity[k]||!ncity[j]))return false;
  }
  for(auto&r:notes)if(r.type>=NEVENT||r.x>=N||r.y>=N)return false;
  return true;
 }
};
static_assert(std::is_trivial<World>::value && sizeof(World)<28000,"Save budget");
} // namespace gen
