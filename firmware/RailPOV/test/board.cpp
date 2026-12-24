#include "../src/main.cpp"
#include <cassert>
using namespace rail;
void run(unsigned ms){
    auto start=nowTick;
    while(nowTick-start<ms*1000ULL){
        loop();nowTick+=100;
        assert(!M5.Mic.running);
    }
}
void key(char c){
    M5.Keyboard.data.word={c};run(54);M5.Keyboard.data.word={};run(55);
}
void space(){
    M5.Keyboard.data.space=true;run(65);M5.Keyboard.data.space=false;run(60);
}
int main(int argc,char**){
    if(argc>1)M5.Display.w=135;
    setup();run(1150);
    assert(sensor.ready&&sensor.stable==48&&!game.sensorError);
    assert(M5.Display.rot==0&&screen.portrait==(argc>1));
    assert(game.state()==IDLE_PATROL&&game.data.score==0);
    M5.Keyboard.data.enter=true;M5.BtnA.trigger=true;run(50);
    M5.Keyboard.data.enter=false;M5.BtnA.trigger=false;
    for(char c:"wlkjuz0")key(c);
    assert(game.state()==IDLE_PATROL);
    space();assert(game.state()==RUN_LINE);space();assert(game.state()==AIRBORNE);
    assert(M5.Speaker.notes>0);
    key('d');assert(game.state()==IDLE_PATROL);
    key('p');key('i');assert(game.data.palette==Mono&&game.data.invert);
    key('v');key('m');assert(game.data.volume==4&&game.data.mute==1);
    key('a');run(975);assert(sensor.ready&&game.data.axis==1&&game.data.calibrated==3);
    key('c');run(930);assert(!sensor.failed&&sensor.ready);
    M5.Imu.data.accel={0,-.17f,.985f};run(600);assert(sensor.out.roll>.78f);
    key('x');run(320);assert(sensor.out.roll<-.7f);
    key('s');assert(!game.dirty&&journal.nvs.writes>=2);
    auto& j=journal;Data d;
    assert(j.open(d)&&d.calibrated==3&&d.volume==4&&d.axis==1);
    uint32_t seq=j.seq;d.score=7431;
    assert(j.save(d));j.nvs.slots[j.seq&1][9]^=1;
    assert(j.open(d)&&d.score!=7431&&j.seq==seq);
    M5.Imu.online=false;run(90);space();assert(game.sensorError&&game.state()==IDLE_PATROL);
    printf("PASS device %dx%d, LCD %d frames, action isolation, IMU, sound, NVS rollback\n",M5.Display.width(),M5.Display.height(),M5.Display.frames);
}
