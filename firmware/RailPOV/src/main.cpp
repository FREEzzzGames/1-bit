#include <M5Cardputer.h>
#include <esp_system.h>
#include "Storage.h"
#include "Render.h"

namespace rail {
static Screen screen;
static Game game;
static IMU sensor;
static OneButton action;
static Journal journal;
static uint32_t lastPoll=0,lastPaint=0,lastStep=0,lastSave=0,lag=0;
static uint16_t seen=0,edges=0;
static bool panelOK=false,soundOK=false;
static int volume=-1;

void draw(){
    if(!panelOK)return;
    render(screen,game);
    M5.Display.pushImage(0,0,M5.Display.width(),M5.Display.height(),screen.pix);
}
void readKeys(){
    const auto& k=M5Cardputer.Keyboard.keysState();
    uint16_t mask=0;bool space=k.space;
    for(char c:k.word){mask|=service(c);if(c==' ')space=true;}
    bool down=ACTION_BUTTON==Button::Space?space:ACTION_BUTTON==Button::Enter?k.enter:M5Cardputer.BtnA.isPressed();
    action.sample(down,millis());edges|=mask&~seen;seen=mask;
}
void updateSound(){
    auto& a=game.audio;
    if(soundOK){
        const uint8_t level[]={0,16,30,50,73,102,138,178};
        int v=game.data.mute?0:game.data.volume;
        if(volume!=v){M5.Speaker.setVolume(level[v]);volume=v;}
        if(a.cut)M5.Speaker.stop();
        if(v)for(auto& c:a.slots)if(c.ptr)M5.Speaker.playRaw(c.ptr,c.count,c.hz,false,1,c.ch,true);
    }
    a.drain();
}
void commit(){
    if(!game.dirty)return;
    uint32_t now=millis();
    if(!game.requestSave&&now-lastSave<(game.urgent?850u:20000u))return;
    if(journal.save(game.data)){
        if(game.requestSave)game.note("NVS / SAVED");
        game.dirty=false;
    }else game.note("NVS / ERROR");
    lastSave=now;game.requestSave=game.urgent=false;
}
void stepGame(){
    uint16_t commands=edges;edges=0;
    auto& d=game.data;
    if(commands&(Cal|Axis)){
        int next=d.axis^int(bool(commands&Axis));
        if((commands&Cal)||!(d.calibrated&(1<<next)))sensor.begin();
        else sensor.apply(d.zero[next]);
        action.swallow();game.audio.stop();
    }
    bool present=M5.Imu.isEnabled();
    if(present){
        M5.Imu.update();
        const auto& raw=M5.Imu.getImuData();
        Sample s{{raw.accel.x,raw.accel.y,raw.accel.z},{raw.gyro.x,raw.gyro.y,raw.gyro.z}};
        if(sensor.update(s,DT,d.axis,d.flips)){
            d.zero[d.axis]=sensor.zero;d.calibrated|=1u<<d.axis;
            game.change(true);game.note(d.axis?"ZERO / DESK":"ZERO / HAND");
            action.swallow();
        }
    }
    game.cal=sensor.stable;game.calibrating=present&&sensor.calibrating;
    game.sensorError=!present||sensor.failed;
    game.tick(sensor.out,action.take(),commands,(seen&Reset)!=0);
    if(game.swallow||game.calibrating||game.sensorError)action.swallow();
}
void boot(){
    auto cfg=M5.config();cfg.internal_imu=true;cfg.internal_spk=true;cfg.internal_mic=false;
    M5Cardputer.begin(cfg,true);
    M5Cardputer.Display.setRotation(0);
    screen.portrait=M5.Display.width()==H&&M5.Display.height()==W;
    panelOK=screen.portrait||(M5.Display.width()==W&&M5.Display.height()==H);
    if(!panelOK){M5.Display.print("RAIL / LCD");return;}
    M5.Display.setSwapBytes(true);M5.Display.setBrightness(165);
    Data d;
    if(!journal.open(d))d.seed=esp_random()|1u;
    game.boot(d);
    if(d.calibrated&(1u<<d.axis))sensor.apply(d.zero[d.axis]);else sensor.begin();
    soundOK=M5.Speaker.begin()||M5.Speaker.isRunning();
    if(!journal.ok)game.note("NVS / ERROR");
    if(!soundOK)game.note("ES8311 / OFF");
    game.calibrating=sensor.calibrating;updateSound();draw();
    M5Cardputer.update();readKeys();action.swallow();edges=0;
    lastSave=millis();lastStep=lastPaint=lastPoll=micros();
}
void frame(){
    uint32_t now=micros();
    if(!panelOK||now-lastPoll<2500u){yield();return;}
    lastPoll=now;M5Cardputer.update();readKeys();
    // Unsigned subtraction tolerates micros() wrap. Bound a single catch-up to four ticks.
    uint32_t elapsed=now-lastStep;lastStep=now;
    lag+=bound<uint32_t>(elapsed,0,66666u)*HZ;
    if(lag<1000000u)return;
    while(lag>=1000000u){lag-=1000000u;stepGame();}
    updateSound();commit();
    if(now-lastPaint>=FRAME_US){lastPaint=now;draw();}
}
} // namespace rail
void setup(){rail::boot();}
void loop(){rail::frame();}
