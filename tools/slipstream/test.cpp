#include <cassert>
#include <cstdio>
#include <cmath>
#include <cstring>
#include "App.h"
#include "Sound.h"
#include "pilot.h"
using namespace air;
static Game g;
static Input press(int k){U a=Input::mask(k);return {a,a};}
static void checkMotion(const Flight& f){
 assert(std::isfinite(f.p.x+f.p.y+f.p.z+f.speed+f.pitch+f.bank+f.yaw));
 assert(f.p.x>=0&&f.p.x<world&&f.p.y>=0&&f.p.y<world&&f.speed>=0);
}
int main(){
 printf("Game RAM %zu bytes, profile %zu bytes\n",sizeof g,sizeof(Log));
 static_assert(sizeof(Game)<152000,"device arena");
 for(int i=1;i<tasks;i++){
  g.tick(press('s'));assert(g.log.mission==U(i));g.tick(press(10));
  Pilot pilot;int n=0;
  while(g.page==AIR&&n<LOGIC_HZ*330){
   g.tick(pilot.decide(g));checkMotion(g.f);if(++n%79==0)g.draw();
  }
  printf("Mission %d   %5.2fs   stars %d   %s\n",i,n*dt,g.f.stars,g.f.reason);
  assert(g.f.win&&g.page==END&&g.log.stars[i]>=1&&g.log.best[i]==U(n*TICK));
  g.draw();g.tick(press('z'));assert(g.page==HOME);
 }
 assert(g.log.medals()>=34);
 for(int i=0;i<fleet;i++){
  for(int mode=2;mode<=3;mode++){
   Sim s;s.log.plane=i;s.log.mission=mode;s.start();Pilot p;bool measured=false;
   for(int t=0;t<40*120&&s.page==AIR;t++){
    s.tick(p.decide(s));
    if(mode==2&&!measured&&!s.f.ground){assert(ab(s.f.dist-s.plane().run)<4);measured=true;}
   }
   assert(s.f.win);
  }
  Sim s;s.log.plane=i;s.start();s.f.p.z=2000;
  for(int j=0;j<4000;j++)s.tick({Input::mask('i'),0});
  assert(s.page==AIR&&ab(s.f.speed-s.plane().vmax())<.05f);
 }
 puts("Six takeoff rolls, six approaches and six level speed checks OK");
 Sim t;t.start();t.f.p={.01f,12,.1f};t.f.p.z=2000;t.f.yaw=-PI_*.5f;t.tick({});
 assert(t.f.p.x>world-8);t.f.p.y=.01f;t.f.yaw=PI_;t.tick({});assert(t.f.p.y>world-8);
 t.f.speed=t.plane().vs()*.73f;t.tick({});assert(t.f.stall);
 for(int j=0;j<400;j++)t.tick({Input::mask('i'),0});
 assert(!t.f.stall);
 t.f.p={46*cell,29*cell,.2f};t.f.pitch=-.22f;t.tick({});assert(t.page==END&&!t.f.win);
 t.start();t.f.p=airports[0].origin()+Z*.2f;t.f.pitch=-.29f;t.tick({});assert(t.page==END&&!t.f.win);
 t.start();t.f.p=airports[0].origin()+Z*.02f;t.f.speed=t.plane().vs()*1.25f;t.f.pitch=-.065f;t.tick({});assert(t.f.ground);
 t.start();t.tick(press('f'));int j=0;
 while(t.f.bank<1.53f&&j++<100)t.tick(press('d'));
 for(int q=0;q<86;q++)t.tick({});
 assert(t.f.mask&(1<<KNIFE));
 t.tick(press('x'));assert(!t.f.acro);
 t.tick(press('m'));assert(t.page==MAP);t.tick(press('n'));assert(t.f.nav==2);
 int n=t.f.frames;t.tick(press(10));t.tick(press('p'));t.tick({});assert(t.f.frames==n);
 t.tick(press('r'));assert(t.page==AIR&&t.f.frames==0);
 Log l=g.log;l.seq++;l.checksum=l.sum();assert(l.good());
 for(size_t i=0;i<sizeof l;i++){Log bad=l;reinterpret_cast<B*>(&bad)[i]^=32;assert(!bad.good());}
 l.mission=tasks;l.checksum=l.sum();assert(!l.good());
 g.log.mission=0;
 for(unsigned i=0;i<5;i++){g.book=i;g.page=BOOK;g.draw();}
 U seed=2713,coverage=0;Audio audio;int16_t samples[800];
 for(int i=0;i<760;i++){
  U r=roll(seed);g.log.light=i%3;g.log.plane=i%6;g.log.cam=(i/6)%2;
  g.log.mission=i%tasks;g.start(i%11==0);
  g.f.p={float(roll(seed)%23040),float(roll(seed)%23040),float(roll(seed)%2100)};
  g.f.agl=g.f.p.z-floorZ(g.f.p);g.f.pitch=(int(r%620)-310)*.01f;g.f.bank=(int((r>>12)%620)-310)*.01f;
  g.f.yaw=(int((r>>21)%620)-310)*.01f;g.f.frames=i*32;
  g.age=int(r%99999);
  if(i%13==0)g.page=HOME;
  if(i%17==0)g.page=MAP;
  if(i%29==0)g.page=PAUSED;
  g.draw();audio.generate(g,i%7,samples,800);
  for(int j=0;j<W*H;j+=211)coverage=coverage*33+g.pix[j];
 }
 assert(coverage);printf("Checks OK. Screen fingerprint %08x\n",unsigned(coverage));
}
