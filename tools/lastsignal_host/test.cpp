#include <cassert>
#include <cstdio>
#include "../../firmware/LastSignal/LastSignal.ino"
void checkNative(){
 auto &d=M5Cardputer.Display;assert(d.rot==0&&d.writes==0);
 bool landscape=d.w>d.h;
 for(int y=0;y<d.h;y++)for(int x=0;x<d.w;x++){
  int lx=landscape?134-y:x,ly=landscape?x:y;
  if(displayFlip){lx=134-lx;ly=239-ly;}
  assert(d.buf[y*d.w+x]==(cv.pixelBit(lx,ly)?0xffff:0));
 }
}
void shot(const char* name){
 cv.oob=0;draw();assert(cv.oob==0);checkNative();
 if(name){FILE*f=fopen(name,"wb");assert(f);fprintf(f,"P6\n135 240\n255\n");for(int y=0;y<240;y++)for(int x=0;x<135;x++){unsigned char v=cv.pixelBit(x,y)?255:0;unsigned char rgb[3]={v,v,v};fwrite(rgb,1,3,f);}fclose(f);}
}
int main(int argc,char** argv){
 bool portrait=argc>1&&strcmp(argv[1],"portrait")==0;M5Cardputer.Display.size(portrait?135:240,portrait?240:135);
 setup();assert(page==TITLE);shot("title.ppm");
 press('\n');assert(page==BRIEF);shot("brief.ppm");press('\n');assert(page==SCENE);shot("scene.ppm");
 for(int i=0;i<10;i++){selectScene(i);shot(nullptr);for(int j=0;j<3;j++){hot=j;inspect();assert(LS::seen(sv,i,j));shot(i==0&&j==0?"detail.ppm":nullptr);}}
 assert(LS::clueCount(sv)==30);
 openArchive();shot("archive.ppm");openMap();shot("map.ppm");page=ROSTER;shot("roster.ppm");page=HELP;shot("help.ppm");
 openLedger();assert(LS::score(sv)==-1);doAudit();assert(report==-1);shot("report.ppm");
 for(int i=0;i<8;i++){caseId=i;field=0;for(int n=-1;n<LS::correctNames[i];n++)changeChoice(1);field=1;for(int f=-1;f<LS::correctFates[i];f++)changeChoice(1);}
 field=2;for(int i=-1;i<LS::correctCulprit;i++)changeChoice(1);
 assert(LS::filled(sv)==8&&LS::score(sv)==9);
 page=LEDGER;shot("ledger.ppm");doAudit();assert(page==ENDING&&sv.solved);shot("ending.ppm");
 press('l');assert(sv.lang==1);shot("ending-de.ppm");for(int i=0;i<10;i++){selectScene(i);shot(i==0?"scene-de.ppm":nullptr);for(int j=0;j<3;j++){hot=j;inspect();shot(i==0&&j==0?"detail-de.ppm":nullptr);}} openMap();shot("map-de.ppm");openLedger();shot("ledger-de.ppm");page=ROSTER;shot("roster-de.ppm");page=HELP;shot("help-de.ppm");LS::Save reloaded{};prefs.getBytes("state",&reloaded,sizeof(reloaded));assert(LS::valid(reloaded)&&reloaded.solved&&LS::score(reloaded)==9&&reloaded.lang==1);
 sv.names[0]=sv.names[1];assert(LS::score(sv)==-2);sv.names[0]=LS::correctNames[0];
 sv.fates[0]=7;assert(LS::score(sv)==8);sv.fates[0]=LS::correctFates[0];
 page=TITLE;press('o');assert(displayFlip);shot(nullptr);press('o');assert(!displayFlip);shot(nullptr);press('n');assert(page==RESET);press('\n');assert(LS::clueCount(sv)==0&&LS::filled(sv)==0);assert(page==TITLE&&sv.lang==1);
 printf("Native %dx%d, rotation 0, static bit buffer, exact pixel orientation PASS\n",M5Cardputer.Display.width(),M5Cardputer.Display.height());
 printf("All 10 scenes, 30 clues, 8 deductions, notes, map, reset, persistence, complete and error endings, frame bounds PASS\n");
}
