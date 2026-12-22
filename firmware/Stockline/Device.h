#pragma once
#include <M5Cardputer.h>
#include <Preferences.h>
#include <esp_system.h>
#include "Arcade.h"
#include "Sound.h"

namespace handheld {
using namespace stock;
static Screen buffer;
static Arcade game;
static Preferences store;
static bool persistent=false,ledAvailable=false;

static uint32_t prevUs=0,paintUs=0,battMs=0,saveMs=0,seenKeys=0,edge=0;

static uint32_t pending=0;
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
        result|=keyFor(c);
    }
    return result;
}
static SoundBank bank;
void audio(){
    int level=game.settings.volume;
    if(level!=previousVolume){
        M5.Speaker.setVolume(volume[level]);previousVolume=level;
        if(!level)M5.Speaker.stop();
    }
    if(level){
        for(int i=0;i<game.s.nNotes;i++){
            const auto &n=game.s.notes[i];
            auto clip=bank.sample(n);
            M5.Speaker.playRaw(clip.data,clip.count,clip.rate,false,1,clip.channel,true);
        }
    }
    game.s.nNotes=0;
    if(level&&game.page==Play&&!game.race.done){
        if(M5.Speaker.isPlaying(0)<2){
            const auto &car=game.race.cars[0];
            const auto *pcm=bank.engine(car.rpm(),car.gas,car.skid);
            M5.Speaker.playRaw(pcm,SoundBank::block,16000,false,1,0,false);
        }
    }
}
void effects(){
    if(previousLight!=game.settings.light){
        previousLight=game.settings.light;
        M5.Display.setBrightness(brightness[previousLight]);
    }
    Ink led=game.s.flash>0?game.s.led:dim(game.s.a,4);
    if(!game.settings.led)led=0;
    if(ledAvailable&&led!=previousLed){
        M5.Led.setColor(0,((led>>11)&31)<<3,((led>>5)&63)<<2,(led&31)<<3);
        previousLed=led;
    }
}
void save(){
    if(!game.needsSave||!persistent)return;
    // Defer flash writes until stopped or during the countdown.
    if(game.page==Play&&game.race.lights==0)return;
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
    auto cfg=M5.config();cfg.internal_imu=false;cfg.internal_spk=true;cfg.internal_mic=false;
    M5Cardputer.begin(cfg,true);
    M5Cardputer.Display.setRotation(0);
    buffer.wide=M5.Display.width()==H&&M5.Display.height()==W;
    if(!buffer.wide&&(M5.Display.width()!=W||M5.Display.height()!=H)){
        M5.Display.fillScreen(0);M5.Display.setCursor(3,8);M5.Display.print("Panel size error");
        while(true)delay(100);
    }
    M5.Display.setSwapBytes(true);
    persistent=store.begin("fzstockline",false);
    if(persistent&&store.getBytesLength("cfg1")==sizeof(Settings))
        store.getBytes("cfg1",&game.settings,sizeof(Settings));
    game.boot(esp_random());
    game.battery=M5.Power.getBatteryLevel();
    ledAvailable=M5.Led.begin();
    if(ledAvailable){M5.Led.setAutoDisplay(true);M5.Led.setBrightness(55);}
    effects();draw();
    M5.Speaker.begin();bank.prepare();
    if(!persistent)game.status("БЕЗ СОХРАНЕНИЯ");
    M5Cardputer.update();seenKeys=buttons();prevUs=paintUs=micros();battMs=millis();
}
void frame(){
    M5Cardputer.update();
    uint32_t us=micros(),dt=us-prevUs;prevUs=us;
    dt=bound<uint32_t>(dt,0,83335);
    uint32_t held=buttons();
    edge|=held&~seenKeys;seenKeys=held;

    pending+=dt;
    if(pending<16667){delay(1);return;}
    Input in;in.held=held;in.tap=edge;edge=0;
    while(pending>=16667){
        game.tick(in);in.tap=0;pending-=16667;
    }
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
