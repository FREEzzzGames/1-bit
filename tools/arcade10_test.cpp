#include "../firmware/Arcade10/Arcade.h"
#include "arcade10_monitor.h"
#include <cassert>
#include <cstdio>
using namespace arcade;
static Arcade g;
static Monitor monitor;
static Screen back,wide;
static Studio scene;
static void checkView(){
    wide.wide=true;g.render(back);g.render(wide);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++)
        assert(back.pix[y*W+x]==wide.pix[(W-1-x)*H+y]);
}
static void tap(uint32_t key=0,int ticks=1){
    for(int j=0;j<ticks;j++){
        g.tick({0u,j?0u:key});
        g.s.nNotes=0;g.s.cut=false;
    }
}
static void menus(){
    assert(keyFor('9')==Up&&keyFor('0')==Down&&keyFor(',')==Left&&keyFor('L')==Right);
    assert(keyFor('A')==Left&&keyFor('d')==Right&&keyFor('e')==Up&&keyFor('z')==Down);
    g.settings.last=0xff;g.boot(777);
    assert(g.settings.valid()&&g.id==0&&g.skill()==1);
    int16_t block[Monitor::n];
    g.tick({});monitor.render(g.s,block);assert(Monitor::energy(block)>0);
    g.tick({0,Mute});monitor.render(g.s,block);assert(Monitor::energy(block)==0);
    tap(Mute);tap(Setup);assert(g.page==Options);
    tap(Left);assert(g.skill()==0);tap(Right);assert(g.skill()==1);
    for(int k=0;k<parameters;k++){
        int was=g.settings.get(k);
        tap(Right);checkView();tap(Left);
        assert(was==g.settings.get(k));tap(Down);
    }
    tap(Exit);tap(Index);assert(g.page==Catalog);checkView();
    tap(Up);tap(Fire);assert(g.id==9&&g.page==Play);tap(Pause);tap(Exit);tap(Down);
    for(int id=0;id<count;id++){
        assert(g.page==Hall&&g.id==id&&g.scene.w.demo);
        tap(0,600);checkView();assert(g.scene.w.score>0);
        tap(Info);assert(g.page==Rules);checkView();
        for(auto line:games[id].help)assert(back.length(line)<=22);
        tap(Fire);assert(g.page==Play&&!g.scene.w.demo);tap(0,40);checkView();
        int t=g.scene.w.t;
        tap(Pause,110);assert(g.page==Paused);checkView();
        tap(Info);tap(Exit);assert(g.page==Paused&&g.scene.w.t==t);
        tap(Fire);tap();assert(g.scene.w.t==t+1);
        tap(Exit);tap(Exit);assert(g.page==Hall);
        assert(g.settings.records[1][id].runs==1);tap(Right);
    }
    tap(Stats);checkView();tap(Up);assert(g.selection==10);tap(Exit);
    tap(Fire);tap();g.scene.w.lives=1;g.scene.w.crash(60,70);
    tap(0,47);assert(g.page==Over);checkView();tap(Fire);assert(g.page==Play&&g.scene.w.t==0);
    tap(Exit);tap(Exit);
    puts("PASS 10 live previews, rules, pause and restart, menu, controls, records, mute and both framebuffer layouts");
}
static void marathon(){
    for(int k=0;k<2;k++){
        tap(Marathon);assert(g.page==Tour);checkView();tap(Fire);
        int sum=0;
        for(int i=0;i<10;i++){
            assert(g.page==Play&&g.tour&&g.id==i);
            if(k)g.scene.w.score=goals[i]+175;
            for(int j=0;j<3400&&g.page==Play;j++)tap();
            assert(g.scene.w.t<=roundTicks);
            if(!k&&i==2)assert(g.scene.w.t==roundTicks);
            assert(g.cup[i]>=0&&g.cup[i]<=1000);
            sum+=g.cup[i];assert(g.cupTotal==sum);
            checkView();
            if(i<9){assert(g.page==Between);tap(Fire);}
        }
        assert(g.page==Final&&g.settings.records[1][10].runs==uint32_t(k+1));
        if(k)assert(sum==10000&&g.settings.records[1][10].best==10000);
        tap(Exit);
    }
    tap(Marathon);tap(Fire);tap(0,8);tap(Pause);tap(Exit);
    assert(g.page==Hall&&!g.tour&&g.settings.records[1][10].runs==2);
    puts("PASS marathon timeout, ten stages, total, cap, single score write and voluntary exit");
}
static void maze(){
    using C=Circuit;
    for(int seed=1;seed<=1024;seed++){
        scene.start(5,seed%3,seed*24329);
        auto& m=scene.circuit;int q[C::cells]={m.pos},head=0,tail=1,n=0;
        bool seen[C::cells]={};seen[m.pos]=true;
        while(head<tail){
            int v=q[head++];assert(v%C::cols>0&&v%C::cols<C::cols-1&&v/C::cols>0&&v/C::cols<C::rows-1);
            n+=m.map[v]>=2;
            for(int d:{-1,1,C::cols,-C::cols}){
                int j=v+d;if(!m.map[j]||seen[j])continue;
                q[tail++]=j;seen[j]=true;
            }
        }
        assert(n>150&&m.remaining==n);
        for(int i=0;i<C::cells;i++)assert(bool(m.map[i])==seen[i]);
    }
    puts("PASS 1024 generated mazes, every pickup reachable");
}
static void mechanics(){
    auto& w=scene.w;
    scene.start(0,1,1);w.level=3;scene.reset();assert(scene.fleet.boss&&scene.fleet.enemy[20].hp>=14);
    scene.start(1,1,1);auto& s=scene.snake;s.fruit=s.chain[0]+1;s.timer=1;
    scene.tick({});assert(s.len==5&&s.foods==1&&w.score==65);
    scene.tick({0,Up});scene.tick({0,Left});assert(s.queued==2);
    scene.start(2,1,1);auto& b=scene.bricks;
    scene.tick({0,Fire});for(int k:{1,2,3})b.power(k,w);
    assert(b.half()==23&&b.pierce);for(auto& ball:b.balls)assert(ball.alive);
    scene.start(3,1,1);auto& a=scene.blocks;
    memset(a.board[17],1,9);memset(a.board[16],1,9);a.board[15][0]=2;
    a.clearing=3u<<16;a.compress(w);assert(a.board[17][0]==2&&a.lines==2&&w.score==400);
    scene.start(4,1,1);auto& f=scene.ford;
    f.rest=2;scene.tick({0,Left});scene.tick({});assert(f.x==52);
    for(int k=0;k<3;k++){
        f.x=f.center(k);f.row=1;f.rest=0;scene.tick({0,Up});assert(f.homes&(1<<k));
    }
    assert(w.event==Advance);
    scene.start(5,1,1);scene.tick({0,Fire});assert(!scene.circuit.charge&&scene.circuit.freeze==180);
    scene.start(6,1,1);auto& d=scene.duel;
    for(int k=0;k<5;k++){scene.tick({0,Fire});d.ball.y=21;scene.tick({});}
    assert(d.goals==5&&w.event==Advance);
    scene.start(7,1,1);scene.jump.x=.1f;scene.tick({0,Left});assert(scene.jump.x>130);
    scene.start(8,1,1);auto& road=scene.traffic;
    scene.tick({Up,Left});assert(road.lane==0&&road.speed>1.5f);
    scene.tick({Down,0});scene.tick({Down,0});assert(road.speed<1.5f);
    scene.start(9,1,1);auto& t=scene.tanks;
    t.shots[0]={67,214,1,true,true};scene.tick({});assert(w.event==Crash&&w.lives==2);
    for(int k=0;k<66;k++)scene.tick({});
    assert(w.event==Running&&t.map[Bastion::core]==3);
    puts("PASS boss, food, queued input, bonuses, rows, crossings, EMP, goals, wrap, braking, core loss and respawn");
}
static void stress(){
    Rng rng;
    for(int i=0;i<10;i++)for(int level=0;level<3;level++)for(int k=0;k<20;k++){
        scene.start(i,level,rng.next());uint32_t held=0;
        for(int t=0;t<2200;t++){
            if(scene.w.event==Out)scene.start(i,level,rng.next());
            uint32_t next=t%13?held:(rng.next()&31);
            scene.tick({next,next&~held});held=next;
            if(t%181==0)scene.paint(back);
            assert(scene.w.lives>=0&&scene.w.lives<=3&&scene.w.score>=0);
        }
    }
    puts("PASS 1,320,000 input ticks across 10 games and 3 difficulties");
}
int main(){
    menus();marathon();maze();mechanics();stress();
    printf("Static core + video + synth storage: %zu bytes\n",sizeof(Arcade)+sizeof(Screen)+90*136*sizeof(Ink)+sizeof(SoundBank));
}
