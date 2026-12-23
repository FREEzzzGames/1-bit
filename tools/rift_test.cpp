#include "../firmware/Rift/Rift.h"
#include "rift_monitor.h"
#include <cassert>
#include <cstdio>
using namespace rift;
static Screen front,rotated;
static Monitor mon;
static void checkLCD(const Game& g){
    g.render(front);rotated.portrait=true;g.render(rotated);
    int lit=0;
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        auto pix=front.pix[y*W+x];
        assert(pix==rotated.pix[x*H+H-y-1]);
        if(pix>10000)++lit;
    }
    assert(lit>50);
}
static void combatTest(){
    Combat m;
    auto& a=m.f[0];auto& r=m.f[1];
    auto reset=[&](int hero=0,int other=1){
        m.begin(Versus,hero,other,1,1,1,30,797);m.enter(Active);a.x=98;r.x=124;
    };
    auto frames=[&](int n,uint32_t held=0){
        while(n--)m.tick({},{held,0});
    };
    reset();m.tick({Right|Run,Up});assert(a.y>0&&a.vx>1&&a.wind<100);
    frames(8);m.tick({0,Knee});assert(a.move==AirKick);
    reset();m.tick({0,Jab});frames(4,Down);assert(r.hp==100&&r.duck);
    reset();m.tick({0,Jab});frames(4,Guard);assert(r.hp==100&&r.blockTime&&r.block==100&&r.energy>0);
    reset();m.tick({Down,Boot});frames(11,Guard);assert(r.hp<100&&r.fall);
    reset();m.tick({Down,Boot});frames(11,Guard|Down);assert(r.hp==100&&r.block<100);
    reset();r.block=5;m.tick({0,Strong});frames(10,Guard);assert(r.hp<100&&r.stun>20);
    reset();m.tick({0,Grip});frames(7,Guard);assert(r.hp<100&&r.x<a.x);
    reset();m.tick({Down,Strong});frames(19);assert(r.y>0&&r.fall&&r.hp<100);
    reset(0,7);m.tick({0,Strong},{0,Second});frames(9);assert(a.hp<100&&r.hp==100&&r.parry);
    reset();int j=0;
    for(auto button:{Jab,Jab,Strong,Boot}){
        m.tick({0,button});
        while(a.hitCount<=j&&a.move!=Idle)m.tick({});
        assert(a.hitCount==j+1);j++;
    }
    assert(m.best[0]==4&&r.hp<=75);
    reset();a.energy=99;m.tick({0,Power});assert(a.move==Idle);
    a.energy=100;m.tick({0,Power});assert(a.move==Storm&&!a.energy&&m.hold>0);
    frames(45);assert(m.best[0]>=2&&r.hp<90);
    for(int id=0;id<heroes;id++)for(int n=0;n<2;n++){
        reset(id);a.x=32;r.x=141;m.tick({Down,Down});m.tick({0,n?Left:Right});m.tick({0,n?Strong:Jab});
        assert(a.move==(n?cast[id].two:cast[id].one));
        if(a.move==Bolt||a.move==Blast||a.move==Faultline){
            frames(20);assert(m.shot[0].live());frames(47);assert(!m.shot[0].live()&&r.hp<100);
        }else if(a.move==Warp){frames(15);assert(a.x>r.x&&a.dir==-1);}
    }
    reset(1,1);a.x=42;r.x=198;m.tick({0,First},{0,First});frames(45);
    assert(!m.shot[0].live()&&!m.shot[1].live()&&r.hp==100&&a.hp==100);
    reset();m.clock=1;frames(1);assert(m.sudden&&m.phase==Active);m.tick({0,Jab});frames(7);
    assert(m.phase==After&&m.victor==0);
    reset();a.hp=2;m.tick({},{0,Jab});frames(20);assert(m.phase==Stagger&&m.victor==1);
    m.tick({},{0,Power});assert(m.phase==Finale);frames(200);assert(m.phase==Done&&m.sealed);
    reset();r.hp=1;m.tick({0,Jab});frames(350);assert(!m.sealed&&m.phase==Done);
    puts("PASS combo J J K I, blocks, parry, throw, launch, jump, 24 motions, projectiles, finishers, overtime");
}
static void menus(){
    Game g;g.boot(7766);auto tap=[&](uint32_t key){g.tick({0,key});};
    for(int i=0;i<heroes;i++){
        g.hero=i;g.newTrail();assert(g.settings.valid()&&g.settings.save.hero==i);
    }
    Settings bad=g.settings;bad.save.order[0]=bad.save.order[2];assert(!bad.valid());
    bad.param[Music]=255;g.settings=bad;g.boot(999);assert(g.settings.valid()&&!g.settings.save.live);
    tap(Jab);tap(Right);tap(Jab);assert(g.page==Map);checkLCD(g);
    auto restore=g.settings;Game resumed;resumed.settings=restore;resumed.boot(77);
    resumed.tick({0,Jab});assert(resumed.page==Resume);resumed.tick({0,Jab});
    assert(resumed.page==Map&&resumed.foe==g.foe&&resumed.hero==g.hero);
    for(int stage=0;stage<7;stage++){
        assert(g.page==Map&&g.settings.save.tier==stage);
        tap(Jab);assert(g.page==Play&&g.mode==Ladder);
        auto& m=g.fight;
        for(int i=0;i<2;i++){
            while(m.phase==Intro)tap(0);
            m.f[0].x=110;m.f[1].x=134;m.f[1].hp=1;m.brain[1].think=90;tap(Jab);
            for(int j=0;j<18;j++)tap(0);
            if(i==1){assert(m.phase==Stagger);tap(Power);assert(m.phase==Finale);}
            for(int j=0;j<240&&g.page==Play&&m.phase!=Intro;j++)tap(0);
        }
        assert(g.page==Over&&g.settings.valid());tap(Jab);
    }
    assert(!g.settings.save.live&&g.settings.clears==1&&g.settings.stats[1].finishes==7);
    assert(g.page==Home);tap(Down);tap(Down);tap(Jab);tap(Jab);
    assert(g.page==Play&&g.mode==Survival&&g.fight.goal==1);
    g.fight.f[0].hp=33;g.fight.resolve(0);g.fight.enter(Done);tap(0);assert(g.streak==1&&g.carry==51);
    tap(Jab);assert(g.fight.f[0].hp==51);
    tap(Help);int time=g.fight.age;for(int i=0;i<5;i++){checkLCD(g);tap(Right);}
    tap(Exit);assert(g.page==Play&&time==g.fight.age);
    g.mode=Training;g.start();tap(Bot);assert(g.fight.drill==Cover);tap(Bot);assert(g.fight.drill==Spar);
    tap(Reset);assert(g.fight.f[0].energy==100&&g.fight.f[1].hp==100);
    for(auto page:{Home,Pick,Stage,Stats,Options,Paused,Leave,Confirm,Resume}){g.page=page;checkLCD(g);}
    puts("PASS 7-step ladder, resume, safety checks, statistics, survival HP, training, help and rotation");
}
static void musicTest(){
    int16_t block[Monitor::n];
    for(int i=0;i<12;i++){
        auto clip=mon.bank.voice(i);assert(clip.count==speech[i].samples&&clip.count<=10900);
    }
    for(int k=1;k<=3;k++){
        Game g;g.settings.param[Music]=k;g.boot(455);
        for(int i=0;i<850;i++){
            g.tick({});mon.render(g.s,block);if(!i)assert(Monitor::energy(block)>100);
        }
        g.tick({0,Mute});mon.render(g.s,block);assert(!Monitor::energy(block));
    }
    Bus bus;bus.emit(Punch,180,5);mon.render(bus,block);assert(mon.match(block,Punch,180)>.99);
    puts("PASS music, mute, impact audio and 12 voice clips");
}
static void stress(){
    Game g;g.boot(317);Rng rng;
    int seals=0;
    for(int k=0;k<132;k++){
        Combat& m=g.fight;int a=k%12,b=(a+1+k/12)%12;
        m.begin(Duel,a,b,k%6,k%4,1+k%3,45,rng.next());
        g.page=Play;
        for(int j=0;j<20000&&m.phase!=Done;j++){
            m.tick({},{},true);
            for(auto& f:m.f){
                assert(f.x>=13.99f&&f.x<=226.01f&&f.y>=0&&f.hp<=100&&f.hp>=0&&f.energy<=100);
                assert(f.move>=Idle&&f.move<CountMoves&&f.block>=0&&f.wind>=0);
            }
            if(j%189==0||(m.phase==Finale&&m.age==51))checkLCD(g);
        }
        assert(m.phase==Done&&m.victor>=0&&m.wins[m.victor]==m.goal);
        seals+=m.sealed;
    }
    assert(seals>=90);
    for(int j=0;j<35000;j++){
        if(g.page==Play&&g.fight.phase==Done)g.go(Home);
        uint32_t key=1u<<rng.pick(21);g.tick({key,key});if(j%43==0)checkLCD(g);
        assert(g.settings.valid());g.s.nNotes=0;
    }
    printf("PASS 132 CPU matches, %d finishers and 35000 random inputs\n",seals);
}
int main(){combatTest();menus();musicTest();stress();}
