#include <M5Cardputer.h>
#include <Preferences.h>
#include "GameLogic.h"
#include "Story.h"
#include "Art.h"
#include "Font.h"

M5Canvas cv(&M5Cardputer.Display);
Preferences prefs;
LS::Save sv;
bool prefOK=false,dirty=true;
int W=135,H=240,scene=0,hot=0,caseId=0,field=0,crewId=0,mapRow=0,archiveId=0,report=0;
enum Page {TITLE,BRIEF,SCENE,DETAIL,LEDGER,ROSTER,MAP,ARCHIVE,HELP,REPORT,RESET,ENDING}; Page page=TITLE;
uint16_t fg=0xffff,bg=0;
int lastArt=-1;
uint8_t pixels[ART_W*ART_H/8];

void save(){sv.scene=scene; if(prefOK)prefs.putBytes("state",&sv,sizeof(sv));}
void palette(){fg=sv.invert?0:0xffff;bg=sv.invert?0xffff:0;}
uint16_t cp(const char*&p){
 unsigned char a=(unsigned char)*p;if(!a)return 0;p++;
 if(a<0x80){if(a>='a'&&a<='z')a-=32;return a;}
 if((a&0xe0)==0xc0&&*p){uint16_t c=((a&0x1f)<<6)|((unsigned char)*p++&0x3f);if(c>=0x430&&c<=0x44f)c-=32;if(c==0x451)c=0x401;return c;}
 if((a&0xf0)==0xe0&&*p){p++;if(*p)p++;}
 return '?';
}
int idx(uint16_t c){if(c>=32&&c<=126)return c-32;if(c>=0x410&&c<0x430)return 95+c-0x410;if(c==0x401)return 127;return '?' - 32;}
void letter(uint16_t ch,int x,int y,int s,uint16_t color){
 int g=idx(ch);
 for(int r=0;r<9;r++){uint8_t b=pgm_read_byte(&glyphs[g][r]);for(int i=0;i<6;i++)if(b&(1<<(5-i))){if(s==1)cv.drawPixel(x+i,y+r,color);else cv.fillRect(x+i*s,y+r*s,s,s,color);}}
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
void footer(const char*a,const char*b=""){line(H-26);center(a,H-23,fg);if(*b)center(b,H-11,fg);}
void bar(const char* s,int y,bool active){if(active){cv.fillRect(4,y-2,W-8,12,fg);text(s,7,y,bg,1,20);}else text(s,7,y,fg,1,20);}
int b64(char c){if(c>='A'&&c<='Z')return c-'A';if(c>='a'&&c<='z')return c-'a'+26;if(c>='0'&&c<='9')return c-'0'+52;if(c=='+')return 62;if(c=='/')return 63;return -1;}
void loadArt(int id){
 if(lastArt==id)return;
 memset(pixels,0,sizeof(pixels));
 const char* p=artFrames[id];uint32_t val=0;int bits=-8;size_t out=0;
 for(;*p&&out<sizeof(pixels);p++){int t=b64(*p);if(t<0)continue;val=(val<<6)|t;bits+=6;if(bits>=0){pixels[out++]=uint8_t((val>>bits)&255);bits-=8;}}
 lastArt=id;
}
bool bitAt(int x,int y){return x>=0&&x<ART_W&&y>=0&&y<ART_H&&((pixels[y*(ART_W/8)+x/8]>>(7-x%8))&1);}
int ax(){return (W-ART_W)/2;}
void art(int id,int y){
 loadArt(id);cv.fillRect(ax(),y,ART_W,ART_H,bg);
 for(int j=0;j<ART_H;j++){int start=-1;for(int i=0;i<=ART_W;i++){bool p=i<ART_W&&bitAt(i,j);if(p&&start<0)start=i;if(!p&&start>=0){cv.drawFastHLine(ax()+start,y+j,i-start,fg);start=-1;}}}
}
void crop(int id,const Clue& c,int x,int y){
 loadArt(id);int sx=max(0,min(ART_W-58,int(c.x)-29)),sy=max(0,min(ART_H-36,int(c.y)-18));
 cv.drawRect(x-1,y-1,118,74,fg);
 for(int j=0;j<36;j++)for(int i=0;i<58;i++)cv.fillRect(x+2*i,y+2*j,2,2,bitAt(sx+i,sy+j)?fg:bg);
 int tx=x+2*(c.x-sx),ty=y+2*(c.y-sy);
 cv.drawLine(tx-5,ty,tx+5,ty,fg);cv.drawLine(tx,ty-5,tx,ty+5,fg);
}
void inspect(){LS::mark(sv,scene,hot);save();page=DETAIL;}
void selectScene(int n){scene=LS::cyc(n,0,LS::SCENES);hot=0;save();page=SCENE;}
void back(){if(page==TITLE)return;if(page==BRIEF||page==ENDING||page==RESET){page=TITLE;return;}if(page==REPORT){page=LEDGER;return;}page=SCENE;}
void openLedger(){if(scene<8)caseId=scene;field=0;page=LEDGER;}
void openMap(){mapRow=0;for(int i=0;i<10;i++)if(chronology[i]==scene)mapRow=i;page=MAP;}
void nextArchive(int d){for(int i=0;i<30;i++){archiveId=LS::cyc(archiveId,d,30);if(LS::seen(sv,archiveId/3,archiveId%3))return;}}
void openArchive(){archiveId=scene*3+hot;if(!LS::seen(sv,archiveId/3,archiveId%3))nextArchive(1);page=ARCHIVE;}

void title(){
 header("FREEZZZ // 07","V1");
 art(2,18);
 cv.fillRect(5,138,W-10,52,bg);line(137);center("LAST",140,fg,2);center("SIGNAL",161,fg,2);center("ПОЛЯРНАЯ СТАНЦИЯ",185,fg);
 char b[22];snprintf(b,sizeof(b),"УЛИКИ %02d/30",LS::clueCount(sv));center(b,200,fg);
 footer("ENTER ПРОДОЛЖИТЬ","H ПОМОЩЬ  N СБРОС");
}
void drawBrief(){
 header("ДЕЛО 07 / ВВЕДЕНИЕ");
 wrap("ПОЛЯРНАЯ СТАНЦИЯ МОЛЧИТ. ИЗ ВОСЬМИ СОТРУДНИКОВ НИКТО НЕ ВЫШЕЛ НА СВЯЗЬ. ТВОЙ ПРИБОР ЭХО ВОССТАНАВЛИВАЕТ ПОСЛЕДНИЕ МОМЕНТЫ. ОСМОТРИ 10 СЦЕН, УСТАНОВИ ИМЕНА И СУДЬБЫ ВОСЬМИ ФИГУР И НАЙДИ ВИНОВНИКА.",6,23,W-12,13,13,fg);
 footer("ENTER НАЧАТЬ","H УПРАВЛЕНИЕ");
}
void drawScene(){
 char b[24];snprintf(b,sizeof(b),"ЭХО %02d/10",scene+1);header(b,story[scene].time);art(scene,17);
 for(int i=0;i<3;i++){const auto& c=story[scene].c[i];int x=ax()+c.x,y=17+c.y;cv.fillCircle(x,y,5,bg);cv.drawCircle(x,y,5,fg);if(i==hot)cv.drawCircle(x,y,7,fg);char t[2]={char('1'+i),0};text(t,x-3,y-4,fg);}
 line(137);center(story[scene].title,140,fg);center(story[scene].tag,151,fg);
 for(int i=0;i<3;i++){char b[4];snprintf(b,sizeof(b),"%c%d",LS::seen(sv,scene,i)?'+':'-',i+1);if(i==hot)cv.fillRect(4,163+i*15,W-8,13,fg);
  uint16_t color=i==hot?bg:fg;text(b,7,165+i*15,color);text(story[scene].c[i].label,24,165+i*15,color,1,17);
 }
 footer("A/D ЭХО  E/Z УЛИКА","ENTER ОСМОТР  J ДЕЛО");
}
void drawDetail(){
 char b[48];snprintf(b,sizeof(b),"УЛИКА %d.%d",scene+1,hot+1);header(b,story[scene].time);
 crop(scene,story[scene].c[hot],(W-116)/2,20);
 center(story[scene].c[hot].label,98,fg);line(111);
 wrap(story[scene].c[hot].note,6,116,W-12,8,12,fg);
 footer("E/Z ДРУГАЯ УЛИКА","DEL НАЗАД  J ДЕЛО");
}
void drawRoster(){
 char b[16];snprintf(b,sizeof(b),"%d/8",crewId+1);header("ДОСЬЕ",b);
 // stylized identity badge drawn in the same 1-bit palette, no portrait spoilers.
 int cx=W/2;cv.drawRect(cx-26,21,52,48,fg);cv.drawCircle(cx,34,10,fg);cv.fillTriangle(cx-20,62,cx,38,cx+20,62,fg);
 char id[3]={char('0'+crewId+1),0};text(id,cx-3,56,bg);
 center(crew[crewId].name,75,fg);center(crew[crewId].role,88,fg);line(101);
 wrap(crew[crewId].bio,6,107,W-12,8,12,fg);
 footer("A/D СОТРУДНИК","DEL НАЗАД  J ДЕЛО");
}
const char* nameAt(int n){return n<0?"НЕИЗВЕСТНО":crew[n].name;}
const char* fateAt(int n){return n<0?"НЕИЗВЕСТНО":fates[n];}
void drawLedger(){
 char b[16];snprintf(b,sizeof(b),"%d/8",LS::filled(sv));header("ДЕЛО",b);
 center(story[caseId].tag,20,fg,2);center(story[caseId].title,43,fg);
 const char* labels[3]={"ИМЯ","ИСХОД","ВИНОВНИК"};
 const char* vals[3]={nameAt(sv.names[caseId]),fateAt(sv.fates[caseId]),nameAt(sv.culprit)};
 for(int i=0;i<3;i++){
  int y=59+i*39;bool active=i==field;
  cv.drawRect(4,y,W-8,35,fg);if(active)cv.fillRect(4,y,W-8,12,fg);
  text(labels[i],8,y+2,active?bg:fg);
  wrap(vals[i],8,y+15,W-16,2,10,fg);
 }
 char c[48];snprintf(c,sizeof(c),"УЛИКИ %02d/30  V СУД",LS::clueCount(sv));center(c,182,fg);
 center("A/D ФИГУРА E/Z ПОЛЕ",195,fg);
 footer("ENTER +  Q -  R ДОСЬЕ","V ПРОВЕРКА  DEL НАЗАД");
}
void drawMap(){
 header("ХРОНОЛОГИЯ");
 for(int i=0;i<10;i++){int j=chronology[i],y=20+i*18;bool active=i==mapRow;char b[64];snprintf(b,sizeof(b),"%s %s",story[j].time,story[j].title);if(active)cv.fillRect(3,y-2,W-6,15,fg);text(b,5,y,active?bg:fg,1,21);}
 footer("E/Z ВЫБОР ENTER ЭХО","R ДОСЬЕ  J ДЕЛО");
}
void drawArchive(){
 header("АРХИВ");
 if(!LS::clueCount(sv)){wrap("УЛИКИ ПОКА НЕ НАЙДЕНЫ. ОСМОТРИ СЦЕНЫ И СОБЕРИ СВИДЕТЕЛЬСТВА.",6,40,W-12,9,13,fg);}
 else {int s=archiveId/3,i=archiveId%3;char b[24];snprintf(b,sizeof(b),"ЭХО %02d / %02d",s+1,i+1);center(b,22,fg);center(story[s].title,35,fg);center(story[s].c[i].label,48,fg);line(62);wrap(story[s].c[i].note,6,69,W-12,11,12,fg);}
 footer("E/Z УЛИКИ","DEL НАЗАД  J ДЕЛО");
}
void drawHelp(){
 header("УПРАВЛЕНИЕ");
 const char* h[]={"A/D  СМЕНА ЭХО","E/Z  ВЫБОР УЛИКИ","ENTER  ОСМОТР","J  ДЕЛО / ВЕРСИИ","R  ДОСЬЕ","M  ХРОНОЛОГИЯ","K  АРХИВ УЛИК","V  ПРОВЕРКА","Q  НАЗАД В ВЫБОРЕ","C  ИНВЕРСИЯ","DEL / G0  НАЗАД","N  СБРОС В МЕНЮ"};
 for(int i=0;i<12;i++)text(h[i],6,22+i*15,fg,1,21);
 footer("ENTER НАЗАД","ВСЁ РАБОТАЕТ ОФЛАЙН");
}
void doAudit(){
 report=LS::score(sv);
 if(report>=0){if(sv.attempts<65535)sv.attempts++;if(report==9)sv.solved=1;save();}
 page=report==9?ENDING:REPORT;
}
void drawReport(){
 header("ОТЧЁТ");
 if(report==-1)wrap("ЗАПОЛНИ ВСЕ 8 ИМЁН И ИСХОДОВ, А ТАКЖЕ НАЗОВИ ВИНОВНИКА.",6,43,W-12,11,13,fg);
 else if(report==-2)wrap("ОДИН ЧЕЛОВЕК НЕ МОЖЕТ БЫТЬ ДВУМЯ ФИГУРАМИ. УБЕРИ ПОВТОРЫ В ДЕЛЕ.",6,43,W-12,11,13,fg);
 else {char b[8];snprintf(b,sizeof(b),"%d/9",report);center(b,31,fg,3);wrap("СОВПАЛО С ФАКТАМИ. ОТЧЁТ НЕ УКАЗЫВАЕТ, КАКИЕ ВЕРСИИ ОШИБОЧНЫ. СВЕРЬ УЛИКИ И ДОСЬЕ.",6,82,W-12,10,12,fg);}
 footer("ENTER / DEL К ДЕЛУ","R ДОСЬЕ  K АРХИВ");
}
void drawEnding(){
 header("ДЕЛО ЗАКРЫТО");center("9/9",25,fg,3);line(59);
 wrap("ОРЕН ВЕЙЛ СКРЫВАЛ ПРОПАЖУ ТОПЛИВА. ОН ОТКЛЮЧИЛ ЗАЩИТУ И БЕЖАЛ. РАССЛЕДОВАНИЕ ВОССТАНОВИЛО СУДЬБЫ ВСЕХ ВОСЬМИ. НИКА СПАСЛАСЬ. АРХИВ ПЕРЕДАН СПАСАТЕЛЯМ.",6,67,W-12,12,12,fg);
 char b[25];snprintf(b,sizeof(b),"ПОПЫТКИ %u",sv.attempts);center(b,202,fg);
 footer("ENTER В МЕНЮ","J ОТКРЫТЬ ДЕЛО");
}
void drawReset(){header("СБРОС ДЕЛА");wrap("УДАЛИТЬ НАЙДЕННЫЕ УЛИКИ И ВСЕ ВЕРСИИ? ЭТО НАЧНЁТ НОВОЕ РАССЛЕДОВАНИЕ.",6,45,W-12,11,14,fg);footer("ENTER УДАЛИТЬ","DEL ОТМЕНА");}
void draw(){palette();switch(page){case TITLE:title();break;case BRIEF:drawBrief();break;case SCENE:drawScene();break;case DETAIL:drawDetail();break;case LEDGER:drawLedger();break;case ROSTER:drawRoster();break;case MAP:drawMap();break;case ARCHIVE:drawArchive();break;case HELP:drawHelp();break;case REPORT:drawReport();break;case RESET:drawReset();break;case ENDING:drawEnding();break;}cv.pushSprite(0,0);}
void changeChoice(int d){if(field==0)sv.names[caseId]=LS::choice(sv.names[caseId],d);if(field==1)sv.fates[caseId]=LS::choice(sv.fates[caseId],d);if(field==2)sv.culprit=LS::choice(sv.culprit,d);sv.solved=0;save();}
void press(char c){
 dirty=true;
 if(c=='\b'){back();return;}
 if(page==RESET){if(c=='\n'){uint8_t inv=sv.invert;LS::reset(sv);sv.invert=inv;scene=hot=0;caseId=field=0;save();page=TITLE;}return;}
 if(c=='c'){sv.invert^=1;save();return;}
 if(c=='h'){page=HELP;return;}
 if(page==TITLE){if(c=='n'){page=RESET;return;}if(c=='\n'||c==' '){page=sv.solved?ENDING:(LS::clueCount(sv)==0&&LS::filled(sv)==0?BRIEF:SCENE);return;}}
 if(c=='j'){openLedger();return;}if(c=='r'){page=ROSTER;return;}if(c=='m'){openMap();return;}if(c=='k'){openArchive();return;}
 switch(page){
 case TITLE:break;
 case BRIEF:if(c=='\n'||c==' ')page=SCENE;break;
 case SCENE: if(c=='a')selectScene(scene-1);if(c=='d')selectScene(scene+1);if(c=='e')hot=LS::cyc(hot,-1,3);if(c=='z')hot=LS::cyc(hot,1,3);if(c=='\n'||c==' ')inspect();break;
 case DETAIL:if(c=='a')selectScene(scene-1);if(c=='d')selectScene(scene+1);if(c=='e'){hot=LS::cyc(hot,-1,3);inspect();}if(c=='z'){hot=LS::cyc(hot,1,3);inspect();}if(c=='\n'||c==' ')page=SCENE;break;
 case LEDGER:if(c=='a')caseId=LS::cyc(caseId,-1,8);if(c=='d')caseId=LS::cyc(caseId,1,8);if(c=='e')field=LS::cyc(field,-1,3);if(c=='z')field=LS::cyc(field,1,3);if(c=='\n'||c==' ')changeChoice(1);if(c=='q')changeChoice(-1);if(c=='v')doAudit();break;
 case ROSTER:if(c=='a'||c=='e')crewId=LS::cyc(crewId,-1,8);if(c=='d'||c=='z')crewId=LS::cyc(crewId,1,8);if(c=='\n')page=SCENE;break;
 case MAP:if(c=='a'||c=='e')mapRow=LS::cyc(mapRow,-1,10);if(c=='d'||c=='z')mapRow=LS::cyc(mapRow,1,10);if(c=='\n'||c==' ')selectScene(chronology[mapRow]);break;
 case ARCHIVE:if(c=='a'||c=='e')nextArchive(-1);if(c=='d'||c=='z')nextArchive(1);if(c=='\n'&&LS::clueCount(sv)){scene=archiveId/3;hot=archiveId%3;page=DETAIL;}break;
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
 W=M5Cardputer.Display.width();H=M5Cardputer.Display.height();
 cv.setColorDepth(16);
 if(W<128||H<236||!cv.createSprite(W,H)){M5Cardputer.Display.fillScreen(0);M5Cardputer.Display.print("LAST SIGNAL: DISPLAY ERROR");while(true)delay(100);}
 M5Cardputer.Display.setBrightness(160);
 LS::reset(sv);prefOK=prefs.begin("fz-lastsignal",false);
 if(prefOK&&prefs.getBytesLength("state")==sizeof(sv)){LS::Save p{};prefs.getBytes("state",&p,sizeof(p));if(LS::valid(p))sv=p;}
 scene=sv.scene;dirty=true;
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
