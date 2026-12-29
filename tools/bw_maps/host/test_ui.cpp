#include <cassert>
#include <cstdio>
#include "../../../firmware/FreezzzMaps/FreezzzMaps.ino"
void shot(const char*name){
 loop();auto&d=M5Cardputer.Display;assert(d.rot==0&&d.swap&&d.writes==0);
 for(int y=0;y<d.h;y++)for(int x=0;x<d.w;x++){
  int lx=d.w>d.h?134-y:x,ly=d.w>d.h?x:y;if(flip){lx=134-lx;ly=239-ly;}assert(cv.buf[ly][lx]<13);assert(d.buf[y*d.w+x]==RGB[cv.buf[ly][lx]]);
 }
 if(!name)return;FILE*f=fopen(name,"wb");assert(f);fprintf(f,"P6\n135 240\n255\n");for(int y=0;y<240;y++)for(int x=0;x<135;x++){auto c=RGB[cv.buf[y][x]];unsigned char rgb[3]={(unsigned char)(((c>>11)&31)*255/31),(unsigned char)(((c>>5)&63)*255/63),(unsigned char)((c&31)*255/31)};fwrite(rgb,1,3,f);}fclose(f);
}
int main(int argc,char**argv){
 assert(argc>=2);SD.root=argv[1];bool portrait=argc>2;M5Cardputer.Display.size(portrait?135:240,portrait?240:135);
 setup();assert(packOK&&screen==MAP);shot("map.ppm");
 press('f');assert(screen==SEARCH);for(char c:std::string("pforzheim"))press(c);shot("search.ppm");press('\n');assert(screen==RESULTS&&count>0);shot("results.ppm");press('1');assert(hasStart&&screen==MAP);shot("start.ppm");
 press('f');for(char c:std::string("stuttgart"))press(c);press('\n');assert(count>0);press('2');assert(hasFinish&&route.status==OK&&route.meters>30000&&route.meters<80000&&route.points>100);shot("route.ppm");
 printf("Real Pforzheim-Stuttgart route %u m, %u sec, %u points, %u labels\n",route.meters,route.seconds,route.points,route.visited);
 press('w');shot("zoom.ppm");press('v');shot(nullptr);press('l');shot("route-de.ppm");press('o');shot(nullptr);press('h');shot("help.ppm");press('\b');shot(nullptr);press('c');assert(!hasStart&&!hasFinish);shot(nullptr);
 printf("UI, search, real map tiles, route construction, zoom, languages and exact native orientation pass\n");
}
