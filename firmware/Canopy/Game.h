#pragma once
#include <stdint.h>
#include <stddef.h>

namespace canopy {
using U = uint64_t;
constexpr int STEP=50, HZ=1000/STEP, HISTORY=24, BADGES=12;
constexpr uint32_t MAGIC=0x314E4143u;
constexpr U GOAL=300000000000ULL, LIMIT=9000000000000000ULL;
enum Item {CREW,AGENT,HANDS,STORE,LABEL,SITE,ITEMS};
enum Mode {FLOW,LIMITED,HOLD};
enum Chance {NORMAL,FAIR,RAIN,SLUMP,AUCTION};
enum Result {DONE,NEED_CASH,LOCKED,AT_LIMIT};
enum Event {SILENT,PRESS,CHIME,BUY,BUZZ,SOLD,PERK,POWER,UPLAND,WIN};
constexpr uint32_t landScale[]={1,3,9,24,65,180};
constexpr uint32_t baseValue[]={200,280,400,560,780,1100};
constexpr U sitePrice[]={3600,100000,1800000,21000000,245000000,0};
constexpr int prices[]={42,36,85,58,170};
constexpr int ratios[]={180,180,264,248,255};
constexpr int unlocks[]={5,5,3,3,3};
template<class T> inline T lesser(T a,T b){return a<b?a:b;}
template<class T> inline T larger(T a,T b){return a>b?a:b;}
inline int bound(int n,int a,int b){return n<a?a:n>b?b:n;}
inline U add(U x,U y){return x>=LIMIT-y?LIMIT:x+y;}
inline uint32_t nextRandom(uint32_t& x){x^=x<<13;x^=x>>17;x^=x<<5;return x;}
inline uint32_t crc32data(const void* p,size_t n){
 const uint8_t* b=static_cast<const uint8_t*>(p);uint32_t t=~0u;
 for(size_t i=0;i<n;++i){t^=b[i];for(int j=0;j<8;++j)t=(t>>1)^((t&1)?0xedb88320u:0);}
 return ~t;
}
struct Deal {
 uint32_t units,cents,seconds,who;
 U payout()const{return U(units)*cents;}
};
// Stable save format. Monetary values are cents. A fraction in each channel
// prevents lost slow production and prevents sales accumulating while idle.
struct Data {
 U balance=0,revenue=0,crops=0,shipped=0,lifetime=0,record=0;
 uint32_t magic=MAGIC,seq=0,rng=42,seconds=0,ticks=0,season=0;
 uint32_t stock=0,level[ITEMS]={},produced=0,processed=0;
 uint32_t market=100,history[HISTORY]={},event=0,eventLeft=0;
 uint32_t mode=0,holdOrder=0,delivered=0,taps=0,combos=0,boosts=0;
 uint32_t energy=0,boost=0,medals=0,cleared=0,perfectSale=0;
 uint32_t wide=0,sound=2,light=3;
 Deal offers[3]={};
 uint32_t reservedFormat=0,checksum=0;
 uint32_t sum()const{return crc32data(this,offsetof(Data,checksum));}
 int zone()const{return int(level[SITE]);}
 uint32_t scale()const{return landScale[zone()];}
 uint32_t cap()const{
  uint32_t n=level[STORE];return (60+50*n+25*n*n)*scale();
 }
 int levelCap(int id)const{return id==SITE?5:unlocks[id]*(zone()+1);}
 uint32_t hands()const{uint32_t n=level[HANDS];return (1+n+n*n/8)*scale();}
 uint32_t rate(int id,bool live=true)const{
  uint32_t n=level[id],r=scale()*n*(2+n/5);
  if(id==CREW)r=r/2;
  if(live&&boost)r*=3;
  if(live&&event==RAIN&&id==CREW)r*=2;
  return r;
 }
 int count()const{int m=0;for(int i=0;i<BADGES;i++)m+=(medals>>i)&1;return m;}
 int premium()const{return 15*level[LABEL]+2*count()+lesser<uint32_t>(delivered,30u)+30*lesser<uint32_t>(season,30u);}
 uint32_t base()const{return baseValue[zone()]*(100+premium())/100;}
 uint32_t price()const{return (base()*market+50)/100;}
 uint32_t reserved()const{return holdOrder?offers[holdOrder-1].units:0;}
 uint32_t freeUnits()const{return stock>reserved()?stock-reserved():0;}
 bool canAuto()const{return mode==FLOW||(mode==LIMITED&&market>=115);}
 U cost(int id)const{
  if(id==SITE)return sitePrice[zone()]*100;
  U v=prices[id]*100;
  for(uint32_t i=0;i<level[id];i++)v=(v*ratios[id]+99)/100;
  return ((v+99)/100)*100;
 }
 bool good() const {
  if(magic!=MAGIC||checksum!=sum()||level[SITE]>5||!rng||ticks>=HZ||wide>1||light>4||sound>4||
     event>AUCTION||eventLeft>24||market<55||market>180||holdOrder>3||mode>HOLD||
     produced>=HZ||processed>=HZ||energy>1000||boost>12*HZ||cleared>1||medals>=1u<<BADGES||
     balance>LIMIT||revenue>LIMIT||lifetime>LIMIT||record>LIMIT||crops>LIMIT||shipped>crops)return false;
  for(int i=0;i<SITE;i++)if(level[i]>uint32_t(levelCap(i)))return false;
  if(stock>cap()||crops-shipped!=stock)return false;
  for(auto& d:offers)if(!d.units||d.units>cap()||!d.cents||d.cents>50000||d.who>5||!d.seconds||d.seconds>180)return false;
  for(auto v:history)if(v<55||v>180)return false;
  return true;
 }
};
static_assert(sizeof(Data)<=352,"Keep saves small");
static_assert(sizeof(Data)-offsetof(Data,checksum)==4,"CRC must cover every field");
inline bool newer(uint32_t a,uint32_t b){return int32_t(a-b)>0;}
inline bool choose(Data &out,const Data &candidate,bool found){
 if(candidate.good()&&(!found||newer(candidate.seq,out.seq))){out=candidate;return true;}
 return found;
}
struct Game {
 Data d;
 int streak=0,grace=0,voice=0;
 bool victory=false,moved=false,expired=false,charged=false;
 uint32_t discovered=0;
 void effect(int n){voice=larger(voice,n);}
 uint32_t random(uint32_t n){return nextRandom(d.rng)%n;}
 void offer(int i){
  Deal &a=d.offers[i];
  constexpr uint32_t delay[]={55,90,120},share[]={20,42,72},bonus[]={125,149,176};
  uint32_t usage=share[i]+random(9);
  a.units=larger<uint32_t>(1u,d.cap()*usage/100);
  a.seconds=delay[i]+random(15);
  a.who=(d.zone()+i+random(1+d.zone()))%6;
  a.cents=d.base()*(bonus[i]+random(15))/100;
 }
 void refresh(){
  for(auto &v:d.history)v=100;
  for(int i=0;i<3;i++)offer(i);
 }
 void init(uint32_t seed){d.rng=seed?seed:42;refresh();}
 void nextSeason(){
  if(!d.cleared)return;
  Data n;n.seq=d.seq;n.rng=d.rng;n.sound=d.sound;n.light=d.light;n.wide=d.wide;
  n.season=lesser<uint32_t>(d.season+1,9999u);n.lifetime=d.lifetime;n.record=d.record;
  d=n;refresh();streak=grace=0;victory=expired=charged=moved=false;discovered=0;effect(UPLAND);
 }
 void check(){
  bool ok[BADGES]={d.taps>=50,d.level[CREW]&&d.level[AGENT],d.combos>0,d.delivered>0,
   d.revenue>=100000,d.perfectSale>0,d.boosts>=3,d.zone()>=2,d.delivered>=12,
   d.shipped>=1000000,d.zone()==5,d.revenue>=GOAL&&d.zone()==5};
  for(int i=0;i<BADGES;i++)if(ok[i]&&!(d.medals&(1u<<i))){
   d.medals|=1u<<i;discovered|=1u<<i;effect(PERK);
  }
  if(!d.cleared&&ok[BADGES-1]){
   d.cleared=1;victory=true;effect(WIN);
   if(!d.record||d.seconds<d.record)d.record=d.seconds;
  }
 }
 Result buy(int id){
  if(int(d.level[id])>=d.levelCap(id))return d.zone()==5?AT_LIMIT:LOCKED;
  U c=d.cost(id);if(d.balance<c)return NEED_CASH;
  d.balance-=c;d.level[id]++;effect(BUY);
  if(id==SITE){
   // A pending order survives expansion with its original price and deadline.
   for(int i=0;i<3;i++)if(int(d.holdOrder)!=i+1)offer(i);
   moved=true;effect(UPLAND);
  }
  check();return DONE;
 }
 uint32_t grow(uint32_t n){
  n=lesser(n,d.cap()-d.stock);d.stock+=n;d.crops+=n;return n;
 }
 uint32_t tap(bool manual){
  if(d.stock==d.cap())return 0;
  bool topped=streak>=20;
  if(manual){streak=lesser(20,streak+1);grace=16;}
  if(!topped&&streak==20){d.combos++;effect(CHIME);}
  uint32_t n=d.hands()*(d.boost?3:1);
  if(streak>=20)n*=2;
  else if(streak>=10)n+=n/2;
  uint32_t gained=grow(n);d.taps++;
  if(!d.boost)charge(manual?16:6);
  effect(PRESS);
  return gained;
 }
 void charge(int n){if(d.energy<1000){d.energy=lesser<uint32_t>(1000u,d.energy+n);if(d.energy==1000){charged=true;effect(CHIME);}}}
 bool fire(){
  if(d.energy<1000||d.boost)return false;
  d.energy=0;d.boost=HZ*12;d.boosts++;effect(POWER);return true;
 }
 U ship(uint32_t n,uint32_t cents){
  if(!n||n>d.stock)return 0;
  d.stock-=n;d.shipped+=n;U pay=U(n)*cents;
  d.balance=add(d.balance,pay);d.revenue=add(d.revenue,pay);d.lifetime=add(d.lifetime,pay);
  return pay;
 }
 U sell(uint32_t n,bool manual=true){
  n=lesser(n,d.freeUnits());if(!n)return 0;
  if(d.market>=135)d.perfectSale=1;
  if(manual)effect(SOLD);
  return ship(n,d.price());
 }
 U sign(int idx){
  auto& a=d.offers[idx];
  if(d.stock<a.units){d.holdOrder=(int(d.holdOrder)==idx+1)?0:idx+1;effect(CHIME);return 0;}
  U pay=ship(a.units,a.cents);
  d.holdOrder=0;d.delivered++;check();offer(idx);effect(PERK);return pay;
 }
 void quote(){
  for(int i=0;i<HISTORY-1;i++)d.history[i]=d.history[i+1];
  int anchor=d.event==FAIR?144:d.event==SLUMP?70:d.event==AUCTION?161:100;
  int p=int(d.market)+(anchor-int(d.market))/2+int(random(31))-15;
  d.market=bound(p,60,175);d.history[HISTORY-1]=d.market;
 }
 void second(){
  d.seconds++;
  if(d.eventLeft&&!--d.eventLeft)d.event=NORMAL;
  if(d.seconds%72==48){d.event=1+random(4);d.eventLeft=24;effect(CHIME);}
  if(d.seconds%6==0)quote();
  for(int i=0;i<3;i++)if(!--d.offers[i].seconds){
   if(int(d.holdOrder)==i+1){d.holdOrder=0;expired=true;}
   offer(i);
  }
  if(!d.boost)charge(8);
  check();
 }
 void step(){
  if(grace&&!--grace)streak=0;
  d.produced+=d.rate(CREW);
  if(d.produced>=HZ){grow(d.produced/HZ);d.produced%=HZ;}
  if(d.canAuto()){
   d.processed+=d.rate(AGENT);
   if(d.processed>=HZ){sell(d.processed/HZ,false);d.processed%=HZ;}
  }
  if(d.boost)d.boost--;
  if(++d.ticks>=HZ){d.ticks=0;second();}
 }
};
}
