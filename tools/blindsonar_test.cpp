#include "../firmware/BlindSonar/Arcade.h"
#include "blindsonar_monitor.h"
#include <set>
#include <vector>
#include <utility>
#include <algorithm>
using namespace sonar;
static Arcade game;
static Monitor mon;
static Screen back,wide;
static int frames=0;
static void checkFrame(){
    back.wide=false;wide.wide=true;game.render(back,{});game.render(wide,{});
    for(int y=0;y<H;y++)for(int x=0;x<W;x++)
        assert(back.pix[y*W+x]==wide.pix[(W-1-x)*H+y]);
    ++frames;
}
static void pump(uint32_t key=0,int16_t* pcm=nullptr,uint32_t held=0){
    game.tick({held|key,key});mon.render(game.s,pcm);
}
static void pass(int n){for(int i=0;i<n;i++)pump();}
static void setupRun(Mode mode,int level,int variant){
    game=Arcade{};game.boot(503);game.speaker=true;
    if(mode==Crew)pump(Down);
    pump(Fire);assert(game.page==Select&&game.mode==mode);
    for(int i=0;i<level;i++)pump(Down);
    if(variant==0){
        pump(Fire);
        if(mode==Crew){assert(game.page==AudioCheck);pump(AcceptKey);}
    }else game.start(variant);
    assert(game.page==Play&&game.dive.autoFan==(mode==Solo));
    pass(6);
}
static void testSignals(){
    Waters w;
    int16_t pcm[Monitor::n];
    double energy=0;
    for(int i=0;i<=8;i++){
        Passive p;Bus s;int hits=0;
        for(int j=0;j<240;++j){
            p.listen(s,i);mon.render(s,pcm);
            if(j%gap(i)==0){assert(mon.match(pcm,Echo,pitch(i))>.995);energy+=Monitor::energy(pcm);++hits;}
        }
        assert(hits==1+239/gap(i));
        if(i){assert(pitch(i)<pitch(i-1));assert(gap(i)>gap(i-1));}
    }
    assert(energy>120000);
    for(int id=0;id<levels;++id){
        int par=0;
        for(int r=0;r<8;++r){
            assert(w.build(id,r));assert(w.targets>=1&&w.targets<=4);
            if(!r)par=w.par;
            assert(w.par==par);
            assert(w.allowed(w.start,w.bearing));
            for(int i=0;i<area;i++)if(w.open[i]){
                assert(w.shortest(w.start,i)>=0);
                for(int h=0;h<4;h++)if(w.allowed(i,h)){
                    int next=neighbor(i,h);
                    assert(next>=0&&next<area&&w.allowed(next,(h+2)%4));
                    assert(w.distance(i,h)==1+w.distance(next,h));
                }
            }
        }
    }
    printf("PASS physical ranges, monotonically increasing pitch and rate, 12 routes x 8 orientations\n");
}
static int decodeSector(int offset,int16_t recording[][Monitor::n]){
    assert(Monitor::energy(recording[offset+10])>1200);
    if(mon.match(recording[offset+17],Echo,1710)>.95){
        assert(mon.match(recording[offset+24],Echo,1710)>.95&&mon.match(recording[offset+31],Echo,1710)>.95);
        return 0;
    }
    if(mon.match(recording[offset+28],Echo,980)>.95)return 1;
    return 2;
}
static int16_t recording[145][Monitor::n];
static void scan(int* out){
    for(int i=0;i<138;++i)pump(i==0?Fire:0u,
        i%46==10||i%46==17||i%46==24||i%46==31||i%46==28?recording[i]:nullptr);
    for(int i=0;i<3;i++)out[i]=decodeSector(i*46,recording);
    pass(13);
}
static int targetBearing(){
    int count=0;int16_t block[Monitor::n];
    for(int i=0;i<122;++i){
        bool detect=i==12||i==32||i==52||i==72;
        pump(i==0?AcceptKey:0u,detect?block:nullptr);
        if(detect&&mon.match(block,Buoy,905)>.93)++count;
    }
    assert(count>=1&&count<=4);return count-1;
}
static int advanceOne(){
    // Detect relay and docking chords from mono samples after the move.
    int16_t first[Monitor::n],finale[Monitor::n];
    for(int i=0;i<92;i++)pump(i==0?Up:0u,i==60?first:i==91?finale:nullptr);
    if(mon.match(first,Bell,436)>.94){
        pass(63);
        return mon.match(finale,Bell,872)>.94?2:1;
    }
    return 0;
}
static int compassReading(){return game.dive.courseDegrees()/90;}
static void face(int wanted){
    int turn=wrap(wanted-compassReading(),4);
    if(!turn)return;
    pump(turn==1?Right:turn==2?Reverse:Left);pass(47);
    assert(compassReading()==wanted);
}
// This player has only compassReading(), acoustic observations and key presses.
// It maintains its own relative coordinates. It does not get a map, collision
// query, destination, exit count, or the simulation's actual position.
static int explore(){
    using XY=std::pair<int,int>;
    using Path=std::vector<int>;
    std::set<XY> seen;Path stack;
    int x=0,y=0;
    for(int steps=1;steps<=1200;++steps){
        seen.emplace(x,y);
        int target=targetBearing();int sides[3];scan(sides);
        int heading=compassReading(),way[4]={};
        for(int i=0;i<3;i++)way[(heading+i+3)%4]=sides[i];
        if(stack.empty()){
            face((heading+2)%4);
            scan(sides);way[(heading+2)%4]=sides[1];
        }
        int pick=-1;
        for(int delta:{0,1,3,2}){
            int d=(target+delta)%4;
            if(!way[d]||seen.count({x+stepX[d],y+stepY[d]}))continue;
            pick=d;break;
        }
        if(pick<0){
            assert(!stack.empty());pick=(stack.back()+2)%4;stack.pop_back();
        }else stack.push_back(pick);
        face(pick);int outcome=advanceOne();
        x+=stepX[pick];y+=stepY[pick];
        if(outcome==2)return steps;
        if(outcome==1){stack.clear();seen.clear();}
    }
    assert(false);return -1;
}
static void allTrips(){
    for(Mode mode:{Solo,Crew}){
        int moves=0,maxPath=0;
        for(int i=0;i<levels;i++)for(int v=0;v<8;v++){
            setupRun(mode,i,v);
            int steps=explore();auto& d=game.dive;
            assert(game.page==Results&&d.result==Surface&&d.hull==3);
            assert(steps==d.moves&&steps>=d.map.par&&d.anchor==d.map.targets);
            assert(game.settings.valid()&&game.needsSave);
            assert(game.settings.best[mode][i].moves==d.moves&&game.settings.best[1-int(mode)][i].rank==0);
            moves+=steps;maxPath=maxi(maxPath,steps);
            if(!v)checkFrame();
        }
        printf("PASS %s: 96/96 blind navigation runs by heading and decoded mono PCM. %d moves, max %d, no strikes\n",
            mode==Solo?"solo":"crew",moves,maxPath);
    }
}
static void channelTest(){
    setupRun(Crew,2,0);
    for(int t=0;t<120;t++){
        game.frame=t*73;
        game.dive.heading=t%4;game.dive.act=Resting;
        game.render(back,{});
        game.dive.position=t%area;game.dive.hull=t%3+1;
        game.dive.moves=t;game.dive.scans=t/2;game.dive.autoFan=t%2;
        game.dive.packet.scan(1,t%5,0);game.dive.packet.tick=t;
        game.dive.act=Receiving;game.notice=8;game.message="SONAR";
        Screen alt;game.render(alt,{});assert(!memcmp(back.pix,alt.pix,sizeof(back.pix)));
        checkFrame();
    }
    printf("PASS 120 channel isolation checks: identical crew pixels for the same compass and time\n");
}
static void controls(){
    game=Arcade{};game.boot(91);game.speaker=true;
    assert(game.page==Home&&game.root==0);checkFrame();pump(Fire);checkFrame();pump(Fire);checkFrame();
    assert(game.page==Play&&game.mode==Solo);
    assert(keyFor('9')==Up&&keyFor('0')==Down&&keyFor('l')==Right&&keyFor(',')==Left);
    pump(Up);for(int i=0;i<280;i++)pump(0,nullptr,Up);
    assert(game.dive.moves==3&&game.dive.hull==3&&game.dive.scans==1);checkFrame();
    pump(Down);pump(Left);pass(30);assert(compassReading()==3);
    pump(Reverse);pass(50);assert(compassReading()==1);pump(Pause);checkFrame();
    int tick=game.dive.ticks;pass(83);assert(game.dive.ticks==tick);
    pump(Pause);pump(Up);for(int i=0;i<61;i++)pump(0,nullptr,Up);
    pump(Down);pass(60);assert(game.dive.moves==4);pump(Up);pass(155);
    assert(game.page==Results&&game.dive.stars()==3&&game.settings.chosen[0]==1);
    Settings saved;memcpy(&saved,&game.settings,sizeof(saved));
    game=Arcade{};game.settings=saved;game.boot(120);game.speaker=true;pump(Fire);
    assert(game.selected==1&&game.settings.best[0][0].rank==3&&game.settings.best[1][0].rank==0);
    setupRun(Solo,0,0);pump(Left);pass(30);
    for(int i=0;i<3;i++){pump(Up);pass(110);}
    assert(game.page==Results&&game.dive.result==Lost);checkFrame();
    pump(Fire);assert(game.dive.hull==3&&game.page==Play);
    pump(Pause);pump(Up);pump(Fire);assert(game.page==Home);
    pump(Down);pump(Down);pump(Fire);assert(game.page==School);
    for(int i=0;i<12;++i){checkFrame();pump(Fire);pass(155);pump(Right);}
    pump(AcceptKey);assert(game.page==Drill);
    for(int i=0;i<6;i++){
        checkFrame();pass(165);
        int k=game.ear.solution;
        for(int j=0;j<k;j++)pump(Down);
        pump(AcceptKey);pump(AcceptKey);
    }
    assert(game.settings.quizBest==6&&game.ear.question==6);
    printf("PASS solo first, forward/stop/turn, auto scan, hull, restart, pause, NVS, 12 lessons and quiz\n");
}
int main(){testSignals();controls();channelTest();allTrips();printf("PASS %d frame comparisons at rotation 0, RAM core %zu + audio %zu + frame %zu bytes\n",frames,sizeof(Arcade),sizeof(SoundBank),sizeof(Screen));}

