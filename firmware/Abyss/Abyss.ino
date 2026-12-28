#include <M5Cardputer.h>
#include <Preferences.h>
#include "GameLogic.h"
#include "Story.h"
#include "Art.h"
#include "Font.h"
#include "MonoCanvas.h"

MonoCanvas cv;
bool displayFlip=false;
Preferences prefs;
static const char* const buildId="ABYSS R1.0";
LS::Save sv;
const Crew* crew=crewRU;
const Scene* story=storyRU;
const char** fates=fatesRU;
const char** events=eventsRU;
const char* tr(const char* ru,const char* de){return sv.lang?de:ru;}
void language(){crew=sv.lang?crewDE:crewRU;story=sv.lang?storyDE:storyRU;fates=sv.lang?fatesDE:fatesRU;events=sv.lang?eventsDE:eventsRU;}

bool prefOK=false,dirty=true;
int W=135,H=240,scene=0,hot=0,caseId=0,field=0,crewId=0,mapRow=0,archiveId=0,report=0,timeSlot=0;
uint16_t bright=0x073a;
enum Page {TITLE,BRIEF,SCENE,DETAIL,LEDGER,ROSTER,MAP,ARCHIVE,TIMELINE,LOCKED,HELP,REPORT,RESET,ENDING}; Page page=TITLE;
uint16_t fg=0xffff,bg=0;
int lastArt=-1;
uint8_t pixels[17*240];
int imageW=135,imageH=240,stride=17;

void save(){sv.scene=scene; if(prefOK)prefs.putBytes("state",&sv,sizeof(sv));}
void palette(){static const uint16_t colors[3]={0x073a,0x27ec,0xfe47};fg=0xffff;bg=0;bright=colors[sv.palette%3];}
uint16_t cp(const char*&p){
 unsigned char a=(unsigned char)*p;if(!a)return 0;p++;
 if(a<0x80){if(a>='a'&&a<='z')a-=32;return a;}
 if((a&0xe0)==0xc0&&*p){uint16_t c=((a&0x1f)<<6)|((unsigned char)*p++&0x3f);if(c>=0x430&&c<=0x44f)c-=32;if(c==0x451)c=0x401;if(c==0xe4)c=0xc4;if(c==0xf6)c=0xd6;if(c==0xfc)c=0xdc;return c;}
 if((a&0xf0)==0xe0&&*p){p++;if(*p)p++;}
 return '?';
}
int idx(uint16_t c){if(c>=32&&c<=126)return c-32;if(c>=0x410&&c<0x430)return 95+c-0x410;if(c==0x401)return 127;if(c==0xc4)return 128;if(c==0xd6)return 129;if(c==0xdc)return 130;return '?' - 32;}
void letter(uint16_t ch,int x,int y,int s,uint16_t color){
 int g=idx(ch);
 for(int r=0;r<11;r++){uint8_t b=pgm_read_byte(&glyphs[g][r]);for(int i=0;i<6;i++)if(b&(1<<(5-i))){if(s==1)cv.drawPixel(x+i,y+r,color);else cv.fillRect(x+i*s,y+r*s,s,s,color);}}
}
int chars(const char* a){int n=0;while(*a){cp(a);n++;}return n;}
void text(const char* a,int x,int y,uint16_t color,int scale=1,int limit=99){
 int n=0;while(*a&&n<limit){letter(cp(a),x+n*6*scale,y,scale,color);n++;}
}
void center(const char* a,int y,uint16_t color,int scale=1){
 int l=chars(a);while(scale>1&&l*6*scale>W-6)scale--;int n=min(l,(W-4)/(6*scale));text(a,(W-n*6*scale)/2,y,color,scale,n);
}
void wrap(const char* a,int x,int y,int width,int lines,int step=12,uint16_t color=0xffff){
 uint16_t buf[32];int maxc=min(31,width/6),n=0,row=0;const char* p=a;
 auto flush=[&](){if(row>=lines)return;for(int i=0;i<n;i++)letter(buf[i],x+i*6,y+row*step,1,color);row++;n=0;};
 while(*p&&row<lines){
  if(*p=='\n'){p++;flush();continue;}
  if(*p==' '){p++;continue;}
  uint16_t word[64];int k=0;
  while(*p&&*p!=' '&&*p!='\n'){uint16_t ch=cp(p);if(k<64)word[k++]=ch;}
  if(n>0&&n+1+k>maxc)flush();
  if(row>=lines)break;
  if(n>0&&n<maxc)buf[n++]=' ';
  for(int j=0;j<k&&row<lines;j++){if(n==maxc)flush();if(row<lines)buf[n++]=word[j];}
 }
 if(n&&row<lines)flush();
}
void line(int y){cv.drawFastHLine(3,y,W-6,fg);}
void header(const char* title,const char* right=""){
 cv.fillSprite(bg);int n=chars(right);text(title,4,2,fg,1,max(1,(W-8)/6-n-(n?1:0)));if(n)text(right,W-4-n*6,2,fg);line(14);
}
void footer(const char*a,const char*b=""){line(H-26);center(a,H-24,fg);if(*b)center(b,H-12,fg);}
void bar(const char* s,int y,bool active){if(active){cv.fillRect(4,y-2,W-8,12,fg);text(s,7,y,bg,1,20);}else text(s,7,y,fg,1,20);}
int b64(char c){if(c>='A'&&c<='Z')return c-'A';if(c>='a'&&c<='z')return c-'a'+26;if(c>='0'&&c<='9')return c-'0'+52;if(c=='+')return 62;if(c=='/')return 63;return -1;}
void loadPacked(int kind,int id){
 int key=kind*100+id;if(lastArt==key)return;
 memset(pixels,0,sizeof(pixels));
 const char* p=kind==0?artFrames[id]:kind==1?detailFrames[id]:profileFrames[id];
 imageW=kind==2?PROFILE_W:ART_W;imageH=kind==0?ART_H:kind==1?DETAIL_H:PROFILE_H;
 stride=(imageW+7)/8;size_t need=size_t(stride)*imageH;
 uint32_t val=0;int bits=-8;size_t out=0;
 for(;*p&&out<need;p++){int t=b64(*p);if(t<0)continue;val=(val<<6)|t;bits+=6;if(bits>=0){pixels[out++]=uint8_t((val>>bits)&255);bits-=8;}}
 lastArt=key;
}
bool bitAt(int x,int y){return x>=0&&x<imageW&&y>=0&&y<imageH&&((pixels[y*stride+x/8]>>(7-x%8))&1);}
void image(int kind,int id,int x,int y){
 loadPacked(kind,id);cv.fillRect(x,y,imageW,imageH,bg);
 for(int j=0;j<imageH;j++){int start=-1;for(int i=0;i<=imageW;i++){bool p=i<imageW&&bitAt(i,j);if(p&&start<0)start=i;if(!p&&start>=0){cv.drawFastHLine(x+start,y+j,i-start,fg);start=-1;}}}
}
void photo(int id){image(0,id,(W-ART_W)/2,0);}
void detailPhoto(int id,int y){image(1,id,(W-DETAIL_W)/2,y);}
void thumb(int id,int x,int y,int tw,int th){
 loadPacked(0,id);
 for(int j=0;j<th;j++)for(int i=0;i<tw;i++)cv.drawPixel(x+i,y+j,bitAt(i*imageW/tw,j*imageH/th)?fg:bg);
}
void overlay(const char* txt,int x,int y){
 int n=min(chars(txt),(W-4)/6);int ww=n*6;
 x=max(2,min(W-ww-2,x));cv.fillRect(x-2,y-1,ww+4,12,bg);text(txt,x,y,fg,1,n);
}
void middleOverlay(const char* txt,int y){overlay(txt,(W-min(chars(txt),(W-4)/6)*6)/2,y);}
void focus(int x,int y){
 // unobtrusive double-contrast viewfinder corner marks, not numbered dots
 x=max(9,min(W-10,x));y=max(19,min(H-26,y));
 for(int sx=-1;sx<=1;sx+=2)for(int sy=-1;sy<=1;sy+=2){
  int xx=x+sx*7,yy=y+sy*7;
  cv.drawLine(xx,yy,xx-sx*4,yy,bg);cv.drawLine(xx,yy,xx,yy-sy*4,bg);
  cv.drawLine(xx,yy+sy,xx-sx*4,yy+sy,fg);cv.drawLine(xx+sx,yy,xx+sx,yy-sy*4,fg);
 }
}
void bigWords(const char* v,int y){
 // Two lines of centered type for person and fate choices; use a larger size if it fits.
 if(chars(v)<=10){center(v,y,fg,2);return;}
 const char* p=strchr(v,' ');
 if(p&&size_t(p-v)<70){char first[72];memcpy(first,v,p-v);first[p-v]=0;
 if(chars(first)<=10&&chars(p+1)<=10){center(first,y,fg,2);center(p+1,y+23,fg,2);return;}}
 center(v,y+9,fg);
}
void inspect(){LS::mark(sv,scene,hot);save();page=DETAIL;}
void selectScene(int n){
 int total=LS::accessibleScenes(sv);
 if(n<0)n=total-1;
 if(n>=total){if(total<16){page=LOCKED;return;}n=0;}
 scene=n;hot=0;save();page=SCENE;
}
void back(){if(page==TITLE)return;if(page==BRIEF||page==ENDING||page==RESET){page=TITLE;return;}if(page==REPORT){page=LEDGER;return;}page=SCENE;}
void openLedger(){for(int i=0;i<LS::accessibleCases(sv);i++)if(caseScenes[i]==scene)caseId=i;caseId=min(caseId,LS::accessibleCases(sv)-1);field=0;page=LEDGER;}
int chronologicalAt(int row){int k=0;for(int i=0;i<16;i++)if(chronology[i]<LS::accessibleScenes(sv)){if(k++==row)return chronology[i];}return 0;}
void openMap(){mapRow=0;for(int i=0;i<LS::accessibleScenes(sv);i++)if(chronologicalAt(i)==scene)mapRow=i;page=MAP;}
void nextArchive(int d){int n=LS::accessibleScenes(sv)*3;for(int i=0;i<n;i++){archiveId=LS::cyc(archiveId,d,n);if(LS::seen(sv,archiveId/3,archiveId%3))return;}}
void openArchive(){archiveId=scene*3+hot;if(!LS::seen(sv,archiveId/3,archiveId%3))nextArchive(1);page=ARCHIVE;}
void compareScene(){if(scene==0)selectScene(1);else if(scene==1)selectScene(0);else if(scene==10)selectScene(11);else if(scene==11)selectScene(10);}
void drawLocked(){
 header(tr("НЕИЗВЕСТНЫЙ ОБЪЕКТ","UNBEKANNTES OBJEKT"));
 thumb(7,46,22,44,78);
 char b[20];snprintf(b,sizeof(b),"%d/12",min(12,LS::clueCount(sv)));center(b,106,fg,2);
 wrap(tr("ОТКРОЙ 12 УЛИК И ИЗУЧИ КОНВЕРТ В КАЮТЕ. ТАМ ПУТЬ К СКРЫТОМУ ОБЪЕКТУ.","FINDE 12 INDIZIEN UND ÖFFNE DEN UMSCHLAG IN DER KABINE. DORT IST DIE VERBORGENE ROUTE."),6,139,W-12,6,12,fg);
 middleOverlay(tr("DEL ВЕРНУТЬСЯ","DEL ZURÜCK"),225);
}
void title(){
 photo(6);
 cv.fillRect(0,0,W,16,bg);text(buildId,4,3,fg,1,16);text(sv.lang?"L:DE":"L:RU",W-28,3,fg);
 cv.fillRect(3,146,W-6,73,bg);
 center("LAST SIGNAL II",150,fg,1);center("ABYSS",166,fg,3);
 center("NEREUS-9 / 1989",205,fg);
 middleOverlay(tr("ENTER НАЧАТЬ","ENTER START"),225);
}
void drawBrief(){
 photo(0);
 cv.fillRect(0,112,W,H-112,bg);line(112);
 center("NEREUS-9 / 1989",116,fg);
 wrap(tr("ЛОДКУ НАШЛИ ПУСТОЙ. ЧАСЫ ЗАМЕРЛИ В 03:17. РАДИОГРАММА ОТ НЕИЗВЕСТНОГО. ВОССТАНОВИ СОБЫТИЯ.","BOOT LEER GEFUNDEN. UHREN STEHEN AUF 03:17. FUNK VON UNBEKANNT. REKONSTRUIERE DIE EREIGNISSE."),6,134,W-12,6,13,fg);
 middleOverlay(tr("ENTER  НАЧАТЬ","ENTER  START"),226);
}
void drawScene(){
 photo(scene);
 char b[20];snprintf(b,sizeof(b),"%02d/%02d",scene+1,LS::accessibleScenes(sv));overlay(story[scene].time,5,4);overlay(b,W-5-chars(b)*6,4);
 auto &c=story[scene].c[hot];focus(c.x+(W-135)/2,c.y);
 middleOverlay((scene==0||scene==1||scene==10||scene==11)?tr("ENTER ОСМОТР X ПАРА","ENTER ANSEHEN X PAAR"):tr("ENTER  ОСМОТР","ENTER  ANSEHEN"),225);
 // three tiny evidence pips beneath timestamp; filled dots have been recorded.
 for(int i=0;i<3;i++){int x=4+i*6;cv.fillRect(x-1,18,5,5,bg);if(LS::seen(sv,scene,i))cv.fillRect(x,19,3,3,fg);else cv.drawRect(x,19,3,3,fg);}
}
void drawDetail(){
 header(tr("УЛИКА","INDIZ"),story[scene].time);
 detailPhoto(scene*3+hot,15);
 cv.fillRect(0,127,W,H-127,bg);
 center(story[scene].c[hot].label,129,fg);line(142);
 wrap(story[scene].c[hot].note,6,146,W-12,7,12,fg);
 middleOverlay(tr("E/Z  УЛИКА   DEL","E/Z INDIZ  DEL"),225);
}
void drawRoster(){
 char b[16];snprintf(b,sizeof(b),"%d/%d",crewId+1,LS::accessibleCrew(sv));header(tr("ДОСЬЕ","AKTE"),b);
 image(2,crewId,(W-PROFILE_W)/2,17);
 bigWords(crew[crewId].name,110);
 center(crew[crewId].role,156,fg);line(168);
 wrap(crew[crewId].bio,6,171,W-12,4,12,fg);
 middleOverlay(tr("A/D ДОСЬЕ  DEL","A/D AKTE  DEL"),225);
}
const char* nameAt(int n){return n<0?tr("НЕИЗВЕСТНО","UNBEKANNT"):crew[n].name;}
const char* fateAt(int n){return n<0?tr("НЕИЗВЕСТНО","UNBEKANNT"):fates[n];}
void drawLedger(){
 char b[16];snprintf(b,sizeof(b),"%d/9",LS::filled(sv));header(story[caseScenes[caseId]].tag,b);
 detailPhoto(caseScenes[caseId]*3,15);
 cv.fillRect(0,127,W,H-127,bg);
 const char* labels[3]={tr("ИМЯ","NAME"),tr("ИСХОД","SCHICKSAL"),tr("КТО ПОСЛАЛ СИГНАЛ","WER FUNKTE ZULETZT")};
 const char* vals[3]={nameAt(sv.names[caseId]),fateAt(sv.fates[caseId]),nameAt(sv.culprit)};
 center(labels[field],130,fg);bigWords(vals[field],143);
 const char* steps[3]={tr("ИМЯ","NAME"),tr("ИСХОД","ENDE"),tr("СИГНАЛ","FUNK")};int xx[3]={8,49,89};
 for(int i=0;i<3;i++){text(steps[i],xx[i],192,fg);if(i==field)cv.drawFastHLine(xx[i],205,chars(steps[i])*6,fg);}
 line(214);center(tr("E/Z ПОЛЕ  ENTER +","E/Z FELD  ENTER +"),216,fg);
 center(tr("A/D ФИГУРА  T ПОРЯДОК","A/D PERSON T ABLAUF"),228,fg);
}
void drawTimeline(){
 char b[16];snprintf(b,sizeof(b),"%d/4",LS::timeFilled(sv));header(tr("ПОРЯДОК СОБЫТИЙ","EREIGNISFOLGE"),b);
 for(int i=0;i<4;i++){int y=24+i*45;char t[6];snprintf(t,sizeof(t),"%d.",i+1);text(t,6,y+5,fg);
  if(i==timeSlot){cv.drawRect(20,y,W-25,37,fg);cv.fillRect(20,y,W-25,12,fg);text(tr("ВЫБРАНО","AUSWAHL"),24,y+1,bg);}
  else text(tr("СОБЫТИЕ","EREIGNIS"),24,y+1,fg);
  wrap(sv.order[i]<0?tr("НЕИЗВЕСТНО","UNBEKANNT"):events[sv.order[i]],24,y+16,W-30,2,11,fg);
 }
 footer(tr("E/Z ПУНКТ ENTER +","E/Z WAHL ENTER +"),tr("Q МЕНЬШЕ V ПРОВЕРКА","Q ZURÜCK V TEST"));
}
void drawMap(){
 header(tr("ХРОНОЛОГИЯ","ZEITACHSE"));
 int start=(mapRow/5)*5;
 for(int k=0;k<5;k++){int i=start+k;if(i>=LS::accessibleScenes(sv))break;int j=chronologicalAt(i),y=18+k*39;bool active=i==mapRow;
  if(active)cv.fillRect(3,y,W-6,37,fg);
  thumb(j,5,y+1,19,34);
  uint16_t color=active?bg:fg;text(story[j].time,29,y+2,color);
  wrap(story[j].title,29,y+14,W-34,2,11,color);
 }
 footer(tr("E/Z ВЫБОР ENTER ЭХО","E/Z WAHL ENTER ECHO"),tr("R ДОСЬЕ  J ДЕЛО","R AKTE  J FALL"));
}
void drawArchive(){
 header(tr("АРХИВ","ARCHIV"));
 if(!LS::clueCount(sv)){wrap(tr("УЛИКИ ПОКА НЕ НАЙДЕНЫ. ОСМОТРИ СЦЕНЫ.","NOCH KEINE INDIZIEN. UNTERSUCHE DIE SZENEN."),6,40,W-12,9,13,fg);}
 else {int s=archiveId/3,i=archiveId%3;detailPhoto(archiveId,15);cv.fillRect(0,127,W,H-127,bg);center(story[s].c[i].label,129,fg);line(142);wrap(story[s].c[i].note,6,146,W-12,7,12,fg);}
 middleOverlay(tr("E/Z УЛИКИ   DEL","E/Z INDIZIEN  DEL"),225);
}
void drawHelp(){
 header(tr("УПРАВЛЕНИЕ","STEUERUNG"));
 const char* h[]={tr("L РУССКИЙ / DE","L DEUTSCH / RU"),tr("A/D СМЕНА ЭХО","A/D ECHO WECHSELN"),tr("E/Z ВЫБОР УЛИКИ","E/Z INDIZ WÄHLEN"),tr("ENTER ОСМОТР / +","ENTER ANSEHEN / +"),tr("J ДЕЛО  R ДОСЬЕ","J FALL  R AKTEN"),tr("M ХРОНОЛОГИЯ","M ZEITACHSE"),tr("K АРХИВ УЛИК","K INDIZIEN"),tr("T ПОРЯДОК СОБЫТИЙ","T EREIGNISFOLGE"),tr("X СРАВНИТЬ КАДРЫ","X ECHO-PAAR"),tr("V ПРОВЕРКА  Q -","V PRÜFEN  Q -"),tr("C ЦВЕТ  O РАЗВОРОТ","C FARBE  O BILD 180"),tr("DEL / G0 НАЗАД","DEL / G0 ZURÜCK"),tr("N СБРОС В МЕНЮ","N NEUSTART IM MENÜ")};
 for(int i=0;i<13;i++)text(h[i],6,20+i*14,fg,1,21);
 footer(tr("ENTER НАЗАД","ENTER ZURÜCK"),tr("ВСЁ РАБОТАЕТ ОФЛАЙН","ALLES OFFLINE"));
}
void doAudit(){
 report=LS::score(sv);
 if(report>=0){if(sv.attempts<65535)sv.attempts++;if(report==LS::MAX_SCORE)sv.solved=1;save();}
 page=report==LS::MAX_SCORE?ENDING:REPORT;
}
void drawReport(){
 header(tr("ОТЧЁТ","BERICHT"));
 if(report==-1)wrap(tr("НУЖНЫ 9 ИМЁН И ИСХОДОВ, АВТОР СИГНАЛА И 4 СОБЫТИЯ В ПОРЯДКЕ T. НАЙДИ СКРЫТЫЙ ОБЪЕКТ.","9 NAMEN UND SCHICKSALE, FUNKER UND 4 EREIGNISSE IN T. FINDE DAS VERBORGENE OBJEKT."),6,43,W-12,11,13,fg);
 else if(report==-2)wrap(tr("ОДИН ЧЕЛОВЕК НЕ МОЖЕТ БЫТЬ ДВУМЯ ФИГУРАМИ. УБЕРИ ПОВТОРЫ В ДЕЛЕ.","EINE PERSON DARF NICHT ZWEIMAL VORKOMMEN. ENTFERNE DOPPELTE NAMEN."),6,43,W-12,11,13,fg);
 else if(report==-3)wrap(tr("В ПОРЯДКЕ T СОБЫТИЯ НЕ ДОЛЖНЫ ПОВТОРЯТЬСЯ.","IN T DÜRFEN EREIGNISSE NICHT DOPPELT VORKOMMEN."),6,43,W-12,11,13,fg);
 else {char b[12];snprintf(b,sizeof(b),"%d/14",report);center(b,31,fg,3);wrap(tr("СОВПАЛО С ФАКТАМИ. ОТЧЁТ НЕ УКАЗЫВАЕТ, КАКИЕ ВЕРСИИ ОШИБОЧНЫ. СВЕРЬ УЛИКИ И ПОРЯДОК.","PASSEND ZU DEN FAKTEN. DER BERICHT ZEIGT KEINE EINZELFEHLER. PRÜFE INDIZIEN UND FOLGE."),6,82,W-12,10,12,fg);}
 footer(tr("ENTER / DEL К ДЕЛУ","ENTER / DEL FALL"),tr("T ПОРЯДОК K АРХИВ","T ABLAUF K ARCHIV"));
}
void drawEnding(){
 header(tr("ДЕЛО ЗАКРЫТО","FALL GELÖST"));center("14/14",25,fg,3);line(59);
 wrap(tr("NEREUS-9 ОСТАЛАСЬ ПУСТОЙ ПОСЛЕ ПЕРЕХОДА НА LANTERN. СИГНАЛ 03:17 ПЕРЕДАЛ ЭЛИАС НОРД. СКРЫТАЯ СТАНЦИЯ РАСКРЫТА. СУДЬБЫ ВСЕХ ДЕВЯТИ УСТАНОВЛЕНЫ.","NEREUS-9 WAR NACH DEM TRANSFER NACH LANTERN LEER. DEN FUNK UM 03:17 SENDETE ELIAS NORD. STATION ENTTARNT. ALLE NEUN SCHICKSALE SIND GEKLÄRT."),6,67,W-12,11,12,fg);
 char b[25];snprintf(b,sizeof(b),tr("ПОПЫТКИ %u","VERSUCHE %u"),sv.attempts);center(b,202,fg);
 footer(tr("ENTER В МЕНЮ","ENTER MENÜ"),tr("J ОТКРЫТЬ ДЕЛО","J FALL ÖFFNEN"));
}
void drawReset(){header(tr("СБРОС ДЕЛА","FALL ZURÜCKSETZEN"));wrap(tr("УДАЛИТЬ НАЙДЕННЫЕ УЛИКИ И ВСЕ ВЕРСИИ? ЭТО НАЧНЁТ НОВОЕ РАССЛЕДОВАНИЕ.","ALLE INDIZIEN UND THESEN LÖSCHEN? DIES STARTET EINE NEUE ERMITTLUNG."),6,45,W-12,11,14,fg);footer(tr("ENTER УДАЛИТЬ","ENTER LÖSCHEN"),tr("DEL ОТМЕНА","DEL ABBRUCH"));}
void draw(){palette();switch(page){case TITLE:title();break;case BRIEF:drawBrief();break;case SCENE:drawScene();break;case DETAIL:drawDetail();break;case LEDGER:drawLedger();break;case ROSTER:drawRoster();break;case MAP:drawMap();break;case ARCHIVE:drawArchive();break;case TIMELINE:drawTimeline();break;case LOCKED:drawLocked();break;case HELP:drawHelp();break;case REPORT:drawReport();break;case RESET:drawReset();break;case ENDING:drawEnding();break;}cv.present(M5Cardputer.Display,displayFlip,bright);}
void changeChoice(int d){if(field==0)sv.names[caseId]=LS::choice(sv.names[caseId],d,LS::accessibleCrew(sv));if(field==1)sv.fates[caseId]=LS::choice(sv.fates[caseId],d,9);if(field==2)sv.culprit=LS::choice(sv.culprit,d,LS::accessibleCrew(sv));sv.solved=0;save();}
void press(char c){
 dirty=true;
 if(c=='\b'){back();return;}
 if(page==RESET){if(c=='\n'){uint8_t pal=sv.palette,lang=sv.lang;LS::reset(sv);sv.palette=pal;sv.lang=lang;language();scene=hot=0;caseId=field=0;save();page=TITLE;}return;}
 if(c=='o'){displayFlip=!displayFlip;return;}if(c=='c'){sv.palette=(sv.palette+1)%3;save();return;}if(c=='l'){sv.lang^=1;language();save();return;}
 if(c=='h'){page=HELP;return;}
 if(page==TITLE){if(c=='n'){page=RESET;return;}if(c=='\n'||c==' '){page=sv.solved?ENDING:(LS::clueCount(sv)==0&&LS::filled(sv)==0?BRIEF:SCENE);return;}}
 if(c=='t'){page=TIMELINE;return;}if(c=='x'&&(page==SCENE||page==DETAIL)){compareScene();return;}if(c=='j'){openLedger();return;}if(c=='r'){crewId=min(crewId,LS::accessibleCrew(sv)-1);page=ROSTER;return;}if(c=='m'){openMap();return;}if(c=='k'){openArchive();return;}
 switch(page){
 case TITLE:break;
 case BRIEF:if(c=='\n'||c==' ')page=SCENE;break;
 case SCENE: if(c=='a')selectScene(scene-1);if(c=='d')selectScene(scene+1);if(c=='e')hot=LS::cyc(hot,-1,3);if(c=='z')hot=LS::cyc(hot,1,3);if(c=='\n'||c==' ')inspect();break;
 case DETAIL:if(c=='a')selectScene(scene-1);if(c=='d')selectScene(scene+1);if(c=='e'){hot=LS::cyc(hot,-1,3);inspect();}if(c=='z'){hot=LS::cyc(hot,1,3);inspect();}if(c=='\n'||c==' ')page=SCENE;break;
 case LEDGER:if(c=='a')caseId=LS::cyc(caseId,-1,LS::accessibleCases(sv));if(c=='d')caseId=LS::cyc(caseId,1,LS::accessibleCases(sv));if(c=='e')field=LS::cyc(field,-1,3);if(c=='z')field=LS::cyc(field,1,3);if(c=='\n'||c==' ')changeChoice(1);if(c=='q')changeChoice(-1);if(c=='v')doAudit();break;
 case ROSTER:if(c=='a'||c=='e')crewId=LS::cyc(crewId,-1,LS::accessibleCrew(sv));if(c=='d'||c=='z')crewId=LS::cyc(crewId,1,LS::accessibleCrew(sv));if(c=='\n')page=SCENE;break;
 case MAP:if(c=='a'||c=='e')mapRow=LS::cyc(mapRow,-1,LS::accessibleScenes(sv));if(c=='d'||c=='z')mapRow=LS::cyc(mapRow,1,LS::accessibleScenes(sv));if(c=='\n'||c==' ')selectScene(chronologicalAt(mapRow));break;
 case ARCHIVE:if(c=='a'||c=='e')nextArchive(-1);if(c=='d'||c=='z')nextArchive(1);if(c=='\n'&&LS::clueCount(sv)){scene=archiveId/3;hot=archiveId%3;page=DETAIL;}break;
 case TIMELINE:if(c=='a'||c=='e')timeSlot=LS::cyc(timeSlot,-1,4);if(c=='d'||c=='z')timeSlot=LS::cyc(timeSlot,1,4);if(c=='\n'||c==' '||c=='q'){sv.order[timeSlot]=LS::choice(sv.order[timeSlot],c=='q'?-1:1,4);sv.solved=0;save();}if(c=='v')doAudit();break;
 case LOCKED:if(c=='\n'||c==' ')page=SCENE;break;
 case HELP:if(c=='\n'||c==' ')page=SCENE;break;
 case REPORT:if(c=='\n'||c==' ')page=LEDGER;break;
 case ENDING:if(c=='\n'||c==' ')page=TITLE;break;
 case RESET:break;
 }
}
void setup(){
 auto cfg=M5.config();cfg.internal_imu=false;cfg.internal_spk=false;cfg.internal_mic=false;
 M5Cardputer.begin(cfg,true);
 M5Cardputer.Display.setRotation(0);
 W=MonoCanvas::WIDTH;H=MonoCanvas::HEIGHT;
 // Always compose at 135x240. Native orientation detected during presentation.
 // No allocation: static one-bit framebuffer and 240-pixel transfer buffer.
 M5Cardputer.Display.setBrightness(160);
 M5Cardputer.Display.setSwapBytes(true);
 LS::reset(sv);prefOK=prefs.begin("fz-abyss",false);
 if(prefOK&&prefs.getBytesLength("state")==sizeof(sv)){LS::Save p{};prefs.getBytes("state",&p,sizeof(p));if(LS::valid(p))sv=p;}
 scene=sv.scene;language();dirty=true;
}
void loop(){
 M5Cardputer.update();
 if(M5Cardputer.BtnA.wasPressed())press('\b');
 if(M5Cardputer.Keyboard.isChange()&&M5Cardputer.Keyboard.isPressed()){
  auto k=M5Cardputer.Keyboard.keysState();
  if(k.del)press('\b');else if(k.enter)press('\n');else if(k.space)press(' ');
  else for(char c:k.word){if(c>='A'&&c<='Z')c+=32;press(c);break;}
 }
 if(dirty){dirty=false;draw();}
 delay(12);
}
