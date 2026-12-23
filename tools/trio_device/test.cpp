#include "../../firmware/Trio/Trio.ino"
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
    key('s');key('a');assert(game.settings.get(Duration)==0);
    for(int i=0;i<4;i++)key('s');
    int light=M5.Display.light;key('a');assert(M5.Display.light<light);key('q');
    key('m');int notes=M5.Speaker.notes;advanceTime(890);assert(notes==M5.Speaker.notes);
    key('m');advanceTime(880);assert(M5.Speaker.notes>notes);
    key('s');key('s');key('s');key('j');assert(game.page==Choose&&game.mode==League);
    key('d');key('t');key('s');key('k');key('q');key('j');assert(game.page==Hub);
    key('j');assert(game.page==Play&&game.match.men[2].id==8);advanceTime(1200);
    M5.Keyboard.data.word={'d','e'};advanceTime(195);
    assert(game.match.men[2].pos.x>118&&game.match.men[2].energy<1);
    M5.Keyboard.data.word={'d','k'};advanceTime(110);M5.Keyboard.data.word.clear();advanceTime(50);
    assert(game.match.stats[0].shots==1);
    key('p');assert(game.page==Paused);int time=game.match.time;
    key('h');advanceTime(200);key('q');assert(game.page==Paused&&game.match.time==time);
    key('l');key('p');assert(game.page==Play);
    nowTick=0xffffff00ULL;advanceTime(450);
    for(int n=0;n<800&&game.page==Play;n++)advanceTime(100);
    assert(game.page==Break);key('t');key('s');key('k');key('q');key('j');assert(game.match.men[2].id==9);
    for(int n=0;n<800&&(game.page==Play||game.page==Simulate);n++)advanceTime(100);
    assert(game.page==Score&&game.settings.league.round==1);
    advanceTime(900);
    Settings saved;store.getBytes("cfg1",&saved,sizeof(saved));
    assert(saved.valid()&&saved.played==1&&saved.league.round==1);
    static const Game blank{};game=blank;setup();advanceTime(220);
    key('s');key('j');assert(game.page==Hub&&game.league().round==1);
    assert(game.settings.starters[1][1]==4&&M5.Display.rot==0);
    printf("PASS device mock %d x %d. Simultaneous controls, two halves, substitution, portrait/landscape mapping, NVS reload, speaker and brightness. %d frames.\n",M5.Display.width(),M5.Display.height(),M5.Display.frames);
}
