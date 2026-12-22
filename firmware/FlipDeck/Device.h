#pragma once
#include <M5Cardputer.h>
#include <Preferences.h>
#include <esp_system.h>
#include "Arcade.h"

namespace handheld {
using namespace flip;
static Screen buffer;
static Arcade game;
static Preferences store;
static bool persistent=false,ledAvailable=false,listening=false,haveSamples=false;
static int16_t samples[256];
static uint32_t prevUs=0,paintUs=0,battMs=0,saveMs=0,seenKeys=0,edge=0;
static uint32_t shakeMs=0;
static uint32_t pending=0;
static float cx=0,cy=0,ax=0,ay=0,gz=0,gyroZero=0,loudness=0;
static int previousLight=-1,previousVolume=-1;
static Ink previousLed=0xffff;
static const uint8_t brightness[]={78,133,190,255};
static const uint8_t volume[]={0,32,63,103,158};

uint32_t buttons(){
    auto& k=M5Cardputer.Keyboard.keysState();
    uint32_t result=(k.enter?uint32_t(AcceptKey):0u)|(k.space?uint32_t(Fire):0u);
    if(k.del)result|=Exit;
    if(M5Cardputer.BtnA.isPressed())result|=Fire;
    for(char c:k.word){
        if(c>='A'&&c<='Z')c+='a'-'A';
        if(c>='0'&&c<='9'){result|=Key1<<(c=='0'?9:c-'1');continue;}
        switch(c){
            case 'a':case ',':result|=Left;break;
            case 'd':case '/':result|=Right;break;
            case 'e':case 'w':case ';':result|=Up;break;
            case 'z':case 's':case '.':result|=Down;break;
            case ' ':result|=Fire;break;
            case 'q':result|=Exit;break;
            case 'p':result|=Pause;break;
            case 'r':result|=Reset;break;
            case 'c':result|=Color;break;
            case 'm':result|=Sound;break;
            case 'k':result|=Cal;break;
            case 'h':result|=Help;break;
            case 'b':result|=Light;break;
            case 't':result|=Tilt;break;
            case 'i':result|=Axis;break;
            case 'v':result|=Voice;break;
            case 'l':result|=Led;break;
            case 'f':result|=Flip;break;
        }
    }
    return result;
}
void zero(){
    if(!game.sense)return;
    float x=0,y=0,z=0;
    for(int i=0;i<24;i++){
        M5.Imu.update();const auto& m=M5.Imu.getImuData();
        x+=m.accel.x;y+=m.accel.y;z+=m.gyro.z;delay(5);
    }
    cx=x/24.f;cy=y/24.f;gyroZero=z/24.f;ax=ay=gz=0;
    if(!isfinite(cx+cy+gyroZero))game.sense=false;
}
float deadZone(float v){
    if(fabsf(v)<.044f)return 0;
    return bound((v-copysignf(.044f,v))*3.05f,-1.f,1.f);
}
void sensor(Input& in,float elapsed){
    if(!game.sense||!game.settings.imu)return;
    M5.Imu.update();
    const auto& m=M5.Imu.getImuData();
    float x=m.accel.x,y=m.accel.y,z=m.accel.z;
    if(!isfinite(x+y+z+m.gyro.z))return;
    float k=elapsed/(.043f+elapsed);
    ax+=k*(x-cx-ax);ay+=k*(y-cy-ay);gz+=k*(m.gyro.z-gyroZero-gz);
    // Portrait, keyboard to the left. Axis permutations are selectable in the guide.
    float u=deadZone(-ay),v=deadZone(-ax);
    int map=game.settings.axis;
    if(map&4){float tmp=u;u=v;v=tmp;}
    in.x=(map&1)?-u:u;in.y=(map&2)?-v:v;in.twist=gz;
    uint32_t ms=millis();
    if(x*x+y*y+z*z>3.1f&&ms-shakeMs>530){in.shake=true;shakeMs=ms;}
}
void micOff(){
    M5.Mic.end();memset(samples,0,sizeof(samples));haveSamples=listening=false;
    loudness=0;M5.Speaker.begin();previousVolume=-1;
}
void audio(){
    if(game.s.mic&&!listening){
        M5.Speaker.stop();M5.Speaker.end();
        listening=M5.Mic.begin();
        if(!listening){game.s.mic=false;game.status("НЕТ МИКРОФОНА");micOff();}
    }
    if(!game.s.mic&&listening)micOff();
    if(listening&&!M5.Mic.isRecording()){
        if(haveSamples){
            int32_t avg=0,absSum=0;
            for(int16_t q:samples)avg+=q;
            avg/=256;
            for(int16_t q:samples)absSum+=abs(int(q)-avg);
            loudness=bound((absSum/256.f-205.f)/2200.f,0.f,1.f);
        }
        // Only a short RAM buffer is used for intensity. No files or network.
        haveSamples=M5.Mic.record(samples,256,16000);
        if(!haveSamples){game.s.mic=false;game.status("ОШИБКА MIC");micOff();}
    }
    if(!listening){
        int level=game.settings.volume;
        if(level!=previousVolume){
            M5.Speaker.setVolume(volume[level]);previousVolume=level;
            if(!level)M5.Speaker.stop();
        }
        if(game.s.note&&level)M5.Speaker.tone(game.s.note,game.s.ms,0,true);
    }
    game.s.note=0;
}
void effects(){
    if(previousLight!=game.settings.light){
        previousLight=game.settings.light;
        M5.Display.setBrightness(brightness[previousLight]);
    }
    Ink led=game.s.flash>0?game.s.led:dim(game.s.a,4);
    if(listening)led=red;
    if(!game.settings.led)led=0;
    if(ledAvailable&&led!=previousLed){
        M5.Led.setColor(0,((led>>11)&31)<<3,((led>>5)&63)<<2,(led&31)<<3);
        previousLed=led;
    }
}
void save(){
    if(!game.needsSave||!persistent)return;
    // Keep writes off the pinball physics path.
    if(game.page==Play)return;
    uint32_t ms=millis();if(ms-saveMs<450)return;
    saveMs=ms;
    if(store.putBytes("cfg1",&game.settings,sizeof(Settings))==sizeof(Settings))game.needsSave=false;
    else {persistent=false;game.status("ОШИБКА ЗАПИСИ");}
}
void draw(){
    game.render(buffer,Input{});
    M5.Display.pushImage(0,0,M5.Display.width(),M5.Display.height(),buffer.pix);
}
void boot(){
    auto cfg=M5.config();cfg.internal_imu=true;cfg.internal_spk=true;cfg.internal_mic=true;
    M5Cardputer.begin(cfg,true);
    M5Cardputer.Display.setRotation(0);
    buffer.wide=M5.Display.width()==H&&M5.Display.height()==W;
    if(!buffer.wide&&(M5.Display.width()!=W||M5.Display.height()!=H)){
        M5.Display.fillScreen(0);M5.Display.setCursor(3,8);M5.Display.print("Panel size error");
        while(true)delay(100);
    }
    M5.Display.setSwapBytes(true);
    persistent=store.begin("fzflipdeck",false);
    if(persistent&&store.getBytesLength("cfg1")==sizeof(Settings))
        store.getBytes("cfg1",&game.settings,sizeof(Settings));
    game.boot(esp_random());game.sense=M5.Imu.isEnabled();
    game.battery=M5.Power.getBatteryLevel();
    ledAvailable=M5.Led.begin();
    if(ledAvailable){M5.Led.setAutoDisplay(true);M5.Led.setBrightness(55);}
    effects();draw();
    M5.Speaker.begin();zero();
    if(!persistent)game.status("БЕЗ СОХРАНЕНИЯ");
    else if(!game.sense)game.status("КЛАВИШИ A D E Z");
    M5Cardputer.update();seenKeys=buttons();prevUs=paintUs=micros();battMs=millis();
}
void frame(){
    M5Cardputer.update();
    uint32_t us=micros(),dt=us-prevUs;prevUs=us;
    dt=bound<uint32_t>(dt,0,50000);
    uint32_t held=buttons();
    edge|=held&~seenKeys;seenKeys=held;
    pending+=dt;
    if(pending<8333){delay(1);return;}
    Input in;in.held=held;in.tap=edge;edge=0;in.wind=loudness;
    sensor(in,pending*.000001f);
    while(pending>=8333){
        game.tick(in);in.tap=0;in.shake=false;pending-=8333;
    }
    if(game.recenter){game.recenter=false;zero();prevUs=micros();pending=0;}
    audio();effects();save();
    if(millis()-battMs>25000 && game.page!=Play){game.battery=M5.Power.getBatteryLevel();battMs=millis();}
    uint32_t target=game.page==Play?16000u:30000u;
    if(us-paintUs>=target){
        paintUs=us;
        game.render(buffer,in);
        M5.Display.pushImage(0,0,M5.Display.width(),M5.Display.height(),buffer.pix);
        delay(1);
    }
}
} // namespace handheld
