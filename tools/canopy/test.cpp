#define CANOPY_TEST
#include "App.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace canopy;
static void check(const Game&g){
 auto d=g.d;d.checksum=d.sum();assert(d.good());
 assert(d.crops==d.shipped+d.stock);
 assert(d.balance<=d.revenue&&d.revenue<=d.lifetime);
 assert(d.price()>0&&d.stock<=d.cap());
}
static void transactions(){
 Game g;g.init(941);auto &d=g.d;check(g);
 assert(g.buy(CREW)==NEED_CASH);assert(!g.sell(5));
 assert(g.grow(900)==60&&g.grow(1)==0);
 assert(g.sell(1)==200&&d.stock==59&&d.balance==200);
 assert(g.sell(5000)==11800&&!d.stock&&d.balance==12000);
 assert(g.buy(CREW)==DONE&&g.buy(AGENT)==DONE&&d.balance==4200);
 for(int i=0;i<5*HZ;i++)g.step();
 assert(d.shipped==65&&d.stock==0&&d.balance>4200);
 d.mode=HOLD;for(int i=0;i<5*HZ;i++)g.step();assert(d.stock==5);
 d.mode=LIMITED;d.market=114;assert(!d.canAuto());d.market=115;assert(d.canAuto());
 assert(!g.sign(2)&&d.holdOrder==3);
 uint32_t units=d.reserved();g.grow(999);U before=d.balance;
 assert(g.sell(100)==U(60-units)*d.price()&&d.stock==units);
 U reward=d.offers[2].payout();assert(g.sign(2)==reward&&!d.stock&&d.holdOrder==0);
 assert(d.delivered==1&&d.balance>=before+reward);
 g.sign(0);assert(d.holdOrder==1);g.sign(0);assert(!d.holdOrder);
 g.sign(1);d.offers[1].seconds=1;g.second();assert(!d.holdOrder&&g.expired);
 for(int i=0;i<20;i++)g.tap(true);
 assert(g.streak==20&&g.tap(true)==2&&d.combos==1);
 for(int j=0;j<20;j++)g.step();
 assert(!g.streak);g.charge(9999);assert(g.fire()&&!g.fire());
 for(int j=0;j<12*HZ;j++)g.step();
 assert(!d.boost);check(g);
 Game b;b.init(777);
 b.d.balance=b.d.revenue=b.d.lifetime=100000000000000ULL;
 for(int z=0;z<6;z++){
  for(int id=0;id<SITE;id++){
   while(int(b.d.level[id])<b.d.levelCap(id)){
    U old=b.d.balance,c=b.d.cost(id);assert(b.buy(id)==DONE);assert(old-c==b.d.balance);
    assert(b.d.cost(id)>c);check(b);
   }
   assert(b.buy(id)==(z<5?LOCKED:AT_LIMIT));
  }
  if(z==5)break;
  b.sign(0);Deal old=b.d.offers[0];assert(b.buy(SITE)==DONE);
  assert(!memcmp(&old,&b.d.offers[0],sizeof old));b.sign(0);
 }
 assert(b.d.cleared&&b.buy(SITE)==AT_LIMIT);
 U life=b.d.lifetime;b.nextSeason();check(b);assert(b.d.season==1&&b.d.lifetime==life&&b.d.base()==260&&!b.d.balance&&!b.d.zone());
}
static void saves(){
 App a;a.begin(199,false);a.key(10);a.key(32);a.tick();a.key('r');a.key('v');
 assert(a.dirty&&!a.delaySave);
 Data first=a.snapshot();assert(first.good());a.saved(3);assert(!a.dirty);
 a.key(32);a.tick();Data second=a.snapshot();assert(second.good());
 Data out;bool found=choose(out,first,false);found=choose(out,second,found);
 assert(found&&out.seq==2&&out.stock==2&&out.wide);
 for(size_t i=0;i<offsetof(Data,checksum)+4;i++){
  Data damaged=second;reinterpret_cast<unsigned char*>(&damaged)[i]^=32;assert(!damaged.good());
  assert(choose(out,first,false));choose(out,damaged,true);assert(out.seq==1);
 }
 second.seq=0;second.checksum=second.sum();first.seq=~0u;first.checksum=first.sum();
 assert(choose(out,first,false));assert(choose(out,second,true));assert(out.seq==0);
 a.key('v');a.saved(0);assert(a.saveStatus<0&&a.dirty&&a.delaySave>0);
 a.saved(1);a.key('p');a.saved(1);uint32_t t=a.d.seconds;
 for(int i=0;i<1200;i++)a.tick(true);
 assert(a.d.seconds==t&&!a.dirty);a.key('p');
 for(int i=0;i<31*HZ;i++)a.tick(true);
 assert(a.dirty&&!a.delaySave);
 App clone;clone.d=a.snapshot();a.saved(1);clone.begin(12,true);assert(clone.d.wide);clone.key(10);
 for(int i=0;i<18000;++i){a.tick();clone.tick();}
 assert(a.snapshot().checksum==clone.snapshot().checksum);
}
static unsigned run(uint32_t seed,int profile){
 Game g;g.init(seed);Data& d=g.d;
 for(unsigned sec=0;sec<86400;sec++){
  for(int j=0;j<HZ;j++){
   if((profile==0||sec<18||(profile==1&&sec%120<12))&&j%4==0)g.tap(profile!=1);
   if((!profile||sec<20||profile==1)&&j%10==0)g.sell(d.stock);
   if(profile!=2)g.fire();
   g.step();
  }
  if(sec%(profile?5:1)==0){
   int id=SITE;U c=d.zone()==5?GOAL:d.cost(SITE);
   for(int i=0;i<SITE;i++)if(!(i==HANDS&&profile==2)&&int(d.level[i])<d.levelCap(i)&&d.cost(i)<c){id=i;c=d.cost(i);}
   if(d.balance>=c)g.buy(id);
  }
  if(sec%60==0)check(g);
  if(d.cleared){assert(d.revenue>=GOAL&&d.zone()==5);check(g);return sec;}
 }
 assert(false);return 0;
}
static void screens(){
 App a;a.begin(4544,false);
 for(int i=0;i<2;++i){
  a.d.wide=i;
  for(int z=0;z<6;z++){
   a.d.level[SITE]=z;
   for(int j=0;j<SITE;j++)a.d.level[j]=a.d.levelCap(j)-1;
   a.d.holdOrder=1;a.d.stock=a.d.cap();a.d.revenue=a.d.balance=LIMIT-1234567;
   a.d.season=30;a.d.event=AUCTION;a.d.market=175;a.d.boost=100;a.d.seconds=990000;
   for(int k=0;k<3;k++)a.g.offer(k);
   for(int page=0;page<=RESTART;page++){
    a.page=page;
    for(int k=0;k<14;k++){
     a.row=k%6;a.lot=k%3;a.guide=k%6;a.order=k%3;a.stat=k;a.draw();
     assert(a.w*a.h==32400&&a.w==(i?240:135));
    }
   }
  }
 }
 App stress;stress.begin(1111,false);uint32_t v=781;
 const char cmds[]="       \n\n\n123451adezqfpbhmr8v\b\t";
 for(int i=0;i<150000;i++){
  if(i%4==0)stress.key(cmds[nextRandom(v)%(sizeof(cmds)-1)]);
  stress.tick(i%13>3);if(!(i%27))stress.draw();
  if(stress.dirty&&!stress.delaySave){assert(stress.snapshot().good());stress.saved(3);}
  if(!(i%271))check(stress.g);
 }
}
int main(){
 transactions();saves();screens();
 for(int profile=0;profile<3;profile++){
  unsigned best=86400,worst=0,total=0;
  for(int k=1;k<=30;k++){auto t=run(72*k+1,profile);total+=t;best=lesser(t,best);worst=larger(t,worst);}
  printf("Profile %d: 30/30 wins. Range %u..%u s, avg %u s\n",profile,best,worst,total/30);
 }
 printf("OK: 90 campaigns, 150000 input frames, 1680 screen states, %zu damaged saves, rotation and restart\n",offsetof(Data,checksum)+4);
}
