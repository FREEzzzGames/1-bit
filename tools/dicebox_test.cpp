#include "../firmware/DiceBox/Arcade.h"
#include "../firmware/DiceBox/Sound.h"
#include <cassert>
#include <algorithm>
#include <array>
#include <cmath>
using namespace dice;
static Screen back,wide;
static Arcade g;
static int samplesChecked;
static void checkFrame(){
    back.wide=false;wide.wide=true;g.render(back,{});g.render(wide,{});
    for(int y=0;y<H;y++)for(int x=0;x<W;x++)
        assert(back.pix[y*W+x]==wide.pix[(W-1-x)*H+y]);
    ++samplesChecked;
}
static void tap(uint32_t key){
    g.tick({key,key});g.tick({});
}
static void settle(){int timeout=100;while(g.busy()&&timeout-->0)g.tick({});assert(timeout>0);}
static void scoreTests(){
    // Independent reference using sorted values and contiguous runs.
    int nFive=0,nHouse=0,nBoth=0,nSmall=0,nLarge=0;
    for(int id=0;id<7776;id++){
        uint8_t d[5];int n=id,total=0;
        for(auto& k:d){k=1+n%6;n/=6;total+=k;}
        Hand h;h.read(d);std::sort(d,d+5);
        for(int i=1;i<=6;++i)assert(h.value[i-1]==int(std::count(d,d+5,i))*i);
        int pair=0,pairs=0,trio=0,four=0;
        for(int i=1;i<5;i++){
            if(d[i]==d[i-1]&&pair!=2*d[i]){pairs=pair?pair+2*d[i]:0;pair=2*d[i];}
            if(i>=2&&d[i]==d[i-2])trio=3*d[i];
            if(i>=3&&d[i]==d[i-3])four=4*d[i];
        }
        bool house=d[0]==d[1]&&d[3]==d[4]&&d[1]!=d[3]&&(d[2]==d[1]||d[2]==d[3]);
        bool five=d[0]==d[4],small=!pair&&d[4]==5,large=!pair&&d[0]==2;
        assert(h.value[Pair]==pair&&h.value[TwoPairs]==pairs&&h.value[Trio]==trio&&h.value[Quad]==four);
        assert(h.value[SmallRun]==15*small&&h.value[LargeRun]==20*large);
        assert(h.value[House]==(house?total:0)&&h.value[Five]==50*five&&h.value[Chance]==total);
        nFive+=five;nHouse+=house;nBoth+=pairs>0;nSmall+=small;nLarge+=large;
    }
    assert(nFive==6&&nHouse==300&&nBoth==2100&&nSmall==120&&nLarge==120);
    Card c;c.clear();for(int i=0;i<6;i++)c.mark[i]=3*(i+1);
    assert(c.upper()==63&&c.total()==113);--c.mark[0];assert(c.bonus()==0&&c.total()==62);
    c.mark[0]=5;for(int i=1;i<6;i++)c.mark[i]=5*(i+1);
    const int lower[9]={12,22,18,24,15,20,28,30,50};
    for(int i=6;i<15;i++)c.mark[i]=lower[i-6];
    assert(c.total()==374);
    printf("PASS 7776 ordered five-die hands, 15 categories, 63 bonus boundary, max 374\n");
}
static uint32_t zeroThenSix(){
    static int i=0;return i++?5:0;
}
static void rollerTests(){
    Rng rng;
    Rng fake;fake.source=zeroThenSix;assert(fake.pick(6)==5);
    for(int d=2;d<=1000;d++){
        for(int i=0;i<200;++i){int v=rng.pick(d);assert(v>=0&&v<d);}
    }
    for(int d:{2,4,6,8,10,12,20,100}){
        int count[100]={};
        for(int k=0;k<200000;++k)++count[rng.pick(d)];
        float mean=200000.f/d;
        for(int j=0;j<d;j++)assert(fabsf(float(count[j])-mean)<6*sqrtf(mean));
    }
    Throw a;a.spec=make(5,6,High,3,2);
    int d[5]={5,1,6,3,5};for(int i=0;i<5;i++)a.value[i]=d[i];
    a.tally();assert(a.total==18&&a.used==21);
    a.spec.rule=Low;a.tally();assert(a.total==11&&bits(a.used)==3);
    a.spec=make(5,6,Hits,5);a.tally();assert(a.total==3&&a.used==21);
    a.spec=make(2,10,Percent);int seen[101]={};
    for(int v=0;v<100;v++){a.value[0]=v/10;a.value[1]=v%10;a.tally();assert(a.total>=1&&a.total<=100);++seen[a.total];}
    for(int i=1;i<=100;i++)assert(seen[i]==1);
    a.spec=make(3,6,Digits);a.value[0]=2;a.value[1]=6;a.value[2]=3;a.tally();assert(a.total==263);
    Rng allSix;allSix.source=[](){return 5u;};a.roll(make(1,6,Burst),allSix);
    assert(a.total==198&&a.capped&&a.bonusRolls==32);
    a.roll(make(24,1000),rng);auto old=a;
    a.roll(make(24,1000),rng,0x555555);
    for(int i=0;i<24;i+=2)assert(a.value[i]==old.value[i]);
    for(auto& t:ready){
        assert(t.plan.valid());
        for(int j=0;j<150;++j){
            a.roll(t.plan,rng);
            for(int i=0;i<t.plan.count();i++){
                if(t.plan.rule==Fudge)assert(a.value[i]>=-1&&a.value[i]<=1);
                else if(t.plan.rule==Percent)assert(a.value[i]>=0&&a.value[i]<=9);
                else if(t.plan.rule!=Burst)assert(a.value[i]>=1&&a.value[i]<=t.plan.sideAt(i));
            }
        }
        g.enterTray(t.plan,Home);g.roll();checkFrame();
        for(int i=0;i<5;i++){for(int k=0;k<9;k++)g.tick({});checkFrame();}
        settle();checkFrame();
    }
    for(int k:sizes){
        g.enterTray(make(1,k),Home);g.roll();settle();checkFrame();
        g.enterTray(make(24,k),Home);g.roll();settle();checkFrame();
    }
    assert(g.log.size==32&&g.log.get(0).spec.count()==24&&g.log.get(0).spec.sideAt(0)==1000);
    printf("PASS d2..d1000 ranges, 1600000 distribution samples, %d presets, 100 percentile pairs, holds and history\n",readyCount);
}
static void controls(){
    g=Arcade{};g.boot(777);checkFrame();
    tap(Down);tap(Fire);assert(g.page==Tray);
    tap(keyFor('l'));tap(Up);assert(g.plan.count()==2&&g.plan.part[0].side==7);
    tap(keyFor(','));tap(Fire);settle();int first=g.rolled.value[0];
    tap(keyFor('1'));g.tick({0,0,true});settle();assert(g.rolled.value[0]==first&&g.log.size==2);
    tap(Stats);assert(g.page==Detail);checkFrame();tap(Exit);tap(Edit);
    assert(g.page==Builder);
    tap(Down);tap(New);tap(keyFor('3'));tap(keyFor('7'));tap(AcceptKey);
    assert(g.draft.part[0].side==37);
    tap(Down);tap(Right);tap(SaveKey);assert(g.settings.occupied==1&&g.settings.saved[0].count()==3);
    tap(Fire);assert(g.page==Tray);tap(Exit);assert(g.page==Home);
    tap(Up);tap(Fire);assert(g.page==Setup);
    tap(Down);tap(Down);tap(New);g.typeLetter('V');g.typeLetter('1');tap(AcceptKey);
    assert(strcmp(g.settings.lobby.names[0],"V1")==0);
    tap(Fire);assert(g.page==Turn);g.tick({0,0,true});assert(!g.settings.game.throws);
    tap(Fire);settle();tap(Num1);tap(Num1<<2);
    assert(g.settings.game.locks==5);
    uint8_t v[5];memcpy(v,g.settings.game.values,5);
    tap(Fire);settle();assert(g.settings.game.values[0]==v[0]&&g.settings.game.values[2]==v[2]);
    tap(Fire);settle();assert(g.settings.game.throws==3);
    tap(Fire);assert(g.page==Pick);tap(Exit);tap(Stats);checkFrame();tap(Exit);tap(Exit);
    assert(g.page==Home);tap(Fire);tap(Up);tap(Fire);tap(Fire);
    assert(g.page==Replace);tap(Fire);assert(g.settings.game.throws==3);tap(Exit);tap(Fire);
    assert(g.page==Turn&&g.settings.game.throws==3);
    tap(AcceptKey);int i=0;while(g.settings.game.points(i))i++;g.row=i;
    tap(AcceptKey);assert(g.page==CrossOut);tap(Exit);assert(g.page==Pick);
    tap(AcceptKey);tap(AcceptKey);assert(g.settings.game.cards[0].mark[i]==0&&g.settings.game.turn==1);
    Shake sh;
    for(int k=0;k<80;k++)assert(!sh.read(0,0,1,1));
    assert(!sh.read(2,0,1,1)&&sh.read(-2,0,1,1));
    for(int i=0;i<60;i++)assert(!sh.read(float(i%2?-2:2),0,1,1));
    SoundBank bank;bank.prepare();
    for(Timbre t:{Knock,Tock,Chime,Chips}){auto c=bank.sample({t,440,3});assert(c.count>=800&&c.rate==16000&&c.channel==3);}
    printf("PASS keyboard, names, shake debounce, audio, slots, pause, throw ceiling and zero confirmation\n");
}
static void matches(){
    int matches=0,turns=0,reloads=0;
    for(int fast=0;fast<=1;fast++)for(int n=1;n<=4;n++)for(int mask=0;mask<(1<<n);++mask){
        g=Arcade{};g.boot(21+mask+56*n);g.settings.speed=2;
        auto& table=g.settings.lobby;table.seats=n;table.shortGame=fast;
        for(int p=0;p<n;p++)table.role[p]=(mask&(1<<p))?1+((mask+p)%3):0;
        g.newMatch();
        bool restored=false;
        for(int i=0;i<20000&&g.page!=Final;i++){
            auto& m=g.settings.game;assert(m.valid());
            if(g.busy()){g.tick({});continue;}
            if(!restored&&m.throws){
                Settings saved;memcpy(&saved,&g.settings,sizeof(saved));assert(saved.valid());
                g=Arcade{};memcpy(&g.settings,&saved,sizeof(saved));g.boot(654);
                tap(Fire);tap(Fire);assert(g.page==Turn);
                assert(!memcmp(saved.game.values,g.settings.game.values,5)&&saved.game.turn==g.settings.game.turn);
                restored=true;++reloads;continue;
            }
            if(g.page==Turn){
                if(g.wait){g.tick({});continue;}
                if(m.bot()){g.tick({Fire,0});continue;}
                if(m.throws==1&&!m.locks){tap(Num1);continue;}
                tap(m.throws>=2?AcceptKey:Fire);
            }else if(g.page==Pick||g.page==CrossOut)tap(AcceptKey);
            else assert(false);
        }
        auto& m=g.settings.game;
        assert(g.page==Final&&m.valid()&&m.turn==n*(fast?9:15)&&m.over());
        for(int p=0;p<n;p++){
            assert(m.cards[p].filled()==m.rounds()&&m.cards[p].total()<=374);
            assert(m.cards[m.top()].total()>=m.cards[p].total());
        }
        if(mask==0||mask==(1<<n)-1){checkFrame();tap(Stats);checkFrame();}
        matches++;turns+=m.turn;
    }
    Settings fail;fail.game.started=1;fail.game.table.seats=0;assert(!fail.valid());
    printf("PASS %d complete games, %d turns, %d mid-turn restores, all human/bot seating masks 1..4, standard and blitz\n",matches,turns,reloads);
    printf("PASS %d mirrored layout frame comparisons and %zu-byte save state\n",samplesChecked,sizeof(Settings));
}
int main(){g.boot(23);scoreTests();rollerTests();controls();matches();}
