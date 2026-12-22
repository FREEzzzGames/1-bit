#include "../firmware/Stockline/Arcade.h"
#include "../firmware/Stockline/Sound.h"
#include <cassert>
#include <set>
#include <algorithm>
#include <cmath>
using namespace stock;
static Screen back,rot;
static Arcade game;
static int frames;
static void checkFrame(){
    back.wide=false;rot.wide=true;game.render(back,{});game.render(rot,{});
    for(int y=0;y<H;++y)for(int x=0;x<W;++x)
        assert(back.pix[y*W+x]==rot.pix[(134-x)*240+y]);
    ++frames;
}
static void tap(char key){
    uint32_t mask=keyFor(key);assert(mask);
    game.tick({mask,mask});game.tick({});
}
static void courseChecks(){
    Track tr;
    std::set<int> lengths;
    for(int i=0;i<rounds;i++){
        tr.build(i);assert(tr.length>1300&&tr.length<3300);
        lengths.insert(ir(tr.length));
        for(int n=0;n<samples;n++){
            auto a=tr.at(n);
            assert(fabsf(a.k)*tr.half<.45f);
            assert(fabsf(a.f.len()-1)<.001f);
            assert(fabsf((tr.at(n+1).c-a.c).len()-tr.spacing)<.10f*tr.spacing);
            for(int j=13;j<=samples-13;j++)assert((a.c-tr.at(n+j).c).len()>tr.half*2+8);
        }
        assert((tr.get(0).c-tr.get(tr.length).c).len()<.05f);
    }
    assert(lengths.size()==rounds);
    printf("PASS geometry: 10 closed distinct circuits, width, sampling, radius, separation\n");
}
static uint32_t portraitHash(int driver,int team,int top,int bottom){
    back.clear();portrait(back,35,0,driver,team);
    uint32_t h=0;
    for(int j=top;j<bottom;j++)for(int x=0;x<70;x++)h=h*31u+back.pix[j*W+x];
    return h;
}
static void grids(){
    std::set<int> numbers;std::set<uint32_t> helmets;
    for(int p=0;p<drivers;++p){
        numbers.insert(roster[p].no);uint32_t h=portraitHash(p,0,0,32);helmets.insert(h);
        std::set<uint32_t> suits;
        for(int t=0;t<makes;t++){
            assert(h==portraitHash(p,t,0,32));suits.insert(portraitHash(p,t,41,72));
            int occur[makes]={};
            for(int q=0;q<drivers;q++)++occur[teamOf(q,p,t)];
            assert(teamOf(p,p,t)==t);
            for(int n:occur)assert(n==2);
        }
        assert(suits.size()==makes);
    }
    assert(numbers.size()==drivers&&helmets.size()==drivers);
    printf("PASS 200 pilot/constructor choices, distinct helmets, race numbers and team suits\n");
}
static void inputs(){
    assert(keyFor('9')==Up&&keyFor('0')==Down&&keyFor('L')==Right&&keyFor(',')==Left);
    assert(keyFor('e')==0&&keyFor('z')==0);
    game.boot(41);checkFrame();tap('h');assert(game.page==Guide);checkFrame();tap('h');
    for(int i=0;i<3;i++)tap('0');
    tap(' ');assert(game.mode==Practice&&game.page==Setup);checkFrame();
    tap('0');tap(' ');assert(game.field==DriverPick);tap(',');checkFrame();tap(' ');
    assert(game.settings.pilot==19);
    tap('0');tap(' ');tap('l');tap(' ');
    assert(game.settings.team==1);
    tap('0');tap(' ');tap(',');checkFrame();tap(' ');assert(game.settings.track==9);
    tap('0');tap(' ');assert(game.page==Play&&game.race.target==0&&game.race.count==1);
    auto& r=game.race;auto& c=r.cars[0];checkFrame();
    while(r.lights)game.tick({});
    auto hold=[](uint32_t mask,int frames){for(int i=0;i<frames;++i)game.tick({mask,0});};
    hold(keyFor('9')|keyFor('l'),28);assert(c.v>35&&c.d>1);
    hold(keyFor('9')|keyFor(','),65);assert(c.d<0&&c.v>39);
    float speed=c.v;hold(keyFor('0'),18);assert(c.v<speed-2);
    tap('p');assert(game.page==Paused);checkFrame();
    auto tic=r.ticks;hold(Up,15);assert(tic==r.ticks);
    tap('p');tap('a');assert(!game.settings.assist);tap('a');
    int ticks=0;
    while(c.lap<2&&ticks++<15000)game.updateRace({},true);
    assert(c.lap==2&&game.page==Play&&game.settings.best[9].time==c.best);
    tap('p');tap('r');assert(c.lap==-1);tap('p');tap('9');tap(' ');
    assert(game.page==Setup);tap('q');tap('9');tap(' ');
    assert(game.mode==Duel);checkFrame();
    tap(' ');assert(game.page==Play&&r.count==2);
    assert(c.pilot!=r.cars[1].pilot);
    while(game.page==Play&&ticks++<48000)game.updateRace({},true);
    assert(game.page==Finish&&r.finishers==2);checkFrame();
    tap('q');tap('9');tap(' ');tap(' ');
    assert(game.mode==Single&&r.count==20);
    assert(game.settings.cup.done==0);
    printf("PASS keyboard including 9+L and 9+comma, 0 brake, pause, duel, single and practice records\n");
}
static void driveChecks(){
    Settings s;Race r;
    r.start(Duel,s,0,53);auto& a=r.cars[0];auto& b=r.cars[1];
    a.s=0;b.s=8;a.d=b.d=0;a.v=b.v=55;
    r.draft();assert(a.slipstream>.75f&&b.slipstream==0);
    Car other=a;other.slipstream=0;
    for(int k=0;k<70;k++){r.drive(a,0,1,0,true);r.drive(other,0,1,0,true);}
    assert(a.v>other.v);
    b.s=a.s+4.4f;b.v=20;float v=a.v;r.bump(0,1);assert(a.v<v&&b.v>20);
    b.s=a.s;b.d=a.d+1.6f;b.side=-4;
    r.bump(0,1);assert(fabsf(a.d-b.d)>=carWide&&a.side<0);
    a.d=14;a.side=5;v=a.v;r.rail(0);assert(a.v<v&&a.d<13&&a.side<0);
    r.start(Practice,s,4,94);a.s=500;a.v=75;a.d=0;
    float worst=0,wear=a.wear;int knocks=0;
    for(int j=0;j<3200;j++){r.tick({Up,0},true);worst=fmaxf(worst,a.skid);knocks+=r.thud==13;}
    assert(a.wear>wear&&worst>.5f&&knocks>0);
    float pace=-1;
    for(int n=0;n<4;++n){
        s.level=n;r.start(Duel,s,1,19);assert(b.pace>pace);pace=b.pace;
    }
    SoundBank bank;bank.prepare();long long energy=0;
    for(int n=0;n<340;n++){
        auto ptr=bank.engine(1100+(n%10)*855,.9f,.3f);
        for(int j=0;j<SoundBank::block;++j)energy+=abs(int(ptr[j]));
    }
    assert(energy>10000000);
    printf("PASS draft, contact resolution, banked turns, tyre wear, 4 AI levels, engine audio\n");
}
static void runCup(){
    game=Arcade{};game.settings.pilot=15;game.settings.team=3;game.boot(513);tap(' ');tap(' ');
    int total=0;for(int a:award)total+=a;
    for(int n=0;n<rounds;++n){
        assert(game.page==Play&&game.race.mode==Season&&game.race.track.id==n);
        auto& r=game.race;int limit=360*60;
        auto& cup=game.settings.cup;
        assert(r.cars[0].team==3&&r.cars[0].pilot==15);
        while(game.page==Play&&limit-->0){
            game.updateRace({},true);
            if(limit%997==0)checkFrame();
            for(auto& c:r.cars){
                assert(std::isfinite(c.v+c.d+c.s)&&c.v>=0&&c.v<99);
                assert(fabsf(c.d)<r.track.half&&c.wear<=1);
            }
        }
        assert(limit>0&&game.page==Finish&&r.finishers==drivers);
        assert(cup.done==n+1&&cup.active&&game.needsSave);
        checkFrame();tap('t');assert(game.page==Standings);
        checkFrame();tap('l');assert(game.book);checkFrame();
        int expected=0,teamTotal=0;
        for(int i=0;i<makes;++i){
            assert(cup.standing(cup.at(i+1,true),true)==i+1);
            teamTotal+=cup.value(i,true);
        }
        for(int i=0;i<drivers;++i){
            assert(cup.standing(cup.at(i+1,false),false)==i+1);
            expected+=cup.points[i];
            assert(r.cars[i].lap==r.target&&r.cars[i].best>10000);
            if(i)assert(r.cars[r.order[i-1]].finish<=r.cars[r.order[i]].finish);
        }
        assert(expected==total*(n+1)&&teamTotal==expected&&game.settings.valid());
        tap('q');tap(' ');checkFrame();
        if(n==rounds-1){assert(game.page==Podium);break;}
        Settings flash;memcpy(&flash,&game.settings,sizeof(flash));
        game=Arcade{};memcpy(&game.settings,&flash,sizeof(flash));game.boot(431+n);
        tap(' ');assert(game.page==Resume);tap(' ');
    }
    tap(' ');tap('9');tap(' ');assert(game.page==Setup);tap(' ');assert(game.page==Confirm);
    tap(' ');assert(game.settings.cup.done==rounds);
    printf("PASS complete championship: 200 finishes, 9 reboots, driver + constructor points, trophy, reset protection\n");
    printf("PASS %d pairs of identical native/rotated 135x240 frames. Arcade %zu bytes, Settings %zu bytes.\n",frames,sizeof(Arcade),sizeof(Settings));
}
int main(){courseChecks();grids();inputs();driveChecks();runCup();}
