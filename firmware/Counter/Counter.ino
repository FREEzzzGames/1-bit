// FREEzzz COUNTER | M5Stack Cardputer ADV | M5Launcher application image
#include <M5Cardputer.h>
#include <Preferences.h>
#include <new>
#include "App.h"

#ifdef SET_LOOP_TASK_STACK_SIZE
SET_LOOP_TASK_STACK_SIZE(16384);
#endif
alignas(bx::Game) static uint8_t arenaRam[sizeof(bx::Game)];
static bx::Game *game;
static Preferences nv;
static bool storageOK=false,audioOK=false;
static uint32_t lastTick=0,held=0,taps=0;
static int prevLum=-1,prevVol=-1;
static const char* bank(uint32_t n){return (n&1)?"career1":"career0";}
static void restoreGame(){
 storageOK=nv.begin("fz-counter",false);
 bool found=false;
 if(storageOK)for(int slot=0;slot<2;slot++){
  bx::Save rec;
  if(nv.getBytesLength(bank(slot))==sizeof rec&&nv.getBytes(bank(slot),&rec,sizeof rec)==sizeof rec&&rec.good()){
   if(!found||int32_t(rec.seq-game->data.seq)>0){game->data=rec;found=true;}
  }
 }
 game->saveError=!storageOK;
 game->begin(esp_random());
}
static void saveGame(){
 bx::Save rec=game->data,test;
 rec.seq++;rec.hash=rec.sum();
 const char *key=bank(rec.seq);
 if(storageOK&&nv.putBytes(key,&rec,sizeof rec)==sizeof rec&&nv.getBytes(key,&test,sizeof test)==sizeof test&&
    test.good()&&test.seq==rec.seq&&test.hash==rec.hash){
  game->data=rec;game->dirty=game->saveError=false;
 }else{game->saveError=true;game->saveIn=480;}
}
static void scanKeys(){
 M5Cardputer.update();auto& keys=M5Cardputer.Keyboard.keysState();uint32_t now=0;
 for(auto ch:keys.word){
  if(ch>='A'&&ch<='Z')ch+='a'-'A';
  now|=bx::Input::mask(ch);
 }
 if(keys.del||M5Cardputer.BtnA.isPressed())now|=bx::Input::mask(8);
 if(keys.enter)now|=bx::Input::mask(10);
 if(keys.space)now|=bx::Input::mask(32);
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
static void feedback(){
 int sound=game->sound;game->sound=0;
 if(prevLum!=int(game->data.light)){prevLum=game->data.light;M5Cardputer.Display.setBrightness(43+53*prevLum);}
 if(!audioOK)return;
 auto &sp=M5Cardputer.Speaker;
 if(prevVol!=int(game->data.volume)){prevVol=game->data.volume;sp.setVolume(prevVol*38);}
 if(!sound||!prevVol||sp.isPlaying(uint8_t(0))>=2)return;
 // Ring bell, glove impacts, air and canvas transients. Queue-safe static PCM buffers.
 static int16_t pcm[3][3000];static unsigned slot=0;static uint32_t rng=731;
 static const int span[]={0,330,1250,970,1350,1750,3000,2390};
 int n=span[sound],lo=0,phase=0;auto out=pcm[slot];
 for(int i=0;i<n;++i){
  int raw=int(bx::roll(rng)>>18)-8192;lo=(lo*3+raw)/4;
  int p=0;
  if(sound==bx::BELL)p=int(6550*bx::sn(i*.375f)+3680*bx::sn(i*.569f)+1520*bx::sn(i*.966f));
  else if(sound==bx::CLICK)p=int(5100*bx::sn(i*.418f));
  else if(sound==bx::WHOOSH)p=lo*3*i/n;
  else{
   int base=sound==bx::FALL?68:sound==bx::CRACK?104:sound==bx::PARRY?230:152;
   phase=(phase+base+190*(n-i)/n)&16383;
   p=lo*2+(i<180?raw:0)+(phase<8192?phase-4096:12288-phase);
  }
  out[i]=int16_t(p*(n-i)/n);
 }
 if(sp.playRaw(out,n,16384,false,1,0,false))slot=(slot+1)%3;
}
void setup(){
 auto config=M5.config();config.internal_imu=false;config.internal_spk=true;config.internal_mic=false;
 M5Cardputer.begin(config,true);
 M5Cardputer.Display.setRotation(0);M5Cardputer.Display.setSwapBytes(true);
 game=new(arenaRam)bx::Game();
 restoreGame();audioOK=M5Cardputer.Speaker.begin();feedback();
 game->draw();showFrame();lastTick=millis();
}
void loop(){
 scanKeys();uint32_t now=millis();
 if(now-lastTick>=bx::TICK){
  if(now-lastTick>132)lastTick=now-132;
  do{game->tick({held,taps});taps=0;lastTick+=bx::TICK;}while(now-lastTick>=bx::TICK);
  feedback();game->draw();showFrame();
  if(game->dirty&&!game->saveIn)saveGame();
 }
 delay(1);
}
