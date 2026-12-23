#include "../../firmware/CardRoom/CardRoom.ino"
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
    key('t');key('e');
    assert(game.page==Data&&std::string(game.message)=="ОШИБКА КАРТЫ SD");
    SD.card=true;
    key('e');key('e');assert(SD.files["/CARDROOM/CR00001.CSV"].find("SESSION")!=std::string::npos);
    assert(SD.files["/CARDROOM/CR00002.CSV"].find("TOTAL")!=std::string::npos);
    key('p');key('9');assert(game.opt==Journal);
    ok();key('q');assert(game.settings.get(Journal)&&game.page==Hall);
    key('0');ok();assert(game.id==1&&game.page==Play);
    key('l');assert(game.fee()==40);key(',');assert(game.fee()==20);
    key(' ',2400);assert(!game.busy()&&game.settings.historySize()==1);
    M5.BtnA.trigger=true;advanceTime(130);M5.BtnA.trigger=false;advanceTime(2200);
    assert(game.settings.historySize()==2);
    auto& csv=SD.files["/CARDROOM/ROUNDS.CSV"];
    assert(std::count(csv.begin(),csv.end(),'\n')==3&&csv.find("БАККАРА")!=std::string::npos);
    key('j');key('e');assert(SD.files["/CARDROOM/CR00003.CSV"].find("2,БАККАРА,20,")!=std::string::npos);key('q');
    SD.card=false;key(' ');assert(!game.settings.get(Journal));advanceTime(2010);
    assert(std::count(csv.begin(),csv.end(),'\n')==3);
    key('m');int notes=M5.Speaker.notes;advanceTime(920);assert(notes==M5.Speaker.notes);
    key('m');key('f');advanceTime(870);
    Settings saved;store.getBytes("cfg1",&saved,sizeof(saved));
    assert(saved.valid()&&saved.historySize()==3&&saved.bank==game.bank()&&saved.get(Pace)==1);
    nowTick=0xffffff00ULL;advanceTime(300);key('q');assert(game.page==Hall);
    key('0');key('0');ok();ok();advanceTime(1000);
    assert(game.hand().state==Exchange);key('1');key('4');advanceTime(900);
    store.getBytes("cfg1",&saved,sizeof(saved));assert(saved.valid()&&saved.hand.live()&&saved.hand.pick==9);
    auto amount=saved.bank;
    game=Arcade{};setup();advanceTime(200);
    assert(game.id==Draw&&game.page==Play&&game.hand().pick==9&&game.bank()==amount-20);
    key(' ',1400);assert(game.settings.historySize()==4&&game.hand().state==Ended);
    assert(game.bank()==amount-20+game.hand().total);
    printf("PASS device mock %d x %d. Input, rotation 0, persistence, audio, wraparound, numbered CSV, journal and missing SD. %d frames.\n",M5.Display.width(),M5.Display.height(),M5.Display.frames);
}
