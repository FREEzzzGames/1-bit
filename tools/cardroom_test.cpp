#include "../firmware/CardRoom/Arcade.h"
#include "cardroom_monitor.h"
#include <cassert>
#include <string>
#include <algorithm>
#include <cstdio>
using namespace room;
static void rankAudit(){
    int five[11]={},three[6]={};
    for(Card a=0;a<52;a++)for(Card b=a+1;b<52;b++)for(Card c=b+1;c<52;c++){
        Card small[3]={a,b,c};++three[category(threeScore(small))];
        for(Card d=c+1;d<52;d++)for(Card e=d+1;e<52;e++){
            Card set[5]={a,b,c,d,e};++five[category(fiveScore(set))];
        }
    }
    const int expected[]={1302540,1098240,123552,54912,10200,5108,3744,624,36,4,0};
    const int small[]={16440,3744,1096,720,52,48};
    for(int i=0;i<11;++i)assert(expected[i]==five[i]);
    for(int i=0;i<6;++i)assert(small[i]==three[i]);
    Card wheel[]={12,0,1,2,16};assert(fiveScore(wheel)==packed(4,5));
    Card lowPair[]={0,13,4,7,9},jacks[]={9,22,4,7,10};
    assert(drawPay(fiveScore(lowPair))==0&&drawPay(fiveScore(jacks))==1);
    Card board[]={8,9,10,11,12},hole[]={13,14};uint8_t mark=0;
    assert(sevenScore(hole,board,5,&mark)==packed(9,14)&&mark==124);
    assert(studOdds(fiveScore(board))==100&&drawPay(fiveScore(board))==800);
    Card allAces[]={12,25,38,51,joker},wild[]={9,10,11,12,joker},noTrips[]={0,13,16,6,joker};
    assert(category(paiScore(allAces))==10&&category(paiScore(wild))==9);
    assert(category(paiScore(noTrips))==1&&noTrips[4]==joker);
    puts("PASS all 2,598,960 five-card and 22,100 three-card hands, ace-low, kickers, board plays and restricted joker");
}
static Round example(std::initializer_list<int> values){
    Round r;r.base=r.fee=r.stake1=20;r.budget=10000;
    int i=0;for(int v:values)r.shoe.order[i++]=Card(v);return r;
}
static void fixtures(){
    Round a=example({12,8,11,7});a.pairs(2);a.check21();assert(a.total==50);
    a=example({7,12,11,10});a.pairs(2);a.state=Insurance;
    assert(a.act(Insure)&&a.total==30&&a.fee==30);
    a=example({4,9,7,6});a.pairs(2);a.check21();assert(a.act(Surrender)&&a.total==10);
    a=example({12,5,25,9,3,7});a.pairs(2);a.check21();
    assert(a.act(Split)&&a.state==Ended&&a.me.n==2&&a.other.n==2&&a.fee==40&&a.total==40);
    a=example({3,12,4,4,9});a.pairs(2);a.check21();
    assert(a.act(DoubleBet)&&a.me.black()==21&&a.rival.black()==17&&a.rival.n==2&&a.total==80);
    a=example({12,12,11,11});a.pairs(2);a.check21();assert(a.net()==0);
    Cards h;h.add(12);h.add(25);h.add(21);assert(h.black()==12);h.add(8);assert(h.black()==22);
    const int hitMasks[]={1023,1023,1023,767,252,240,192,0};
    for(int i=0;i<8;i++){
        assert(bankDraw(i,-1)==(i<=5));
        for(int j=0;j<10;j++)assert(bankDraw(i,j)==bool(hitMasks[i]&(1<<j)));
    }
    a=example({8,8,5,7});a.side=1;a.punto();assert(a.total==39&&a.shoe.taken==4);
    a=example({8,8,6,6});a.side=2;a.punto();assert(a.total==180);
    a=example({8,8,6,6});a.side=0;a.punto();assert(a.net()==0);
    a=example({12,0});a.side=0;a.dragon();assert(!a.total);
    a=example({12,25});a.side=0;a.dragon();assert(a.total==10);
    a=example({12,25});a.side=2;a.dragon();assert(a.total==240);
    a=example({4,17,30});a.redDog();assert(a.total==240);
    a=example({1,3,2});a.redDog();assert(a.act(DoubleBet)&&a.fee==40&&a.total==240);
    a=example({9,10});a.redDog();assert(a.net()==0);
    a=example({10,23,1,2,3,5,18});a.pairs(1);a.state=TieWar;
    assert(a.act(Rematch)&&a.fee==40&&a.total==60&&a.shoe.taken==7);
    a=example({8,13,9,17,10,20,11,25,12,24});a.id=Stud;a.pairs(5);a.state=Ante;
    assert(a.act(ContinueBet)&&a.fee==60&&a.total==4080);
    a=example({0,5,1,20,2,16});a.id=Trio;a.pairs(3);a.state=Ante;
    assert(a.act(ContinueBet)&&a.total==160&&a.reason==Unqualified);
    a=example({0,3,14,4,28,5});a.id=Trio;a.pairs(3);a.state=Ante;
    assert(a.act(ContinueBet)&&a.total==20&&a.net()==-20);
    a=example({8,9,10,11,0,12});a.deal(a.me,5);a.id=Draw;a.state=Exchange;a.pick=15;
    assert(a.act(Replace)&&a.total==16000&&a.shoe.taken==6);
    a=example({0,1,2,3,4,5,6,7,8,9,10,11,12,13});a.id=Pai;a.pairs(7);a.state=Divide;
    assert(!a.act(Confirm));a.pick=house(a.me);assert(a.act(Confirm)&&a.state==Ended);
    puts("PASS insurance, surrender, split aces, double, soft 17, 88 banker draws, main table bets, ties, war, ante bonuses and payouts");
}
static void simulate(){
    Rng user{879},rng{578821};Settings s;Ledger session;
    for(int id=0;id<10;id++){
        int n=(id==Texas?3200:50000);
        for(int i=0;i<n;++i){
            if(s.bank<20)s.refill(session);
            int k=user.pick(6);
            while(k>0&&minCost(id,stakes[k])>int64_t(s.bank))--k;
            if(minCost(id,stakes[k])>int64_t(s.bank)){s=Settings{};session=Ledger{};}
            s.rate[id]=k;s.last=id;
            uint64_t before=s.bank;
            auto& r=s.hand;r.start(id,stakes[k],s.bank,user.pick(3),user.pick(3),i&1,rng);
            assert(r.safe());
            while(r.live()){
                auto opt=r.options();assert(opt.n&&opt.n<=5);
                if(id==Draw)r.pick=user.pick(32);
                if(id==Pai)r.pick=house(r.me);
                Action a=opt.a[user.pick(opt.n)];
                assert(r.act(a));assert(r.moves<65);assert(r.safe());
            }
            assert(r.state==Ended&&r.total>=0&&r.fee>0&&r.fee<=int64_t(before)&&r.shoe.taken<64);
            int seen[53]={};
            for(int j=0;j<r.shoe.taken;j++)assert(++seen[r.shoe.order[j]]<=games[id].decks);
            s.put(session);
            assert(s.bank==before-r.fee+r.total&&s.bank==uint64_t(session.balance()));
            assert(s.recent(0).paid==unsigned(r.total)&&s.recent(0).balance==s.bank);
            assert(s.recent(0).net()==r.net()&&s.recent(0).id()==id&&s.recent(0).rate()==k);
            if(i%100==0)assert(s.valid()&&session.valid());
        }
        printf("PASS %s, %d hands\n",games[id].name,n);
    }
    assert(s.historySize()==32&&s.valid());
    for(int i=0;i<200;++i){
        Round r;r.start(Texas,20,20,0,i%3,i&1,rng);
        while(r.live()){assert(!r.canRaise());assert(r.act(Call));}
        assert(r.fee<=20&&r.net()>=-20);
    }
    Round a;a.start(Texas,100,10000,0,2,true,rng);
    Round b=a;b.me.c[0]=0;b.me.c[1]=1;
    assert(a.act(Raise)&&b.act(Raise));
    assert(a.opponent.state==b.opponent.state&&a.botNote==b.botNote&&a.theirs==b.theirs);
    puts("PASS limited funds and hidden-card isolation");
}
static bool send(void* p,const char* data,size_t n){static_cast<std::string*>(p)->append(data,n);return true;}
static void csvCheck(const Arcade& g){
    std::string text;Csv out{send,&text};out.stats(g.settings,g.session);
    assert(out.ok&&text.find("БЛЭКДЖЕК")!=std::string::npos);
    size_t off=0;int lines=0;
    while(off<text.size()){
        size_t end=text.find("\r\n",off);assert(end!=std::string::npos);
        int n=int(std::count(text.begin()+off,text.begin()+end,','));
        assert(n==(lines<23?41:lines==23?0:lines<157?3:lines==157?0:7));
        off=end+2;lines++;
    }
    assert(lines==159+g.settings.historySize());
    Csv fail{[](void*,const char*,size_t){return false;},nullptr};fail.stats(g.settings,g.session);assert(!fail.ok);
}
static Screen frame1,frame2;
static void checkUI(Arcade& g){
    frame2.wide=true;g.render(frame1);g.render(frame2);
    int dots=0;
    for(int x=0;x<W;++x)for(int y=0;y<H;++y){
        assert(frame1.pix[y*W+x]==frame2.pix[(W-1-x)*H+y]);
        dots+=frame1.pix[y*W+x]!=night;
    }
    assert(dots>200);
}
static void tap(Arcade& g,uint32_t k=0){g.tick({0u,k});g.s.nNotes=0;g.s.cut=false;}
static void settle(Arcade& g){
    int n=0;
    while(g.busy()){
        if(n%31==0)checkUI(g);
        tap(g);assert(++n<150);
    }
}
static void user(){
    assert(keyFor(',')==Left&&keyFor('L')==Right&&keyFor('0')==Down&&keyFor('9')==Up);
    Arcade g;g.boot(3273);assert(g.settings.valid()&&g.page==Hall);
    checkUI(g);csvCheck(g);
    tap(g,History);checkUI(g);tap(g,Exit);
    tap(g,Guide);for(int i=0;i<manualPages;i++){checkUI(g);tap(g,Right);}tap(g,Exit);
    tap(g,Setup);for(int i=0;i<parameters;i++){checkUI(g);tap(g,Down);}tap(g,Exit);
    for(int id=0;id<10;id++){
        assert(g.id==id);checkUI(g);
        tap(g,Info);for(int i=0;i<3;i++){checkUI(g);tap(g,Right);}tap(g,Exit);
        tap(g,Fire);assert(g.page==Play);checkUI(g);
        for(int j=0;j<5;++j){
            auto before=g.bank();auto n=g.settings.life.rec[hallId].rounds;
            if(g.twoSides())tap(g,Down);
            tap(g,Fire);assert(g.busy());if(j%2)tap(g,Fire);settle(g);
            for(int z=0;z<80;++z)g.tick({Fire,0u});
            while(g.hand().live()){
                checkUI(g);assert(g.settings.valid());
                Arcade resume;resume.settings=g.settings;resume.boot(234);
                assert(resume.page==Play&&resume.hand().live()&&resume.bank()==g.bank());
                assert(resume.hand().shoe.taken==g.hand().shoe.taken);
                tap(g,Exit);assert(g.page==Concede);tap(g,Fire);assert(g.page==Play);
                if(id==Pai)tap(g,AutoSet);
                if(id==Draw){tap(g,Num1);tap(g,Num1<<2);}
                tap(g,Fire);settle(g);
            }
            checkUI(g);
            assert(g.bank()==before+g.hand().total-g.hand().fee);
            assert(g.settings.valid()&&g.settings.life.rec[hallId].rounds==n+1);
        }
        tap(g,Right);assert(g.fee()==40);tap(g,Left);
        tap(g,Stats);assert(g.scope==id);tap(g,Exit);assert(g.page==Play);
        tap(g,Exit);tap(g,Down);
    }
    tap(g,Stats);assert(g.scope==hallId);
    for(int i=0;i<11;++i){
        for(int j=0;j<dataPages;++j){checkUI(g);tap(g,Right);}
        tap(g,Down);tap(g,Switch);
    }
    tap(g,Rank);for(int i=0;i<4;i++){
        int out[10];g.ranking(out);
        for(int j=1;j<10;j++)assert(g.rankKey(out[j-1])>=g.rankKey(out[j]));
        checkUI(g);tap(g,Right);
    }
    tap(g,History);for(int i=0;i<32;i++){checkUI(g);tap(g,Right);}
    tap(g,Export);assert(g.exportRequested);csvCheck(g);
    Arcade reboot;reboot.settings=g.settings;reboot.boot(15);
    assert(reboot.settings.valid()&&reboot.bank()==g.bank()&&reboot.settings.historySize()==32);
    assert(!reboot.session.rec[hallId].rounds&&reboot.settings.life.rec[hallId].rounds==50);
    csvCheck(reboot);
    Arcade dry;dry.boot(7);tap(dry,Fire);
    dry.settings.rate[0]=5;dry.settings.hand=example({2,3,4,5});
    dry.hand().base=dry.hand().fee=500;dry.hand().finish(0);
    for(int i=0;i<20;i++)dry.settings.put(dry.session);
    tap(dry,Fire);assert(dry.page==Refill);checkUI(dry);tap(dry,Fire);
    assert(dry.bank()==10000&&dry.settings.valid()&&dry.session.refills==1&&dry.fee()==20);
    reboot.settings.param[Volume]=42;reboot.boot(4);assert(reboot.settings.valid());
    puts("PASS controls, one settlement, resume, ledger, journal, 42-column CSV and both display mappings");
}
static void audioTest(){
    static Monitor player;Arcade g;g.boot(93);
    int16_t pcm[Monitor::n];
    for(int i=1;i<=3;i++){
        g.settings.param[Soundtrack]=i;int audible=0;
        for(int j=0;j<360;++j){
            g.tick({0u,j==0||j==20?Fire:0u});player.render(g.s,pcm);
            if(Monitor::energy(pcm)>80)++audible;
        }
        assert(audible>140);g.tick({0u,Mute});player.render(g.s,pcm);
        assert(Monitor::energy(pcm)==0);tap(g,Mute);
    }
    printf("PASS audio and mute, save block %zu bytes\n",sizeof(Settings));
}
int main(){rankAudit();fixtures();simulate();user();audioTest();}

