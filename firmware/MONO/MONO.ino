// FREEzzz MONO | M5Stack Cardputer ADV | application image for M5Launcher
#include <M5Cardputer.h>
#include <SPI.h>
#include <SD.h>
#include "Studio.h"
#include "Visual.h"
using namespace mono;

static Studio studio;
static Visual screen;
static View front,back;
static QueueHandle_t commands,views;
static bool down[128]{},usedMute=false;
static uint32_t nextKey[128]{};
static uint32_t bootAt=0,lastPaint=0,lastBattery=0;
static int charge=-1;
static bool failed=false;

// Only this task owns the session, SD handles and the audio buffers.
// The other core receives independent snapshots for the full-frame renderer.
static void audioTask(void*){
 auto&sp=M5Cardputer.Speaker;auto&mic=M5Cardputer.Mic;
 bool mounted=SD.begin(12,SPI,25000000,"/sd",14,false);
 if(!mounted){SD.end();mounted=SD.begin(12,SPI,10000000,"/sd",14,false);}
 studio.start(mounted);
 mic.end();sp.end();
 auto sc=sp.config();sc.sample_rate=Hz;sc.dma_buf_len=128;sc.dma_buf_count=5;
 sc.task_priority=5;sc.task_pinned_core=0;sp.config(sc);
 auto mc=mic.config();mc.sample_rate=Hz;mc.dma_buf_len=256;mc.dma_buf_count=6;
 mc.task_priority=5;mc.task_pinned_core=0;mic.config(mc);
 studio.spkError=!sp.begin();int lastVol=-1;
 static int16_t pcm[3][Block],input[3][768];
 int ring=0,rd=0,wr=0,pending=0;bool capturing=false;
 uint32_t paint=0,dropUntil=0,previous=0;
 for(;;){
  Input evt;
  for(int n=0;n<24&&xQueueReceive(commands,&evt,0)==pdTRUE;n++)studio.key(evt);
  uint32_t t=millis();studio.now=t;
  if(studio.mic&&!capturing){
   sp.end();rd=wr=pending=0;
   capturing=mic.begin();
   if(!capturing){
    mic.end();studio.finishWrite(false);studio.msg("MIC START FAILED");studio.spkError=!sp.begin();lastVol=-1;
   }
  }
  if(capturing){
   if(studio.wantMic){
    while(pending>int(mic.isRecording())){
     studio.capture(input[rd],768);rd=(rd+1)%3;--pending;
    }
    while(studio.wantMic&&pending<2){
     if(!mic.record(input[wr],768,Hz)){studio.wantMic=false;studio.writer.error=true;break;}
     wr=(wr+1)%3;++pending;
    }
   }
   if(!studio.wantMic){
    uint32_t start=millis();while(mic.isRecording()&&millis()-start<150)delay(1);
    while(pending>int(mic.isRecording())&&!studio.writer.error){
     studio.capture(input[rd],768);rd=(rd+1)%3;--pending;
    }
    mic.end();capturing=false;
    studio.finishWrite(!studio.waiting);studio.spkError=!sp.begin();lastVol=-1;previous=0;
   }
  }else if(studio.rendering){
   for(int j=0;j<8&&studio.rendering;j++)studio.offline(pcm[ring]);
   previous=0;
  }else{
   if(lastVol!=studio.s.volume){lastVol=studio.s.volume;sp.setVolume(lastVol);}
   if(!studio.spkError&&sp.isPlaying(uint8_t(0))<2){
    studio.audio(pcm[ring],Block);
    uint32_t sent=millis();
    if(previous&&sent-previous>19&&studio.running)dropUntil=sent+900;
    previous=sent;
    if(sp.playRaw(pcm[ring],Block,Hz,false,1,0,false))ring=(ring+1)%3;
    else dropUntil=sent+900;
   }
  }
  t=millis();
  if(t-paint>=33){
   paint=t;studio.underrun=int32_t(dropUntil-t)>0;
   studio.view(back,t);xQueueOverwrite(views,&back);
  }
  vTaskDelay(1);
 }
}
static void sendKey(int key,int mods,int tilt,uint32_t now){
 Input e{key,mods,tilt,now};
 if(xQueueSend(commands,&e,0)!=pdTRUE&&key<0)xQueueSend(commands,&e,pdMS_TO_TICKS(5));
}
static void readControls(uint32_t now){
 M5Cardputer.update();
 auto&kb=M5Cardputer.Keyboard;auto&k=kb.keysState();
 bool keys[128]{};
 for(auto&pos:kb.keyList()){
  if(unsigned(pos.x)>=14||unsigned(pos.y)>=4)continue;
  unsigned char c=kb.getKeyValue(pos).value_first;
  if(c>=32&&c<127)keys[c]=true;
 }
 keys[KBack]=k.del;keys[KTab]=k.tab;keys[KReturn]=k.enter;keys[' ']=k.space;
 int mods=(k.shift?Shift:0)|(k.fn?Fn:0)|(k.ctrl?Ctrl:0)|(k.alt?Alt:0)|(k.opt?Opt:0)
         |(keys['m']?Mute:0)|(keys['\'']?Solo:0)|(keys['p']?Repeat:0);
 static int old=-1,lastTilt=0;static uint32_t imuAt=0;int tilt=lastTilt;
 if(k.opt&&now-imuAt>24){
  imuAt=now;float ax=0,ay=0,az=0;
  if(M5.Imu.getAccel(&ax,&ay,&az))tilt=bound(50+int(ax*90),0,100);
 }
 if(mods!=old||abs(tilt-lastTilt)>1){
  sendKey(0,mods,tilt,now);old=mods;lastTilt=tilt;
 }
 if(M5Cardputer.BtnA.wasPressed())sendKey(' ',Fn,0,now);
 for(int j=0;j<16;j++){
  int c=Keys[j];
  if(down[c]&&!keys[c])sendKey(-1-j,mods,0,now);
  if(keys[c]&&keys['m'])usedMute=true;
 }
 if(down['m']&&!keys['m']){if(!usedMute)sendKey('m',mods,0,now);usedMute=false;}
 for(int c=1;c<128;c++)if(keys[c]&&c!='m'&&c!='p'&&c!='\''){
  if(!down[c]){sendKey(c,mods,0,now);nextKey[c]=now+360;}
  else if(strchr("-=;,./",c)&&int32_t(now-nextKey[c])>=0){sendKey(c,mods,0,now);nextKey[c]=now+80;}
 }
 memcpy(down,keys,sizeof down);
}
static void presentFrame(){
 auto&lcd=M5Cardputer.Display;
 lcd.startWrite();
 if(lcd.width()==240)lcd.pushImage(0,0,240,135,screen.pixels);
 else{
  static Ink strip[8][135];
  for(int x=0;x<240;x+=8){
   for(int i=0;i<8;i++)for(int y=0;y<135;y++)strip[i][134-y]=screen.pixels[240*y+x+i];
   lcd.pushImage(0,x,135,8,&strip[0][0]);
  }
 }
 lcd.endWrite();
}
void setup(){
 auto config=M5.config();config.internal_imu=true;config.internal_spk=true;config.internal_mic=true;
 M5Cardputer.begin(config,true);
 auto&lcd=M5Cardputer.Display;lcd.setRotation(0);lcd.setSwapBytes(true);lcd.setBrightness(175);
 screen.pixels=(Ink*)malloc(240*135*sizeof(Ink));
 commands=xQueueCreate(48,sizeof(Input));views=xQueueCreate(1,sizeof(View));
 SPI.begin(40,39,14,12);
 bootAt=millis();
 failed=!screen.pixels||!commands||!views||xTaskCreatePinnedToCore(audioTask,"MonoAudio",14336,nullptr,3,nullptr,0)!=pdPASS;
 if(failed){lcd.fillScreen(0);lcd.setCursor(3,10);lcd.print("MONO: RAM ERROR");}
}
void loop(){
 if(failed){delay(100);return;}
 uint32_t now=millis();
 if(front.ready)readControls(now);
 if(now-lastPaint>=33){
  lastPaint=now;
  xQueueReceive(views,&front,0);
  if(now-lastBattery>5000||charge<0){
   lastBattery=now;charge=M5Cardputer.Power.getBatteryLevel();if(charge<0)charge=0;
  }
  if(now-bootAt<950||!front.ready)screen.intro(now-bootAt);
  else{
   static int light=-1;
   if(front.light!=light){light=front.light;M5Cardputer.Display.setBrightness(light);}
   screen.draw(front,now,charge);
  }
  presentFrame();
 }
 delay(1);
}

