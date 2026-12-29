// FREEzzz AQUA • application for Cardputer ADV / M5Launcher
#include <M5Cardputer.h>
#include <SD.h>
#include <SPI.h>
#include <Preferences.h>
#include "App.h"
#include "Storage.h"

struct LocalMedia {
 Preferences nv;
 bool card=false,flash=false;
 void begin(){
  SPI.begin(40,39,14,12);
  card=SD.begin(12,SPI,20000000,"/sd",5,false)&&(SD.exists("/AQUA")||SD.mkdir("/AQUA"));
  flash=nv.begin("fz-aqua",false);
 }
 bool ready(int m){return m?flash:card;}
 const char* path(int j){return j?"/AQUA/TANKS_B.SAV":"/AQUA/TANKS_A.SAV";}
 const char* key(int j){return j?"tanksB":"tanksA";}
 bool exists(int m,int j){return m?nv.isKey(key(j)):SD.exists(path(j));}
 bool read(int m,int j,aq::Record&r){
  if(m)return nv.getBytesLength(key(j))==sizeof r&&nv.getBytes(key(j),&r,sizeof r)==sizeof r;
  File f=SD.open(path(j),FILE_READ);if(!f)return false;
  bool ok=f.size()==sizeof r&&f.read(reinterpret_cast<uint8_t*>(&r),sizeof r)==sizeof r;
  f.close();return ok;
 }
 bool write(int m,int j,const aq::Record&r){
  if(m)return nv.putBytes(key(j),&r,sizeof r)==sizeof r;
  File f=SD.open(path(j),FILE_WRITE);if(!f)return false;
  bool ok=f.write(reinterpret_cast<const uint8_t*>(&r),sizeof r)==sizeof r;
  f.flush();f.close();return ok;
 }
};
static aq::App aquarium;
static LocalMedia media;
static aq::Storage<LocalMedia> storage(media);
static uint32_t drawn=0,integrated=0;

static void powerMode(){
 static int frequency=0,backlight=-1;
 int requested=aquarium.limit();
 if(frequency!=requested){
  // ESP32-S3: 240 / 160 / 80 MHz, retaining an 80 MHz APB for SPI.
  if(getCpuFrequencyMhz()!=uint32_t(requested))setCpuFrequencyMhz(requested);
  aquarium.cpu=int(getCpuFrequencyMhz());frequency=requested;
 }
 int v=aquarium.brightness();
 if(backlight!=v){M5Cardputer.Display.setBrightness(v);backlight=v;}
}
static void controls(uint32_t now){
 static char held=0;static uint32_t repeatAt=0;
 M5Cardputer.update();
 auto&k=M5Cardputer.Keyboard.keysState();
 char c=k.del?'\b':k.enter?'\n':k.tab?'\t':k.space?' ':k.word.empty()?0:k.word[0];
 if(c>='A'&&c<='Z')c+=32;
 if(M5Cardputer.BtnA.wasPressed())aquarium.key('\b');
 if(held!=c){
  if(c)aquarium.key(c);
  repeatAt=now+300;held=c;
 }else if(c&&strchr("adez;.,/",c)&&int32_t(now-repeatAt)>=0){
  aquarium.key(c);repeatAt=now+(aquarium.screen==aq::MOVE?65:145);
 }
}
void setup(){
 auto config=M5.config();
 config.internal_imu=false;config.internal_spk=false;config.internal_mic=false;
 M5Cardputer.begin(config,true);
 M5Cardputer.Display.setRotation(0);
 M5Cardputer.Display.setSwapBytes(true);
 aquarium.begin();powerMode();
 aquarium.draw();aquarium.present(M5Cardputer.Display);
 media.begin();
 if(storage.load(aquarium.state)){
  aquarium.dest=storage.last;aquarium.resume();
  if(storage.broken)aquarium.note("ЗАГРУЖЕНА КОПИЯ");
  if(storage.last==1&&media.card)aquarium.mark();
 }else{
  aquarium.saved(storage.save(aquarium.state));
  if(!aquarium.ioError)aquarium.note(storage.broken?"ОШИБКА СТАРОЙ ЗАПИСИ":"ENTER МЕНЮ  SPACE ЕДА",3200);
 }
 powerMode();integrated=drawn=millis();aquarium.forceFrame=true;
}
void loop(){
 uint32_t now=millis();
 controls(now);
 if(now-integrated>=20){
  aquarium.update(aq::low(500,int(now-integrated)));integrated=now;
  powerMode();
 }
 if(aquarium.due()){
  int last=aquarium.dest,where=storage.save(aquarium.state);
  aquarium.saved(where);
  if(last==0&&where==1)aquarium.note("СБОЙ SD  ЗАПИСЬ FLASH",3200);
 }
 if(aquarium.forceFrame||now-drawn>=1000u/uint32_t(aquarium.fps())){
  drawn=now;aquarium.draw();aquarium.present(M5Cardputer.Display);
 }
 // Delay yields the CPU. Input stays responsive even at 5 display frames/s.
 delay(aquarium.level()==0?3:aquarium.level()==1?10:17);
}
