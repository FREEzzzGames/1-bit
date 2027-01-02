#include "App.h"
#include <cassert>
#include <cstdio>
using namespace bx;
static Game g;
static U key(int k){return Input::mask(k);}
static void tap(int k){g.tick({0,key(k)});}
static void tests(){
 g.begin(123);g.draw();tap(10);assert(g.page==SELECT);g.draw();tap(10);assert(g.page==CAMP);
 tap(10);tap(10);assert(g.page==FIGHT);int ticks=g.clock;
 tap('p');assert(g.page==PAUSE);for(int i=0;i<60;i++)g.tick({});assert(g.clock==ticks);
 tap('h');g.draw();tap(8);tap('p');assert(g.page==FIGHT);
 g.a[0].move=CROSS;g.a[1].guard=1;g.impact(0,95);assert(g.a[1].life==100&&g.a[1].shield<100);
 g.a[0].low=1;g.impact(0,95);assert(g.a[1].life<100&&g.a[1].energy<1000&&g.a[0].all.body==1);
 int hp=g.a[1].life;g.impact(0,213);assert(g.a[1].life==hp);
 g.a[0].low=0;g.a[1].slip=6;g.impact(0,95);assert(g.a[1].life==hp);
 g.a[1].slip=0;g.a[1].life=1;g.impact(0,95);assert(g.page==COUNT);
 for(int i=0;i<90;i++)g.tick({});
 assert(g.page==COUNT);g.draw();g.done(0,1);assert(g.data.win==1&&g.data.stage==1);
 tap('r');assert(g.page==REPLAY);g.draw();tap(8);assert(g.page==RESULT);
 for(int i=0;i<9;i++)g.tick({});
 tap(10);tap(10);assert(g.data.train[0]==1&&g.data.stars==0);
 Save v=g.data;v.hash=v.sum();assert(v.good());v.stage++;assert(!v.good());
 g.start();g.live();g.knock(0);for(int i=0;i<155;i++)tap(g.expected?'d':'a');assert(g.page==FIGHT);
 g.clock=1;g.tick({});assert(g.page==CORNER);g.draw();tap(10);assert(g.round==2);
 g.mode=TRAIN;g.start();g.live();for(int i=0;i<4010;i++)g.tick({key('d'),i%11?0u:key('k')});
 assert(g.page==FIGHT);tap(8);tap('q');tap('q');assert(g.page==RESULT);
 for(int j=0;j<8;j++){g.setCareer();g.start();g.done(0,1);g.data.stars=0;}
 assert(g.data.stage==8&&g.data.defenses==1);
}
int main(){
 tests();int total=0,outcome[4]={},wins=0;
 for(int h=0;h<4;h++)for(int o=0;o<8;o++)for(int d=0;d<3;d++)for(int run=0;run<4;run++){
  g.begin(949+total*817);g.data.difficulty=d;g.data.rounds=run%3;g.data.seconds=d;
  g.mode=QUICK;g.hero=h;g.rival=o;g.start();U s=g.seed;
  for(int n=0;n<20000&&g.page!=RESULT;n++){
   if(g.page==CORNER||g.page==INTRO)tap(10);
   else if(g.page==COUNT&&!g.fallen&&run>0)tap(g.expected?'d':'a');
   else{
    U held=g.distance()>104?key('d'):0;
    if(n%147<30)held|=key(32);
    if(n%189<40)held|=key('w');
    if(n%156<20)held|=key('z');
    U hit=(n%(12+run*4))?0:key("jkli"[roll(s)%4]);
    g.tick({held,hit});
   }
   if(n%398==0){g.sideView=run%3;g.draw();}
   for(auto &p:g.a){
    assert(p.id>=0&&p.id<12&&p.energy>=0&&p.energy<=1000);
    assert(p.life<=100&&p.all.hits<=p.all.thrown);
    assert(p.pos.x>=-223&&p.pos.x<=223&&p.pos.y>=-223&&p.pos.y<=223);
   }
  }
  assert(g.page==RESULT&&g.winner>=-1&&g.winner<=1);outcome[g.finish]++;wins+=g.winner==0;total++;
 }
 printf("%d matches, %d player wins, %d decisions, %d KO, %d TKO. Game RAM %zu bytes\n",total,wins,outcome[0],outcome[1],outcome[2],sizeof(Game));
 assert(total==384&&wins>0&&wins<total);
}
