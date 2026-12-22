#pragma once
#include "Dive.h"

namespace sonar {
enum Page {Home,Select,AudioCheck,Play,Paused,Results,School,Guide,Options,Drill};
enum Mode {Solo,Crew};
struct Record {
    uint16_t moves=0;uint8_t rank=0;
};
struct Settings {
    uint32_t version=0x424c5301u;
    uint8_t volume=4,light=2,dimDive=1,theme=0,autoScan=1;
    uint8_t chosen[2]={},quizBest=0;
    Record best[2][levels];
    bool valid()const{
        if(version!=0x424c5301u||volume<1||volume>8||light>3||dimDive>1||theme>2||autoScan>1||quizBest>6)return false;
        for(int i=0;i<2;i++){
            if(chosen[i]>=levels)return false;
            for(auto& r:best[i])if(r.rank>3||(r.rank>0)!=(r.moves>0))return false;
        }
        return true;
    }
    int cleared(int i)const{int n=0;for(auto& r:best[i])n+=r.rank>0;return n;}
};
constexpr int schoolCount=12;
constexpr int exercises[4][3]={{0,1,4},{3,0,0},{0,0,2},{2,3,1}};
struct Ear {
    Pattern packet;
    Passive ping;
    int lesson=0,demo=0,question=0,candidate=0,solution=0,correct=0;
    bool answered=false;
    void example(int i,Bus& bus){
        bus.clear();lesson=i;packet=Pattern{};ping.reset();demo=0;
        if(i<4)demo=153;
        else if(i<8){
            auto& t=exercises[i-4];packet.scan(t[0],t[1],t[2]);
        }else packet.locate(i-8);
    }
    void update(Bus& bus){
        if(demo>0){constexpr int dist[]={0,1,2,5};ping.listen(bus,dist[lesson]);--demo;}
        else if(packet.active())packet.play(bus);
    }
    void replay(Bus& bus){
        bus.clear();packet=Pattern{};ping.reset();demo=0;
        if(question%2==0){
            int d[]={0,0,0};d[solution]=2+question/2;
            packet.scan(d[0],d[1],d[2]);
        }else packet.locate(solution);
    }
    void next(Rng& rng,Bus& bus){
        answered=false;candidate=0;solution=rng.pick(question%2?4:3);replay(bus);
    }
};
struct Arcade {
    Settings settings;
    Page page=Home,previous=Home;
    Mode mode=Solo;
    Rng rng;
    Bus s;
    Dive dive;
    Ear ear;
    Pattern tune;
    int frame=0,root=0,option=0,selected=0,help=0,repeat=0,notice=0,battery=-1;
    bool needsSave=false,speaker=false,remix=false,checked=false,newBest=false;
    const char* message="";
    void status(const char* txt){message=txt;notice=92;}
    void boot(uint32_t seed){
        if(!settings.valid()){settings=Settings{};needsSave=true;}
        rng.state=seed?seed:2315;page=Home;root=0;mode=Solo;
    }
    void silence(){s.clear();tune=Pattern{};ear.packet=Pattern{};ear.demo=0;}
    void menu(){silence();page=Home;notice=0;}
    void select(Mode m){
        mode=m;page=Select;selected=settings.chosen[m];notice=0;silence();
    }
    void start(int variant=-1){
        silence();notice=0;
        if(!speaker){status("НЕТ ЗВУКОВОГО ВЫХОДА");return;}
        int v=variant>=0?variant:remix?rng.pick(8):0;
        if(!dive.begin(selected,v)){status("ОШИБКА МАРШРУТА");return;}
        dive.autoFan=mode==Solo&&settings.autoScan;
        page=Play;newBest=false;
        if(settings.chosen[mode]!=selected){settings.chosen[mode]=selected;needsSave=true;}
    }
    void chooseDive(){
        if(mode==Crew&&!checked){silence();page=AudioCheck;return;}
        start();
    }
    void finish(){
        page=Results;option=0;
        if(dive.result!=Surface)return;
        auto& r=settings.best[mode][selected];int grade=dive.stars();
        if(!r.moves||grade>r.rank||(grade==r.rank&&dive.moves<r.moves)){
            r.rank=grade;r.moves=uint16_t(mini(65535,dive.moves));newBest=true;
        }
        if(selected+1<levels)settings.chosen[mode]=selected+1;
        needsSave=true;
    }
    void settingsKeys(int dir){
        if(!option)settings.volume=bound(settings.volume+dir,1,8);
        else if(option==1)settings.light=wrap(settings.light+dir,4);
        else if(option==2)settings.dimDive^=1;
        else if(option==3)settings.autoScan^=1;
        else if(option==4)settings.theme=wrap(settings.theme+dir,3);
        needsSave=true;
    }
    void pause(){
        page=Paused;silence();option=0;dive.stop();notice=0;
        if(dive.act==Receiving&&(dive.packet.kind==Fan||dive.packet.kind==Locator))dive.packet.tick=0;
    }
    void returnTrip(){page=Play;dive.passive.reset();notice=0;silence();}
    void tick(Input in){
        if(++frame>600000)frame=0;
        if(notice>0)--notice;
        if(in.hit(Quieter|Louder)){
            settings.volume=bound(int(settings.volume)+(in.hit(Louder)?1:-1),1,8);
            needsSave=true;
            static const char* v[]={"","ГРОМКОСТЬ 1/8","ГРОМКОСТЬ 2/8","ГРОМКОСТЬ 3/8","ГРОМКОСТЬ 4/8",
                                    "ГРОМКОСТЬ 5/8","ГРОМКОСТЬ 6/8","ГРОМКОСТЬ 7/8","ГРОМКОСТЬ 8/8"};
            if(page!=Play||mode==Solo)status(v[settings.volume]);
        }
        if(in.hit(Light)){settings.light=wrap(settings.light+1,4);needsSave=true;}
        if(page==Play){
            if(in.hit(Pause|Exit|Mute|Help)){
                pause();
                if(in.hit(Help)){previous=Paused;page=Guide;help=0;}
                return;
            }
            if(in.hit(Example)&&mode==Solo){
                settings.autoScan^=1;dive.autoFan=settings.autoScan;needsSave=true;
                status(settings.autoScan?"АВТООБЗОР ВКЛ":"АВТООБЗОР ВЫКЛ");
            }
            dive.step(in,s);
            if(dive.result!=Underway)finish();
            return;
        }
        if(in.hit(Help)){
            silence();
            if(page==Guide)page=previous;
            else{previous=page;page=Guide;help=0;}
            return;
        }
        if(in.hit(Mute)){silence();return;}
        int dx=0,dy=0;
        if(in.on(Left|Right|Up|Down)){
            if(in.hit(Left|Right|Up|Down)){repeat=23;dx=in.dx();dy=in.dy();}
            else if(repeat>0&&--repeat==0){repeat=8;dx=in.dx();dy=in.dy();}
        }else repeat=0;
        bool ok=in.hit(press),back=in.hit(Exit);
        int dir=dy?dy:dx;
        switch(page){
            case Home:
                root=wrap(root+dir,5);
                if(ok){
                    if(root<2){remix=false;select(root==0?Solo:Crew);}
                    if(root==2){page=School;ear=Ear{};}
                    if(root==3){previous=Home;page=Guide;help=0;}
                    if(root==4){page=Options;option=0;}
                }
                break;
            case Select:
                if(back){menu();break;}
                selected=wrap(selected+dir,levels);
                if(in.hit(Remix))remix=!remix;
                if(ok)chooseDive();
                break;
            case AudioCheck:
                if(back){silence();page=Select;break;}
                if(in.hit(Fire))tune.start(Check,55);
                if(in.hit(AcceptKey)){checked=true;start();}
                break;
            case Paused:
                option=wrap(option+dir,4);
                if(back||in.hit(Pause)||(ok&&option==0))returnTrip();
                else if(ok&&option==1)start(dive.map.variant);
                else if(ok&&option==2){page=Select;silence();}
                else if(ok&&option==3)menu();
                break;
            case Results:
                if(back){menu();break;}
                option=wrap(option+dir,3);
                if(ok){
                    if(!option&&dive.result==Surface&&selected+1<levels){++selected;start();}
                    else if(!option&&dive.result==Surface){menu();}
                    else if(option==1&&dive.result==Lost)start((dive.map.variant+1)%8);
                    else if(!option||option==1)start(dive.map.variant);
                    else {page=Select;silence();}
                }
                break;
            case School:
                if(back){menu();break;}
                if(dir){ear.example(wrap(ear.lesson+dir,schoolCount),s);}
                if(in.hit(Fire))ear.example(ear.lesson,s);
                if(in.hit(AcceptKey)){
                    page=Drill;ear.question=ear.correct=0;ear.next(rng,s);
                }
                ear.update(s);
                break;
            case Drill:
                if(back){silence();page=School;break;}
                if(ear.question==6){
                    if(ok){page=School;silence();}
                    break;
                }
                if(dir&&!ear.answered)ear.candidate=wrap(ear.candidate+dir,ear.question%2?4:3);
                if(in.hit(Fire))ear.replay(s);
                if(in.hit(AcceptKey)){
                    if(ear.answered){
                        if(++ear.question==6){
                            if(ear.correct>settings.quizBest){settings.quizBest=ear.correct;needsSave=true;}
                            silence();
                        }else ear.next(rng,s);
                    }else{
                        ear.answered=true;
                        if(ear.candidate==ear.solution)++ear.correct;
                    }
                }
                ear.update(s);
                break;
            case Guide:
                help=wrap(help+dir,5);
                if(ok||back)page=previous;
                break;
            case Options:
                if(back){menu();break;}
                option=wrap(option+dy,5);
                if(dx||ok)settingsKeys(dx?dx:1);
                if(in.hit(Example))tune.start(Check,55);
                break;
            default:break;
        }
        if(tune.active())tune.play(s);
    }
    void render(Screen& b,Input in)const;
};
} // namespace sonar
#include "Display.h"
