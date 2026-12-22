#pragma once
#include <M5Cardputer.h>
#include <Preferences.h>
#include <esp_system.h>
#include "Display.h"

namespace handheld {
using namespace lumi;
static Panel buffer;
static Game game;
static Preferences store;
static bool persistent=false,ledAvailable=false,listening=false,haveSamples=false;
static int16_t samples[256];
static uint32_t prevUs=0,paintUs=0,battMs=0,saveMs=0,seenKeys=0,edge=0;
static uint32_t shakeMs=0,pending=0,serial=0;
static int activeRecord=-1;
static char typed=0,heldLetter=0;
static float cx=0,cy=0,ax=0,ay=0,gz=0,gyroZero=0,loudness=0;
static int previousLight=-1,previousVolume=-1;
static Ink previousLed=0xffff;
static const uint8_t brightness[]={72,130,193,255};
static const uint8_t volume[]={0,27,51,88,122};

uint32_t buttons(char& letter){
    auto& k=M5Cardputer.Keyboard.keysState();letter=0;
    uint32_t result=(k.enter?uint32_t(Confirm):0u)|(k.space?uint32_t(Action):0u);
    if(k.del)result|=Erase;
    if(M5Cardputer.BtnA.isPressed())result|=Action;
    for(char c:k.word){
        if(c>='A'&&c<='Z')c+='a'-'A';
        if((c>='a'&&c<='z')||(c>='0'&&c<='9'))letter=c;
        if(game.view==Typing)continue;
        if(c>='1'&&c<='8'){result|=Digit<<(c-'1');continue;}
        switch(c){
            case 'a':case ',':result|=West;break;
            case 'd':case '/':result|=East;break;
            case 'e':case ';':result|=Jump;break;
            case 'z':case '.':result|=Duck;break;
            case ' ':result|=Action;break;
            case 'q':result|=Back;break;
            case 'p':result|=BookKey;break;
            case 'm':result|=Volume;break;
            case 'k':result|=Cal;break;
            case 'h':result|=GuideKey;break;
            case 'b':result|=Light;break;
            case 't':result|=ImuKey;break;
            case 'i':result|=Axes;break;
            case 'v':result|=Voice;break;
            case 'l':result|=LedKey;break;
            case 'x':result|=Nests;break;
            case 's':result|=SaveKey;break;
            case 'n':result|=NameKey;break;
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
    if(!game.sense||!game.save.imu)return;
    M5.Imu.update();
    const auto& m=M5.Imu.getImuData();
    float x=m.accel.x,y=m.accel.y,z=m.accel.z;
    if(!isfinite(x+y+z+m.gyro.z))return;
    float k=elapsed/(.043f+elapsed);
    ax+=k*(x-cx-ax);ay+=k*(y-cy-ay);gz+=k*(m.gyro.z-gyroZero-gz);
    float u=deadZone(-ay),v=deadZone(-ax);
    int map=game.save.axis;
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
    if(game.listen&&!listening){
        M5.Speaker.stop();M5.Speaker.end();
        listening=M5.Mic.begin();
        if(!listening){game.listen=0;game.tell("НЕТ МИКРОФОНА");micOff();}
    }
    if(!game.listen&&listening)micOff();
    if(listening&&!M5.Mic.isRecording()){
        if(haveSamples){
            int32_t avg=0,absSum=0;
            for(int16_t q:samples)avg+=q;
            avg/=256;
            for(int16_t q:samples)absSum+=abs(int(q)-avg);
            loudness=bound((absSum/256.f-190.f)/2300.f,0.f,1.f);
        }
        haveSamples=M5.Mic.record(samples,256,16000);
        if(!haveSamples){game.listen=0;game.tell("ОШИБКА MIC");micOff();}
    }
    if(!listening){
        int level=game.save.volume;
        if(level!=previousVolume){
            M5.Speaker.setVolume(volume[level]);previousVolume=level;
            if(!level)M5.Speaker.stop();
        }
        if(game.hz&&level)M5.Speaker.tone(game.hz,game.duration,0,true);
    }
    game.hz=0;
}
void effects(){
    bool resting=game.idleTicks>5400&&game.atHome()&&!game.listen;
    int light=resting?44:brightness[game.save.light];
    if(previousLight!=light){previousLight=light;M5.Display.setBrightness(light);}
    Ink led=game.ledTime>0?game.lamp:dim(game.color(),5);
    if(game.view==Living&&game.pet().health<45)led=rose;
    if(listening)led=red;
    if(!game.save.led||resting||game.pet().sleeping)led=0;
    if(ledAvailable&&led!=previousLed){
        M5.Led.setColor(0,((led>>11)&31)<<3,((led>>5)&63)<<2,(led&31)<<3);
        previousLed=led;
    }
}
const char* recordKey(int idx){return idx==0?"home0":"home1";}
void loadFamily(){
    persistent=store.begin("fzlumi",false);
    if(!persistent)return;
    Record records[2]{};
    for(int k=0;k<2;k++){
        if(store.getBytesLength(recordKey(k))==sizeof(Record))
            store.getBytes(recordKey(k),&records[k],sizeof(Record));
    }
    activeRecord=latest(records[0],records[1]);
    if(activeRecord>=0){game.save=records[activeRecord].family;serial=records[activeRecord].serial;}
}
void saveFamily(){
    if(!game.needsSave)return;
    if(!persistent){
        if(game.saveNow)game.tell("ЗАПИСЬ НЕДОСТУПНА");
        game.saveNow=false;return;
    }
    uint32_t ms=millis();
    if(!game.saveNow&&(ms-saveMs<1900||game.view==Playing))return;
    bool urgent=game.saveNow;game.saveNow=false;
    int k=activeRecord==0?1:0;
    Record out{};out.family=game.save;out.serial=serial+1;out.check=out.digest();
    saveMs=ms;
    Record back{};
    if(out.valid()&&store.putBytes(recordKey(k),&out,sizeof(out))==sizeof(out)
       &&store.getBytes(recordKey(k),&back,sizeof(back))==sizeof(back)
       &&back.valid()&&back.serial==out.serial&&back.check==out.check){
        activeRecord=k;serial=out.serial;game.needsSave=false;
        if(urgent&&game.tipTime==0&&game.atHome())game.tell("СОХРАНЕНО",55);
    }else{game.tell("ОШИБКА ЗАПИСИ");persistent=false;}
}
void draw(const Input& in={}){
    buffer.render(game,in);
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
    loadFamily();game.boot(esp_random());game.sense=M5.Imu.isEnabled();
    game.battery=M5.Power.getBatteryLevel();
    ledAvailable=M5.Led.begin();
    if(ledAvailable){M5.Led.setAutoDisplay(true);M5.Led.setBrightness(55);}
    effects();draw();M5.Speaker.begin();zero();
    if(!persistent)game.tell("БЕЗ СОХРАНЕНИЯ",220);
    else if(!game.sense)game.tell("КЛАВИШИ A D E Z");
    M5Cardputer.update();seenKeys=buttons(heldLetter);prevUs=paintUs=micros();battMs=millis();
}
void frame(){
    M5Cardputer.update();
    uint32_t us=micros(),dt=us-prevUs;prevUs=us;
    dt=bound<uint32_t>(dt,0,100000);
    char c=0;uint32_t held=buttons(c);
    edge|=held&~seenKeys;seenKeys=held;
    if(c&&heldLetter!=c&&game.view==Typing)typed=c;
    heldLetter=c;
    pending+=dt;
    if(pending<16667){delay(1);return;}
    Input in;in.held=held;in.tap=edge;edge=0;in.wind=loudness;in.letter=typed;typed=0;
    sensor(in,pending*.000001f);
    while(pending>=16667){
        game.tick(in);in.tap=0;in.shake=false;in.letter=0;pending-=16667;
    }
    if(game.recenter){game.recenter=false;zero();prevUs=micros();pending=0;}
    audio();effects();saveFamily();
    if(millis()-battMs>25000 && game.view!=Playing){game.battery=M5.Power.getBatteryLevel();battMs=millis();}
    uint32_t target=game.view==Playing?15000u:game.idleTicks>5400&&game.atHome()?95000u:30500u;
    if(us-paintUs>=target){paintUs=us;draw(in);}
    delay(1);
}
} // namespace handheld
