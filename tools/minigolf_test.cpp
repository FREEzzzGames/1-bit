#include <cassert>
#include <cstdio>
#include "../firmware/MiniGolf/Arcade.h"
#include "../firmware/MiniGolf/Sound.h"
#include "minigolf_player.hpp"
using namespace golf;
static Arcade game;
static Screen tall,wide;
static Rng rnd;
static SoundBank bank;
static void checkView(){
    wide.wide=true;game.render(tall,{});game.render(wide,{});
    int pixels=0;
    for(int y=0;y<240;++y)for(int x=0;x<135;++x){
        Ink p=tall.pix[135*y+x];assert(p==wide.pix[(134-x)*240+y]);pixels+=p!=night;
    }
    assert(pixels>250);
}
static void run(int frames,uint32_t key=0,float twist=0){
    for(int i=0;i<frames;++i){
        Input input;input.tap=i==0?key:0;input.held=key;input.twist=twist;
        game.tick(input);
        for(int j=0;j<game.s.nNotes;j++){
            auto clip=bank.sample(game.s.notes[j]);
            assert(clip.count>0&&clip.data&&clip.rate>=7000&&clip.rate<=46000&&clip.channel<8);
        }
        game.s.nNotes=0;
    }
}
static void controls(){
    game.boot(217);game.battery=88;
    run(1,Left);assert(game.id==72);run(1,Right);assert(game.id==0);
    run(1,More);assert(game.id==1);run(1,Less);assert(game.id==0);
    for(int i=0;i<Modes;i++){run(1,Down);assert(game.mode()==(i+1)%Modes);}
    for(int i=0;i<9;i++){
        run(1,Key1<<i);assert(game.id==i*9);checkView();
        run(1,Help);for(int j=0;j<3;j++){checkView();run(1,Right);}run(1,Exit);
    }
    run(1,Key1);run(1,Down);run(100,Fire);run(2);
    assert(game.page==Play&&game.mode()==Practice&&game.run.strokes==0);
    float v=game.angle;run(60,0,42);assert(fabsf(game.angle-v)>.26f);
    run(1,Lock);v=game.angle;run(45,0,80);assert(game.angle==v);
    run(1,Left|Down);assert(game.angle<v&&v-game.angle<.002f);
    run(1,Up);run(1,Key1<<5);assert(fabsf(game.selected-.6f)<.001f);
    v=game.angle;run(1,Lock);run(100,Fire,64);assert(game.angle==v&&game.power>.6f);
    run(1);assert(game.run.strokes==1&&game.run.ball.state==Flying);
    run(1,Pause);checkView();V p=game.run.position;run(80);assert((game.run.position-p).len()==0);
    run(1,Pause);run(1,Undo);assert(game.run.strokes==0&&(game.run.position-game.course.tee).len()<.1f);
    run(1,Exit);assert(game.page==Menu);
    puts("PASS keys, gyro integration, lock, fine aim, held shot, pause and undo");
}
static int solve(){
    auto& a=game;
    run(1);int tries=0;
    while(a.page==Play&&tries++<10){
        auto cmd=golftest::choose(a.course,a.run.position,a.phase,rnd);
        run(cmd.wait);
        a.angle=cmd.angle;a.selected=cmd.power;
        run(1,Fire);run(1);
        for(int i=0;i<930&&(a.run.ball.state==Flying||a.splash);i++){
            run(1);
            assert(isfinite(a.run.position.x+a.run.position.y));
            assert(a.course.field(a.run.position)>2.9f);
        }
    }
    if(!a.run.sunk)fprintf(stderr,"Failed to sink hole %d, strokes %d\n",a.course.index,a.run.strokes);
    assert(a.run.sunk&&a.page==Card&&a.run.strokes<=10);return a.run.strokes;
}
static void marathon(){
    game.start(0,Marathon);
    int sum=0;
    for(int i=0;i<total;i++){
        assert(game.course.index==i);checkView();
        auto& c=game.course;
        assert(c.field(c.cup)>20&&c.field(c.tee)>20&&c.n>=3&&c.n<=8);
        for(int k=0;k<c.features;k++)for(V p:{c.cup,c.tee})
            assert((c.item[k].p-p).len()>c.item[k].r+2);
        sum+=solve();
        assert(game.settings.low[i]>0);
        if(i==32){
            run(1,Exit);assert(game.page==Menu&&game.settings.runNext==33);
            run(1,Variant);assert(game.page==Play&&game.run.index==33&&game.run.scores[0]==sum);
        }else{run(64);run(1,Fire);}
    }
    assert(game.page==Finish&&game.settings.allBest==sum&&game.settings.runNext==0);
    checkView();
    printf("PASS 81/81 holes sunk in %d strokes, marathon resumed after hole 33, both pixel layouts\n",sum);
}
static void formats(){
    game.start(54,Tour);int sum=0;
    for(int i=0;i<9;i++){sum+=solve();run(64);run(1,Fire);}
    assert(game.page==Finish&&game.settings.record[6]==sum);
    game.start(0,Duel);solve();run(65);run(1,Fire);assert(game.run.player==1&&game.course.index==0);
    solve();run(65);run(1,Fire);assert(game.run.player==0&&game.course.index==1);
    game.start(0,Precision);
    for(int i=0;i<9;i++){
        run(1);run(1,Key1);run(1,Fire);run(150);assert(game.page==Card);
        run(70);run(1,Fire);
    }
    assert(game.page==Finish&&game.run.scores[0]<=900);
    game.start(0,ClockRun);run(60);assert(game.run.secondsLeft==10800);
    run(1,Fire);run(1);run(1,Pause);int remaining=game.run.secondsLeft;
    run(63);assert(game.run.secondsLeft==remaining);run(1,Pause);run(10800);assert(game.page==Finish);
    game.start(0,Shuffle);
    for(int i=0;i<18;i++)for(int j=i+1;j<18;j++)assert(game.run.order[i]!=game.run.order[j]);
    puts("PASS tour, practice, two players, clock, precision, 18-hole mix, marathon");
}
static void mechanics(){
    Course c;c.load(0);c.features=0;
    Motion start;start.launch(c.tee,-quarter,.39f);
    Motion grass=start,sand=start,iceBall=start;
    for(int i=1;i<=38;i++)grass.advance(c,i);
    c.add(Sand,c.tee,78);
    for(int i=1;i<=38;i++)sand.advance(c,i);
    c.item[0].kind=Frost;
    for(int i=1;i<=38;i++)iceBall.advance(c,i);
    assert(iceBall.p.y<grass.p.y&&grass.p.y<sand.p.y);
    for(Kind kind:{Water,Lava}){
        c.item[0].kind=kind;Motion b=start;assert(b.advance(c,1)==Splash);
    }
    c.load(54);Motion b;b.launch(c.tee,-quarter,.6f);
    for(int i=1;i<=350;i++)b.advance(c,i);
    assert(b.teleports==1);
    c.load(0);b.launch(c.tee,0,.68f);for(int i=1;i<=80;i++)b.advance(c,i);
    assert(b.bumps>=1);
    for(int id=0;id<81;id++){
        c.load(id);
        for(int i=0;i<30;i++){
            Motion m;m.launch(c.tee,rnd.noise()*quarter-quarter,.6f+rnd.noise()*.4f);
            while(m.state==Flying){
                m.advance(c,i*43+m.age);
                assert(m.age<=840&&isfinite(m.p.x+m.p.y+m.v.x+m.v.y));
                assert(c.field(m.p)>2.9f);
            }
        }
    }
    puts("PASS resistance, hazards, portal, rails and 2430 random shots");
}
int main(){bank.prepare();controls();marathon();formats();mechanics();}
