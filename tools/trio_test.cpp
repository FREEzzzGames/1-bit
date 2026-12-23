#include "../firmware/Trio/Trio.h"
#include "trio_monitor.h"
#include <cassert>
#include <cstdio>
#include <cmath>
using namespace trio;
static Game g;
static Monitor mon;
static Screen back,portraitBuffer;
static void checkView(){
    portraitBuffer.portrait=true;g.render(back);g.render(portraitBuffer);
    assert(W==240&&H==135);
    int pixels=0;
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        pixels+=back.pix[y*W+x]!=ink;
        assert(back.pix[y*W+x]==portraitBuffer.pix[x*135+(134-y)]);
    }
    assert(pixels>200);
}
static void tap(uint32_t key=0,int n=1){
    for(int i=0;i<n;++i){g.tick({0u,i?0u:key});g.s.nNotes=0;g.s.cut=false;}
}
static void reset(){
    static const Game blank{};
    g=blank;g.boot(99173);
}
static void menus(){
    reset();checkView();assert(keyFor('W')==Up&&keyFor('s')==Down&&keyFor('a')==Left&&keyFor('D')==Right&&keyFor('e')==Run);
    assert(keyFor('J')==Pass&&keyFor('k')==Shot&&keyFor('l')==Lead&&keyFor('i')==Skill);
    int16_t block[Monitor::n];
    g.tick({});mon.render(g.s,block);assert(mon.energy(block)>0);
    g.tick({0,Mute});mon.render(g.s,block);assert(mon.energy(block)==0);tap(Mute);
    tap(Help);for(int i=0;i<4;i++){checkView();tap(Pass);}assert(g.page==Home);
    tap(Up);tap(Pass);assert(g.page==Totals);checkView();tap(Exit);
    tap(Up);tap(Pass);assert(g.page==Options);
    for(int i=0;i<parameters;i++){
        int was=g.settings.get(i);tap(Right);checkView();tap(Left);assert(was==g.settings.get(i));tap(Down);
    }
    tap(Exit);tap(Up);tap(Pass);assert(g.page==Lineup);
    for(int i=0;i<8;i++){
        for(int j=0;j<5;j++){tap(Down);checkView();}
        tap(Right);
    }
    tap(Exit);assert(g.page==Home);g.menu=0;tap(Pass);checkView();
    tap(Team);tap(Down);tap(Pass);assert(g.settings.starters[0][0]==3);tap(Shot);
    assert(g.settings.starters[0][1]==3&&g.settings.starters[0][0]==2);
    tap(Exit);tap(Lead);tap(Pass);assert(g.page==Play&&g.match.plan[0]==Press);
    assert(g.match.men[2].id==3);
    checkView();tap(0,83);tap(Pause);int time=g.match.time;
    tap(0,100);tap(Help);tap(Exit);assert(g.page==Paused&&g.match.time==time);checkView();
    tap(Exit);assert(g.page==Leave);tap(Exit);tap(Pause);tap(0,2);assert(g.page==Play&&g.match.time<time);
    g.match.time=1;tap();assert(g.page==Break);checkView();
    tap(Team);tap(Down);tap(Shot);tap(Exit);tap(Pass);assert(g.match.men[2].id==4&&g.match.period==1);
    tap(Exit);tap(Exit);tap(Pass);assert(g.page==Home&&!g.settings.played);
    puts("PASS landscape 240x135, both native panel layouts, menu, 40 player cards, substitutions, soundtrack, pause and exit");
}
static void fresh(int skill=1){
    auto& m=g.match;m.begin(0,2,g.settings,skill,45,false,57);
    m.enter(Live);m.b.protect=0;
}
static void gameplay(){
    reset();auto& m=g.match;fresh();
    assert(Input{}.dir().len2()==0);
    for(int k=0;k<14;k++)m.tick({});
    assert(m.men[2].pos.x==114&&m.men[2].pos.y==70);
    fresh();
    float x=m.men[2].pos.x;
    for(int j=0;j<13;j++)m.tick({Run|Right,0});
    assert(m.men[2].pos.x>x+10&&m.men[2].energy<.99f);
    fresh();m.tick({0,Pass});
    assert(m.b.owner==-1&&m.b.to==1&&m.focus==1&&m.stats[0].passes==1);
    for(int j=0;j<46&&m.b.owner<0;j++)m.tick({});
    assert(m.b.owner==1&&m.stats[0].complete==1&&m.assist==2);
    fresh();m.tick({0,Lead});assert(m.b.to==1&&m.receiverRun==2&&m.runTicks>0);
    fresh();m.tick({0,Skill|Up});assert(m.men[2].burst>0&&m.men[2].energy<.92f);
    fresh();m.tick({0,Shot});m.tick({});float weak=m.b.v.len();
    assert(m.b.owner==-1&&m.stats[0].shots==1);
    fresh();m.tick({Shot,Shot});
    for(int i=0;i<23;i++)m.tick({Shot,0});
    assert(m.charge>20);m.tick({Up,0});
    assert(m.b.v.len()>weak&&m.b.v.y<0);
    fresh();m.b.owner=5;m.b.pos=m.men[5].pos;m.tick({0,Pass|Lead|Skill});
    assert(m.focus==1&&m.press&&m.rush);
    m.tick({0,Shot});assert(m.men[1].slide);
    fresh();m.b.owner=-1;m.b.pos={107,23.5f};m.b.v={0,-2};m.freeBall();assert(m.b.v.y>0);
    fresh();m.b.owner=-1;m.b.pos={225,52};m.b.v={3,0};m.freeBall();assert(m.b.v.x<0&&m.hitPost&&m.phase==Live);
    fresh();m.b.owner=-1;m.b.pos={225,34};m.b.v={4.5f,0};m.freeBall();assert(m.b.v.x<0&&m.phase==Live);
    fresh();m.b.owner=-1;m.b.pos={227,70};m.b.last=2;m.assist=1;m.b.v={4,0};m.freeBall();
    assert(m.phase==Goal&&m.stats[0].score==1&&m.goals[2]==1&&m.assists[1]==1);
    for(int i=0;i<60;i++)m.tick({});
    assert(m.phase==Ready||m.phase==Goal);
    fresh();m.b.owner=-1;m.b.pos={17,70};m.b.v={-1,0};m.b.strike=true;m.b.last=5;m.freeBall();
    assert(m.b.owner==0&&m.stats[0].saves==1);
    m.tick({0,Pass});assert(m.b.owner<0&&m.b.to>0);
    puts("PASS acceleration, stamina, passing, assist, skills, variable shot, switch, pressure, tackle, posts, boards, goal and keeper save");
}
static void scheduleTest(){
    reset();Rng rng;
    for(int c=0;c<8;c++)for(int seed=1;seed<=32;seed++){
        rng.state=seed*385529;Season s;schedule(s,League,c,g.settings,rng);
        int played[8][8]={};
        for(int r=0;r<14;r++){
            int seen=0;s.round=r;assert(mine(s,League)>=0&&opponent(s,League)!=c);
            for(auto& k:s.games[r]){assert(k.a!=k.b);seen|=(1<<k.a)|(1<<k.b);played[k.a][k.b]++;}
            assert(seen==255);
        }
        for(int a=0;a<8;a++)for(int b=0;b<8;b++)assert(played[a][b]==(a!=b));
    }
    puts("PASS 256 double round-robin schedules, 14 matchdays, 56 matches each");
}
static void verifyRound(Mode mode,int n){
    auto& s=g.league();int gf=0,ga=0,goals=0,played=0,won=0,lost=0;
    assert(s.valid(mode)&&s.round==n);
    for(auto& r:s.table){
        if(mode==League)assert(r.played()==n);
        gf+=r.gf;ga+=r.ga;won+=r.w;lost+=r.l;played+=r.played();
    }
    for(auto val:s.goals)goals+=val;
    assert(gf==ga&&goals<=gf&&goals>=0&&won==lost);
    assert(played==(mode==League?8*n:n==1?8:n==2?12:14));
}
static void seasonTest(Mode mode,int length,int seed){
    reset();g.settings.last=seed%8;g.settings.param[Duration]=length;
    g.rng.state=seed;g.menu=mode;tap(Pass);tap(Pass);assert(g.page==Hub);checkView();
    int games=0;int rounds=mode==Cup?3:14;
    for(int i=0;i<rounds;i++){
        assert(!g.league().done(mode));tap(Pass);
        if(g.page==Play){
            ++games;assert(g.home!=g.awayTeam);
            g.match.watch=true;
            for(int t=0;t<40000&&g.page!=Score;t++){
                if(g.page==Break)tap(Pass);else tap();
                if(t%1201==0)checkView();
            }
            assert(g.page==Score&&g.settings.played==uint32_t(games));
            assert(g.match.ticks==seconds[length]*120);
            if(mode==Cup)assert(g.match.winner()>=0);
            checkView();tap(Pass);
        }else{
            assert(mode==Cup&&g.page==Simulate);
            for(int j=0;j<300&&g.page==Simulate;j++)tap();
        }
        verifyRound(mode,i+1);
        if(g.page==Honours){checkView();tap(Exit);}
        assert(g.page==Hub);
        for(int a=0;a<3;a++){tap(Down);checkView();}
        Settings stored=g.settings;
        reset();g.settings=stored;g.boot(seed+i);g.menu=mode;tap(Pass);
        assert(g.page==Hub&&g.league().round==i+1);
    }
    auto& s=g.league();assert(s.done(mode));
    if(mode==League){
        int list[8];ranking(s,list);assert(s.champion==list[0]);
        for(int i=1;i<8;i++)assert(!better(s.table[list[i]],s.table[list[i-1]]));
    }else{
        assert(s.champion==s.games[2][0].win);
        for(int r=0;r<2;r++)for(int j=0;j<(4>>r);j++){
            auto& prev=s.games[r][j];auto& dest=s.games[r+1][j/2];
            assert(prev.win==(j%2?dest.b:dest.a));
        }
    }
    tap(Next);assert(g.page==Replace);tap(Exit);assert(s.done(mode));
    printf("PASS %s, %d second halves, %d local fixtures, autosave/resume and champion %s\n",modes[mode],seconds[length],games,clubs[s.champion].name);
}
static void pens(){
    reset();fresh();auto& m=g.match;
    m.period=1;m.knockout=true;m.endPeriod();assert(m.phase==SpotReady);
    g.page=Play;checkView();
    for(int i=0;i<8;i++){
        m.timer=20;m.tick({0,Shot|Up});assert(m.phase==SpotFly);
        m.aim=1;m.dive=(i==7?1:-1);checkView();
        for(int k=0;k<22;k++)m.tick({});
        assert(m.phase==SpotCall);checkView();m.timer=68;m.tick({});
        assert(i==7?m.phase==End:m.phase==SpotReady);
    }
    assert(m.pen[0]==4&&m.pen[1]==3&&m.winner()==0);
    fresh();m.period=1;m.endPeriod();assert(m.phase==End&&m.winner()==-1);
    puts("PASS league draws, best-of-three penalties and sudden death");
}
static void stress(){
    reset();Rng rng;auto& m=g.match;
    int goals=0;
    for(int i=0;i<72;i++){
        int c=i%8;m.begin(c,(c+1+rng.pick(7))%8,g.settings,i%3,45,true,rng.next(),i%2);
        uint32_t held=0;g.page=Play;
        for(int t=0;t<22000&&m.phase!=End;t++){
            if(m.phase==Half)m.restart(g.settings);
            uint32_t p=t%11?held:(rng.next()&511);
            m.tick({p,p&~held});held=p;
            assert(m.focus>=1&&m.focus<=2&&m.b.owner>=-1&&m.b.owner<6);
            assert(std::isfinite(m.b.pos.x)&&std::isfinite(m.b.pos.y));
            for(auto& pl:m.men)assert(std::isfinite(pl.pos.x)&&std::isfinite(pl.pos.y)&&pl.energy>=0&&pl.energy<=1);
            if(t%211==0)g.render(back);
        }
        assert(m.phase==End&&m.winner()>=0&&m.ticks==5400);
        goals+=m.stats[0].score+m.stats[1].score;
    }
    printf("PASS 72 full-length matches, all clubs and difficulties, %d goals. State %zu bytes, save %zu bytes\n",goals,sizeof(g),sizeof(g.settings));
}
int main(){
    menus();gameplay();scheduleTest();pens();
    for(int len=0;len<4;len++){seasonTest(League,len,90177+len);seasonTest(Cup,len,119710+len);}
    stress();
}
