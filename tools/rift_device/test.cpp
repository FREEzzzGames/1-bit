#include "../../firmware/Rift/Rift.ino"
using namespace handheld;
void advanceTime(int ms){
    auto start=nowTick;
    while(nowTick-start<uint64_t(ms)*1000){loop();assert(!M5.Mic.running);}
}
void key(char c,int hold=65){
    M5.Keyboard.data.word={c};advanceTime(hold);
    M5.Keyboard.data.word.clear();advanceTime(66);
}
void ok(){
    M5.Keyboard.data.enter=true;advanceTime(60);M5.Keyboard.data.enter=false;advanceTime(80);
}
int main(int argc,char**){
    if(argc>1)M5.Display.w=135;
    setup();advanceTime(400);
    assert(game.page==Home&&game.speaker&&M5.Speaker.notes&&M5.Display.rot==0&&buffer.portrait==(argc>1));
    key('w');key('w');ok();assert(game.page==Options);
    key('a');assert(game.settings.get(Level)==0);
    for(int i=0;i<6;i++)key('s');
    int light=M5.Display.light;key('a');assert(M5.Display.light<light);key('q');
    key('m');int notes=M5.Speaker.notes;advanceTime(890);assert(notes==M5.Speaker.notes);
    key('m');advanceTime(880);assert(M5.Speaker.notes>notes);
    assert(store.v.size()==sizeof(Settings));
    key('w');key('w');key('j');assert(game.page==Pick&&game.mode==Versus);
    key('d');ok();key('d');ok();assert(game.page==Stage);key('d');ok();
    advanceTime(1600);assert(game.page==Play&&game.fight.phase==Active);
    M5.Keyboard.data.word={'d','e',','};advanceTime(210);auto& a=game.fight.f[0];auto& r=game.fight.f[1];
    assert(a.x>85&&a.wind<100&&r.x<165);
    M5.Keyboard.data.word={'f','i'};advanceTime(60);
    assert(a.move==Straight&&r.move==Wheel);
    M5.Keyboard.data.word.clear();advanceTime(110);key('p');assert(game.page==Paused);
    auto tick=game.fight.tickNo;key('h');advanceTime(300);assert(game.page==Book&&tick==game.fight.tickNo);
    key('q');key('q');ok();assert(game.page==Home);
    key('s');ok();ok();ok();ok();assert(game.mode==Training&&game.page==Play);
    key('c');assert(game.fight.drill==Cover);
    M5.Keyboard.data.space=true;advanceTime(85);assert(game.fight.f[0].guarding);M5.Keyboard.data.space=false;
    key('r');assert(game.fight.f[0].hp==100);
    key('q');key('q');ok();key('s');key('s');key('s');ok();ok();
    assert(game.page==Map&&game.settings.save.live==1);
    Settings saved;store.getBytes("cfg1",&saved,sizeof(saved));assert(saved.valid()&&saved.save.live);
    printf("PASS device, rotation 0, %dx%d, %d LCD updates, keys, audio and preferences\n",M5.Display.width(),M5.Display.height(),M5.Display.frames);
}
