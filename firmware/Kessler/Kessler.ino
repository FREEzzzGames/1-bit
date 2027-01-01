// FREEzzz KESSLER for Cardputer ADV / standalone M5Launcher application
#include <M5Cardputer.h>
#include <Preferences.h>
#include "App.h"

static ks::App game;
static Preferences nv;
static bool audioOK, nvOK;
static bool held[128];
static uint32_t clockAt;
static int vol=-1, lum=-1, sfxDelay=0;

static const char* bank(int id){return (id&1)?"orbit1":"orbit0";}
static void restoreGame(){
 nvOK=nv.begin("fz-kessler",false);
 if(nvOK)for(int slot=0;slot<2;slot++){
  ks::Save last;
  if(nv.getBytesLength(bank(slot))==sizeof last&&nv.getBytes(bank(slot),&last,sizeof last)==sizeof last&&last.good()&&
    int32_t(last.seq-game.data.seq)>0)game.data=last;
 }
 game.saveError=!nvOK;
 game.begin();
}
static void saveGame(){
 ks::Save next=game.data;
 next.seq++;next.hash=next.sum();
 const char *key=bank(next.seq);
 ks::Save test;
 if(nvOK&&nv.putBytes(key,&next,sizeof next)==sizeof next&&nv.getBytes(key,&test,sizeof test)==sizeof test&&
    test.good()&&test.seq==next.seq){
    game.data=next;game.saveError=game.dirty=false;
 }else{game.saveError=true;game.saveIn=600;}
}
static void scan(){
 M5Cardputer.update();
 auto&keys=M5Cardputer.Keyboard.keysState();bool pressed[128]={};
 for(auto ch:keys.word){
  if(ch>='A'&&ch<='Z')ch+=32;
  if(uint8_t(ch)<128)pressed[uint8_t(ch)]=true;
 }
 pressed[8]=keys.del;pressed[9]=keys.tab;pressed[10]=keys.enter;pressed[32]=keys.space;
 if(M5Cardputer.BtnA.wasPressed())game.key(8);
 for(int i=1;i<128;i++)if(pressed[i]&&!held[i])game.key(i);
 memcpy(held,pressed,sizeof held);
}
static void effects(){
 int s=game.g.snd;game.g.snd=0;
 if(lum!=game.data.bright){lum=game.data.bright;M5Cardputer.Display.setBrightness(42+53*lum);}
 if(!audioOK)return;
 if(vol!=game.data.volume){vol=game.data.volume;M5Cardputer.Speaker.setVolume(vol*38);}
 if(sfxDelay)sfxDelay--;
 if(!s||!vol||(sfxDelay&&s<ks::ALERT))return;
 // Short synthesized mechanical transients. The speaker queues pointers, so retain three buffers.
 if(M5Cardputer.Speaker.isPlaying(uint8_t(0))>=2)return;
 static int16_t pcm[3][2400];static int slot=0;static uint32_t noise=1783;
 static const int freq[]={0,980,1640,330,750,450,103,1270,810,89,174,550,140};
 static const int length[]={0,260,490,320,670,1000,1170,1010,1640,1460,1890,2110,2370};
 auto out=pcm[slot];int n=length[s],phase=0,a0=0;
 bool grit=s==ks::BULLET||s==ks::BOOM||s==ks::ROCKET||s==ks::BLAST||s==ks::HIT;
 for(int i=0;i<n;++i){
  int delta=(s==ks::GET||s==ks::CLEAR)?n+i:n-i;
  phase=(phase+freq[s]*(delta+n/4)/n)&16383;
  int p=phase<8192?phase-4096:12288-phase;
  if(grit){int r=(ks::World::next(noise)>>18)-8192;a0=(a0*2+r)/3;p+=2*a0;}
  out[i]=int16_t(p*(n-i)/n);
 }
 if(M5Cardputer.Speaker.playRaw(out,n,16384,false,1,0,false))slot=(slot+1)%3;
 sfxDelay=n/550+1;
}
void setup(){
 auto config=M5.config();config.internal_imu=false;config.internal_spk=true;config.internal_mic=false;
 M5Cardputer.begin(config,true);
 auto &lcd=M5Cardputer.Display;
 lcd.setRotation(0);
 if(lcd.width()!=240||lcd.height()!=135)lcd.setRotation(1);
 lcd.setSwapBytes(true);
 audioOK=M5Cardputer.Speaker.begin();
 game.seed=esp_random();restoreGame();effects();clockAt=millis()-ks::TICK;
}
void loop(){
 scan();uint32_t t=millis();
 if(t-clockAt>=ks::TICK){
  if(t-clockAt>132)clockAt=t-132;
  do{game.tick();clockAt+=ks::TICK;}while(t-clockAt>=ks::TICK);
  effects();game.draw();
  M5Cardputer.Display.pushImage(0,0,240,135,game.pix);
  if(game.dirty&&!game.saveIn)saveGame();
 }
 delay(1);
}
