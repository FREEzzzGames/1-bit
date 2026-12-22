#pragma once
#include "Physics.h"
namespace golf {
enum Page { Menu,Play,Paused,Guide,Card,Finish };
enum Mode { Tour,Practice,Duel,ClockRun,Precision,Shuffle,Marathon,Modes };
constexpr const char* modes[Modes]={
    "ТУР 9","ТРЕНИРОВКА","НА ДВОИХ","90 СЕКУНД","ТОЧНОСТЬ","МИКС 18","МАРАФОН 81"};
constexpr const char* rule[Modes]={
    "9 ЛУНОК НА ОДНОМ ПОЛЕ","U ОТМЕНЯЕТ УДАР","ПО ОЧЕРЕДИ НА ЛУНКЕ","БОЛЬШЕ ЛУНОК ЗА 90 С",
    "ОДИН УДАР НА ЛУНКУ","18 ЛУНОК ИЗ 9 ПОЛЕЙ","V ПРОДОЛЖИТЬ СЕРИЮ"};
struct Settings {
    uint16_t record[worlds]={},mixBest=0,allBest=0,clockBest=0,pointsBest=0;
    uint16_t runScore=0;
    uint8_t low[total]={},runNext=0,runStart=0;
    uint8_t volume=2,light=2,imu=1,axis=0,led=1,gain=1,skin=0,guide=2,mode=Tour,last=0;
    void validate(){
        volume%=5;light%=4;imu%=2;axis%=2;led%=2;gain%=4;skin%=6;guide%=3;
        last%=total;mode%=Modes;
        if(runNext>=total||runStart>=total||runScore>810)runNext=0;
    }
};
constexpr Ink skins[]={ice,amber,teal,pink,rgb(204,255,41),rgb(253,95,24)};
struct GameRound {
    V position,previous;
    Motion ball;
    V trail[12];
    int trailFill=0,trailAt=0,strokes=0,penalty=0;
    int index=0,player=0,scores[2]={},parSum=0;
    int last=0,start=0,secondsLeft=90*120,baseScore=0;
    int order[18]={};
    bool timer=false,undo=false,sunk=false;
    float previousAim=0,previousPower=0;
};
struct Backdrop {
    int scene=-1;
    bool wide=false;
    Ink saved[W*H];
};
struct Arcade {
    Settings settings;
    Session s;
    Course course;
    GameRound run;
    mutable Backdrop bg;
    Page page=Menu,prior=Menu;
    int id=0,battery=-1,message=0,helpPage=0,cool=0,charge=0,turnTime=0;
    int resetTime=0,menuRepeat=0,splash=0;
    uint32_t clock=0,phase=0;
    bool sense=true,needsSave=false,recenter=false,release=false,locked=false;
    float angle=-quarter,power=.50f,selected=.50f;
    char toast[64]={};
    int mode()const{return settings.mode;}
    void status(const char* label,int ticks=100){
        snprintf(toast,sizeof(toast),"%s",label);message=ticks;
    }
    void value(const char* label,int n){
        snprintf(toast,sizeof(toast),"%s %d",label,n);message=88;
    }
    void boot(uint32_t seed){
        settings.validate();s.rng.state=seed?seed:12493;
        id=settings.last;page=Menu;course.load(id);
    }
    void options(const Input& in){
        if(in.hit(Color)){
            settings.skin=(settings.skin+1)%6;value("МЯЧ",settings.skin+1);
        }
        if(in.hit(Sound)){settings.volume=(settings.volume+1)%5;value("ЗВУК",settings.volume);}
        if(in.hit(Light)){settings.light=(settings.light+1)%4;value("ЯРКОСТЬ",settings.light+1);}
        if(in.hit(Tilt)){settings.imu^=1;status(!sense?"НЕТ ДАТЧИКА":settings.imu?"ГИРОСКОП ВКЛ":"ТОЛЬКО КЛАВИШИ");}
        if(in.hit(Axis)){settings.axis^=1;status(settings.axis?"ПОВОРОТ ОБРАТНЫЙ":"ПОВОРОТ ПРЯМОЙ");}
        if(in.hit(Cal)){recenter=true;status(sense?"ЦЕНТР ЗАДАН":"НЕТ ДАТЧИКА");}
        if(in.hit(Gain)){settings.gain=(settings.gain+1)%4;value("ЧУВСТВИТЕЛЬНОСТЬ",settings.gain+1);}
        if(in.hit(GuideLine)){
            settings.guide=(settings.guide+1)%3;
            status(settings.guide==2?"ТРАЕКТОРИЯ":settings.guide?"КОРОТКАЯ ЛИНИЯ":"БЕЗ ЛИНИИ");
        }
        if(in.hit(Color|Sound|Light|Tilt|Axis|Gain|GuideLine)){needsSave=true;s.sound(Click,462);}
        if(in.hit(Lock)){locked=!locked;status(locked?"ПРИЦЕЛ ЗАКРЕПЛЕН":"ПРИЦЕЛ СВОБОДЕН",77);}
        if(in.hit(Variant)&&page!=Menu){
            settings.led^=1;needsSave=true;status(settings.led?"LED ВКЛ":"LED ВЫКЛ");
        }
    }
    int length()const{return mode()==Marathon?81:mode()==Shuffle?18:mode()==Practice?1:9;}
    int holeIndex()const{
        if(mode()==Shuffle)return run.order[run.index%18];
        if(mode()==Marathon||mode()==ClockRun)return (run.start+run.index)%total;
        return run.start/9*9+(run.start%9+run.index)%9;
    }
    void ready(){
        course.load(holeIndex());phase=0;
        run.position=run.previous=course.tee;run.ball=Motion{};run.ball.p=run.position;
        run.strokes=run.penalty=run.trailFill=run.trailAt=0;
        run.undo=run.sunk=false;page=Play;
        turnTime=splash=charge=cool=message=resetTime=0;
        angle=bearing(course.nodes[1]-course.tee);power=selected=.50f;
        s.a=course.world==Volcano?red:course.world==Alpine?blue:course.world==Pinball?pink:mint;
    }
    void start(int at,int type,bool resume=false){
        id=at;settings.last=id;settings.mode=type;needsSave=true;
        run=GameRound{};run.start=id;
        if(type==Shuffle){
            for(int i=0;i<9;i++){
                int a=(id/9+i)%9*9+s.rng.pick(9);
                run.order[i]=a;run.order[i+9]=a/9*9+(a%9+1+s.rng.pick(8))%9;
            }
        }
        if(type==Marathon&&resume&&settings.runNext){
            run.start=settings.runStart;run.index=settings.runNext;run.scores[0]=settings.runScore;
            for(int j=0;j<run.index;j++)run.parSum+=survey[(run.start+j)%total].par;
        }
        ready();release=true;s.sound(Pluck,585);
    }
    void home(){
        page=Menu;course.load(id);message=menuRepeat=charge=resetTime=0;phase=0;
        s.sound(Click,306);
    }
    void menu(Input in){
        if(in.on(Left|Right|More|Less))menuRepeat=menuRepeat%600+1;else menuRepeat=0;
        if(in.hit(Left|Right|More|Less)||(menuRepeat>42&&menuRepeat%17==0)){
            int area=(id/9+in.dx()+9)%9;
            int hole=(id%9+9+int(in.on(More))-int(in.on(Less)))%9;
            id=9*area+hole;course.load(id);message=0;phase=0;s.sound(Click,470+14*area);
        }
        if(in.hit(Up|Down)){
            settings.mode=(mode()+Modes+in.dy())%Modes;needsSave=true;s.sound(Click,710);message=0;
        }
        for(int i=0;i<9;i++)if(in.hit(Key1<<i)){
            id=i*9+id%9;course.load(id);phase=0;s.sound(Click,547);message=0;
        }
        if(in.hit(Variant)&&mode()==Marathon&&settings.runNext){start(id,Marathon,true);return;}
        if(in.hit(press))start(id,mode());
    }
    void updateRecord(uint16_t& dest,int count,bool high=false){
        if(dest==0||(high?count>dest:count<dest)){dest=bound(count,0,65535);needsSave=true;}
    }
    void finish(){
        if(mode()==Tour)updateRecord(settings.record[run.start/9],run.scores[0]);
        if(mode()==Marathon){updateRecord(settings.allBest,run.scores[0]);settings.runNext=0;needsSave=true;}
        if(mode()==Shuffle)updateRecord(settings.mixBest,run.scores[0]);
        if(mode()==Precision)updateRecord(settings.pointsBest,run.scores[0],true);
        if(mode()==ClockRun)updateRecord(settings.clockBest,run.index,true);
        page=Finish;message=0;cool=54;s.sound(Pluck,987);
    }
    void complete(bool sunk){
        run.sunk=sunk;run.undo=false;
        if(mode()==ClockRun){
            if(sunk)++run.index;
            int timer=run.secondsLeft;ready();run.timer=true;run.secondsLeft=timer;
            status(sunk?"В ЛУНКЕ!":"ЕЩЕ РАЗ",48);return;
        }
        if(sunk&&mode()!=Precision&&mode()!=Practice){
            auto& old=settings.low[course.index];
            if(!old||run.strokes<old){old=run.strokes;needsSave=true;}
        }
        run.last=mode()==Precision?(sunk?100:run.ball.state==Splash?0:
              bound(99-ir((run.position-course.cup).len()*.67f),0,99)):run.strokes;
        run.scores[run.player]+=run.last;
        if(run.player==0)run.parSum+=course.par;
        page=Card;message=0;cool=60;
        if(mode()==Marathon){
            settings.runStart=run.start;settings.runNext=(run.index+1)%total;
            settings.runScore=run.scores[0];needsSave=true;
        }
        if(sunk)s.sound(Pluck,660,3,amber);
    }
    void next(){
        if(mode()==Duel&&run.player==0){run.player=1;ready();release=true;return;}
        run.player=0;++run.index;
        if(run.index>=length()){finish();return;}
        ready();release=true;
    }
    void undoShot(){
        if(!run.undo||mode()!=Practice)return;
        run.position=run.previous;run.ball=Motion{};run.ball.p=run.position;
        run.strokes=run.baseScore;run.undo=false;run.trailFill=0;
        angle=run.previousAim;selected=power=run.previousPower;
        charge=splash=0;status("УДАР ОТМЕНЕН",67);
    }
    void fire(){
        run.previous=run.position;run.previousAim=angle;run.previousPower=power;run.baseScore=run.strokes;
        run.undo=true;run.ball.launch(run.position,angle,power);
        run.timer=true;++run.strokes;run.trailFill=0;run.trailAt=0;
        charge=resetTime=message=0;s.sound(Click,344+ir(power*243),0,ice);
    }
    void aim(const Input& in){
        if(charge||in.on(press)){
            if(!in.on(press)){fire();return;}
            charge=charge%280+1;
            if(charge<=16)power=selected;
            else{
                float x=(charge-17)/131.5f;
                power=.02f+.98f*(1.f-fabsf(x-1));
            }
            return;
        }
        if(in.hit(Up))angle=bearing(course.goal(run.position)-run.position);
        if(in.on(More|Less))selected=bound(selected+(int(in.on(More))-int(in.on(Less)))*.004f,.02f,1.f);
        for(int i=0;i<10;i++)if(in.hit(Key1<<i))selected=(i+1)*.1f;
        power=selected;
        int dir=in.dx();
        turnTime=dir?smaller(70,turnTime+1):0;
        float rate=dir*(turnTime<=10?.75f:turnTime<34?1.57f:2.86f);
        if(sense&&settings.imu&&!locked&&fabsf(in.twist)>1.05f){
            static const float gain[]={.45f,.85f,1.35f,2.1f};
            rate+=(settings.axis?1.f:-1.f)*gain[settings.gain]*in.twist*tau/360.f;
        }
        angle=angleWrap(angle+rate*step*(in.on(Down)?.14f:1.f));
    }
    void motion(){
        auto& m=run.ball;
        if(m.age%3==0){
            run.trail[run.trailAt]=m.p;run.trailAt=(run.trailAt+1)%12;
            run.trailFill=smaller(run.trailFill+1,12);
        }
        int gate=m.teleports;
        Outcome result=m.advance(course,phase,&s);run.position=m.p;
        if(gate!=m.teleports)run.trailFill=0;
        if(result==Flying)return;
        if(result==Splash){
            splash=50;
            if(mode()!=Precision){++run.penalty;run.strokes=smaller(run.strokes+1,10);}
            return;
        }
        if(result==Cup||mode()==Precision||run.strokes>=10){complete(result==Cup);return;}
        angle=bearing(course.goal(run.position)-run.position);power=selected;
    }
    void tick(Input in){
        ++clock;if(s.flash>0)--s.flash;if(message>0)--message;if(resetTime>0)--resetTime;
        options(in);
        if(page==Guide){
            if(in.hit(Left|Right|Up|Down))helpPage=(helpPage+(in.hit(Left|Up)?2:1))%3;
            if(in.hit(Help|press|Exit)){page=prior;release=in.on(press);message=0;}
            return;
        }
        if(in.hit(Help)){prior=page;page=Guide;helpPage=message=charge=0;power=selected;return;}
        if(page==Menu){++phase;menu(in);return;}
        if(in.hit(Exit)){home();return;}
        if(page==Finish){
            if(cool)--cool;else if(in.hit(press))start(id,mode());
            return;
        }
        if(page==Card){
            if(cool>0){
                --cool;
                if(run.sunk&&(cool==44||cool==29))s.sound(Pluck,cool==44?830:992,3,amber);
            }else if(in.hit(press|Up)){
                if(mode()==Practice){start(id,Practice);return;}
                next();
            }
            return;
        }
        if(in.hit(Reset)){
            if(resetTime){start(id,mode());return;}
            resetTime=175;status("ЕЩЕ R ДЛЯ РЕСТАРТА",175);charge=0;power=selected;return;
        }
        if(in.hit(Pause)||(page==Paused&&in.hit(press))){
            page=page==Paused?Play:Paused;release=in.on(press);charge=0;power=selected;
            s.sound(Click,385);return;
        }
        if(page==Paused)return;
        ++phase;
        if(release){if(!in.on(press))release=false;in.held&=~press;in.tap&=~press;}
        if(mode()==ClockRun&&run.timer&&--run.secondsLeft<=0){finish();return;}
        if(in.hit(Undo)&&mode()==Practice){undoShot();return;}
        if(splash){
            if(--splash==0){
                if(mode()==Precision||run.strokes>=10){complete(false);return;}
                run.position=run.previous;run.ball.p=run.previous;run.ball.state=Rest;power=selected;
                status("ШТРАФ +1",65);
            }
            return;
        }
        if(run.ball.state==Flying)motion();
        else aim(in);
    }
    void render(Screen& d,const Input& in)const;
};
} // namespace golf
#include "Display.h"
