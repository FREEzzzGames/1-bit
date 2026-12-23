#pragma once
#include "Season.h"
namespace trio {
enum Page {Home,Choose,Lineup,Hub,Play,Break,Paused,Score,Simulate,Rules,Options,Totals,Replace,Leave,Honours};
constexpr const char* homeItems[]={"БЫСТРЫЙ МАТЧ","ЛИГА","КУБОК","СОСТАВЫ","НАСТРОЙКИ","МОИ ИТОГИ"};
constexpr const char* stages[]={"1/4 ФИНАЛА","ПОЛУФИНАЛ","ФИНАЛ","ЧЕМПИОН"};
struct Game {
    Settings settings;
    Match match;
    Rivals rivals;
    Rng rng;
    Tune tune;
    Bus s;
    Page page=Home,origin=Home,fromLineup=Home;
    Mode mode=Friendly;
    int frame=0,age=0,repeat=0,menu=0,row=0,tab=0,roundView=0,picked=0,home=0,awayTeam=1;
    int helpPage=0,notice=0,battery=-1,lastVolume=4;
    bool urgent=false,needsSave=false,speaker=false,observer=false;
    char message[72]={};
    void status(const char* txt){snprintf(message,sizeof(message),"%s",txt);notice=95;}
    void click(int f=618){if(settings.get(Volume))s.emit(Pip,f,6);}
    void go(Page p){
        if(page==Play||p==Play)tune.silence(s);
        page=p;age=0;repeat=0;notice=0;
    }
    void save(bool now=false){needsSave=true;urgent=urgent||now;}
    void boot(uint32_t seed){
        if(!settings.valid()){static constexpr Settings clean{};settings=clean;save();}
        if(settings.get(Volume))lastVolume=settings.get(Volume);
        rng.state=seed?seed:17351;home=settings.last;awayTeam=(home+1)%8;go(Home);
    }
    Season& league(){return settings.season(mode);}
    const Season& league()const{return settings.season(mode);}
    int tactic()const{return settings.plan;}
    void changePlan(int d=1){
        settings.plan=mod(settings.plan+d,3);match.plan[0]=tactic();save();click(777);
    }
    void enterHub(){
        home=league().club;tab=0;roundView=low(league().round,mode==Cup?2:13);go(Hub);
    }
    void choose(){
        home=settings.last;awayTeam=(home+1+rng.pick(7))%8;row=0;go(Choose);
    }
    void lineup(){
        fromLineup=page;picked=settings.starters[home][1];go(Lineup);click();
    }
    void startMatch(){
        bool friendly=mode==Friendly;
        if(!friendly){
            if(league().done(mode))return;
            home=league().club;awayTeam=opponent(league(),mode);
            rivals.start(league(),mode,settings,rng);
            if(awayTeam<0){observer=true;go(Simulate);return;}
        }
        observer=false;
        int level=friendly?settings.get(Level):league().level,dur=friendly?settings.get(Duration):league().dur;
        match.begin(home,awayTeam,settings,level,seconds[dur],mode==Cup,rng.next());
        match.audio=settings.get(Volume)?&s:nullptr;
        go(Play);
    }
    void submit(){
        if(!observer){
            ++settings.played;settings.won+=match.winner()==0;settings.draws+=match.winner()<0;
            settings.goals+=match.stats[0].score;settings.against+=match.stats[1].score;
        }
        if(mode!=Friendly){
            auto& sea=league();rivals.commit(sea,mode,match);
            if(sea.done(mode)&&sea.champion==home){
                if(mode==League)++settings.leagues;else ++settings.cups;
            }
        }
        save(true);
        if(observer){observer=false;if(league().done(mode))go(Honours);else enterHub();}
        else go(Score);
    }
    void play(Input in){
        if(in.hit(Help)){origin=Paused;helpPage=0;go(Rules);return;}
        if(in.hit(Pause|Exit)){go(Paused);return;}
        match.audio=settings.get(Volume)?&s:nullptr;
        match.tick(in);
        if(mode!=Friendly)rivals.advance(settings,1);
        if(match.phase==Half){go(Break);click(1410);}
        if(match.phase==End){
            if(mode==Friendly||rivals.advance(settings,10))submit();else go(Simulate);
            click(1370);
        }
    }
    void controls(Input in){
        if(++frame>600000)frame=0;
        if(age<500000)++age;
        if(notice>0)--notice;
        if(in.hit(Mute)){
            settings.param[Volume]=settings.get(Volume)?0:lastVolume;
            tune.silence(s);save();status(settings.get(Volume)?"ЗВУК ВКЛЮЧЕН":"ЗВУК ВЫКЛЮЧЕН");
        }
        if(page==Play){play(in);return;}
        if(page==Simulate){if(rivals.advance(settings,96))submit();return;}
        if(in.hit(Help)&&page!=Rules){origin=page;helpPage=0;go(Rules);click();return;}
        int dx=0,dy=0;
        if(in.on(Up|Down|Left|Right)){
            if(in.hit(Up|Down|Left|Right)){repeat=23;dx=in.dx();dy=in.dy();}
            else if(repeat>0&&--repeat==0){repeat=9;dx=in.dx();dy=in.dy();}
        }else repeat=0;
        bool ok=in.hit(Pass),back=in.hit(Exit);
        int d=dy?dy:dx;
        if(d||back||ok)click(d?695:back?409:890);
        switch(page){
          case Home:
            if(d)menu=mod(menu+d,6);
            if(ok){
                if(menu<3){mode=Mode(menu);if(mode!=Friendly&&league().live)enterHub();else choose();}
                else if(menu==3){home=settings.last;lineup();}
                else if(menu==4){row=0;go(Options);}
                else go(Totals);
            }break;
          case Choose:
            if(mode==Friendly&&dy)row=1-row;
            if(dx||(mode!=Friendly&&dy)){
                if(row){do{awayTeam=mod(awayTeam+d,8);}while(awayTeam==home);}
                else{home=mod(home+(dx?dx:dy),8);if(awayTeam==home)awayTeam=mod(awayTeam+1,8);}
            }
            if(back){if(mode!=Friendly&&league().live)enterHub();else go(Home);}
            else if(in.hit(Team))lineup();
            else if(in.hit(Lead))changePlan();
            else if(ok){
                settings.last=home;save(true);
                if(mode==Friendly)startMatch();
                else{schedule(league(),mode,home,settings,rng);enterHub();}
            }break;
          case Lineup:
            if(dx&&fromLineup==Home)home=mod(home+dx,8);
            if(dy)picked=mod(picked+dy,5);
            if(back||in.hit(Team)){go(fromLineup);break;}
            if((ok||in.hit(Shot))&&picked!=0){
                int k=ok?0:1;auto& pair=settings.starters[home];
                if(pair[1-k]==picked)pair[1-k]=pair[k];
                pair[k]=picked;save(true);click(985);
            }
            if(in.hit(Lead))changePlan();
            break;
          case Hub:{
            auto& sea=league();int last=low(sea.round,mode==Cup?2:13);
            if(dy){tab=mod(tab+dy,3);roundView=last;}
            if(dx){
                if(tab==1&&mode==League)roundView=mod(roundView+dx,14);
                else tab=mod(tab+dx,3);
            }
            if(back)go(Home);
            else if(in.hit(Next))go(Replace);
            else if(in.hit(Team))lineup();
            else if(in.hit(Lead))changePlan();
            else if(ok){if(sea.done(mode))go(Honours);else startMatch();}
            break;}
          case Replace:
            if(back)enterHub();else if(ok)choose();
            break;
          case Play:case Simulate:break;
          case Break:
            if(in.hit(Team))lineup();
            else if(in.hit(Lead))changePlan();
            else if(ok){match.restart(settings);go(Play);}
            else if(back){origin=Break;go(Leave);}
            break;
          case Paused:
            if(d||in.hit(Lead))changePlan(d?d:1);
            if(ok||in.hit(Pause))go(Play);
            else if(back){origin=Paused;go(Leave);}
            break;
          case Leave:
            if(ok){if(mode==Friendly)go(Home);else enterHub();}
            else if(back||in.hit(Pause))go(match.phase==Half?Break:Paused);
            break;
          case Score:
            if(ok||back){
                if(mode!=Friendly){if(league().done(mode)&&ok)go(Honours);else enterHub();}
                else if(ok)startMatch();else go(Home);
            }
            break;
          case Honours:
            if(ok||back)enterHub();else if(in.hit(Next))go(Replace);
            break;
          case Totals:
            if(ok||back)go(Home);
            break;
          case Options:
            if(dy)row=mod(row+dy,parameters);
            if(ok||dx){
                int val=settings.get(row)+(dx?dx:1);
                settings.param[row]=row==Volume?bound(val,0,8):mod(val,limits[row]);
                if(row==Volume&&settings.get(Volume))lastVolume=settings.get(Volume);
                if(row==Volume||row==Soundtrack)tune.silence(s);
                click(920);save();
            }
            if(back)go(Home);
            break;
          case Rules:
            if(back||in.hit(Help))go(origin);
            else if(ok&&helpPage==3)go(origin);
            else if(d||ok)helpPage=mod(helpPage+(d?d:1),4);
            break;
        }
    }
    void tick(Input in){
        controls(in);
        if(page!=Play&&page!=Simulate)tune.update(s,settings,home,false);
    }
    void render(Screen& b)const;
};
} // namespace trio
#include "Visual.h"
