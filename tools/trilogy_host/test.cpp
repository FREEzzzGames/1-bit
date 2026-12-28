#include <cassert>
#include <cstdio>
#include "../../firmware/Trilogy/Trilogy.ino"
void shot(const char* name=nullptr){
 canvas.oob=0;render();assert(canvas.oob==0);auto& d=M5Cardputer.Display;assert(d.rot==0&&d.writes==0&&d.swap);
 for(int y=0;y<d.h;y++)for(int x=0;x<d.w;x++){
  int lx=d.w>d.h?134-y:x,ly=d.w>d.h?x:y;
  if(settings.flip){lx=134-lx;ly=239-ly;}
  assert(d.buf[y*d.w+x]==(canvas.pixelBit(lx,ly)?themeColor():0));
 }
 if(name){FILE*f=fopen(name,"wb");assert(f);fprintf(f,"P6\n135 240\n255\n");uint16_t bright=themeColor();for(int y=0;y<240;y++)for(int x=0;x<135;x++){bool v=canvas.pixelBit(x,y);unsigned char rgb[3]={(unsigned char)(v?((bright>>11)&31)*255/31:0),(unsigned char)(v?((bright>>5)&63)*255/63:0),(unsigned char)(v?(bright&31)*255/31:0)};fwrite(rgb,1,3,f);}fclose(f);}
}
#define RUN_CHAPTER(NS, I, NUM, SCORE) do { \
 startEpisode(I);shot();dispatch('\n');shot();dispatch('\n');shot(); \
 for(int s=0;s<NUM;s++){NS::selectScene(s);shot();for(int c=0;c<3;c++){NS::hot=c;NS::inspect();assert(NS::LS::seen(NS::sv,s,c));shot();}} \
 NS::openLedger();shot(); \
 for(int i=0;i<NS::LS::CASES;i++){NS::caseId=i;NS::field=0;for(int n=-1;n<NS::LS::correctNames[i];n++)NS::changeChoice(1);NS::field=1;for(int n=-1;n<NS::LS::correctFates[i];n++)NS::changeChoice(1);} \
 NS::field=2;for(int n=-1;n<NS::LS::correctCulprit;n++)NS::changeChoice(1); \
 assert(NS::LS::clueCount(NS::sv)==NUM*3); \
 NS::openMap();shot();NS::openArchive();shot();NS::page=NS::ROSTER;shot();NS::page=NS::HELP;shot(); \
 } while(0)
int main(int argc,char** argv){
 bool portrait=argc>1&&strcmp(argv[1],"portrait")==0;M5Cardputer.Display.size(portrait?135:240,portrait?240:135);
 setup();assert(shell==HUB);shot("hub.ppm");
 dispatch('s');assert(shell==OPTIONS);shot("settings.ppm");dispatch('l');assert(settings.lang==1);shot();dispatch('c');shot();dispatch('o');shot();dispatch('o');dispatch('l');dispatch('c');dispatch('c');shot();dispatch('\b');assert(shell==HUB);
 RUN_CHAPTER(Polar,0,10,9);
 assert(Polar::LS::score(Polar::sv)==9);Polar::doAudit();shot("ending-polar.ppm");assert(Polar::sv.solved);dispatch('u');assert(shell==HUB&&isSolved(0)&&clueCount(1)==0);
 RUN_CHAPTER(Abyss,1,16,14);
 for(int i=0;i<4;i++){Abyss::timeSlot=i;for(int n=-1;n<Abyss::LS::correctOrder[i];n++){Abyss::page=Abyss::TIMELINE;Abyss::press('\n');}}shot();assert(Abyss::LS::score(Abyss::sv)==14);Abyss::doAudit();shot("ending-abyss.ppm");dispatch('u');assert(isSolved(0)&&isSolved(1)&&clueCount(2)==0);
 RUN_CHAPTER(Metro,2,16,14);
 for(int i=0;i<4;i++){Metro::timeSlot=i;for(int n=-1;n<Metro::LS::correctOrder[i];n++){Metro::page=Metro::TIMELINE;Metro::press('\n');}}shot();assert(Metro::LS::score(Metro::sv)==14);Metro::doAudit();shot("ending-metro.ppm");
 dispatch('l');shot();assert(settings.lang==1&&Polar::sv.lang==1&&Abyss::sv.lang==1&&Metro::sv.lang==1);
 // A second pass through every photograph and close-up in German, including all palettes.
 startEpisode(0);for(int i=0;i<10;i++){Polar::selectScene(i);shot();for(int j=0;j<3;j++){Polar::hot=j;Polar::inspect();shot();}}
 startEpisode(1);for(int i=0;i<16;i++){Abyss::selectScene(i);shot();for(int j=0;j<3;j++){Abyss::hot=j;Abyss::inspect();shot();}}
 startEpisode(2);for(int i=0;i<16;i++){Metro::selectScene(i);shot(i==0?"metro-scene-de.ppm":nullptr);for(int j=0;j<3;j++){Metro::hot=j;Metro::inspect();shot(i==0&&j==0?"metro-detail-de.ppm":nullptr);}}
 for(int i=0;i<4;i++){dispatch('c');shot();}
 for(int i=0;i<3;i++){startEpisode(i);shot();dispatch('u');shot();}
 dispatch('s');optionSelection=2;alterOption(1);shot();dispatch('\b');shot("hub-invert.ppm");alterOption(1);
 dispatch('u');shot("hub-solved.ppm");
 setup();assert(isSolved(0)&&isSolved(1)&&isSolved(2)&&settings.lang==1);shot("hub-reloaded.ppm");
 startEpisode(2);dispatch('n');dispatch('\n');assert(clueCount(2)==0&&isSolved(0)&&isSolved(1));dispatch('u');shot();
 printf("42 photos, 126 clues, 26 dossiers, 3 independent cases, all solved and reset isolated. Global UI and strict RGB565 bitonal mapping %dx%d pass.\n",M5Cardputer.Display.width(),M5Cardputer.Display.height());
}
