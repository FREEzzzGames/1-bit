#include <cassert>
#include <cstdio>
#include "../firmware/Orbit9/Arcade.h"
#include "../firmware/Orbit9/Sound.h"
using namespace orbit;

static Screen tall,wide;
static SoundBank bank;
static Arcade g;
static void checkView(const Input& in={}){
    tall.wide=false;wide.wide=true;
    g.render(tall,in);g.render(wide,in);
    unsigned dots=0;
    for(int y=0;y<240;++y)for(int x=0;x<135;++x){
        Ink p=tall.pix[y*135+x];
        assert(p==wide.pix[(134-x)*240+y]);
        if(p)dots++;
    }
    assert(dots>35);
}
static void run(int span,uint32_t key=0){
    for(int i=0;i<span;++i){
        Input in;in.held=key;in.tap=i?0:key;g.tick(in);
        g.s.nNotes=0;
    }
}
static void menuTest(){
    g.boot(4567);
    for(int i=0;i<10;++i){
        run(1,Key1<<i);assert(g.id==(i==9?2:i)&&g.page==Play);
        if(i==2||i==9)assert(g.bright()==(i==9));
        checkView();run(1,Pause);checkView();
        assert(g.page==Paused);auto t=g.s.ticks;
        run(30);assert(g.s.ticks==t);run(1,Help);
        assert(g.page==Guide);checkView();
        run(1,Exit);assert(g.page==Paused);run(1,Pause);assert(g.page==Play);
        run(1,Reset);assert(!g.s.score);run(1,Exit);assert(g.page==Menu);
        checkView();
    }
    run(1,Left);assert(g.id==1);run(1,Left);run(11,Fire);run(12);
    assert(g.page==Play&&!g.pool.moving&&!g.pool.shots);
    run(1,Exit);run(1,Right);assert(g.id==1);
    auto old=g.settings.bestDino;run(1450);assert(old==g.settings.bestDino&&g.page==Menu);
    for(int i=0;i<count;++i){
        assert(tall.length(names[i])<=10&&tall.length(hint[i])<=22);
        for(auto text:help[i])assert(tall.length(text)<=22);
    }
    puts("PASS 10 shortcuts, nine modes, pause, help, clean launch and Cyrillic layout");
}
static void poolTest(){
    g.start(0);run(98,Fire);assert(g.pool.charging&&g.pool.power==1);run(1);
    assert(g.pool.shots==1&&g.pool.moving);
    run(460);assert(!g.pool.moving&&g.s.score>0);
    int alive=0;
    for(int i=1;i<=10;i++)if(g.pool.marbles[i].live)++alive;
    assert(alive+g.s.score==10);
    // Scratch then recover, with a white ball at the original cue spot.
    auto& p=g.pool;
    p.reset();p.marbles[0].p=p.hole[0];p.marbles[1].p={0,36};p.moving=true;
    g.s.score=0;run(60);assert(!p.moving&&p.marbles[0].live&&g.s.score==0);
    for(int j=1;j<=10;j++)assert((p.marbles[j].p-p.marbles[0].p).len()>8.9f);
    // Shoot a straight final ball using the actual launch input.
    for(int i=2;i<=10;++i)p.marbles[i].live=false;
    p.marbles[0].p={0,0};p.marbles[1].p={25,0};p.aim=0;
    g.s.score=9;run(32,Fire);run(490);
    assert(g.page==End&&g.s.score==10&&g.settings.fewest==1);checkView();
    puts("PASS pool break, pockets, scratch recovery, final ball and result");
}
static void runnerTest(){
    g.start(1);run(200);assert(g.page==End);run(1,Fire);run(1);
    for(int n=0;n<3800;++n){
        Input in;if(g.dino.approaching(g.s)&&g.dino.y==0)in.tap=Up;
        g.tick(in);assert(g.page==Play);
    }
    assert(g.s.score>25);run(1,Pause);assert(g.settings.bestDino==g.s.score);
    printf("PASS runner death, restart and %d consecutive jumps\n",g.s.score);
}
static void fractureTest(){
    g.start(3);float low=100,high=0;
    for(int round=0;round<240;++round){
        g.glass.reset(g.s);
        float area=0;
        for(auto& t:g.glass.tiles){
            assert(t.n>=3&&t.n<Glass::capacity);
            low=fminf(low,t.n);high=fmaxf(high,t.n);
            for(int j=0;j<t.n;++j){
                auto p=t.vertex[j],q=t.vertex[(j+1)%t.n];
                area+=.5f*(p.x*q.y-p.y*q.x);
            }
        }
        assert(area>11840&&area<11870);
    }
    run(1,Fire);assert(g.glass.hits==4);
    run(121,Fire);assert(g.glass.shattered>0);run(34);checkView();
    run(90);assert(g.s.score==1&&!g.glass.hits);
    printf("PASS glass, 240 tessellations (%.0f to %.0f corners per piece), shatter and regenerate\n",low,high);
}
// Closed-loop gravity control from the current position. Only public analog
// input is used to reach the centre. This also covers both tips of the gates.
static Input steer(const Labyrinth& m,int& region){
    Input in;
    V p=m.ballPos,v=m.velocity;
    if(region>=0&&p.len()<m.wall[region].r-4.1f)--region;
    V desired={};
    if(region>=0){
        auto w=m.wall[region];float a=atan2f(p.y,p.x),err=angleWrap(w.gap-a);
        V n=polar(a),t={-n.y,n.x};
        float target=w.r+(fabsf(err)*w.r<3.0f?-6.f:6.f);
        desired=n*(target-p.len())*11+t*bound(err*w.r*6.f,-66.f,66.f);
    }else desired=p*(-6);
    V force=inside((desired-v)*.051f,1);
    in.x=force.x;in.y=force.y;return in;
}
static void mazeTest(){
    g.start(4);auto& m=g.maze;
    run(190,Down);assert(m.ballPos.len()<=58.5f&&m.ballPos.len()>42);
    run(1,Reset);
    for(int i=0;i<10;++i){
        int region=2;
        for(int t=0;t<4800&&!m.win;++t){
            g.tick(steer(m,region));assert(m.ballPos.len()<=58.5f);
        }
        if(!m.win)fprintf(stderr,"maze %d, region %d r %.2f bearing %.3f\n",i,region,m.ballPos.len(),atan2f(m.ballPos.y,m.ballPos.x));
        assert(m.win&&g.settings.fastest&&g.s.score==i+1);
        run(115);assert(m.round==i+1&&!m.win);
    }
    printf("PASS 10 labyrinths solved through tilt, best %.2f sec\n",g.settings.fastest/120.f);
}
static void kineticsTest(){
    g.start(2);run(100,Up);assert(g.zip.open==0);run(120,Down);
    assert(g.zip.open==1);run(1,Variant);assert(!g.bright());
    run(1,Fire);run(100);assert(g.zip.open==0);
    g.start(5);g.s.nNotes=0;Input in;
    in.tap=Key1*31;g.tick(in);assert(g.s.nNotes==5);
    for(int i=0;i<5;i++){
        assert(g.s.notes[i].channel==i);
        if(i>0)assert(g.s.notes[i-1].pitch<g.s.notes[i].pitch);
    }
    run(70,Left);assert(g.harp.last==0&&g.s.score==10);
    run(70,Right);assert(g.harp.last==4&&g.s.score==15);
    run(180);assert(fabsf(g.harp.string[4].offset)<.1f);
    g.start(6);run(70,Fire);assert(g.spring.h<25);run(1);assert(!g.spring.held);
    run(20);assert(g.spring.h>99);run(20);assert(g.spring.h<75);run(300);assert(fabsf(g.spring.h-81)<1);
    g.start(7);run(60,Right);assert(g.rotor.omega>12);run(80);assert(g.rotor.omega<20);
    run(100,Down);assert(g.rotor.omega==0);in={};in.twist=240;g.tick(in);
    assert(g.rotor.omega< -4);run(1,Tilt);run(1,Reset);g.tick(in);assert(g.rotor.omega==0);run(1,Tilt);
    for(int side:{-1,1})for(int qty=1;qty<=2;++qty){
        g.start(8);if(qty==2)run(1,Up);
        run(42,side<0?Left:Right);run(76);
        for(int j=0;j<5;++j){
            int k=side<0?4-j:j;
            float a=g.cradle.b[k].angle;
            if(j<qty)assert(a*side<-.58f);else assert(fabsf(a)<.065f);
        }
        run(840);assert(g.s.score>=10);
    }
    puts("PASS both zippers, 5-voice chords, sweep, spring rebound, spinner, 1/2-ball impacts both ways");
}
static void stress(){
    Rng rng;bank.prepare();
    for(int id=0;id<count;id++){
        g.start(id);
        for(int n=0;n<6400;++n){
            if(g.page==End)g.start(id);
            Input in;in.x=rng.noise();in.y=rng.noise();in.twist=rng.noise()*240;
            in.held=(n/33)%3==0?uint32_t(Fire):0;
            if(n%31==1)in.tap=1u<<rng.pick(5);
            in.shake=n%227==0;
            g.tick(in);
            for(int j=0;j<g.s.nNotes;j++){
                auto sample=bank.sample(g.s.notes[j]);
                assert(sample.channel>=0&&sample.channel<8&&sample.rate>=7000&&sample.rate<=46000);
                int maxval=0;
                for(int l=0;l<sample.count;l++)maxval=bound(abs(sample.data[l]),maxval,32768);
                assert(maxval>9000&&maxval<32766);
            }
            g.s.nNotes=0;
            if(n%53==0)checkView(in);
        }
    }
    printf("PASS 57600 random steps, audio, two display memory layouts. State %zu + audio %zu + screen %zu bytes\n",sizeof(g),sizeof(bank),sizeof(tall));
}
int main(){
    menuTest();poolTest();runnerTest();fractureTest();mazeTest();kineticsTest();stress();
}
