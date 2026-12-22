#pragma once
#include "Camera.h"

namespace stock {
enum Page {Home,Setup,Picker,Resume,Confirm,Play,Paused,Finish,Standings,Podium,Guide};
enum Field {Go,DriverPick,TeamPick,RivalPick,OtherPick,TrackPick,LapPick,LevelPick};
constexpr const char* labels[]={"СТАРТ","ПИЛОТ","МАРКА","СОПЕРНИК","МАРКА 2","ТРАССА","КРУГОВ","УРОВЕНЬ"};
inline int wrap(int k,int n){return (k+n)%n;}
struct Arcade {
    Session s;
    Settings settings;
    Page page=Home,previous=Home,returnTo=Home;
    Mode mode=Season;
    Field field=Go;
    Race race;
    int battery=-1,notice=0,frame=0,repeat=0,home=0,selected=0,item=0,option=0,book=0,offset=0;
    int flashRecord=0,guide=0,lastTrack=-1;
    const char* note="";
    bool needsSave=false;
    void boot(uint32_t seed){
        if(!settings.valid()){settings=Settings{};needsSave=true;}
        s.rng.state=seed?seed:120;evolve();page=Home;
    }
    void evolve(){s.a=teams[settings.team].body;}
    void status(const char* msg){notice=102;note=msg;}
    void click(){s.sound(Click,500,6,s.a);}
    int trackId()const{
        if(mode!=Season)return settings.track;
        if(page==Setup||page==Picker)return 0;
        return smaller(rounds-1,settings.cup.done);
    }
    void load(int id){
        if(lastTrack!=id){race.track.build(id);lastTrack=id;}
    }
    int fields(Field* f)const{
        int n=0;
        f[n++]=Go;f[n++]=DriverPick;f[n++]=TeamPick;
        if(mode==Duel){f[n++]=RivalPick;f[n++]=OtherPick;}
        if(mode!=Season)f[n++]=TrackPick;
        if(mode==Single||mode==Duel)f[n++]=LapPick;
        if(mode!=Practice)f[n++]=LevelPick;
        return n;
    }
    int value(Field f)const{
        switch(f){
            case DriverPick:return settings.pilot;
            case TeamPick:return settings.team;
            case RivalPick:return settings.rival;
            case OtherPick:return settings.other;
            case TrackPick:return settings.track;
            case LapPick:return settings.laps-1;
            case LevelPick:return settings.level;
            default:return 0;
        }
    }
    int options()const{
        switch(field){
            case DriverPick:case RivalPick:return drivers;
            case TeamPick:case OtherPick:return makes;
            case TrackPick:return rounds;
            case LapPick:return 9;
            case LevelPick:return 4;
            default:return 1;
        }
    }
    void cycle(int dir){
        item=wrap(item+dir,options());
        if(field==RivalPick&&item==settings.pilot)item=wrap(item+dir,drivers);
        if(field==TrackPick)load(item);
    }
    void apply(){
        switch(field){
            case DriverPick:
                if(settings.rival==item)settings.rival=settings.pilot;
                settings.pilot=item;break;
            case TeamPick:settings.team=item;break;
            case RivalPick:settings.rival=item;break;
            case OtherPick:settings.other=item;break;
            case TrackPick:settings.track=item;break;
            case LapPick:settings.laps=item+1;break;
            case LevelPick:settings.level=item;break;
            default:break;
        }
        evolve();needsSave=true;
    }
    void openSetup(){
        page=Setup;selected=0;
        load(trackId());evolve();
    }
    void resume(){
        page=Resume;option=0;mode=Season;load(trackId());
    }
    void menu(){page=Home;evolve();}
    void launch(bool fresh=false){
        if(mode==Season&&fresh){
            auto& cup=settings.cup;
            cup=Cup{};cup.active=1;cup.pilot=settings.pilot;
            cup.team=settings.team;cup.level=settings.level;
        }
        if(mode==Season&&settings.cup.done>=rounds){page=Podium;return;}
        page=Play;
        int id=trackId();
        lastTrack=id;race.start(mode,settings,id,s.rng.next());
        s.a=teams[race.cars[0].team].body;
        s.sound(Pluck,371,5,hot);
        needsSave=true;flashRecord=0;notice=0;
    }
    void saveRecord(){
        auto& c=race.cars[0];
        auto& record=settings.best[race.track.id];
        if(c.best&&(!record.time||c.best<record.time)){
            record.time=c.best;record.driver=c.pilot;record.team=c.team;
            needsSave=true;flashRecord=110;
            s.sound(Pluck,1046,3,acid);
        }
    }
    void finish(){
        if(mode==Season){race.score(settings.cup);needsSave=true;}
        saveRecord();
        page=Finish;book=0;offset=bound(race.rank-5,0,larger(0,race.count-10));
        s.sound(Pluck,race.rank<=3?880:520,2,sun);
        s.sound(Pluck,659,5,sun);
    }
    void championship(Page back){
        if(!settings.cup.done){status("ЕЩЕ НЕТ РЕЗУЛЬТАТОВ");return;}
        page=Standings;returnTo=back;book=0;offset=0;
    }
    void updateRace(Input in,bool robot=false){
        auto &c=race.cars[0];
        int prevLap=c.lap;
        if((in.hit(Pause|Exit)||in.hit(Help))&&!c.finish){
            page=Paused;option=0;saveRecord();click();
            if(in.hit(Help)){guide=0;previous=Paused;page=Guide;}
            return;
        }
        race.tick(in,settings.assist,robot);
        if(race.lights==90||race.lights==30)s.sound(Pluck,394,5,hot);
        if(!race.lights&&!race.ticks)s.sound(Pluck,790,5,mint);
        if(race.thud==13)s.sound(Shard,270,4,hot);
        if(c.lap!=prevLap&&c.lap>0){saveRecord();s.sound(Pluck,730,5,cyan);}
        if(race.done)finish();
    }
    void tick(Input in){
        if(++frame>6000000)frame=0;
        if(s.flash>0)--s.flash;
        if(notice>0)--notice;
        if(flashRecord>0)--flashRecord;
        if(in.hit(Sound)){
            settings.volume=uint8_t((settings.volume+1)%5);needsSave=true;
            const char* v[]={"ЗВУК ВЫКЛ","ЗВУК 1","ЗВУК 2","ЗВУК 3","ЗВУК 4"};status(v[settings.volume]);click();
        }
        if(in.hit(Light)){
            settings.light=uint8_t((settings.light+1)%4);needsSave=true;
            const char* v[]={"ЯРКОСТЬ 1","ЯРКОСТЬ 2","ЯРКОСТЬ 3","ЯРКОСТЬ 4"};status(v[settings.light]);
        }
        if(in.hit(Lamps)){
            settings.led^=1;needsSave=true;status(settings.led?"LED ВКЛ":"LED ВЫКЛ");
        }
        if(in.hit(Assist)){
            settings.assist^=1;needsSave=true;
            status(settings.assist?"РУЛЬ С ПОМОЩЬЮ":"РУЛЬ СПОРТ");
        }
        if(page==Play){updateRace(in);return;}
        bool ok=in.hit(press),back=in.hit(Exit);
        if(in.hit(Help)){
            if(page==Guide)page=previous;
            else {previous=page;page=Guide;guide=0;}
            click();return;
        }
        if(page!=Guide&&page!=Standings&&page!=Paused&&page!=Confirm&&in.hit(Stats)){
            championship(page);return;
        }
        int dx=0,dy=0;
        if(in.on(Left|Right|Up|Down)){
            if(in.hit(Left|Right|Up|Down)){repeat=23;dx=in.dx();dy=in.dy();}
            else if(--repeat==0){repeat=8;dx=in.dx();dy=in.dy();}
        }else repeat=0;
        if(dx||dy||ok||back)click();
        int dir=dy?dy:dx;
        auto& cup=settings.cup;
        switch(page){
            case Home:
                home=wrap(home+dir,6);
                if(ok){
                    if(home<4){
                        mode=Mode(home);
                        if(mode==Season&&cup.active)resume();
                        else openSetup();
                    }else if(home==4)championship(Home);
                    else {page=Guide;previous=Home;guide=0;}
                }
                break;
            case Setup:{
                Field rows[8];int n=fields(rows);
                selected=wrap(selected+dy,n);
                if(back){if(mode==Season&&cup.active)resume();else menu();break;}
                if(ok||dx){
                    field=rows[selected];
                    if(field==Go){
                        if(ok){
                            if(mode==Season&&cup.active){page=Confirm;option=0;}
                            else launch(true);
                        }
                    }else{
                        page=Picker;item=value(field);cycle(dx);
                    }
                }
                break;
            }
            case Picker:
                if(dir)cycle(dir);
                if(ok||back){
                    if(ok)apply();
                    page=Setup;load(trackId());
                }
                break;
            case Resume:
                option=wrap(option+dir,3);
                if(back)menu();
                else if(ok){
                    if(option==0){if(cup.done==rounds)page=Podium;else launch();}
                    else if(option==1)championship(Resume);
                    else openSetup();
                }
                break;
            case Confirm:
                option=wrap(option+dir,2);
                if(back||(ok&&option==0))page=Setup;
                else if(ok)launch(true);
                break;
            case Paused:
                option=wrap(option+dir,3);
                if(in.hit(Pause)||back||(ok&&option==0))page=Play;
                else if(in.hit(Reset)||(ok&&option==1))launch();
                else if(ok){
                    if(mode==Season)resume();else openSetup();
                }
                break;
            case Finish:
                offset=bound(offset+dy,0,larger(0,race.count-10));
                if(dx)offset=dx<0?0:larger(0,race.count-10);
                if(back)menu();
                else if(ok){
                    if(mode==Season){
                        if(cup.done==rounds)page=Podium;else resume();
                    }else openSetup();
                }else if(in.hit(Reset)&&mode!=Season)launch();
                break;
            case Standings:
                if(dx||in.hit(Stats)){book^=1;offset=0;}
                offset=bound(offset+dy,0,book?0:10);
                if(ok||back)page=returnTo;
                break;
            case Podium:
                if(ok||back)resume();
                else if(dx)championship(Podium);
                break;
            case Guide:
                guide=wrap(guide+dir,3);
                if(ok||back)page=previous;
                break;
            default:break;
        }
    }
    void render(Screen& b,Input in)const;
};
} // namespace stock
#include "Display.h"
