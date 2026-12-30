// FREEzzz TIDEFALL | M5Stack Cardputer ADV | offline 3v3
#include <M5Cardputer.h>
#include "App.h"

static tide::App app;
static bool held[128]={};
static bool speakerReady=false;
static uint32_t lastTick=0;

static void keyboard() {
    M5Cardputer.update();
    auto &keys=M5Cardputer.Keyboard.keysState();
    bool now[128]={};
    for (auto c:keys.word) {
        if (c>='A' && c<='Z') c+='a'-'A';
        if (uint8_t(c)<128) now[uint8_t(c)]=true;
    }
    now[8]=keys.del;
    now[9]=keys.tab;
    now[10]=keys.enter;
    now[32]=keys.space;
    for (int i=1;i<128;++i) {
        if (now[i] && !held[i]) app.key(char(i));
    }
    memcpy(held,now,sizeof held);
}

static void soundEffect() {
    static const uint16_t pitch[]={0,155,720,94,880,1320,315,120,105,410,1580,82};
    static const uint16_t duration[]={0,34,19,45,65,112,145,145,180,136,380,360};
    int id=int(app.game.sound);
    if (speakerReady && !app.muted && id) M5Cardputer.Speaker.tone(pitch[id],duration[id]);
    app.game.sound=tide::Silent;
}

static void paint() {
    app.render();
    M5Cardputer.Display.pushImage(0,0,240,135,&app.pix[0][0]);
}

void setup() {
    auto config=M5.config();
    config.internal_imu=false;
    config.internal_spk=true;
    config.internal_mic=false;
    M5Cardputer.begin(config,true);
    auto &lcd=M5Cardputer.Display;
    lcd.setRotation(0);
    // M5GFX 0.3.x reports landscape at 0. Older drivers exposed it at 1.
    if (lcd.width()!=240 || lcd.height()!=135) lcd.setRotation(1);
    lcd.setSwapBytes(true);
    lcd.setBrightness(160);
    speakerReady=M5Cardputer.Speaker.begin();
    if (speakerReady) M5Cardputer.Speaker.setVolume(74);
    app.seed=esp_random();
    paint();
    lastTick=millis();
}

void loop() {
    keyboard();
    uint32_t now=millis();
    if (now-lastTick>=tide::tickMs) {
        if (now-lastTick>160) lastTick=now-160;
        do {
            app.update(held);
            lastTick+=tide::tickMs;
        } while (now-lastTick>=tide::tickMs);
        soundEffect();
        paint();
    }
    delay(1);
}
