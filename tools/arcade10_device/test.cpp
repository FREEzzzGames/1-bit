#include "../../firmware/Arcade10/Arcade10.ino"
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
    assert(game.page==Hall&&game.speaker&&M5.Speaker.notes&&M5.Display.rot==0);
    assert(game.battery==70);
    key('0');ok();assert(game.id==1&&game.page==Play);
    key('p');assert(game.page==Paused);int t=game.scene.w.t;
    key('h');advanceTime(500);key('q');assert(game.page==Paused&&game.scene.w.t==t);
    key('q');assert(game.page==Hall&&game.settings.records[1][1].runs==1);
    key('o');key('l');assert(game.skill()==2);
    for(int i=0;i<4;i++)key('0');
    int light=M5.Display.light;
    key(',');assert(M5.Display.light<light);key('q');
    key('m');int notes=M5.Speaker.notes;advanceTime(920);assert(notes==M5.Speaker.notes);
    key('m');advanceTime(870);assert(M5.Speaker.notes>notes);
    Settings saved;store.getBytes("cfg1",&saved,sizeof(saved));
    assert(saved.valid()&&saved.last==1&&saved.records[1][1].runs==1&&saved.get(Skill)==2);
    nowTick=0xffffff00ULL;advanceTime(300);key('9');assert(game.id==0);
    M5.BtnA.trigger=true;advanceTime(130);M5.BtnA.trigger=false;advanceTime(70);
    assert(game.page==Play&&game.id==0);
    M5.Keyboard.data.word={',','9'};M5.Keyboard.data.space=true;advanceTime(230);
    assert(game.scene.fleet.x<67&&game.scene.fleet.y<192&&game.scene.fleet.delay>0);
    M5.Keyboard.data.word.clear();M5.Keyboard.data.space=false;advanceTime(50);
    key('q');key('q');advanceTime(800);
    game=Arcade{};setup();advanceTime(220);
    assert(game.id==0&&game.page==Hall&&game.skill()==2);
    assert(game.settings.records[1][1].runs==1&&game.settings.records[2][0].runs==1);
    printf("PASS device mock %d x %d. Input, rotation 0, persistence, sound, brightness, wraparound. %d frames.\n",M5.Display.width(),M5.Display.height(),M5.Display.frames);
}
