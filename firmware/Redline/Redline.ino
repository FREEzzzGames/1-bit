// FREEzzz REDLINE | Cardputer ADV | M5Launcher application
#include <M5Cardputer.h>
#include <Preferences.h>
#include "App.h"

struct Flash {
 Preferences nv;
 bool ready=false;
 void begin(){ready=nv.begin("fz-redline",false);}
 const char*slot(int i){return i?"garageB":"garageA";}
 bool read(int i,rl::Record&r){
  return ready&&nv.getBytesLength(slot(i))==sizeof r&&nv.getBytes(slot(i),&r,sizeof r)==sizeof r;
 }
 bool write(int i,const rl::Record&r){return ready&&nv.putBytes(slot(i),&r,sizeof r)==sizeof r;}
};
static Flash flash;
static rl::Saves<Flash> saves{flash};
static rl::App app;
static rl::Synth synth;
static rl::Sound parameters;
static portMUX_TYPE audioLock=portMUX_INITIALIZER_UNLOCKED;
static bool held[128]={};
static uint32_t updated=0,painted=0;

static void publish(){
 rl::Sound snap=app.sound();
 portENTER_CRITICAL(&audioLock);parameters=snap;portEXIT_CRITICAL(&audioLock);
}
static void audioThread(void*){
 constexpr int samples=384;
 static int16_t pcm[3][samples];
 int slot=0;
 for(;;){
  if(M5Cardputer.Speaker.isPlaying(uint8_t(0))<2){
   rl::Sound snap;
   portENTER_CRITICAL(&audioLock);snap=parameters;portEXIT_CRITICAL(&audioLock);
   synth.render(snap,pcm[slot],samples);
   if(M5Cardputer.Speaker.playRaw(pcm[slot],samples,rl::hz,false,1,0,false))slot=(slot+1)%3;
  }
  vTaskDelay(1);
 }
}
static void scanKeys(uint32_t now){
 M5Cardputer.update();auto&keys=M5Cardputer.Keyboard.keysState();
 bool down[128]={};static uint32_t repeat[128]={};
 for(auto c:keys.word){if(c>='A'&&c<='Z')c+='a'-'A';if(uint8_t(c)<128)down[uint8_t(c)]=true;}
 down[8]=keys.del;down[9]=keys.tab;down[10]=keys.enter;down[32]=keys.space;
 if(M5Cardputer.BtnA.wasPressed())app.key(8);
 for(int i=1;i<128;i++)if(down[i]){
  if(!held[i]){app.key(char(i));repeat[i]=now+360;}
  else if(int32_t(now-repeat[i])>=0&&(i=='-'||i=='='||(app.paused()&&strchr("adez;.,/",i)))){
   app.key(char(i));repeat[i]=now+145;
  }
 }
 memcpy(held,down,sizeof held);
}
void setup(){
 auto config=M5.config();
 config.internal_imu=false;config.internal_spk=true;config.internal_mic=false;
 M5Cardputer.begin(config,true);
 M5Cardputer.Display.setRotation(0);
 M5Cardputer.Display.setSwapBytes(true);
 flash.begin();saves.load(app.o);app.begin();
 app.saveError=!flash.ready;
 M5Cardputer.Display.setBrightness(app.illumination());
 app.draw();app.present(M5Cardputer.Display);
 synth.begin();publish();
 if(M5Cardputer.Speaker.begin()){
  M5Cardputer.Speaker.setVolume(205);
  app.audioError=xTaskCreatePinnedToCore(audioThread,"rl-pcm",5120,nullptr,3,nullptr,0)!=pdPASS;
 }else app.audioError=true;
 updated=painted=millis();
}
void loop(){
 static int backlight=-1;
 uint32_t now=millis();scanKeys(now);
 if(now-updated>200)updated=now-200;
 while(now-updated>=10){
  app.tick({held['e'],held['z'],held['c'],held['h'],held['x']});updated+=10;
 }
 publish();
 if(now-painted>=33){
  painted=now;
  int level=app.illumination();
  if(level!=backlight){backlight=level;M5Cardputer.Display.setBrightness(level);}
  app.draw();app.present(M5Cardputer.Display);
 }
 if(app.saveIn==1){
  app.saveError=!saves.commit(app.o);
  app.saveIn=app.saveError?3000:0;
 }
 delay(1);
}
