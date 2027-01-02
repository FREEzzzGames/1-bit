// FREEzzz SLIPSTREAM | M5Stack Cardputer ADV | M5Launcher application image
#include <M5Cardputer.h>
#include <Preferences.h>
#include <new>
#include "App.h"
#include "Sound.h"

#ifdef SET_LOOP_TASK_STACK_SIZE
SET_LOOP_TASK_STACK_SIZE(16384);
#endif
alignas(air::Game) static uint8_t arenaRam[sizeof(air::Game)];
static air::Game *game;
static Preferences nv;
static bool storageOK=false,audioOK=false;
static uint32_t lastTick=0,held=0,taps=0;
static int prevVol=-1;
static const char* bank(uint32_t n){return (n&1)?"book1":"book0";}
static void restoreGame(){
 storageOK=nv.begin("fz-slipstream",false);
 bool found=false;
 if(storageOK)for(int slot=0;slot<2;slot++){
  air::Log rec;
  if(nv.getBytesLength(bank(slot))==sizeof rec&&nv.getBytes(bank(slot),&rec,sizeof rec)==sizeof rec&&rec.good()){
   if(!found||int32_t(rec.seq-game->log.seq)>0){game->log=rec;found=true;}
  }
 }
 game->saveError=!storageOK;

}
static void saveGame(){
 air::Log rec=game->log,test;
 rec.seq++;rec.checksum=rec.sum();
 const char *key=bank(rec.seq);
 if(storageOK&&nv.putBytes(key,&rec,sizeof rec)==sizeof rec&&nv.getBytes(key,&test,sizeof test)==sizeof test&&
    test.good()&&test.seq==rec.seq&&test.checksum==rec.checksum){
  game->log=rec;game->dirty=game->saveError=false;
 }else{game->saveError=true;game->saveIn=480;}
}
static void scanKeys(){
 M5Cardputer.update();auto& keys=M5Cardputer.Keyboard.keysState();uint32_t now=0;
 for(auto ch:keys.word){
  if(ch>='A'&&ch<='Z')ch+='a'-'A';
  now|=air::Input::mask(ch);
 }
 if(keys.del||M5Cardputer.BtnA.isPressed())now|=air::Input::mask(8);
 if(keys.enter)now|=air::Input::mask(10);
 if(keys.space)now|=air::Input::mask(32);
 taps|=now&~held;held=now;
}
static void showFrame(){
 auto& lcd=M5Cardputer.Display;
 if(lcd.width()==240&&lcd.height()==135){lcd.pushImage(0,0,240,135,game->pix);return;}
 // Keep the hardware at rotation zero. After rasterization the depth plane is free.
 if(lcd.width()==135&&lcd.height()==240){
  for(int x=0;x<240;x++)for(int y=0;y<135;y++)game->depth[x*135+134-y]=game->pix[y*240+x];
  lcd.pushImage(0,0,135,240,game->depth);
 }
}
static air::Audio motor;
static void feedback(){
 if(!audioOK){game->sound=0;return;}
 auto &sp=M5Cardputer.Speaker;
 if(prevVol!=int(game->log.volume)){prevVol=game->log.volume;sp.setVolume(prevVol*42);}
 if(!prevVol){game->sound=0;return;}
 if(game->page!=air::AIR&&!game->sound&&motor.remain<=0&&motor.hum<1)return;
 static int16_t pcm[3][800];static unsigned slot=0;
 for(int i=0;i<2&&sp.isPlaying(uint8_t(0))<2;i++){
  motor.generate(*game,game->sound,pcm[slot],800);game->sound=0;
  if(!sp.playRaw(pcm[slot],800,air::Audio::hz,false,1,0,false))break;
  slot=(slot+1)%3;
 }
}
void setup(){
 auto config=M5.config();config.internal_imu=false;config.internal_spk=true;config.internal_mic=false;
 M5Cardputer.begin(config,true);
 auto &lcd=M5Cardputer.Display;lcd.setRotation(0);lcd.setSwapBytes(true);lcd.setBrightness(170);
 game=new(arenaRam)air::Game();
 restoreGame();audioOK=M5Cardputer.Speaker.begin();
 game->draw();showFrame();lastTick=millis();
}
void loop(){
 scanKeys();feedback();uint32_t now=millis();
 if(now-lastTick>=air::TICK){
  if(now-lastTick>200)lastTick=now-200;
  bool repaint=game->page==air::AIR||game->page==air::HOME||taps;
  do{game->tick({held,taps});taps=0;lastTick+=air::TICK;}while(now-lastTick>=air::TICK);
  feedback();
  if(repaint){game->draw();showFrame();}
  if(game->dirty&&!game->saveIn)saveGame();
 }
 delay(1);
}
