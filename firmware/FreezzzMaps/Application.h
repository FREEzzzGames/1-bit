#pragma once
#include <M5Cardputer.h>
#include <SPI.h>
#include <SD.h>
#include <Preferences.h>
#include "MapView.h"
using namespace BW;
static const char* const DIR="/FREEzzzMaps";
static const char* const TEMP="/FREEzzzMaps/active-route.tmp";
struct SDIO {
 File files[FILE_COUNT]; uint32_t lengths[FILE_COUNT]{};
 struct Cache{uint32_t pos=NONE,n=0;uint8_t data[1024];} cache[FILE_COUNT];
 bool mount(){
  SPI.begin(40,39,14,12);
  if(!SD.begin(12,SPI,25000000,"/sd",24,false))return false;
  for(int i=0;i<FILE_COUNT;i++){char path[80];snprintf(path,sizeof(path),"%s/%s",DIR,filenames[i]);files[i]=SD.open(path,FILE_READ);if(!files[i]||files[i].isDirectory())return false;lengths[i]=files[i].size();cache[i].pos=NONE;}
  return true;
 }
 uint64_t size(int i){return i>=0&&i<FILE_COUNT?lengths[i]:0;}
 bool readAt(int i,uint32_t offset,void*dest,size_t bytes){
  if(i<0||i>=FILE_COUNT||!files[i]||uint64_t(offset)+bytes>lengths[i])return false;
  uint8_t*out=(uint8_t*)dest;auto&c=cache[i];
  while(bytes){uint32_t base=offset&~1023U;if(c.pos!=base){c.pos=NONE;c.n=minI(1024,lengths[i]-base);if(!files[i].seek(base)||files[i].read(c.data,c.n)!=c.n)return false;c.pos=base;}
   uint32_t in=offset-base;size_t n=minI(bytes,c.n-in);if(!n)return false;memcpy(out,c.data+in,n);out+=n;offset+=n;bytes-=n;
  }return true;
 }
};
SDIO io;Meta meta{};Canvas cv;MapView view{cv};Preferences pref;
Snap start{},finish{};RouteResult route;bool hasStart=false,hasFinish=false,flip=false,dirty=true,packOK=false,prefOK=false;
uint8_t brightness=160;enum Screen{MAP,SEARCH,RESULTS,HELP,ERROR_SCREEN};Screen screen=MAP;
char status[64]="";char query[40]="";Place results[48];uint32_t count=0,selected=0;
const char* tr(const char*ru,const char*de){return view.tr(ru,de);}
void msg(const char*s){snprintf(status,sizeof(status),"%s",s);dirty=true;}
void savePreferences(){if(prefOK){pref.putBool("de",view.lang);pref.putBool("flip",flip);pref.putUChar("bright",brightness);pref.putInt("x",view.center.x);pref.putInt("y",view.center.y);pref.putUChar("zoom",view.zoom);}}
void renderFrame(){cv.present(M5Cardputer.Display,flip);}
void messagePage(const char*title,const char*ln1,const char*ln2="",const char*ln3=""){
 cv.clear();cv.rect(0,0,135,22,PANEL);cv.center(title,5,ROUTE);cv.center(ln1,71,TEXT);cv.center(ln2,88,TEXT);cv.center(ln3,105,MUTED);cv.center("(C) OSM / ODbL",216,MUTED);renderFrame();
}
void deleteRoute(){SD.remove(TEMP);route=RouteResult();}
void clearRoute(){deleteRoute();hasStart=hasFinish=false;msg("");}
void fitRoute(){if(route.status==BW::OK&&route.points){view.fit(route);view.clamp(meta);dirty=true;savePreferences();}}
bool calcRoute(){
 if(!hasStart||!hasFinish){msg(tr("НУЖНЫ 2 ТОЧКИ","2 PUNKTE WAEHLEN"));return false;}
 deleteRoute();messagePage(tr("МАРШРУТ","ROUTE"),tr("РАСЧЁТ ОФЛАЙН","OFFLINE BERECHNUNG"),tr("DEL ОТМЕНА","DEL ABBRUCH"));
 File file=SD.open(TEMP,FILE_WRITE);if(!file){msg(tr("ОШИБКА ЗАПИСИ SD","SD SCHREIBFEHLER"));return false;}
 Pt block[64];uint32_t buffered=0;bool writeOK=true;
 auto flush=[&](){if(buffered&&writeOK){size_t bytes=buffered*sizeof(Pt);writeOK=file.write((const uint8_t*)block,bytes)==bytes;buffered=0;}return writeOK;};
 auto emit=[&](Pt p){if(!writeOK)return false;block[buffered++]=p;return buffered<64||flush();};
 auto keep=[&](){M5Cardputer.update();yield();if(M5Cardputer.BtnA.wasPressed())return false;if(M5Cardputer.Keyboard.isChange()&&M5Cardputer.Keyboard.isPressed()&&M5Cardputer.Keyboard.keysState().del)return false;return true;};
 auto run=[&](uint32_t cap){Solver<SDIO,decltype(emit),decltype(keep)> solver(io,meta,emit,keep);return solver.run(start.start,finish.end,cap);};
 route=run(4096);
 if(route.status==BW::TOO_LARGE){file.close();SD.remove(TEMP);file=SD.open(TEMP,FILE_WRITE);buffered=0;writeOK=bool(file);if(writeOK)route=run(8192);}
 if(route.status==BW::OK&&route.points==0){Pt p{start.x,start.y};emit(p);route.points=1;route.min=route.max=p;}
 bool wrote=flush();file.close();if(!wrote)route.status=BW::DATA_ERROR;
 switch(route.status){
  case BW::OK:msg("");fitRoute();return true;
  case BW::NO_PATH:msg(tr("ПУТИ НЕТ В РЕГИОНЕ","KEIN WEG IN BW"));break;
  case BW::TOO_LARGE:case BW::NO_RAM:msg(tr("МАЛО ПАМЯТИ","ZU WENIG RAM"));break;
  case BW::CANCELLED:msg(tr("ОТМЕНЕНО","ABGEBROCHEN"));break;
  default:msg(tr("ОШИБКА ДАННЫХ SD","SD DATENFEHLER"));break;
 }
 SD.remove(TEMP);return false;
}
void setPoint(bool destination){
 Snap snapped{};uint32_t d=0;
 if(!nearest(io,meta,view.center,snapped,d)){msg(tr("ДОРОГА НЕ НАЙДЕНА","KEINE STRASSE NAH"));return;}
 if(destination){finish=snapped;hasFinish=true;}else{start=snapped;hasStart=true;}
 deleteRoute();char b[64];snprintf(b,sizeof(b),tr("%s: %u М ДО ДОРОГИ","%s: %u M ZUR WEG"),destination?"2":"1",d);msg(b);
 if(hasStart&&hasFinish)calcRoute();
}
bool drawRoute(){
 if(route.status!=BW::OK||!route.points)return true;
 File f=SD.open(TEMP,FILE_READ);if(!f||f.size()!=uint64_t(route.points)*sizeof(Pt))return false;
 Pt block[64],last{};bool first=true;uint32_t rem=route.points;
 while(rem){unsigned n=minI(rem,64);size_t bytes=n*sizeof(Pt);if(f.read((uint8_t*)block,bytes)!=bytes){f.close();return false;}for(unsigned j=0;j<n;j++){Pt p=block[j];if(!valid(p)){f.close();return false;}if(!first)view.segment(last,p,ROUTE,true);first=false;last=p;}rem-=n;yield();}
 f.close();return true;
}
void mapScreen(){
 auto pause=[](){yield();};
 bool okay=view.roads(io,pause);if(!okay){messagePage(tr("ОШИБКА КАРТЫ","KARTENFEHLER"),"CHECK SD DATA");return;}
 if(!drawRoute())msg(tr("ОШИБКА МАРШРУТА","ROUTENDATEI FEHLT"));
 if(!view.labels(io,meta))msg(tr("ОШИБКА МЕСТ","ORTSDATEN FEHLER"));
 view.overlay(hasStart,hasFinish,start,finish,route,status);renderFrame();
}
void drawSearch(){
 cv.clear();cv.rect(0,0,135,20,PANEL);cv.center(tr("ПОИСК МЕСТА","ORT SUCHEN"),5,ROUTE);
 cv.text(tr("НАЗВАНИЕ (DE)","ORTSNAME (DE)"),4,30,MUTED);cv.rect(3,44,129,17,PANEL);
 const char*p=query;int n=strlen(query);if(n>20)p=query+n-20;cv.text(p,6,47,TEXT,20);
 cv.center(tr("НАПРИМЕР:","ZUM BEISPIEL:"),82,MUTED);cv.center("PFORZHEIM",98);cv.center("STUTTGART",112);cv.center("KARLSRUHE",126);
 cv.center(tr("ENTER ПОИСК","ENTER SUCHEN"),207,ROUTE);cv.center(tr("G0 НАЗАД","G0 ZURUECK"),224,MUTED);renderFrame();
}
void searchNow(){
 messagePage(tr("ПОИСК","SUCHE"),tr("ОФЛАЙН ИНДЕКС","OFFLINE INDEX"));auto p=[](){yield();};count=findPlaces(io,meta,query,results,48,p);selected=0;screen=RESULTS;dirty=true;
}
void drawResults(){
 cv.clear();cv.rect(0,0,135,20,PANEL);char b[30];snprintf(b,sizeof(b),"%s %u",tr("НАЙДЕНО","TREFFER"),count);cv.center(b,5,ROUTE);
 if(!count){cv.center(tr("НЕТ РЕЗУЛЬТАТОВ","KEINE TREFFER"),85);cv.center(tr("DEL НОВЫЙ ПОИСК","DEL NEUE SUCHE"),105,MUTED);}
 else{int first=(selected/8)*8;for(int k=0;k<8;k++){int i=first+k;if(i>=int(count))break;int y=24+k*22;bool sel=i==int(selected);if(sel)cv.rect(2,y,131,21,MAIN);else cv.rect(2,y,131,20,PANEL);
  cv.text(results[i].name,5,y+5,sel?BG:TEXT,20);
 }}
 cv.center(tr("E/Z ВЫБОР ENTER","E/Z WAHL ENTER"),207,ROUTE);cv.center(tr("1 СТАРТ 2 ФИНИШ","1 START 2 ZIEL"),224,MUTED);renderFrame();
}
void drawHelp(){
 cv.clear();cv.rect(0,0,135,22,PANEL);cv.center(tr("УПРАВЛЕНИЕ","STEUERUNG"),5,ROUTE);
 const char*l[]={tr("A/D ВЛЕВО/ВПРАВО","A/D LINKS/RECHTS"),tr("E/Z ВВЕРХ/ВНИЗ","E/Z OBEN/UNTEN"),tr("Q/W МАСШТАБ","Q/W ZOOM"),tr("F ПОИСК ГОРОДА","F ORT SUCHEN"),tr("1 СТАРТ 2 ФИНИШ","1 START 2 ZIEL"),tr("R РАСЧЁТ","R ROUTE"),tr("V ВЕСЬ МАРШРУТ","V GESAMTE ROUTE"),tr("C УБРАТЬ МАРШРУТ","C ROUTE LOESCHEN"),tr("L RU / DE","L RU / DE"),tr("O РАЗВОРОТ 180","O BILD 180"),tr("B ЯРКОСТЬ","B HELLIGKEIT"),tr("DEL / G0 НАЗАД","DEL / G0 ZURUECK")};
 for(int i=0;i<12;i++)cv.text(l[i],4,25+i*14,TEXT,21);
 cv.center(tr("БЕЗ GPS / ОФЛАЙН","OHNE GPS / OFFLINE"),198,MUTED);cv.center("(C) OPENSTREETMAP",213,MUTED);cv.center("ODbL  2026-12-27",226,MUTED);renderFrame();
}
void choosePlace(char action){if(!count)return;view.center={results[selected].x,results[selected].y};view.zoom=3;view.clamp(meta);screen=MAP;msg("");if(action=='1'||action=='2')setPoint(action=='2');savePreferences();}
void press(char c){
 dirty=true;
 if(screen==ERROR_SCREEN){return;}
 if(screen==SEARCH){
  if(c=='\n'){searchNow();return;}
  if(c=='\b'){int n=strlen(query);if(n)query[n-1]=0;else screen=MAP;return;}
  int n=strlen(query);if(c>=32&&c<=126&&n<38){query[n]=c;query[n+1]=0;}return;
 }
 if(screen==RESULTS){
  if(c=='\b'){screen=SEARCH;return;}
  if(c=='e'&&count)selected=(selected+count-1)%count;
  if(c=='z'&&count)selected=(selected+1)%count;
  if(c=='\n'||c=='1'||c=='2')choosePlace(c);return;
 }
 if(c=='l'){view.lang=!view.lang;savePreferences();return;}
 if(c=='o'){flip=!flip;savePreferences();return;}
 if(c=='b'){brightness=brightness>=240?60:brightness+45;M5Cardputer.Display.setBrightness(brightness);savePreferences();return;}
 if(screen==HELP){if(c=='\b'||c=='\n'||c=='h')screen=MAP;return;}
 if(c=='h'||c=='\b'){screen=HELP;return;}
 msg("");
 switch(c){
  case 'a':view.pan(-1,0,meta);break;case 'd':view.pan(1,0,meta);break;case 'e':view.pan(0,1,meta);break;case 'z':view.pan(0,-1,meta);break;
  case 'q':case '-':view.zoomBy(1);break;case 'w':case '+':case '=':view.zoomBy(-1);break;
  case 'f':query[0]=0;screen=SEARCH;break;case '1':setPoint(false);break;case '2':setPoint(true);break;
  case 'r':calcRoute();break;case 'v':fitRoute();break;case 'c':clearRoute();break;
 }
 savePreferences();
}
void setup(){
 auto cfg=M5.config();cfg.internal_imu=false;cfg.internal_spk=false;cfg.internal_mic=false;
 M5Cardputer.begin(cfg,true);M5Cardputer.Display.setRotation(0);M5Cardputer.Display.setSwapBytes(true);
 prefOK=pref.begin("fz-bw-maps",false);if(prefOK){view.lang=pref.getBool("de",false);flip=pref.getBool("flip",false);brightness=pref.getUChar("bright",160);view.center={pref.getInt("x",view.center.x),pref.getInt("y",view.center.y)};view.zoom=clampI(pref.getUChar("zoom",3),0,10);}
 M5Cardputer.Display.setBrightness(brightness);messagePage("FREEzzz MAPS",tr("КАРТА BW","KARTE BW"),"MICROSD...");
 packOK=io.mount()&&validatePack(io,meta);if(!packOK){screen=ERROR_SCREEN;messagePage("MAP DATA ERROR","/FREEzzzMaps",tr("ПРОВЕРЬ SD / ZIP","SD / ZIP PRUEFEN"),tr("ПАПКА В КОРНЕ","ORDNER IM SD ROOT"));dirty=false;return;}
 view.clamp(meta);deleteRoute();screen=MAP;dirty=true;
}
void loop(){
 M5Cardputer.update();if(M5Cardputer.BtnA.wasPressed()){
  if(screen==SEARCH||screen==RESULTS||screen==HELP){screen=MAP;dirty=true;}else press('\b');
 }
 if(M5Cardputer.Keyboard.isChange()&&M5Cardputer.Keyboard.isPressed()){
  auto k=M5Cardputer.Keyboard.keysState();if(k.del)press('\b');else if(k.enter)press('\n');else if(k.space)press(' ');
  else for(char c:k.word){if(c>='A'&&c<='Z')c+=32;press(c);break;}
 }
 if(dirty){dirty=false;if(screen==MAP)mapScreen();else if(screen==SEARCH)drawSearch();else if(screen==RESULTS)drawResults();else if(screen==HELP)drawHelp();}delay(15);
}
