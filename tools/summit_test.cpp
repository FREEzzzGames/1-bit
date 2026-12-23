#include "../firmware/Summit/Arcade.h"
#include "summit_monitor.h"
#include <cassert>
#include <set>
#include <string>
using namespace summit;
static Arcade g;
static Screen back,wide;
static Monitor mon;
static void checkFrame(){
    back.wide=false;wide.wide=true;g.render(back);g.render(wide);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++)
        assert(back.pix[y*W+x]==wide.pix[(W-1-x)*H+y]);
}
static void key(uint32_t k=0,int n=1){
    for(int i=0;i<n;++i){g.tick({0u,i?0u:k});mon.render(g.s,nullptr);assert(g.settings.valid());}
}
static void reset(int id=1234){
    g=Arcade{};g.boot(id);g.speaker=true;
}
static void checkBank(){
    reset();key(Fire);
    int groups[nTopics][3]={};std::set<std::string> unique;
    int seen[4]={};
    for(int i=0;i<count;i++){
        const Card& c=cards[i];
        assert(c.topic<nTopics&&c.tier<3);
        groups[c.topic][c.tier]++;
        Lines lines;
        assert(lines.wrapText(c.q,21,5)&&unique.insert(c.q).second);
        std::set<std::string> options;
        for(auto s:c.opt){
            Lines l;assert(s[0]&&l.wrapText(s,17,2));assert(options.insert(s).second);
        }
        auto& current=g.run.list[0];
        current.shuffle(i,g.rng);
        ++seen[current.correct];
        assert(!strcmp(c.opt[0],current.label(current.correct)));
        checkFrame();
    }
    for(int n:seen)assert(n>600&&n<900);
    for(int i=0;i<nTopics;i++)for(int j=0;j<3;j++)assert(groups[i][j]>=15);
    assert(count==3000&&nTopics==10);
    printf("PASS all 3000 prompts, 12000 options, 30 topic/tier combinations, two native layouts at rotation zero\n");
}
static void allDecks(){
    Settings s;Contest run;Rng rng{76501};
    int deals=0;
    for(int topic=0;topic<=nTopics;topic++)for(int tier=0;tier<4;tier++)
    for(int size=0;size<3;size++)for(int sample=0;sample<12;sample++){
        s.param[Topic]=topic;s.param[Skill]=tier;s.param[Size]=size;
        run.start(s);
        int prev=-1;std::set<int> ids;
        for(int i=0;i<run.total;i++){
            run.index=i;
            assert(run.deal(s,rng));++deals;
            auto& c=run.now().card();
            assert(s.used(run.now().id)&&c.tier==run.wanted(s));
            assert(ids.insert(c.subject).second);
            if(topic)assert(c.topic==topic-1);
            else assert(c.topic!=prev);
            prev=c.topic;
            assert(run.prize(i)<run.potential());
            assert(run.used==(i?7:0));run.used=0; // stress all three operations on every card
            assert(run.split(rng)&&!run.split(rng));
            assert(run.active(run.now().correct)&&run.active(run.choice));
            int left=0;for(int j=0;j<4;j++)left+=run.active(j);assert(left==2);
            for(int j=0;j<4;j++){run.roll(1);assert(run.active(run.choice));}
            run.poll(rng,sample%2);run.call(rng,sample%2);
            assert(run.active(run.advice)&&run.used==7);
            int sum=0;
            for(int j=0;j<4;j++){
                sum+=run.votes[j];if(!run.active(j))assert(run.votes[j]==0);
            }
            assert(sum==100);
            if(sample%2)assert(run.advice==run.now().correct&&run.votes[run.now().correct]>50);
        }
        assert(run.potential()==15);
    }
    printf("PASS %d draws with topic filters, all difficulties, no repeated facts per round, hints and history rollover\n",deals);
}
static void answer(bool good=true){
    assert(g.page==Ask);
    int k=(g.run.now().correct+(good?0:1))&3;
    key(PickA<<k);assert(g.page==Confirm);
    key(Fire,68);assert(g.page==Feedback);
    assert(g.run.now().ok()==good);
    key(Fire);
}
static void outcomes(){
    for(int i=0;i<3;i++){
        for(int stop=0;stop<=lengths[i];stop++)for(int safe=0;safe<=2;safe++){
            reset(i+42);g.settings.param[Size]=i;g.settings.param[Steps]=safe;
            key(Fire);assert(g.page==Ask);
            int expected=0;
            for(int j=0;j<stop;j++){
                answer();
                if((j+1==(lengths[i]+1)/3&&safe==2)||(j+1==(2*lengths[i]+1)/3&&safe))
                    expected=tiers[i][j+1];
            }
            if(stop==lengths[i]){
                assert(g.page==Results&&g.run.payout==15&&g.settings.wins==1&&g.run.outcome==Win);
            }else{
                answer(false);
                assert(g.page==Results&&g.run.outcome==Wrong&&g.run.payout==expected);
            }
            assert(g.settings.games==1&&g.settings.best[i]==g.run.payout);
            key(Down);key(Fire);assert(g.page==Review);
            key(Left);assert(g.review==g.run.played()-1);checkFrame();
            key(Exit);key(Exit);assert(g.page==Home);
        }
    }
    reset();g.settings.param[Mode]=1;key(Fire);
    for(int j=0;j<15;j++)answer(j%2);
    assert(g.run.correctCount==7&&g.page==Results&&g.run.outcome==Exercise&&g.settings.games==0);
    reset();key(Fire);answer();key(Cash);assert(g.page==Withdraw);key(Exit);key(Cash);key(Fire);
    assert(g.page==Results&&g.run.outcome==Take&&g.run.payout==1&&g.run.played()==1);
    reset();g.settings.param[Clock]=1;key(Fire);
    key(Down);key(Fire);assert(g.page==Confirm);key(Exit);assert(g.page==Ask);
    key(Half);int removed=g.run.removed;
    key(Half);assert(removed==g.run.removed);
    key(Vote);int ticks=g.run.remaining;key(0,200);assert(ticks==g.run.remaining&&g.page==Poll);
    key(Fire);key(Call);assert(g.page==Phone);key(Fire);assert(g.run.used==7);
    key(Table);checkFrame();key(Fire);key(Pause);ticks=g.run.remaining;
    key(0,2000);assert(g.page==Paused&&g.run.remaining==ticks);
    key(Pause);key(0,ticks+30);assert(g.page==Feedback);key(Fire);
    assert(g.page==Results&&g.run.outcome==Timeout&&g.run.payout==0);
    reset();g.settings.param[Hints]=0;g.settings.param[Check]=0;key(Fire);
    key(Vote);key(Call);key(Half);assert(g.page==Ask&&g.run.used==0);
    key(PickA<<g.run.now().correct);assert(g.page==Pending);
    puts("PASS 99 checkpoint and loss paths, million, withdrawal, practice, review, timer, pause, answers and hints");
}
static void soundAndMenu(){
    reset();
    for(int i=0;i<5;i++){
        assert(g.page==Home);checkFrame();key(Down);
    }
    key(Down);key(Fire);assert(g.page==Rules);
    for(int i=0;i<ruleCount;i++){key(Right);checkFrame();key(Left);key(Down);}
    key(Exit);key(Down);key(Down);key(Fire);assert(g.page==Options);
    for(int i=0;i<optionCount;i++){key(Right);checkFrame();key(Left);key(Down);}
    key(Exit);key(GuideKey);
    for(int i=0;i<5;i++){key(Right);checkFrame();}
    key(Exit);assert(g.page==Home);
    int16_t pcm[Monitor::n];
    double energy[4]={};
    for(int song=0;song<4;song++){
        g.score.silence(g.s);
        g.settings.param[Music]=song;
        for(int j=0;j<640;++j){g.tick({});mon.render(g.s,pcm);energy[song]+=Monitor::energy(pcm);}
    }
    assert(!energy[0]&&energy[1]>10000&&energy[2]>10000&&energy[3]>10000);
    assert(energy[1]!=energy[2]&&energy[2]!=energy[3]);
    key(Mute);assert(!g.settings.get(Vol));
    for(int j=0;j<64;j++){g.tick({});mon.render(g.s,pcm);assert(Monitor::energy(pcm)==0);}
    key(Mute);assert(g.settings.get(Vol)==4);
    for(auto cue:{Intro,Commit,Good,Bad,Gold,Less,Crowd,PhoneRing,Collected}){
        g.settings.param[Music]=0;
        g.score.silence(g.s);g.score.start(cue,g.s);
        double value=0;
        for(int j=0;j<120;j++){g.tick({});mon.render(g.s,pcm);value+=Monitor::energy(pcm);}
        assert(value>1000);
    }
    printf("PASS 3 music themes, 9 audio cues, mute, all menus. Core %zu, display %zu, sound %zu bytes\n",sizeof(g),sizeof(back),sizeof(SoundBank));
}
int main(){checkBank();allDecks();outcomes();soundAndMenu();}
