// FREEzzz KINETIC — Cardputer ADV. The simulation and the entire 135 x 240
// image come from kinetic.frame, compiled by Blood. This file drives I/O.
#include <M5Cardputer.h>
#include "machine.h"

#ifdef SET_LOOP_TASK_STACK_SIZE
SET_LOOP_TASK_STACK_SIZE(16384);
#endif

static uint8_t *pixels;
static uint16_t rgb[256], strip[240 * 9];
static int previousPalette=-1, previousLight=-1;
static bool landscapeBus=false, speaker=false, motion=false;
static float originX=0,originY=0,originZ=0;
static int tiltX=0,tiltY=0,twist=0;
static uint32_t due,held,latch;
static int16_t samples[2][288];

static void zeroTilt() {
    float x=0,y=0,z=0;
    int count=0;
    if(motion) for(int i=0;i<20;i++) {
        if(M5.Imu.update()) {
            auto d=M5.Imu.getImuData();
            x+=d.accel.x;
            y+=d.accel.y;
            z+=d.gyro.z;
            count++;
        }
        delay(5);
    }
    if(count) {
        originX=x/count;
        originY=y/count;
        originZ=z/count;
    }
    tiltX=tiltY=twist=0;
}

static void sampleMotion() {
    if(!motion) return;
    if(!M5.Imu.update()) { twist=0; return; }
    auto d=M5.Imu.getImuData();
    // Turning the handheld clockwise puts its keyboard to the left.
    tiltX=constrain(int((originY-d.accel.y)*320),-180,180);
    tiltY=constrain(int((originX-d.accel.x)*320),-180,180);
    twist=constrain(int(originZ-d.gyro.z),-500,500);
}

static uint32_t keys() {
    auto &key=M5Cardputer.Keyboard.keysState();
    uint32_t m=0;
    if(key.space || M5Cardputer.BtnA.isPressed()) m|=1;
    if(key.enter) m|=2;
    if(key.tab) m|=64;
    static const char pad[]="1234qwerasdfzxcv";
    static const char nav[]="adwstpmkiljo";
    for(char ch:key.word) {
        if(ch>='A' && ch<='Z') ch+='a'-'A';
        if(!ch) continue;
        const char *cap=strchr(pad,ch);
        const char *control=strchr(nav,ch);
        if(cap) m|=1UL<<(15+int(cap-pad));
        if(control) m|=1UL<<(2+int(control-nav));
    }
    return m;
}

// A short damped mechanical impact. Alternate buffers stay alive across DMA.
static void knock(int pitch) {
    if(!speaker || pitch<=0) return;
    static unsigned ch=0;
    ch^=1;
    int16_t *pcm=samples[ch];
    float phase=0,amp=13500.0f;
    uint32_t seed=583;
    for(int i=0;i<288;i++) {
        seed=seed*1664525u+1013904223u;
        float attack=(int(seed>>24)-128)/128.0f;
        phase+=0.00039269908f*pitch*(1.0f+0.35f*amp/13500.0f);
        pcm[i]=(int16_t)(amp*(sinf(phase)+attack*(i<24?0.46f:0.065f)));
        amp*=0.980f;
    }
    M5Cardputer.Speaker.playRaw(pcm,288,16000,false,1,0,true);
}

static void paint() {
    auto &lcd=M5Cardputer.Display;
    int light=kinetic_state(8),palette=kinetic_state(2);
    if(light!=previousLight) {
        const uint8_t levels[]={48,100,162,225};
        lcd.setBrightness(levels[light&3]);
        previousLight=light;
    }
    if(palette!=previousPalette) {
        for(int i=0;i<256;i++) {
            uint32_t c=kinetic_state(i+256);
            rgb[i]=((c>>8)&0xf800)|((c>>5)&0x07e0)|((c>>3)&0x001f);
        }
        previousPalette=palette;
    }
    // One complete indexed frame, no LCD clear, 4320 B of transfer scratch.
    lcd.startWrite();
    if(landscapeBus) {
        for(int y=0;y<135;y+=9) {
            uint16_t *dst=strip;
            for(int j=0;j<9;j++)
                for(int x=0;x<240;x++)
                    *dst++=rgb[pixels[135*x+134-y-j]];
            lcd.pushImage(0,y,240,9,strip);
        }
    } else {
        for(int y=0;y<240;y+=16) {
            for(int i=0;i<2160;i++) strip[i]=rgb[pixels[135*y+i]];
            lcd.pushImage(0,y,135,16,strip);
        }
    }
    lcd.endWrite();
}

void setup() {
    auto config=M5.config();
    config.internal_imu=true;
    config.internal_spk=true;
    config.internal_mic=false;
    M5Cardputer.begin(config,true);
    auto &lcd=M5Cardputer.Display;
    lcd.setRotation(0);
    lcd.setSwapBytes(true);
    landscapeBus=lcd.width()==240 && lcd.height()==135;
    if(!landscapeBus && !(lcd.width()==135 && lcd.height()==240)) {
        lcd.println("240x135 required");
        while(true) delay(1000);
    }
    pixels=kinetic_begin();
    motion=M5.Imu.isEnabled();
    speaker=M5Cardputer.Speaker.begin();
    if(speaker) M5Cardputer.Speaker.setVolume(74);
    zeroTilt();
    kinetic_frame(motion?16384:0,0,0,0);
    paint();
    due=millis()+25;
}

void loop() {
    M5Cardputer.update();
    uint32_t current=keys();
    latch|=(current & ~held);
    held=current;
    uint32_t now=millis();
    if((int32_t)(now-due)<0) { delay(1); return; }
    if(latch & 1024) { zeroTilt(); due=now=millis(); }
    else sampleMotion();
    if((int32_t)(now-due)>50) due=now;
    int click=0;
    do {
        uint32_t code=held|latch|(motion?16384u:0u);
        int effect=kinetic_frame(code,tiltX,tiltY,twist);
        if(effect>0) click=effect;
        latch=0;
        due+=25;
    } while((int32_t)(now-due)>=0);
    knock(click);
    paint();
    delay(1);
}
