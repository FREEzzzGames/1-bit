#pragma once
#include "Studio.h"
namespace arcade {
enum Page {Hall,Play,Paused,Over,Ranking,Rules,Options,Catalog,Tour,Between,Final};
constexpr int roundTicks=45*60;
constexpr int goals[10]={5800,1800,1500,1100,2100,1800,1100,2350,3100,2250};
struct Arcade {
    Settings settings;
    Studio scene;
    Rng rng;
    Bus s;Tune tune;
    Page page=Hall,origin=Hall;
    int id=0,frame=0,age=0,repeat=0,opt=0,selection=0;
    int battery=-1,notice=0,lastVolume=4;
    int cup[10]={},cupTotal=0,cupFrames=0,lastScore=0,lastLevel=0,lastTime=0;
    bool tour=false,record=false,needsSave=false,speaker=false,urgent=false;
    char message[72]={};
    void status(const char* txt){snprintf(message,sizeof(message),"%s",txt);notice=94;}
    int skill()const{return settings.get(Skill);}
    bool sound()const{return settings.get(Volume)&&settings.get(Effects);}
    void click(int freq=783){if(sound())s.emit(Pip,freq,7);}
    void go(Page p){page=p;age=0;repeat=0;notice=0;}
    void showcase(){
        scene.start(id,1,12271u+11777u*id,true);
        scene.w.particles=settings.get(Particles);age=0;
    }
    void boot(uint32_t seed){
        if(!settings.valid()){static constexpr Settings defaults{};settings=defaults;needsSave=true;}
        if(settings.get(Volume))lastVolume=settings.get(Volume);
        rng.state=seed?seed:12029;
        id=settings.last;showcase();go(Hall);
    }
    void hall(){
        tour=false;id=settings.last;
        go(Hall);showcase();click(492);
    }
    void option(int p,int dir){
        int next=settings.get(p)+dir;
        settings.param[p]=p==Volume?bound(next,0,8):mod(next,limits[p]);
        if(p==Volume&&settings.get(Volume))lastVolume=settings.get(Volume);
        if(p==Volume||p==Soundtrack||p==Effects)tune.silence(s);
        click(833);needsSave=true;
    }
    void start(){
        if(!tour){settings.last=id;needsSave=true;}
        go(Play);record=false;
        scene.start(id,skill(),rng.next());
        scene.w.particles=settings.get(Particles);
        if(sound()){s.emit(Chime,690,6);s.emit(Drum,175,7);}
    }
    void tournament(){
        tour=true;cupTotal=0;cupFrames=0;id=0;
        for(auto& c:cup)c=0;
        start();
    }
    int stagePoints()const{return low(1000,int(int64_t(scene.w.score)*1000/goals[id]));}
    void saveScore(int slot,int points,int level,int seconds){
        auto& m=settings.records[skill()][slot];
        record=m.best<uint32_t(points);
        m.put(points,level,seconds);
        needsSave=urgent=true;
    }
    void finish(bool quit=false){
        if(page!=Play&&page!=Paused)return;
        auto& w=scene.w;lastScore=w.score;lastLevel=w.level;lastTime=w.t/60;
        if(!tour){
            if(w.t>0)saveScore(id,w.score,w.level,lastTime);
            if(quit)hall();else go(Over);
        }else if(quit)hall();
        else{
            cup[id]=stagePoints();cupTotal+=cup[id];cupFrames+=w.t;
            if(id==count-1){
                saveScore(count,cupTotal,count,cupFrames/60);go(Final);
            }else go(Between);
        }
        if(!quit&&sound())s.emit(Chime,record?1060:550,7);
    }
    void update(Input in){
        if(in.hit(Exit|Pause)){go(Paused);click(476);return;}
        if(in.hit(Info)){origin=Paused;go(Rules);click();return;}
        auto& w=scene.w;w.bus=sound()?&s:nullptr;
        scene.tick(in);
        if((w.event==Out&&w.eventTime>=43)||(tour&&(w.t>=roundTicks||w.score>=goals[id])))finish();
    }
    void controls(Input in){
        if(++frame>600000)frame=0;
        if(age<500000)++age;
        if(notice>0)--notice;
        if(in.hit(Quieter|Louder|Mute)){
            if(in.hit(Mute)){
                settings.param[Volume]=settings.get(Volume)?0:lastVolume;
                tune.silence(s);needsSave=true;
            }else option(Volume,in.hit(Louder)?1:-1);
            snprintf(message,sizeof(message),"ГРОМКОСТЬ %d",settings.get(Volume));notice=70;
        }
        if(page==Play){update(in);return;}
        int dx=0,dy=0;
        if(in.on(Up|Down|Left|Right)){
            if(in.hit(Up|Down|Left|Right)){repeat=23;dx=in.dx();dy=in.dy();}
            else if(repeat>0&&--repeat==0){repeat=9;dx=in.dx();dy=in.dy();}
        }else repeat=0;
        int dir=dy?dy:dx;
        bool ok=in.hit(Fire),back=in.hit(Exit);
        if(dir)click(732);
        switch(page){
          case Hall:
            if(dir){id=mod(id+dir,count);showcase();}
            if(ok){start();break;}
            if(in.hit(Marathon)){go(Tour);click();break;}
            if(in.hit(Setup)){opt=0;go(Options);click();break;}
            if(in.hit(Stats)){selection=id;go(Ranking);click();break;}
            if(in.hit(Index)){selection=id;go(Catalog);click();break;}
            if(in.hit(Info)){origin=Hall;go(Rules);click();break;}
            if(scene.w.t>1250||(scene.w.event==Out&&scene.w.eventTime>20))showcase();
            scene.tick(scene.pilot());
            break;
          case Paused:
            if(back)finish(true);
            else if(ok||in.hit(Pause)){go(Play);click();}
            else if(in.hit(Info)){origin=Paused;go(Rules);}
            break;
          case Rules:
            if(back||in.hit(Info)){go(origin);click();}
            else if(ok){if(origin==Hall)start();else go(Play);}
            break;
          case Catalog:
            if(dir)selection=mod(selection+dir,10);
            if(back||in.hit(Index)){go(Hall);click();}
            else if(ok){id=selection;start();}
            else if(in.hit(Info)){id=selection;showcase();origin=Hall;go(Rules);}
            break;
          case Ranking:
            if(dir)selection=mod(selection+dir,11);
            if(back||in.hit(Stats)){go(Hall);click();}
            else if(ok){if(selection==10)go(Tour);else{id=selection;start();}}
            break;
          case Options:
            if(dy)opt=mod(opt+dy,parameters);
            if(dx||ok)option(opt,dx?dx:1);
            if(back||in.hit(Setup)){go(Hall);showcase();click();}
            break;
          case Tour:
            if(ok)tournament();
            else if(back||in.hit(Marathon)){go(Hall);click();}
            break;
          case Between:
            if(ok){++id;start();}
            else if(back)hall();
            break;
          case Final:
            if(back)hall();
            else if(ok)tournament();
            break;
          case Over:
            if(back)hall();
            else if(ok)start();
            else if(dir){id=mod(id+dir,count);go(Hall);showcase();}
            break;
          case Play:break;
        }
    }
    void tick(Input in){controls(in);tune.update(s,settings,id,page==Play);}
    void render(Screen& b)const;
};
} // namespace arcade
#include "Display.h"
