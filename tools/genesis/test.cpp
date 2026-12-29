#include "Storage.h"
#include "shot.h"
#include <string>
#include <vector>
#include <map>
#include <cassert>
#include <cstdio>
using namespace gen;
struct FakeDisk {
 std::map<std::string,std::vector<uint8_t>> files;
 bool fail=false;
 struct File {
  std::vector<uint8_t>* data;
  bool fail;
  size_t offset=0;
  size_t size(){return data->size();}
  size_t read(uint8_t*out,size_t count){
   count=std::min(count,size()-offset);
   memcpy(out,data->data()+offset,count);offset+=count;return count;
  }
  size_t write(const uint8_t*in,size_t count){
   if(fail&&count>100)count/=2;
   data->insert(data->end(),in,in+count);return count;
  }
  operator bool()const{return data!=nullptr;}
  void flush(){}
  void close(){}
 };
 bool exists(const char*path){return files.count(path);}
 File open(const char*path,const char*mode){
  if(mode[0]=='r'&&!exists(path))return {nullptr,false};
  if(mode[0]=='w')files[path].clear();
  return {&files[path],fail};
 }
};
static Game g;
static FakeDisk disc;
static Storage<FakeDisk> db(disc);
static World w;
static void checkStorage(){
 g.sdOK=true;g.start(14);
 assert(db.commit(g,1720000000));assert(!g.saveReq);
 Save a=g.save;
 for(int j=0;j<320;j++)g.w.step();
 assert(db.commit(g,1720000001));
 Save b=g.save;
 assert(db.active==1);db.load(g,0);assert(memcmp(&g.save,&b,sizeof b)==0);
 disc.files["/GENESIS/world1B.sav"][48]^=255;
 db.load(g,0);assert(g.backup&&memcmp(&a,&g.save,sizeof a)==0);
 g.w.step();disc.fail=true;assert(!db.commit(g,0));disc.fail=false;
 db.load(g,0);assert(memcmp(&a,&g.save,sizeof a)==0);
 assert(db.commit(g,1720000000));db.load(g,1720003600);
 assert(g.page==RETURNING&&g.remaining==40);
 while(g.page==RETURNING)g.update(35);
 assert(g.w.year()==11&&g.page==SUMMARY);
 assert(away(1720000000,1720000010,false)==0&&away(1720040000,0,false)==0);
 assert(away(1720003600,1720000000,true)==0&&away(1730000000,1720000000,false)==1000);
 assert(db.commit(g,1720003600));
 g.opt.slot=1;db.load(g,0);assert(!g.loaded);
 g.start(6900);assert(db.commit(g,0));
 g.opt.slot=0;db.load(g,0);assert(g.w.year()==11&&g.w.seed==14);
 g.opt.slot=1;db.load(g,0);assert(g.w.seed==6900);
 puts("Storage: round-trip, slots, bit corruption, short write, elapsed time OK");
}
struct LCD {
 bool wide=false;
 int width(){return wide?240:135;}
 int count=0;
 void startWrite(){count=0;}
 void endWrite(){assert(count==135*240);}
 void pushImage(int x,int y,int w,int h,uint16_t*in){
  for(int j=0;j<h;j++)for(int i=0;i<w;i++){
   int u=wide?134-y-j:x+i,v=wide?x+i:y+j;
   assert(u>=0&&u<135&&v>=0&&v<240);assert(in[j*w+i]==g.pix[v][u]);count++;
  }
 }
};
static void checkWorld(){
 int seen[NEVENT]={},cities=0,realms=0;
 for(unsigned seed=1;seed<=32;seed++){
  w.init(seed);assert(w.valid()&&w.count()>=5);
  for(int i=0;i<4000;i++){
   uint32_t old=w.totalNotes;w.step();
   for(uint32_t n=0;n<w.totalNotes-old;n++)seen[w.history(n).type]++;
   if(i%50==0)assert(w.valid());
   cities=high(cities,w.count());realms=high(realms,w.realms());
  }
  assert(w.valid()&&w.wars&&w.disasters&&w.founded>6&&w.realms()>0);
 }
 assert(seen[WAR]&&seen[PACT]&&seen[REVOLT]&&seen[FLIGHT]&&seen[HAZARD]&&seen[WON]&&seen[FALL]);
 for(int a=0;a<NACTION;a++){
  w.init(12345);int x=w.city[0].x,y=w.city[0].y;
  if(a==SETTLE){bool ok=false;for(int u=0;u<N&&!ok;u++)for(int v=0;v<N;v++)if(!w.invoke(a,u,v)){ok=true;break;}assert(ok&&w.count()==7);}
  else{
   if(a==TRUCE)w.relate(0,1,-11);
   assert(!w.invoke(a,x,y));
   if(a==LEARN)assert(w.nation[0].era==1);
   if(a==TRUCE)assert(w.enemy(0)==-1);
   if(a==LAKE||a==METEOR)assert(w.city[0].pop==0);
  }
  assert(w.valid());
 }
 w.init(91);
 for(int j=0;j<2400;j++){
  int x=w.rnd(N),y=w.rnd(N);int a=w.rnd(NACTION);
  w.invoke(a,x,y);w.step();assert(w.valid());
 }
 printf("32 x 1000 years, 16 powers, 2400 interventions OK. Peak cities %d realms %d\n",cities,realms);
}
static void snap(const char*name){g.draw();shot(g,name);}
static void previews(){
 g.sdOK=true;g.opt={};g.start(11);g.feedback=0;g.anim=3550;
 g.save.clockMs=12000;g.w.tick=1;
 g.save.x=64;g.save.y=64;snap("01-map.ppm");
 g.focusOn(0);g.key('r');snap("02-region.ppm");
 // An in-game intervention sequence, no postprocessing of the screenshots.
 for(int i=0;i<3;i++){g.key('g');for(int j=0;j<6;j++)g.key('z');g.key('\n');g.key(' ');assert(g.w.nation[0].era==i+1);}
 g.key('r');g.feedback=0;g.fx=0;assert(g.save.zoom==2);
 snap("03-town.ppm");g.key('n');g.key('n');
 g.key('g');g.key('d');for(int i=0;i<3;i++)g.key('z');g.key('\n');g.key(' ');g.fx=g.feedback=0;
 snap("04-eruption.ppm");g.key('m');snap("05-kingdoms.ppm");g.key('m');
 g.key('h');snap("06-history.ppm");g.key('h');g.key('\n');snap("07-stats.ppm");g.key('\n');snap("08-people.ppm");
 g.key('\b');g.key('\b');g.key('g');snap("09-powers.ppm");g.key('d');snap("10-chaos.ppm");
 g.key('\b');g.key('\b');snap("11-title.ppm");g.key('\n');g.key('k');snap("12-help.ppm");g.key('\b');
 g.key('5');for(int j=0;j<1300;j++)g.update(50);
 g.focusOn(g.chosen());g.save.zoom=2;g.notice=0;g.feedback=0;
 snap("13-late.ppm");g.key('m');snap("14-politics.ppm");g.key('m');g.key('n');g.key('n');snap("15-day.ppm");
 g.key('\b');g.key('z');g.key('z');g.key('z');g.key('z');g.key('\n');snap("16-config.ppm");
 LCD driver;g.present(driver);driver.wide=true;g.present(driver);
 puts("16 screens and portrait/landscape transfer OK");
}
static void controls(){
 const char seq[]="adezqrxchggmk\b\n pnsib12345\t\bvy";
 g.start(445);
 for(int i=0;i<2500;i++){
  if(g.newReq){g.newReq=false;g.start(i+3);}
  g.key(seq[mix32(i)%(sizeof(seq)-1)]);g.update(33);g.draw();assert(g.save.valid());
 }
 g.start(555);while(g.w.count()>0){int i=g.chosen();g.w.lose(i,60000);}
 for(char c:"mr\b\bg\bh\b\n\b") {g.key(c);g.draw();}
 assert(g.w.valid());
 puts("2500 input transitions and empty world OK");
}
int main(){
 printf("World %zu Save %zu Game %zu\n",sizeof(World),sizeof(Save),sizeof(Game));
 checkStorage();checkWorld();controls();previews();
}
