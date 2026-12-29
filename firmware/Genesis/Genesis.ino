// FREEzzz GENESIS | Cardputer ADV | M5Launcher application
#include <M5Cardputer.h>
#include <SPI.h>
#include <SD.h>
#include <Preferences.h>
#include <WiFi.h>
#include <time.h>
#include "Storage.h"

static gen::Game game;
static gen::Storage<fs::SDFS> disk(SD);
static Preferences prefs;
static bool prefsReady=false;
static uint32_t lastFrame=0,lastSync=0,lastMove=0;
static float zeroX=0,zeroY=0;
static const uint8_t brightnessSteps[]={35,65,112,162,210,255};

static uint32_t epochNow(){
 return game.clockOK?uint32_t(time(nullptr)):0;
}
static void startup(const char*line){
 game.box(0,0,135,240,gen::ink);game.mid(89,"GENESIS",gen::mint,2,2);
 game.mid(127,line,gen::white);game.present(M5Cardputer.Display);
}
static void timeSync(){
 // Explicit opt-in. The normal game never starts Wi-Fi.
 if(!game.sdOK||!SD.exists("/GENESIS/time.txt"))return;
 File f=SD.open("/GENESIS/time.txt","r");if(!f||f.size()>160)return;
 String ssid=f.readStringUntil('\n'),pass=f.readStringUntil('\n');f.close();
 if(ssid.endsWith("\r"))ssid.remove(ssid.length()-1);
 if(pass.endsWith("\r"))pass.remove(pass.length()-1);
 if(ssid.isEmpty()||ssid.length()>32||pass.length()>63)return;
 startup("NTP  DEL ПРОПУСТИТЬ");
 WiFi.persistent(false);WiFi.mode(WIFI_STA);
 WiFi.begin(ssid.c_str(),pass.c_str());
 uint32_t since=millis();bool started=false;
 while(millis()-since<10500){
  M5Cardputer.update();
  if(M5Cardputer.Keyboard.keysState().del||M5Cardputer.BtnA.wasPressed())break;
  if(!started&&WiFi.status()==WL_CONNECTED){
   configTime(0,0,"pool.ntp.org","time.cloudflare.com");started=true;
  }
  if(started&&time(nullptr)>1700000000){game.clockOK=true;break;}
  delay(50);
 }
 WiFi.disconnect(true,false);WiFi.mode(WIFI_OFF);
}
static void applyOptions(){
 M5Cardputer.Display.setBrightness(brightnessSteps[game.opt.brightness]);
 M5Cardputer.Speaker.setVolume(game.opt.sound*28);
}
static void neutral(){
 float x,y,z;
 if(game.imuOK&&M5.Imu.getAccel(&x,&y,&z)){zeroX=x;zeroY=y;}
 game.calibrate=false;
}
static void tilt(uint32_t t){
 if(!game.imuOK||!game.opt.tilt||game.page!=gen::PLAY||game.save.zoom==2)return;
 float x,y,z;if(!M5.Imu.getAccel(&x,&y,&z))return;
 float dx=y-zeroY,dy=zeroX-x;
 if(game.opt.tilt==2){dx=-dx;dy=-dy;}
 if(game.opt.tilt==3){float a=dx;dx=dy;dy=a;}
 if(t-lastMove<(fabsf(dx)+fabsf(dy)>.52f?55U:125U))return;
 int u=(dx>0.17f)-(dx<-.17f),v=(dy>0.17f)-(dy<-.17f);
 if(u||v){game.move(u,v);lastMove=t;}
}
static void handleKey(char key,bool repeat){
 int pow=game.power;
 game.key(key);
 if(game.opt.sound&&!repeat){
  bool act=key==' '&&pow>=0;
  M5Cardputer.Speaker.tone(act?(pow>=gen::METEOR?120:930):key=='\b'?360:680,act?85:14);
 }
}
static void pollControls(uint32_t t){
 static char last=0;
 static uint32_t next=0;
 M5Cardputer.update();
 if(M5Cardputer.BtnA.wasPressed())handleKey('\b',false);
 auto&k=M5Cardputer.Keyboard.keysState();
 char c=k.del?'\b':k.enter?'\n':k.tab?'\t':k.space?' ':k.word.empty()?0:k.word[0];
 if(c>='A'&&c<='Z')c+=32;
 if(c!=last){
  if(c)handleKey(c,false);
  last=c;next=t+290;
 }else if(c&&strchr("adez;.,/",c)&&int32_t(t-next)>=0){
  handleKey(c,true);next=t+(game.page==gen::PLAY&&game.save.zoom<2?49:132);
 }
 if(!c)tilt(t);
}
static void storageTasks(uint32_t t){
 if(game.configReq){
  applyOptions();
  if(prefsReady)prefs.putBytes("options",&game.opt,sizeof game.opt);
  game.configReq=false;
 }
 if(game.calibrate)neutral();
 if(game.loadReq)disk.load(game,epochNow());
 if(game.newReq){
  game.newReq=false;disk.archived=0;
  game.start(esp_random());lastSync=t;
 }
 if(!game.loaded)return;
 if(game.sdOK&&game.archiveOK&&game.w.totalNotes-disk.archived>=96)
  game.archiveOK=disk.log(game);
 bool manual=game.saveReq;
 if((manual||(t-lastSync>=60000&&game.changed&&game.sdOK))&&game.page!=gen::RETURNING){
  lastSync=t;
  if(!disk.commit(game,epochNow()))game.msg(game.sdOK?"ОШИБКА ЗАПИСИ SD":"БЕЗ SD  ТОЛЬКО RAM",95);
  else if(manual&&!game.feedback)game.msg(game.archiveOK?"СОХРАНЕНО":"МИР OK  ЛОГ СБОЙ");
 }
}
void setup(){
 auto cfg=M5.config();cfg.internal_imu=true;cfg.internal_spk=true;cfg.internal_mic=false;
 M5Cardputer.begin(cfg,true);
 M5Cardputer.Display.setRotation(0);
 M5Cardputer.Display.setSwapBytes(true);
 prefsReady=prefs.begin("fz-genesis",false);
 gen::Options opts;
 if(prefsReady&&prefs.getBytesLength("options")==sizeof opts&&prefs.getBytes("options",&opts,sizeof opts)==sizeof opts&&opts.valid())game.opt=opts;
 applyOptions();startup("КАРТА SD");
 SPI.begin(40,39,14,12);
 game.sdOK=SD.begin(12,SPI,20000000,"/sd",6,false)&&(SD.exists("/GENESIS")||SD.mkdir("/GENESIS"));
 timeSync();
 game.imuOK=M5.Imu.isEnabled();neutral();
 disk.load(game,epochNow());lastSync=lastFrame=millis();
}
void loop(){
 uint32_t t=millis();
 pollControls(t);
 if(t-lastFrame>=33){
  game.update(gen::low(250,int(t-lastFrame)));lastFrame=t;
  storageTasks(t);
  game.draw();
  game.present(M5Cardputer.Display);
 }
 delay(2);
}
