#include "App.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
using namespace ks;
App app;
void ui(){
 auto &a=app;a.begin();a.draw();assert(a.page==HOME);
 a.key(10);assert(a.page==PLAN&&a.g.cash==165&&a.g.t[2].type==LASER);
 a.key(' ');assert(a.page==SHOP);a.key(10);assert(a.g.t[1].type==GATLING&&a.g.cash==100);
 a.key(' ');a.key(10);assert(a.g.t[1].level==2);
 a.key(10);assert(a.page==BATTLE);for(int i=0;i<42;i++)a.tick();
 a.key(9);int f=a.g.frame;for(int i=0;i<8;i++)a.tick();assert(a.g.frame==f);
 a.key(9);a.key('f');assert(a.g.pulse);a.key('q');a.key(10);assert(!a.g.lock);a.key('3');a.tick();
 assert(a.g.frame==f+3);
 for(int i=0;i<900&&a.page==BATTLE;i++){a.tick();a.draw();}
 assert(a.page==RESULT&&a.data.validRun&&a.data.run.wave==2);
 a.data.hash=a.data.sum();assert(a.data.good());Save probe=a.data;probe.run.cash++;assert(!probe.good());
 a.restore();assert(a.g.wave==2&&a.g.t[1].level==2);a.g.hp=72;a.g.cash=60;a.key('c');assert(a.g.hp==92&&a.g.cash==15);
 a.key('h');for(int i=0;i<4;i++){a.draw();a.key('d');}a.key('h');assert(a.page==PLAN);
 a.key(10);a.g.hp=0;a.tick();assert(a.page==LOSS);a.key(10);assert(a.page==PLAN&&a.g.wave==2);
 a.key(9);a.key('d');a.key('d');a.key(10);assert(a.page==ASK);a.key(10);assert(a.g.mode==HARDCORE);
 a.key(10);a.g.hp=0;a.tick();assert(a.page==LOSS&&!a.data.validRun);
 a.begin();a.key('a');a.key(10);assert(a.g.mode==SANDBOX);
 a.key('q');assert(a.g.wave==50);a.key('r');assert(a.g.wave==1);a.key('j');assert(a.g.wave==10);
 for(int k=0;k<12;k++){
  a.g.sell(1);a.pick=k;a.sel=1;a.key(32);a.draw();a.key(10);
  assert(a.g.t[1].type==k);for(int i=0;i<4;i++){a.key(32);if(i==1)a.key('d');a.draw();a.key(10);}
  assert(a.g.t[1].level==5&&a.g.t[1].branch==2);
 }
 for(auto &p:help)for(auto s:p)assert(length(s)<=38);
 assert(sizeof a<80000);
}
void mechanics(){
 World a;a.fresh(SANDBOX,5);a.launch();auto p=a.spawn(16,60,55,0,1);
 a.strike(*p,400,LASER);assert(a.live()==2);
 a.build(1,SHIELD);a.hurt(sx(1),15);assert(a.hp==100&&a.t[1].shield==1);
 assert(a.orbitalStrike()==0&&a.lance>0&&a.orbitalStrike()==1);a.heat=9500;a.hot=12;a.shock();assert(!a.hot&&a.heat<8000);
 a.build(0,REACTOR);assert(a.grid>200);a.build(3,COOLER);a.build(4,TRACTOR);
 for(int n=0;n<200;n++)a.step();
 a.fresh(0,7);a.wave=50;a.launch();p=a.spawn(28,100,60,.2f,.3f);
 a.strike(*p,p->full*.6f,RAIL);assert(p->art==29&&p->phase&&a.live()==4);
}
void campaigns(){
 int sets[][5]={{2,5,0,7,3},{4,3,0,6,5},{2,5,0,7,9},{5,2,0,3,4},{5,4,0,6,11}};
 for(auto &kit:sets){
  auto &a=app.g;a.fresh(0,23123);app.speed=1;app.sel=1;app.gotoPage(PLAN);
  int minhp=100;
  for(int w=1;w<=50;w++){
   assert(a.wave==w&&app.page==PLAN);
   while(a.hp<=78&&a.cash>=45)app.key('c');
   int order[]={1,3,0,4,2};
   for(int j:order)if(a.t[j].type<0)a.build(j,kit[j]);
   for(int j:order)a.upgrade(j,1);
   app.key(10);int n=0;
   while(app.page==BATTLE&&++n<3200){
    app.tick();if((n%61)==0)app.draw();
    a.focus=a.heat<6800?1:a.heat>=7750?2:0;
    for(auto &b:a.e)if(b.live()&&((b.boss()&&b.wind==10)||(!b.boss()&&b.y>86&&b.vy>.1f)))a.shock();
   }
   minhp=lo(a.hp,minhp);assert(n<3200&&a.hp>0);
   if(w<50){assert(app.page==RESULT&&app.data.run.wave==w+1);app.key(10);}
  }
  assert(app.page==VICTORY&&!app.data.validRun);printf("Campaign passed. Minimum hull %d. Score %d\n",minhp,a.points);
 }
}
void stress(){
 World &a=app.g;
 for(int i=0;i<120;i++){
  a.fresh(i%4,73517+i);a.wave=1+i;a.cash=15000;
  for(int j=0;j<5;j++)if(j!=2){a.build(j,(i+2*j)%12);for(int k=0;k<4;k++)a.upgrade(j,(i&1)+1);}
  a.launch();int n=0;
  while(++n<=1600){
   if(n%70==0)a.mark(n%3?1:-1);
   if(n%145==0)a.shock();
   if(n%50==0)app.fight(a,0,1,1);
   int r=a.step();assert(a.heat>=0&&a.heat<=10000&&a.hp>=0&&a.hp<=100);
   if(r)break;
  }
 }
}
int main(){ui();mechanics();campaigns();stress();printf("KESSLER OK. App %zu, checkpoint %zu\n",sizeof(App),sizeof(Save));}
