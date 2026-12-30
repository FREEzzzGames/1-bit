#include "App.h"
#include <cassert>
#include <set>
using namespace rl;
static App a;
static uint32_t hashBlock(const void* ptr,size_t n){
 const auto*b=(const uint8_t*)ptr;uint32_t h=2166136261U;
 while(n--)h=(h^*b++)*16777619u;
 return h;
}
struct Memory {
 Record slots[2]={};
 bool read(int i,Record&r){r=slots[i];return true;}
 bool write(int i,const Record&r){slots[i]=r;return true;}
};
static int16_t pcm[12000];
static uint32_t sample(int i,int&largest){
 Synth gen;gen.begin();Sound v;
 v.index=i;v.on=true;v.rpm=3200;v.load=.75f;v.master=1;v.pipe=.6f;v.air=.6f;
 gen.render(v,pcm,12000);
 double energy=0;
 for(int k:pcm){largest=high(largest,abs(k));energy+=k*k;}
 assert(energy>1.2e10&&largest<31500);
 uint32_t id=hashBlock(pcm,sizeof pcm);
 v.master=0;gen.render(v,pcm,12000);assert(abs(pcm[11999])<2);
 return id;
}
int main(){
 std::set<int> ids;
 std::set<uint32_t> faces,clips;
 int peak=0,zeros=0,maximum=0,tables=0,delta=0;
 a.begin();
 for(int i=0;i<countCars;++i){
  a.choose(i);auto&d=a.d;const auto&c=d.spec();
  assert(c.id>=0&&c.id<72&&ids.insert(c.id).second);
  if(!c.first)tables++;
  for(int j=1;j<=c.gears;j++)assert(d.roll[j]>0&&(j==1||d.roll[j]>d.roll[j-1]));
  for(int j=0;j<673;++j)a.tick({true});
  a.toast=0;a.draw();
  assert(faces.insert(hashBlock(a.pix,sizeof a.pix)).second);
  assert(clips.insert(sample(i,peak)).second);
  for(int j=673;j<15000;j++)a.tick({true});
  delta=high(delta,abs(d.lap.zero-c.cs100));
  if(abs(d.lap.zero-c.cs100)<=1)zeros++;
  if(d.lap.peak==c.vmax)maximum++;
  assert(d.lap.quarter>d.lap.zero&&a.o.best[i]==d.lap.zero&&a.o.quarter[i]==d.lap.quarter);
  assert(d.speed<=c.vmax&&d.rpm<1.01f*c.limit&&d.gear<=c.gears);
  a.key('r');assert(d.gear>0);
  for(int j=0;j<2500;j++)a.tick({false,true});
  assert(d.speed==0&&d.lap.braked>0);
  a.key('r');assert(d.gear==-1);
  for(int j=0;j<450;j++)a.tick({true});
  assert(d.speed>10&&d.speed<45);
  a.key('d');assert(d.gear==-1);
  a.key('0');a.key('n');
  bool cut=false;
  for(int j=0;j<430;j++){a.tick({true});cut|=a.d.cut>0;}
  assert(cut&&d.speed==0);
  a.key(' ');assert(!d.ignition);
  a.key(' ');assert(d.crank>0);
  for(int j=0;j<200;j++)a.tick({});
  assert(d.rpm>500&&!d.crank);
  a.key('m');for(int j=0;j<700;j++)a.tick({true});
  assert(d.gear==1);a.key('d');assert(d.gear==2);a.key('m');
  a.o.s[ROAD]=2;a.choose(i);
  for(int j=0;j<c.cs100;j++)a.tick({true});
  assert(d.speed<100);a.o.s[ROAD]=0;
  a.key('g');a.draw();a.key('f');assert(a.o.fav[i]);a.key('\n');
 }
 printf("REDLINE %d dry starts within 0.01 s, max error %d cs, %d speed caps reached, %d ratio tables\n",zeros,delta,maximum,tables);
 printf("%zu independent frame hashes and %zu PCM hashes at 3200 rpm, peak %d\n",faces.size(),clips.size(),peak);
 assert(zeros==72&&maximum==72&&tables==11);
 a.choose(53);a.key('p');a.key('v');a.key('b');a.key('g');a.key('j');a.key('\n');
 assert(a.o.car==54&&!a.o.s[TONE]&&!a.o.s[VOICE]);
 a.choose(53);assert(a.o.s[TONE]==1&&a.o.s[VOICE]==1&&a.o.s[FACE]==44);
 Memory ram;Saves<Memory> backup{ram};
 assert(backup.commit(a.o));a.choose(20);assert(backup.commit(a.o));
 Options out;Saves<Memory> read{ram};assert(read.load(out)&&out.car==20);
 ram.slots[0].options.car=1;Saves<Memory> recovered{ram};
 assert(recovered.load(out)&&out.car==53&&out.best[0]==cars[0].cs100);
 for(int j=0;j<COUNT;j++){
  a.page=OPTIONS;a.opt=j;
  for(int k=0;k<sizes[j]+2;k++){a.key('d');a.draw();a.toast=0;a.draw();assert(a.o.valid());}
  a.key('0');
 }
 a.key('\n');
 for(int k=0;k<2700;++k){
  a.o.s[FACE]=1+k%72;a.o.s[THEME]=k/72%3;a.o.s[NUMERALS]=k/216%5;
  a.o.s[UNITS]=k/1080%2;a.d.speed=420;a.d.rpm=9000;a.d.gear=10;a.draw();
 }
 for(char k:"gzaedjfgkkott") {a.key(k);a.draw();}
 printf("Driving, wet grip, limiter, reverse lock, start, menus and A/B recovery OK. App %zu B, record %zu B\n",sizeof a,sizeof(Record));
}
