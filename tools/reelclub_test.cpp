#include "../firmware/ReelClub/Arcade.h"
#include "reelclub_monitor.h"
#include <cassert>
#include <string>
#include <algorithm>
#include <cstdio>
using namespace reel;

static void fixtures(){
    Field a;
    a.icon[1]=a.icon[6]=a.icon[11]=6;a.classic();assert(a.pay==777&&a.hits==1);
    a=Field{};a.icon[11]=5;a.classic();assert(a.pay==40);
    a=Field{};a.icon[6]=5;a.classic();assert(a.pay==10);
    a=Field{};a.icon[6]=6;a.linePay(1,1,6,2);assert(a.pay==40);
    a=Field{};a.icon[1]=a.icon[6]=a.icon[11]=6;a.linePay(1,1,6,2);assert(a.pay==500);
    a=Field{};a.icon[6]=6;a.linePay(4,1,6,3);assert(a.pay==360);
    a=Field{};a.ways();assert(a.pay==81*3*3&&a.hits==81);
    a=Field{};a.cluster(1);assert(a.pay==4*22*2&&a.hits==1);
    a=Field{};for(int x=0;x<5;x++)for(int y=0;y<5;y++)a.icon[cell(x,y)]=(x+y)%2;
    a.cluster(0);assert(a.pay==0);
    a=Field{};assert(a.scattered(5,2)==16&&a.pay==2*16*2);
    Rng rng{11};
    Round r;r.id=9;Field& b=r.append(Base);memset(b.icon,6,sizeof(b.icon));
    r.locked(b,rng);assert(r.feature&&r.n==1&&b.pay==1000);
    Meter m;r.fee=10;
    for(int u:{0,9,10,11,20,50,100,500}){r.total=r.units=u;m.put(r,0);}
    assert(m.valid()&&m.won==5&&m.push==1&&m.maxDry==2&&m.maxRun==5&&m.positive==7);
    for(auto count:m.bins)assert(count==1);
    puts("PASS explicit prizes, paths, clusters, full seal grid and payout boundaries");
}
static void audit(){
    Rng rng{19370045};Round r;Settings s;Ledger session;
    for(int id=0;id<machineCount;id++){
        auto& m=games[id];uint32_t active=0;
        for(int x=0;x<m.w;x++)for(int y=0;y<m.h;y++)active|=cellBit(cell(x,y));
        for(int i=0;i<100000;++i){
            int rate=i%stakeCount;
            if(s.bank<10)s.refill(session);
            if(s.bank<uint64_t(stakes[rate]))rate=0;
            s.rate[id]=rate;
            r.build(id,stakes[rate],rng);
            assert(r.n>=1&&r.n<=maxSteps&&r.frames[0].kind==Base&&r.id==id);
            int prizes=0,steps=0,freeCount=0,drops=0,respins=0;
            for(int j=0;j<r.n;j++){
                auto& f=r.frames[j];prizes+=int(f.pay);steps+=f.hits;
                assert(((f.mask|f.glow)&~active)==0);
                for(int p=0;p<25;p++)assert(f.icon[p]<m.n);
                if(f.kind==SpinFree){freeCount++;assert((id==3||id==8)&&j);}
                if(f.kind==Respin){
                    respins++;assert(id==9&&j);
                    auto held=r.frames[j-1].glow;
                    assert((f.glow&held)==held&&f.glow==f.where(6,m));
                    assert(f.extra>=0&&f.extra<=3);
                    if(f.glow!=held)assert(f.extra==3);
                }
                if(f.kind==Fall){
                    ++drops;assert((id==5||id==7)&&j&&j<8);
                    auto& prev=r.frames[j-1];assert(prev.mask);
                    for(int x=0;x<m.w;x++){
                        int to=m.h-1;
                        for(int y=m.h-1;y>=0;y--)if(!(prev.mask&cellBit(cell(x,y))))
                            assert(prev.icon[cell(x,y)]==f.icon[cell(x,to--)]);
                    }
                }
                if(f.kind==Expand)assert(id==4&&j==1&&popCount(f.glow)==3&&(f.extra==2||f.extra==3));
                if(f.kind==Collect)assert(id==6&&f.where(7,m)&&f.where(6,m)&&f.pay==unsigned(f.extra*5));
                if(f.kind==SpinWheel)assert(id==2&&j==1&&f.extra<8&&f.pay==unsigned(wheels[f.extra]));
            }
            assert(prizes==r.units&&r.total==prizes*stakes[rate]/10&&steps==r.lines);
            assert(freeCount==r.freeCount&&respins==r.repeatCount&&drops==r.drops);
            if(freeCount)assert(freeCount==(id==3?2:3));
            auto from=s.bank;s.put(r,session);
            assert(s.bank==from-stakes[rate]+r.total&&s.bank==uint64_t(session.balance()));
            assert(s.recent(0).paid==unsigned(r.total)&&s.recent(0).balance==s.bank);
            if(i%100==0)assert(s.valid()&&session.valid());
        }
        auto& p=s.life.rec[id];double rt=100.*p.paid/p.bet;
        assert(p.rounds==100000&&p.extras&&p.lost()&&p.won&&rt>85&&rt<115&&s.valid());
        printf("PASS %s, %u rounds, %u features, sample return %.2f%%\n",m.name,unsigned(p.rounds),unsigned(p.extras),rt);
    }
    assert(s.life.rec[hallId].rounds==1000000&&s.historySize()==32&&s.valid());
}
static bool send(void* p,const char* data,size_t n){static_cast<std::string*>(p)->append(data,n);return true;}
static void csvCheck(const Arcade& g){
    std::string text;Csv out{send,&text};out.stats(g.settings,g.session);
    assert(out.ok&&text.find("СЕМЁРКИ")!=std::string::npos);
    size_t off=0;int lines=0;
    while(off<text.size()){
        size_t end=text.find("\r\n",off);assert(end!=std::string::npos);
        int n=int(std::count(text.begin()+off,text.begin()+end,','));
        assert(n==(lines<23?46:lines==23?0:7));
        off=end+2;lines++;
    }
    assert(lines==25+g.settings.historySize());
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
static void wheelTest(){
    Arcade g;g.boot(4798);g.select(2);tap(g,Fire);
    for(int k=0;k<8;++k){
        Field f;f.kind=SpinWheel;f.extra=k;
        frame1.clear(night);wheelView(frame1,f,132,false,games[2].accent);
        assert(frame1.pix[(107-30)*W+67]==(k==7?gold:k%2?wine:navy));
        for(int p=0;p<132;p+=13)wheelView(frame1,f,p,true,games[2].accent);
    }
    puts("PASS all eight wheel stops match the pointer");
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
            Rng clone=g.rng;Round expected;expected.build(id,g.fee(),clone);
            auto before=g.bank();auto n=g.settings.life.rec[hallId].rounds;
            tap(g,Fire);assert(g.busy()&&g.bank()==before-g.fee());
            int ticks=0;
            while(g.busy()){
                if(ticks%31==0)checkUI(g);
                tap(g,ticks==2&&j%2?Fire:ticks==5?Speed:0u);
                assert(++ticks<3000);
            }
            checkUI(g);
            for(int z=0;z<80;++z)g.tick({Fire,0u});
            assert(g.rng.state==clone.state&&g.round.total==expected.total&&g.shown==expected.units);
            assert(g.bank()==before+expected.total-expected.fee);
            assert(g.settings.valid()&&g.settings.life.rec[hallId].rounds==n+1);
        }
        tap(g,Right);assert(g.fee()==20&&g.motion==Still);tap(g,Left);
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
    Round loss;loss.fee=500;dry.settings.rate[0]=5;
    for(int i=0;i<20;i++)dry.settings.put(loss,dry.session);
    tap(dry,Fire);assert(dry.page==Refill);checkUI(dry);tap(dry,Fire);
    assert(dry.bank()==10000&&dry.settings.valid()&&dry.session.refills==1&&dry.fee()==10);
    reboot.settings.param[Volume]=42;reboot.boot(4);assert(reboot.settings.valid());
    puts("PASS controls, one settlement, speed invariance, session, NVS data, archive, 47-column CSV and both display mappings");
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
int main(){fixtures();audit();wheelTest();user();audioTest();}
