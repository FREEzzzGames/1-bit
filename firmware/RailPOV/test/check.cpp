#include "pilot.h"
#include <cassert>
#include <cstdio>
using namespace rail;
static Screen one,two;
void compare(const Game& g){
    two.portrait=true;render(one,g);render(two,g);
    int change=0;
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        auto v=one.pix[one.offset(x,y)];assert(v==two.pix[two.offset(x,y)]);
        change+=v!=one.pix[0];
    }
    assert(change>800);
}
void controls(){
    OneButton button;
    button.sample(true,0);button.sample(false,7);button.sample(true,11);button.sample(true,19);
    assert(!button.take().press);
    button.sample(true,23);assert(button.take().press);
    button.sample(false,81);button.sample(false,94);
    auto a=button.take();assert(a.click&&a.release&&!a.down&&!a.hold);
    button.sample(true,0xfffffff0u);button.sample(true,5);button.sample(true,210);
    assert(button.take().hold);button.sample(false,220);button.sample(false,235);
    a=button.take();assert(!a.click&&a.release);
    IMU s;s.begin();Sample still{{0,0,1},{.12f,0,0}};
    for(int i=0;i<30;i++)s.update(still,DT,0,0);
    s.update({{0,0,1},{40,0,0}},DT,0,0);assert(!s.stable);
    for(int i=0;i<48;i++)s.update(still,DT,0,0);
    assert(s.ready&&!s.failed);
    for(int i=0;i<90;i++)s.update({{.012f,-.008f,1},{.12f,0,0}},DT,0,0);
    assert(fabsf(s.out.roll)<.01f&&fabsf(s.out.pitch)<.01f);
    for(int i=0;i<70;i++)s.update({{-.24f,-.1f,.969f},{}},DT,0,0);
    assert(s.out.roll>.78f&&s.out.pitch>.25f);
    for(int i=0;i<50;i++)s.update({{NAN,0,1},{}},DT,0,0);
    assert(s.failed&&isfinite(s.out.roll));
    Data d;d.seed=0;assert(!d.good());d.seed=81;d.metre=NAN;assert(!d.good());
    puts("PASS IMU calibration, shake rejection, deadzone, debounce and millis wrap");
}
void mechanics(){
    Game g;Data d;g.boot(d);
    for(int i=0;i<2400;i++)g.tick({.23f,-.25f},{});
    assert(g.patrol&&!g.data.score&&!g.data.relics&&g.demo.index>0&&g.desk.roll>.2f);
    g.tick({},{true,false,false,false,true});assert(!g.patrol);
    auto& f=g.live;
    f.index=1;f.pos=segment(d.seed,1).start-.1f;
    g.tick({},{});assert(g.state()==WIPEOUT);
    int w=0;while(g.state()==WIPEOUT&&w<50){g.tick({},{});++w;}
    assert(w==27&&g.data.falls==1&&!f.combo);
    for(int j=0;j<52;j++)g.tick({},{});
    assert(g.data.falls==1&&g.state()==RUN_LINE);
    f.index=3;f.pos=9;f.handled=false;
    for(int i=0;i<79&&f.phase!=WIPEOUT;i++)g.tick({},{false,false,true,false,true});
    assert(f.phase==WIPEOUT&&g.message==Hot&&g.data.falls==2);
    g.clearMotion();f.index=2;f.pos=segment(d.seed,2).start-.02f;f.handled=false;g.tick({},{});
    assert(f.phase==WIPEOUT);
    for(int test=0;test<3;test++){
        Game q;q.boot(d);q.wake();q.tick({},{false,true,false,true,false});
        assert(q.state()==AIRBORNE);
        float window=test==0?.255f:test==1?.18f:.061f;
        while(q.live.remaining()>window)q.tick({},{});
        q.tick({},{true,false,false,false,true});
        for(int i=0;i<4;i++)q.tick({},{false,false,false,false,true});
        q.tick({},{false,true,false,true,false});
        for(int i=0;i<24;i++)q.tick({},{});
        assert(q.data.perfects==uint32_t(test!=0)&&q.state()==RUN_LINE);
    }
    Game idle;idle.boot(d);idle.wake();
    for(int j=0;j<IDLE_SECONDS*HZ;j++)idle.tick({},{});
    assert(idle.state()==IDLE_PATROL&&idle.data.score>0);
    auto score=idle.data.score;for(int i=0;i<180;i++)idle.tick({},{});
    assert(idle.data.score==score);
    puts("PASS airborne timing including late release, heat, barrier, gap, 450ms respawn and 25s patrol");
}
void ride(){
    int replays=0;uint64_t freeze=0;int best=0;
    for(int j=1;j<=6;j++){
        Game g;Data d;d.seed=hash32(319+j);d.palette=j%3;d.invert=j%2;g.boot(d);g.wake();
        test::Pilot pilot;
        for(int i=0;i<30000&&g.live.index<34;i++){
            int replay=g.tape.playing;pilot.tick(g);
            if(g.tape.playing&&!replay){freeze=g.data.score;++replays;}
            if(replay)assert(freeze==g.data.score);
            if(i%153==0)compare(g);
            if(g.live.phase==WIPEOUT){
                fprintf(stderr,"unexpected fall at %u %.2f (seed %u) %s\n",g.live.index,g.live.pos,d.seed,labels[g.message]);assert(false);
            }
            assert(g.data.good());g.audio.drain();
        }
        assert(g.live.index>=34&&g.data.open==15&&g.data.perfects>=7&&g.data.checkpoints==8);
        assert(countBits(g.data.relics)==4&&g.data.best>=25);
        best=g.data.best;
        auto album=g.data.relics;
        for(int i=0;i<RESET_TICKS;i++)g.tick({}, {}, i?0:Reset,true);
        assert(g.data.prestige==1&&g.data.relics==album&&g.data.best==best&&g.data.allTime&&g.data.score==0);
    }
    assert(replays>=18);
    printf("PASS 204 spans across 6 seeds, all zones, %d highlights, best x%d, prestige and artifact retention\n",replays,best);
}
int main(){
    static_assert(sizeof(Game)<8000&&sizeof(Screen)<65000,"RAM cap");
    controls();mechanics();ride();
    printf("PASS fixed sizes: game %zu B, framebuffer %zu B, NVS record %zu B\n",sizeof(Game),sizeof(Screen),sizeof(Packet));
}
