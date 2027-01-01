// FREEzzz CANOPY | M5Stack Cardputer ADV | standalone M5Launcher application
#include <M5Cardputer.h>
#include <Preferences.h>
#include <SPI.h>
#include <SD.h>
#include "App.h"

static canopy::App game;
static Preferences store;
static bool nvsReady=false, cardReady=false, speaker=false, held[128]={};
static int lastOrientation=-1, lastLight=-1, lastVolume=-1;
static uint32_t clockAt;
static const char* bank(uint32_t n){return n&1?"farm1":"farm0";}
static const char* fileName(uint32_t n){return n&1?"/FZCanopy/farm1.sav":"/FZCanopy/farm0.sav";}
static bool readCard(uint32_t n,canopy::Data& v){
 if(!cardReady||!SD.exists(fileName(n)))return false;
 File f=SD.open(fileName(n),FILE_READ);
 if(!f)return false;
 bool ok=f.size()==sizeof v&&f.read(reinterpret_cast<uint8_t*>(&v),sizeof v)==sizeof v;
 f.close();return ok;
}
static bool readInternal(uint32_t n,canopy::Data& v){
 return nvsReady&&store.getBytesLength(bank(n))==sizeof v&&store.getBytes(bank(n),&v,sizeof v)==sizeof v;
}
static void loadProgress(){
 nvsReady=store.begin("fz-canopy",false);
 SPI.begin(40,39,14,12);
 cardReady=SD.begin(12,SPI,10000000);
 if(cardReady&&!SD.exists("/FZCanopy"))cardReady=SD.mkdir("/FZCanopy");
 bool present=false,bad=false;
 for(unsigned i=0;i<2;++i){
  canopy::Data v;
  if(readInternal(i,v)){
   if(!v.good())bad=true;
   present=canopy::choose(game.d,v,present);
  }
  if(readCard(i,v)){
   if(!v.good())bad=true;
   present=canopy::choose(game.d,v,present);
  }
 }
 game.begin(esp_random(),present);
 if(!nvsReady&&!cardReady){game.saveStatus=-1;game.message("НЕТ ПАМЯТИ",canopy::coral,65);}
 else if(bad)game.message(present?"ЗАГРУЖЕН РЕЗЕРВ":"СБОЙ СОХРАНЕНИЯ",canopy::gold,60);
}
static void writeProgress(){
 const canopy::Data data=game.snapshot();canopy::Data tmp;
 int result=0;
 if(data.good()){
  if(nvsReady&&store.putBytes(bank(data.seq),&data,sizeof data)==sizeof data&&readInternal(data.seq,tmp)&&
     tmp.good()&&tmp.seq==data.seq&&tmp.checksum==data.checksum)result|=1;
  if(cardReady){
   File f=SD.open(fileName(data.seq),FILE_WRITE);
   if(f){
    size_t written=f.write(reinterpret_cast<const uint8_t*>(&data),sizeof data);
    f.flush();f.close();
    if(written==sizeof data&&readCard(data.seq,tmp)&&tmp.good()&&tmp.seq==data.seq&&tmp.checksum==data.checksum)result|=2;
   }
  }
 }
 game.saved(result);
}
static void readInput(){
 M5Cardputer.update();auto& keys=M5Cardputer.Keyboard.keysState();bool pressed[128]={};
 for(auto c:keys.word){
  if(c>='A'&&c<='Z')c+='a'-'A';
  if(uint8_t(c)<128)pressed[uint8_t(c)]=true;
 }
 pressed[8]=keys.del||M5Cardputer.BtnA.isPressed();pressed[9]=keys.tab;
 pressed[10]=keys.enter;pressed[32]=keys.space;
 for(int k=1;k<128;k++)if(pressed[k]&&!held[k])game.key(k);
 memcpy(held,pressed,sizeof pressed);
}
static void presentFrame(){
 auto& lcd=M5Cardputer.Display;
 if(lastOrientation!=int(game.d.wide)){
  lastOrientation=game.d.wide;
  lcd.setRotation(lastOrientation?1:0);
  if(lcd.width()!=game.w||lcd.height()!=game.h)lcd.setRotation(lastOrientation?0:3);
  lcd.setSwapBytes(true);
 }
 if(lcd.width()==game.w&&lcd.height()==game.h)lcd.pushImage(0,0,game.w,game.h,game.pix);
}
static void effects(){
 if(lastLight!=int(game.d.light)){lastLight=game.d.light;M5Cardputer.Display.setBrightness(51*(lastLight+1));}
 int event=game.g.voice;game.g.voice=0;
 if(!speaker)return;
 auto& sp=M5Cardputer.Speaker;
 if(lastVolume!=int(game.d.sound)){lastVolume=game.d.sound;sp.setVolume(35*lastVolume);}
 if(!event||!lastVolume||sp.isPlaying(uint8_t(0))>=2)return;
 // Non-musical sound effects. Three buffers keep queued samples valid.
 static int16_t pcm[3][1850];static unsigned slot=0;static uint32_t seed=71;
 static const int frequencies[]={0,650,1240,805,140,1260,1520,260,404,720};
 static const int lengths[]={0,360,600,805,900,930,1300,1450,1670,1850};
 auto out=pcm[slot];int n=lengths[event],phase=0;
 for(int i=0;i<n;++i){
  int delta=(event==canopy::PRESS||event==canopy::BUZZ)?n-i:i;
  phase=(phase+frequencies[event]*(delta+n/2)/n)&16383;
  int p=phase<8192?phase-4096:12288-phase;
  if(event==canopy::PRESS||event==canopy::POWER)p+=(int(canopy::nextRandom(seed)>>19)-4096)/2;
  out[i]=int16_t(p*(n-i)/n);
 }
 if(sp.playRaw(out,n,16384,false,1,0,false))slot=(slot+1)%3;
}
void setup(){
 auto config=M5.config();config.internal_imu=false;config.internal_spk=true;config.internal_mic=false;
 M5Cardputer.begin(config,true);M5Cardputer.Display.setRotation(0);
 loadProgress();speaker=M5Cardputer.Speaker.begin();
 effects();game.draw();presentFrame();clockAt=millis();
}
void loop(){
 readInput();uint32_t t=millis();
 if(t-clockAt>=canopy::STEP){
  if(t-clockAt>1000)clockAt=t-1000;
  do{clockAt+=canopy::STEP;game.tick(held[32]);}while(t-clockAt>=canopy::STEP);
  if(game.dirty&&!game.delaySave)writeProgress();
  effects();game.draw();presentFrame();
 }
 delay(1);
}
