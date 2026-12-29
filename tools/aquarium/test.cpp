#include "App.h"
#include "Storage.h"
#include "shot.h"
#include <cassert>
#include <cstdio>
using namespace aq;
static App g;
void keys(const char*s){for(;*s;s++)g.key(*s);}
struct Memory {
 Record files[2][2]{};
 bool present[2][2]{},ok[2]={true,true},torn[2]{};
 bool ready(int m){return ok[m];}
 bool exists(int m,int j){return present[m][j];}
 bool read(int m,int j,Record&r){if(!present[m][j])return false;r=files[m][j];return true;}
 bool write(int m,int j,const Record&r){
  present[m][j]=true;files[m][j]=r;
  if(torn[m])files[m][j].crc^=0x40;
  return true;
 }
};
void storageTests(){
 Memory flash;Storage<Memory> db(flash);
 State a{};a.init();assert(a.valid());assert(!db.load(a));
 assert(db.save(a)==0);State b=a;
 b.slot=2;b.tanks[1].number--;assert(db.save(b)==0);
 State c{};assert(db.load(c));assert(!memcmp(&c,&b,sizeof c));
 flash.files[0][1].state.tanks[2].prop[0].kind=200;
 assert(db.load(c));assert(db.broken==1&&c.slot==a.slot);
 flash.torn[0]=true;
 assert(db.save(b)==1);
 assert(db.load(c));assert(c.slot==2&&db.last==1);
 flash.ok[0]=false;a.slot=1;assert(db.save(a)==1);
 flash.torn[1]=true;assert(db.save(b)==-1);
 flash.ok[0]=true;flash.torn[0]=false;assert(db.load(c)&&c.slot==1);
 assert(db.save(c)==0);
 flash.ok[1]=false;assert(db.load(c)&&db.last==0&&c.slot==1);
 c.tanks[0].decor=200;assert(db.save(c)<0);
 puts("SD and NVS, CRC, partial write, fallback, slot recovery OK");
}
void motionTests(){
 Life a,b;a.start();b.start();
 assert(a.feed()==nullptr);assert(a.feed()!=nullptr);assert(!b.feed());
 for(int i=0;i<1000;i++)a.advance(33);
 for(int i=0;i<165;i++)b.advance(200);
 assert(a.tank().consumed>0&&a.grains()==b.grains());
 assert(!memcmp(&a.state,&b.state,sizeof a.state));
 for(int k=0;k<TYPES;k++){
  a.start();a.tank().number=0;a.tank().add(k,1,39,90,0);
  a.resume();assert(!a.feed());a.advance(38000);
  assert(a.tank().consumed>0&&a.grains()==0&&a.tank().fish[0].full>32);
 }
 a.start();
 for(int scene=0;scene<3;scene++){
  a.state.slot=scene;a.resume();
  while(a.tank().number<MAX_FISH){int k=a.tank().number;a.tank().add(k%12,k%3,70,48,1);a.spawn(k);}
  for(int j=0;j<18000;j++){
   if(j%485==0)a.feed();
   a.advance(200);
   if(j%100==0)assert(a.state.valid());
   for(auto&f:a.body)assert(std::isfinite(f.x)&&std::isfinite(f.y)&&std::isfinite(f.tilt)&&f.x>0&&f.x<135&&f.y>=0&&f.y<240);
  }
  assert(a.tank().seconds==3600);
  printf("Habitat %d: 14 fish x 1 simulated hour, %u portions, %u bites\n",scene+1,a.tank().meals,a.tank().consumed);
 }
}
struct Display {
 int widthPixels=135,n=0;
 int width()const{return widthPixels;}
 void startWrite(){n=0;}
 void endWrite(){assert(n==32400);}
 void pushImage(int x,int y,int w,int h,uint16_t*p){
  for(int j=0;j<h;j++)for(int i=0;i<w;i++){
   bool portrait=width()==135;
   int u=portrait?x+i:134-y-j,v=portrait?y+j:x+i;
   assert(u>=0&&u<135&&v>=0&&v<240&&p[j*w+i]==g.pix[v][u]);n++;
  }
 }
};
void userTests(){
 g.begin();g.dest=0;
 for(unsigned i=0;i<660;i++){
  auto&m=sprites[i];assert(m.start+3U*m.w*m.h<=sizeof texels);
  assert(m.w>3&&m.h>3);
  int count=0;for(int a=0;a<m.h*m.w;a++)count+=texels[m.start+3*a+2]>=110;
  assert(count>8);
 }
 assert(g.level()==0&&g.fps()==30&&g.brightness()==182);
 g.update(60000);assert(g.level()==1&&g.fps()==12&&g.brightness()==67&&g.limit()==160);
 keys("i");assert(g.level()==0);
 keys("pp");assert(g.fps()==5&&g.brightness()==29&&g.limit()==80);
 keys("p");assert(g.level()==0);
 g.saved(0);keys("l");assert(!g.due());g.update(1999);assert(!g.due());g.update(1);assert(g.due());g.saved(0);
 g.update(60100);assert(g.due());g.saved(1);
 g.update(60000);assert(!g.due());keys("s");assert(g.due());g.saved(1);
 g.update(1800000);assert(g.due());g.saved(1);
 g.start();g.infoMs=0;g.bannerMs=0;g.draw();shot(g,"aqua.ppm");
 Display lcd;g.present(lcd);lcd.widthPixels=240;g.present(lcd);
 keys("g");int old=g.tank().decor;
 for(int k=0;k<OBJECTS;k++){
  g.which=k;
  for(int size=0;size<3;size++){
   g.sizing=size;g.draw();keys("\n");assert(g.screen==MOVE);
   keys("aaex");g.draw();keys("\n");
   assert(g.tank().decor==old+1&&g.tank().prop[old].kind==k&&g.tank().prop[old].flip==1);
   keys("c");g.index=old;keys("\nddr\b");assert(g.screen==SELECT&&g.tank().prop[old].x==63);
   keys("un\b");assert(g.screen==WATCH);
   keys("c");g.index=old;keys("uy");assert(g.tank().decor==old);
   keys("g");
  }
 }
 keys("\bf");old=g.tank().number;
 for(int k=0;k<TYPES;k++){
  g.sel=k;keys("\n");assert(g.tank().number==old+1);
  keys("h");g.index=old;keys("qr");g.draw();keys("uy");
  assert(g.tank().number==old);keys("f");
 }
 keys("\b2");assert(g.tank().fish[0].kind==6);keys("3");assert(g.tank().fish[0].kind==4);keys("1");
 keys("\n");g.row=8;keys("\nn\b");assert(g.screen==WATCH);
 keys("h");while(g.tank().number){keys("uy");if(g.tank().number)keys("h");}
 keys(" ");assert(!g.grains());keys("f\n");assert(g.tank().number==1);
 puts("20 decorations in all sizes, 12 species, edit, rollback, power, autosave timers, two display orientations OK");
}
void stress(){
 const char seq[]="gfcqradxezyuhl2t3s1iopk\b\n ";
 g.begin();
 for(int i=0;i<6500;i++){
  g.key(seq[g.pick(int(sizeof seq)-1)]);g.update(112);
  if(i%4==0)g.draw();
  assert(g.state.valid());
 }
 puts("6500 UI transitions OK");
}
int main(){
 printf("App %zu, record %zu, textures %zu\n",sizeof g,sizeof(Record),sizeof texels+sizeof water);
 storageTests();motionTests();userTests();stress();
}
