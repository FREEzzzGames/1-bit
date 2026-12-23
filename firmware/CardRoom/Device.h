#pragma once
#include <M5Cardputer.h>
#include <Preferences.h>
#include <esp_system.h>
#include "Arcade.h"
#include "Music.h"
#include "Export.h"
#include <SPI.h>
#include <SD.h>

namespace handheld {
using namespace room;
static Screen buffer;
static Arcade game;
static Preferences store;
static bool persistent=false;

static uint32_t prevUs=0,paintUs=0,battMs=0,saveMs=0,seenKeys=0,edge=0;

static uint32_t pending=0;
static int previousLight=-1,previousVolume=-1;
static const uint8_t brightness[]={55,100,168,230};
static const uint8_t volume[]={0,14,26,42,64,84,108,140,178};

uint32_t buttons(){
    auto& k=M5Cardputer.Keyboard.keysState();
    uint32_t result=(k.enter?uint32_t(Fire):0u)|(k.space?uint32_t(Fire):0u);
    if(k.del)result|=Exit;
    if(M5Cardputer.BtnA.isPressed())result|=Fire;
    for(char c:k.word){
        result|=keyFor(c);
    }
    return result;
}
static SoundBank bank;
void audio(){
    int level=game.settings.get(Volume);
    if(level!=previousVolume){
        M5.Speaker.setVolume(volume[level]);previousVolume=level;
        if(!level)M5.Speaker.stop();
    }
    if(game.s.cut){M5.Speaker.stop();game.s.cut=false;}
    if(level&&game.speaker){
        for(int i=0;i<game.s.nNotes;i++){
            const auto &n=game.s.notes[i];
            auto clip=bank.sample(n);
            M5.Speaker.playRaw(clip.data,clip.count,clip.rate,false,1,clip.channel,true);
        }
    }
    game.s.nNotes=0;
}
void effects(){
    int light=brightness[game.settings.get(Light)];
    if(light!=previousLight){previousLight=light;M5.Display.setBrightness(light);}
}
void save(){
    if(!game.needsSave||!persistent)return;
    uint32_t ms=millis();if(ms-saveMs<700&&!game.urgent)return;
    saveMs=ms;game.urgent=false;
    if(store.putBytes("cfg1",&game.settings,sizeof(Settings))==sizeof(Settings))game.needsSave=false;
    else {persistent=false;game.status("ОШИБКА ЗАПИСИ");}
}
bool fileWrite(void* handle,const char* data,size_t count){
    File& f=*static_cast<File*>(handle);
    return f.write(reinterpret_cast<const uint8_t*>(data),count)==count;
}
bool writeSD(bool journal){
    static bool mounted=false;
    if(!mounted){
        SPI.begin(40,39,14,12);
        mounted=SD.begin(12,SPI,25000000);
    }
    if(!mounted)return false;
    if(!SD.exists("/CARDROOM")&&!SD.mkdir("/CARDROOM"))return false;
    char path[44]={};
    static int sequence=1;
    if(journal)strcpy(path,"/CARDROOM/ROUNDS.CSV");
    else {
        do{
            if(sequence>99999)return false;
            snprintf(path,sizeof(path),"/CARDROOM/CR%05d.CSV",sequence++);
        }while(SD.exists(path));
    }
    File f=SD.open(path,journal?FILE_APPEND:FILE_WRITE);
    if(!f){SD.end();mounted=false;return false;}
    Csv csv{fileWrite,&f};
    if(journal){
        if(!f.size())csv.print("\xEF\xBB\xBF%s",roundHeader);
        csv.round(game.settings,0);
    }else csv.stats(game.settings,game.session);
    f.flush();
    bool success=csv.ok&&f.getWriteError()==0;
    f.close();
    if(success&&!journal)game.status(path+10);
    if(!success){SD.end();mounted=false;}
    return success;
}
void cardIO(){
    if(game.appendRequested){
        game.appendRequested=false;
        if(!writeSD(true)){
            game.status("ОШИБКА SD  ЛОГ ВЫКЛ");
            game.settings.param[Journal]=0;game.needsSave=true;
        }
    }
    if(game.exportRequested){
        game.exportRequested=false;
        if(!writeSD(false))game.status("ОШИБКА КАРТЫ SD");
    }
}
void draw(){
    game.render(buffer);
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
    persistent=store.begin("fzcardroom",false);
    if(persistent&&store.getBytesLength("cfg1")==sizeof(Settings))
        store.getBytes("cfg1",&game.settings,sizeof(Settings));
    game.boot(esp_random());
    game.battery=M5.Power.getBatteryLevel();
    effects();draw();
    game.speaker=M5.Speaker.begin()||M5.Speaker.isRunning();bank.prepare();M5.Speaker.setVolume(volume[game.settings.get(Volume)]);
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
    audio();effects();cardIO();save();
    if(millis()-battMs>25000 && game.page!=Play){game.battery=M5.Power.getBatteryLevel();battMs=millis();}
    uint32_t target=game.page==Play?32000u:40000u;
    if(us-paintUs>=target){
        paintUs=us;
        game.render(buffer);
        M5.Display.pushImage(0,0,M5.Display.width(),M5.Display.height(),buffer.pix);
        delay(1);
    }
}
} // namespace handheld
