#pragma once
#include <M5Cardputer.h>
#include <Preferences.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "MonoCanvas.h"
#include "Font.h"

MonoCanvas canvas;
struct InterfaceSettings {
 uint32_t magic=0x465a5433;
 uint8_t lang=0,palette=1,inverse=0,flip=0,brightness=3,chapter=0;
};
InterfaceSettings settings;
Preferences interfacePrefs;
bool interfaceOK=false;
static const uint16_t colors[]={0xffff,0x073a,0x27ec,0xfe47};
static const uint8_t brightnessLevels[]={40,75,115,160,205,255};
uint16_t themeColor(){return colors[settings.palette];}
const char* locale(const char* ru,const char* de){return settings.lang?de:ru;}
void storeInterface(){if(interfaceOK)interfacePrefs.putBytes("ui",&settings,sizeof(settings));}
bool validInterface(const InterfaceSettings& s){
 return s.magic==0x465a5433 && s.lang<=1 && s.palette<4 && s.inverse<=1 && s.flip<=1 && s.brightness<6 && s.chapter<3;
}

namespace Polar {
#include "src/Polar/Episode.h"
}
namespace Abyss {
#include "src/Abyss/Episode.h"
}
namespace Metro {
#include "src/Metro/Episode.h"
}

enum ShellPage { HUB, OPTIONS, PLAY };
ShellPage shell=HUB;
int menuSelection=0,optionSelection=0,activeEpisode=0;
bool refresh=true;
uint16_t paper(){return settings.inverse?0xffff:0;}
uint16_t ink(){return settings.inverse?0:0xffff;}
int clueCount(int i){return i==0?Polar::LS::clueCount(Polar::sv):i==1?Abyss::LS::clueCount(Abyss::sv):Metro::LS::clueCount(Metro::sv);}
bool isSolved(int i){return i==0?Polar::sv.solved:i==1?Abyss::sv.solved:Metro::sv.solved;}
void syncAll(){
 Polar::syncTheme();Abyss::syncTheme();Metro::syncTheme();
 M5Cardputer.Display.setBrightness(brightnessLevels[settings.brightness]);
}
void saveActive(){if(activeEpisode==0)Polar::save();else if(activeEpisode==1)Abyss::save();else Metro::save();}
void goHub(){if(shell==PLAY)saveActive();shell=HUB;menuSelection=settings.chapter;refresh=true;}
void startEpisode(int i){
 activeEpisode=i; settings.chapter=i;storeInterface();syncAll();
 if(i==0){Polar::page=Polar::TITLE;Polar::dirty=true;}
 else if(i==1){Abyss::page=Abyss::TITLE;Abyss::dirty=true;}
 else {Metro::page=Metro::TITLE;Metro::dirty=true;}
 shell=PLAY;refresh=true;
}
void cardThumb(int i,int x,int y,int w,int h){
 // Downsample the original bitonal still by area, then dither at thumbnail size.
 // This preserves silhouettes instead of nearest-neighbor sampling the native dither.
 if(i==0)Polar::loadPacked(0,0);
 else if(i==1)Abyss::loadPacked(0,6);
 else Metro::loadPacked(0,8);
 auto sample=[&](int a,int b){return i==0?Polar::bitAt(a,b):i==1?Abyss::bitAt(a,b):Metro::bitAt(a,b);};
 static const uint8_t thresholds[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
 for(int j=0;j<h;j++)for(int k=0;k<w;k++){
  int x0=k*135/w,x1=(k+1)*135/w,y0=j*240/h,y1=(j+1)*240/h,n=0,lit=0;
  for(int sy=y0;sy<y1;sy++)for(int sx=x0;sx<x1;sx++){n++;lit+=sample(sx,sy);}
  canvas.drawPixel(x+k,y+j,lit*16>n*thresholds[j%4][k%4]+n/2?ink():paper());
 }
}
void drawMenu(){
 using namespace Abyss;
 // Shared artwork + monochrome type. Actual progress counts sit under each chapter.
 uint16_t fg=ink(),bg=paper();canvas.fillSprite(bg);
 center("LAST SIGNAL",5,fg,1);center(locale("3 ИСТОРИИ","3 GESCHICHTEN"),25,fg,1);
 canvas.drawFastHLine(4,44,127,fg);
 const char* names[]={locale("ПОЛЯРНАЯ","POLARSTATION"),"ABYSS","METRO"};
 const char* subtitles[]={locale("СТАНЦИЯ","ERMITTLUNG"),locale("ГЛУБИНА","TIEFSEE"),locale("МОСКВА 2078","MOSKAU 2078")};
 for(int i=0;i<3;i++){
  int y=49+i*52;bool selected=menuSelection==i;
  canvas.drawRect(4,y,127,48,fg);
  if(selected)canvas.fillRect(4,y,127,48,fg);
  uint16_t c=selected?bg:fg;
  cardThumb(i,7,y+3,28,42);
  text(names[i],40,y+5,c,1,14);
  text(subtitles[i],40,y+17,c,1,14);
  char b[20];if(isSolved(i))snprintf(b,sizeof(b),"%s",locale("ЗАКРЫТО","GELÖST"));else snprintf(b,sizeof(b),"%02d/%02d  %s",clueCount(i),i==0?30:48,locale("УЛИК","IND."));
  text(b,40,y+31,c,1,14);
 }
 if(menuSelection==3)canvas.fillRect(4,207,127,16,fg);
 else canvas.drawRect(4,207,127,16,fg);
 center(locale("S  НАСТРОЙКИ","S EINSTELLUNGEN"),210,menuSelection==3?bg:fg);
 center(locale("E/Z ВЫБОР ENTER","E/Z WAHL ENTER"),227,fg);
 canvas.present(M5Cardputer.Display,settings.flip,themeColor());
}
void drawOptions(){
 using namespace Abyss;
 uint16_t fg=ink(),bg=paper();canvas.fillSprite(bg);
 center(locale("НАСТРОЙКИ","EINSTELLUNGEN"),6,fg,1);
 canvas.drawFastHLine(4,21,127,fg);
 const char* paletteNames[]={locale("БЕЛЫЙ","WEISS"),locale("БИРЮЗОВЫЙ","CYAN"),locale("МАТРИЧНЫЙ","GRÜN"),locale("ЯНТАРНЫЙ","BERNSTEIN")};
 const char* labels[]={locale("ЯЗЫК","SPRACHE"),locale("ЦВЕТ","FARBE"),locale("ИНВЕРСИЯ","INVERSION"),locale("ЯРКОСТЬ","HELLIGKEIT"),locale("ПОВОРОТ","DREHUNG")};
 char brightText[12];snprintf(brightText,sizeof(brightText),"%d%%",int(brightnessLevels[settings.brightness])*100/255);
 const char* vals[]={settings.lang?"DEUTSCH":"РУССКИЙ",paletteNames[settings.palette],settings.inverse?locale("ВКЛ","EIN"):locale("ВЫКЛ","AUS"),brightText,settings.flip?"180":"0"};
 for(int i=0;i<5;i++){
  int y=27+i*35;bool selected=optionSelection==i;
  if(selected)canvas.fillRect(4,y,127,31,fg);else canvas.drawRect(4,y,127,31,fg);
  uint16_t c=selected?bg:fg;
  text(labels[i],8,y+3,c,1,19);text(vals[i],8,y+16,c,1,19);
 }
 center(locale("A/D ИЛИ ENTER","A/D ODER ENTER"),207,fg);
 center(locale("DEL НАЗАД","DEL ZURÜCK"),225,fg);
 canvas.present(M5Cardputer.Display,settings.flip,themeColor());
}
void alterOption(int step){
 switch(optionSelection){
  case 0:settings.lang^=1;break;
  case 1:settings.palette=(settings.palette+4+step)%4;break;
  case 2:settings.inverse^=1;break;
  case 3:settings.brightness=(settings.brightness+6+step)%6;break;
  case 4:settings.flip^=1;break;
 }
 storeInterface();syncAll();refresh=true;
}
void dispatch(char c){
 refresh=true;
 if(c=='c'){settings.palette=(settings.palette+1)%4;storeInterface();syncAll();return;}
 if(c=='l'){settings.lang^=1;storeInterface();syncAll();return;}
 if(c=='o'){settings.flip^=1;storeInterface();syncAll();return;}
 if(c=='u'){goHub();return;}
 if(c=='s'){if(shell==PLAY)saveActive();shell=OPTIONS;return;}
 if(shell==OPTIONS){
  if(c=='\b'){goHub();return;}
  if(c=='e')optionSelection=(optionSelection+4)%5;
  if(c=='z')optionSelection=(optionSelection+1)%5;
  if(c=='a')alterOption(-1);
  if(c=='d'||c=='\n'||c==' ')alterOption(1);
  return;
 }
 if(shell==HUB){
  if(c=='a'||c=='e')menuSelection=(menuSelection+3)%4;
  if(c=='d'||c=='z')menuSelection=(menuSelection+1)%4;
  if(c=='\n'||c==' '){if(menuSelection==3)shell=OPTIONS;else startEpisode(menuSelection);}
  return;
 }
 if(c=='\b'&&((activeEpisode==0&&Polar::page==Polar::TITLE)||(activeEpisode==1&&Abyss::page==Abyss::TITLE)||(activeEpisode==2&&Metro::page==Metro::TITLE))){goHub();return;}
 if(activeEpisode==0)Polar::press(c);else if(activeEpisode==1)Abyss::press(c);else Metro::press(c);
}
void render(){
 if(shell==HUB)drawMenu();else if(shell==OPTIONS)drawOptions();
 else if(activeEpisode==0)Polar::draw();else if(activeEpisode==1)Abyss::draw();else Metro::draw();
 refresh=false;
}
void setup(){
 auto cfg=M5.config();cfg.internal_imu=false;cfg.internal_spk=false;cfg.internal_mic=false;
 M5Cardputer.begin(cfg,true);
 M5Cardputer.Display.setRotation(0);
 M5Cardputer.Display.setSwapBytes(true);
 interfaceOK=interfacePrefs.begin("fz-trilogy",false);
 InterfaceSettings loaded;
 if(interfaceOK&&interfacePrefs.getBytesLength("ui")==sizeof(loaded)&&interfacePrefs.getBytes("ui",&loaded,sizeof(loaded))==sizeof(loaded)&&validInterface(loaded))settings=loaded;
 Polar::init();Abyss::init();Metro::init();syncAll();
 menuSelection=settings.chapter;shell=HUB;refresh=true;
}
void loop(){
 M5Cardputer.update();
 if(M5Cardputer.BtnA.wasPressed())dispatch('\b');
 if(M5Cardputer.Keyboard.isChange()&&M5Cardputer.Keyboard.isPressed()){
  auto k=M5Cardputer.Keyboard.keysState();
  if(k.del)dispatch('\b');else if(k.enter)dispatch('\n');else if(k.space)dispatch(' ');
  else for(char c:k.word){if(c>='A'&&c<='Z')c+=32;dispatch(c);break;}
 }
 if(refresh)render();
 delay(12);
}
