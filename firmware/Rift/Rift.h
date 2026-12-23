#pragma once
#include "Visual.h"
namespace rift {
enum Page {Home,Pick,Stage,Map,Play,Paused,Over,Options,Stats,Book,Resume,Confirm,Leave};
struct Game {
    Settings settings;
    Combat fight;
    Bus s;
    Score score;
    Rng rng;
    Page page=Home,previous=Home;
    Mode mode=Ladder;
    int battery=-1,noticeLeft=0,time=0,menu=0,param=0,book=0,focus=0,choice=0;
    int hero=0,foe=1,slot=0,cursor=0,stage=0,streak=0,carry=100,volume=4;
    int recordIndex=0,repeat=0,heldDir=0;
    bool speaker=false,needsSave=false,urgent=false;
    const char* notice="";
    void boot(uint32_t seed){
        if(!settings.valid()){static constexpr Settings clean{};settings=clean;}
        rng.state=seed?seed:365;hero=cursor=settings.last;
        if(settings.get(Volume))volume=settings.get(Volume);
        page=Home;
    }
    void status(const char* txt){notice=txt;noticeLeft=100;}
    void mark(bool now=false){needsSave=true;urgent|=now;}
    void beep(int hz){if(settings.get(Volume))s.emit(Bell,hz,5);}
    void go(Page p){page=p;repeat=0;heldDir=0;}
    void select(){
        slot=0;cursor=hero=settings.last;carry=100;streak=0;go(Pick);
    }
    void newTrail(){
        Trail& tr=settings.save;tr=Trail{};
        tr.live=1;tr.hero=hero;tr.level=settings.get(Level);tr.target=settings.get(Target);tr.clock=settings.get(Clock);
        int pack[11],n=0;
        for(int i=0;i<11;i++)if(i!=hero)pack[n++]=i;
        for(int j=0;j<6;j++){
            int i=rng.pick(n);tr.order[j]=pack[i];pack[i]=pack[--n];
        }
        tr.order[6]=11;mark(true);climb();
    }
    void climb(){
        auto& tr=settings.save;
        mode=Ladder;hero=tr.hero;foe=tr.order[tr.tier];stage=tr.tier==6?5:(tr.tier+hero)%5;
        go(Map);
    }
    void next(){
        int last=foe;
        do{foe=rng.pick(heroes);}while(foe==hero||foe==last);
        stage=mod(stage+1+rng.pick(5),6);start();
    }
    void start(){
        auto& tr=settings.save;
        int level=settings.get(Level),target=settings.get(Target),clock=settings.get(Clock);
        if(mode==Ladder){
            level=bound(tr.level+(tr.tier>=5?1:0)-(tr.tier<2?1:0),0,3);target=tr.target;clock=tr.clock;
        }
        if(mode==Survival)level=low(3,level+streak/4);
        fight.begin(mode,hero,foe,stage,level,target+1,durations[clock],rng.next(),mode==Survival?carry:100);
        fight.voices=settings.get(VoiceOn);fight.particles=settings.get(Sparks);
        s.clear();score=Score{};go(Play);
    }
    void result(){
        bool won=fight.victor==0;
        auto& stat=settings.stats[hero];
        auto update=[&](Record& r,int i){
            if(fight.victor==i){++r.wins;if(fight.sealed)++r.finishes;}else ++r.losses;
            if(r.best<unsigned(fight.best[i]))r.best=fight.best[i];
        };
        update(stat,0);
        if(mode==Versus)update(settings.stats[foe],1);
        if(mode==Ladder){
            auto& tr=settings.save;
            if(won){
                tr.points+=fight.inflicted[0]*10+fight.f[0].hp*6+fight.best[0]*200+(fight.sealed?500:0);
                if(tr.tier==6){
                    ++settings.clears;tr.live=0;
                    if(tr.points>settings.topScore)settings.topScore=tr.points;
                    if(settings.get(VoiceOn)&&settings.get(Volume))s.emit(Say,10,7);
                }else ++tr.tier;
            }else ++tr.fails;
        }
        if(mode==Survival&&won){
            ++streak;carry=low(100,fight.f[0].hp+18);
            if(settings.survived<unsigned(streak))settings.survived=streak;
        }
        mark(true);go(Over);
    }
    void openBook(){
        previous=page;book=0;
        focus=page==Home?settings.last:page==Pick?cursor:hero;
        go(Book);s.clear();
    }
    void chooseHero(){
        if(slot==0){
            hero=cursor;settings.last=hero;mark();stage=rng.pick(6);
            if(mode==Ladder){newTrail();return;}
            if(mode==Survival){next();return;}
            slot=1;cursor=(hero+1)%heroes;
        }else{foe=cursor;go(Stage);}
    }
    void tick(Input in,Input two={},bool demo=false){
        time=(time+1)%50400;
        if(noticeLeft)--noticeLeft;
        bool ok=in.hit(Jab|SpaceKey),back=in.hit(Exit);
        if(in.hit(Mute)){
            if(settings.get(Volume)){
                volume=settings.get(Volume);settings.param[Volume]=0;s.clear();status("ЗВУК ВЫКЛ");
            }else {settings.param[Volume]=volume;status("ЗВУК ВКЛ");beep(540);}
            mark();
        }
        if(page!=Paused&&page!=Book&&page!=Leave)score.update(s,settings,stage,page==Play);
        if(page==Play){
            if(back||in.hit(Pause)){go(Paused);s.clear();return;}
            if(in.hit(Help)){openBook();return;}
            fight.bus=settings.get(Volume)?&s:nullptr;
            fight.tick(in,two,demo);
            if(fight.phase==Done)result();
            return;
        }
        int dx=int(in.hit(Right))-int(in.hit(Left)),dy=int(in.hit(Down))-int(in.hit(Up));
        int dir=in.dy()*4+in.dx();
        if(!dir||dir!=heldDir){repeat=0;heldDir=dir;}
        else if(++repeat>18&&repeat%6==0){dx=in.dx();dy=in.dy();}
        if(dx||dy)beep(335);
        if(back||ok)beep(back?312:685);
        if(page==Book){
            if(in.hit(Help)||back||in.hit(Pause)){go(previous);return;}
            if(dx||ok)book=mod(book+dx+int(ok),5);
            if(dy){
                if(previous==Play||previous==Paused)focus=focus==hero?foe:hero;
                else focus=mod(focus+dy,heroes);
            }
            return;
        }
        if(in.hit(Help)&&(page==Home||page==Pick||page==Paused||page==Map||page==Stage)){openBook();return;}
        switch(page){
          case Home:
            menu=mod(menu+dy,7);
            if(ok){
                if(menu==5){param=0;go(Options);}
                else if(menu==6){recordIndex=settings.last;go(Stats);}
                else {mode=Mode(menu);if(mode==Ladder&&settings.save.live){choice=0;go(Resume);}else select();}
            }
            break;
          case Resume:
            if(back)go(Home);
            else if(dx||dy)choice^=1;
            else if(ok){if(choice)select();else climb();}
            break;
          case Confirm:
            if(back)go(Pick);
            else if(ok)chooseHero();
            break;
          case Pick:
            if(back){
                if(slot){slot=0;cursor=hero;}
                else go(Home);
            }else{
                cursor=mod(cursor/4+dy,3)*4+mod(cursor%4+dx,4);
                if(ok){
                    if(mode==Ladder&&settings.save.live)go(Confirm);else chooseHero();
                }
            }break;
          case Stage:
            if(back){cursor=foe;go(Pick);}
            else if(ok)start();
            else stage=mod(stage+dx+dy,6);
            break;
          case Map:
            if(back)go(Home);else if(ok)start();
            break;
          case Options:
            param=mod(param+dy,parameters);
            if(back){mark(true);go(Home);break;}
            if(dx||ok){
                int n=mod(settings.get(param)+dx+int(ok),limits[param]);
                settings.param[param]=n;
                if(param==Music||param==Volume){s.clear();score=Score{};}
                if(param==Volume&&n)volume=n;
                mark();
            }break;
          case Stats:
            recordIndex=mod(recordIndex+dx+dy,heroes);
            if(back||ok)go(Home);
            break;
          case Paused:
            if(back)go(Leave);else if(ok||in.hit(Pause))go(Play);
            break;
          case Leave:
            if(back||in.hit(Pause))go(Paused);else if(ok)go(Home);
            break;
          case Over:
            if(back)go(Home);
            else if(ok){
                if(mode==Ladder){if(settings.save.live)climb();else go(Home);}
                else if(mode==Survival){
                    if(fight.victor){streak=0;carry=100;}
                    next();
                }else start();
            }
            break;
          default:break;
        }
    }
    void render(Screen& b)const;
};
} // namespace rift
#include "Menu.h"
