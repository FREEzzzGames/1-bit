#include <cassert>
#include <cstdio>
#include "../../firmware/Abyss/Abyss.ino"
void checkNative(){
 auto &d=M5Cardputer.Display;assert(d.rot==0&&d.writes==0&&d.swap);
 bool landscape=d.w>d.h;
 for(int y=0;y<d.h;y++)for(int x=0;x<d.w;x++){
  int lx=landscape?134-y:x,ly=landscape?x:y;
  if(displayFlip){lx=134-lx;ly=239-ly;}
  assert(d.buf[y*d.w+x]==(cv.pixelBit(lx,ly)?bright:0));
 }
}
void shot(const char* name){
 cv.oob=0;draw();assert(cv.oob==0);checkNative();
 if(name){FILE*f=fopen(name,"wb");assert(f);fprintf(f,"P6\n135 240\n255\n");for(int y=0;y<240;y++)for(int x=0;x<135;x++){bool v=cv.pixelBit(x,y);unsigned char rgb[3]={(unsigned char)(v?((bright>>11)&31)*255/31:0),(unsigned char)(v?((bright>>5)&63)*255/63:0),(unsigned char)(v?(bright&31)*255/31:0)};fwrite(rgb,1,3,f);}fclose(f);}
}
int main(int argc,char** argv){
 bool portrait=argc>1&&strcmp(argv[1],"portrait")==0;M5Cardputer.Display.size(portrait?135:240,portrait?240:135);
 setup();assert(page==TITLE);shot("title.ppm");
 assert(LS::accessibleScenes(sv)==8&&LS::accessibleCrew(sv)==8);
 press('\n');assert(page==BRIEF);shot("brief.ppm");press('\n');assert(page==SCENE);shot("scene.ppm");
 press('x');assert(scene==1);press('x');assert(scene==0);
 selectScene(8);assert(page==LOCKED);shot("locked.ppm");back();
 for(int i=0;i<8;i++){selectScene(i);shot(nullptr);for(int j=0;j<3;j++){hot=j;inspect();assert(LS::seen(sv,i,j));shot(i==0&&j==0?"detail.ppm":nullptr);}}
 assert(LS::base(sv)&&LS::accessibleScenes(sv)==16&&LS::accessibleCrew(sv)==8);
 selectScene(8);assert(page==SCENE);shot("base.ppm");
 for(int i=8;i<16;i++){selectScene(i);shot(nullptr);for(int j=0;j<3;j++){hot=j;inspect();assert(LS::seen(sv,i,j));shot(nullptr);}}
 assert(LS::clueCount(sv)==48&&LS::extra(sv)&&LS::accessibleCrew(sv)==9);
 openMap();shot("map.ppm");openArchive();shot("archive.ppm");page=ROSTER;crewId=8;shot("roster.ppm");
 openLedger();assert(LS::score(sv)==-1);doAudit();assert(report==-1);shot("report.ppm");
 for(int i=0;i<9;i++){caseId=i;field=0;for(int n=-1;n<LS::correctNames[i];n++)changeChoice(1);field=1;for(int f=-1;f<LS::correctFates[i];f++)changeChoice(1);}
 field=2;for(int i=-1;i<LS::correctCulprit;i++)changeChoice(1);
 assert(LS::filled(sv)==9&&LS::score(sv)==-1);
 press('t');assert(page==TIMELINE);for(int i=0;i<4;i++){timeSlot=i;for(int j=-1;j<LS::correctOrder[i];j++)press('\n');}shot("timeline.ppm");
 assert(LS::score(sv)==14);
 page=LEDGER;shot("ledger.ppm");doAudit();assert(page==ENDING&&sv.solved);shot("ending.ppm");
 // Both languages and the three exact RGB565 palettes remain bitonal.
 press('l');assert(sv.lang==1);shot("ending-de.ppm");
 for(int i=0;i<16;i++){selectScene(i);shot(i==0?"scene-de.ppm":nullptr);for(int j=0;j<3;j++){hot=j;inspect();shot(i==0&&j==0?"detail-de.ppm":nullptr);}}
 for(int i=0;i<3;i++){press('c');shot(i==0?"green.ppm":i==1?"amber.ppm":nullptr);}
 openMap();shot("map-de.ppm");openLedger();shot("ledger-de.ppm");page=ROSTER;shot("roster-de.ppm");page=HELP;shot("help-de.ppm");
 LS::Save reloaded{};prefs.getBytes("state",&reloaded,sizeof(reloaded));assert(LS::valid(reloaded)&&reloaded.solved&&LS::score(reloaded)==14&&reloaded.lang==1);
 sv.names[0]=sv.names[1];assert(LS::score(sv)==-2);sv.names[0]=LS::correctNames[0];
 sv.order[0]=sv.order[1];assert(LS::score(sv)==-3);sv.order[0]=LS::correctOrder[0];sv.fates[0]=7;assert(LS::score(sv)==13);sv.fates[0]=LS::correctFates[0];
 page=TITLE;press('o');assert(displayFlip);shot(nullptr);press('o');shot(nullptr);press('n');assert(page==RESET);press('\n');assert(LS::clueCount(sv)==0&&LS::filled(sv)==0&&page==TITLE&&sv.lang==1);
 printf("Native %dx%d rotation 0 exact RGB565 palette output PASS\n",M5Cardputer.Display.width(),M5Cardputer.Display.height());
 printf("16 scenes, 48 clues, hidden base, extra dossier, 9 pair deductions and 4 ordered events, sender, both languages, save/reset PASS\n");
}
