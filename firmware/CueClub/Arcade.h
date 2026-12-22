#pragma once
#include "Catalog.h"
namespace cue {
struct Arcade {
    Settings settings;
    Session s;
    Match game,backup;
    Planner plans;
    RobotBrain bot;
    Page page=Menu,prior=Menu;
    int id=0,battery=-1,message=0,spin=0,lift=0,focus=-1,option=-1,sideTimer=0;
    int charging=0,thinking=0,result=0,resetTimer=0,helpPage=0,repeat=0,lastCue=-1;
    uint32_t clock=0;
    bool sense=true,needsSave=false,recenter=false,release=false,locked=false,canUndo=false;
    float angle=-quarter,power=0,recommended=.6f,aimBack=0;
    char toast[64]={};
    void status(const char* label,int ticks=108){
        snprintf(toast,sizeof(toast),"%s",label);message=ticks;
    }
    void value(const char* label,int n){
        snprintf(toast,sizeof(toast),"%s %d",label,n);message=100;
    }
    void boot(uint32_t seed){
        settings.validate();id=settings.last;s.rng.state=seed?seed:12493;
        page=Menu;
    }
    void options(const Input& in){
        if(in.hit(Color)){
            settings.theme=(settings.theme+1)%6;value("СУКНО",settings.theme+1);
        }
        if(in.hit(Sound)){
            settings.volume=(settings.volume+1)%5;value("ЗВУК",settings.volume);
        }
        if(in.hit(Light)){settings.light=(settings.light+1)%4;value("СВЕТ",settings.light+1);}
        if(in.hit(Key1<<9)){settings.led^=1;status(settings.led?"LED ВКЛ":"LED ВЫКЛ");}
        if(in.hit(Tilt)){settings.imu^=1;status(!sense?"НЕТ ДАТЧИКА":settings.imu?"ГИРОСКОП ВКЛ":"ТОЛЬКО КЛАВИШИ");}
        if(in.hit(Axis)){settings.axis^=1;status(settings.axis?"ПОВОРОТ ОБРАТНЫЙ":"ПОВОРОТ ПРЯМОЙ");}
        if(in.hit(Cal)){recenter=true;status(sense?"ЦЕНТР ЗАДАН":"НЕТ ДАТЧИКА");}
        if(in.hit(Gain)){settings.gain=(settings.gain+1)%4;value("ЧУВСТВИТЕЛЬНОСТЬ",settings.gain+1);}
        if(in.hit(GuideLine)){
            settings.guide=(settings.guide+1)%3;
            status(settings.guide==2?"ЛИНИИ ОТСКОКА":settings.guide?"ПРЯМАЯ ЛИНИЯ":"БЕЗ ЛИНИЙ");
        }
        if(in.hit(Labels)){settings.labels^=1;status(settings.labels?"НОМЕРА ВКЛ":"НОМЕРА ВЫКЛ",56);}
        if(in.hit(Color|Sound|Light|Tilt|Axis|Gain|Labels|GuideLine|(Key1<<9))){
            needsSave=true;s.sound(Click,456);
        }
        if(in.hit(Lock)){locked=!locked;status(locked?"ПРИЦЕЛ ЗАКРЕПЛЕН":"ПРИЦЕЛ СВОБОДЕН",77);}
    }
    void prepare(bool initial=false){
        auto& w=game.w;
        charging=sideTimer=thinking=0;focus=option=-1;
        spin=lift=0;power=0;
        plans.build(game);auto choice=plans.options[0];
        recommended=choice.power;
        angle=choice.angle;
        if(!initial&&choice.target>=0&&!game.machine())
            angle=bearing(w.ball[choice.target].p-w.striker().p);
        if(game.machine()){
            if(id==FreePyr&&!game.open){
                float best=choice.quality;int selected=w.cueId;
                for(int i=0;i<w.n;i++)if(w.active(i)){
                    w.cueId=i;plans.build(game);
                    if(plans.options[0].quality>best){best=plans.options[0].quality;selected=i;}
                }
                w.cueId=selected;plans.build(game);
            }else if(id==Bumper&&!w.active(game.side*5)){
                float best=-1.e6f;int selected=w.cueId;
                for(int i=5;i<w.n;i++)if(w.active(i)){
                    w.cueId=i;plans.build(game);
                    float value=plans.options[0].quality+s.rng.noise()*12;
                    if(value>best){best=value;selected=i;}
                }
                w.cueId=selected;plans.build(game);
            }
            game.hand=Fixed;bot.start(game,plans,settings.skill);angle=plans.options[0].angle;
        }
    }
    void start(int n,bool block=false){
        id=n;game.begin(id,settings.format);page=Play;
        release=block;canUndo=locked=false;result=resetTimer=message=0;lastCue=-1;
        if(settings.last!=id){settings.last=id;needsSave=true;}
        prepare(true);s.sound(Click,620);
    }
    void saveScore(){
        if(game.best>settings.series[id]){
            settings.series[id]=bound(game.best,0,65535);needsSave=true;
        }
        if(game.finished()&&game.winner==0&&game.format==Robot&&settings.wins[id]<65535){
            ++settings.wins[id];needsSave=true;
        }
    }
    void finish(){
        int player=game.side;lastCue=game.w.cueId;game.judge();power=0;charging=0;
        if(game.finished()){
            saveScore();page=End;result=56;
            s.sound(Pluck,game.winner==0?880:346);return;
        }
        result=game.foul?122:76;
        if(game.foul){s.sound(Click,270,5,red);status("ФОЛ",result);}
        else if(game.lastPoints>0){s.sound(Pluck,706,5,teal);value("ОЧКИ +",game.lastPoints);message=result;}
        else status(player==game.side?"ЕЩЕ УДАР":"ПЕРЕХОД ХОДА",result);
        prepare();
    }
    void fire(){
        if(game.format==Practice){backup=game;aimBack=angle;canUndo=true;}
        game.fire(angle,power,spin,lift);charging=message=resetTimer=0;
        s.sound(Click,291+int(power*148),0,ice);
    }
    void playBot(){
        ++thinking;
        if(bot.pass<bot.cost&&thinking<178)bot.work(game,plans,s);
        float dest=bot.chosen.angle;
        angle=angleWrap(angle+.16f*angleWrap(dest-angle));
        if((thinking>=66&&bot.pass==bot.cost)||thinking>=178){
            recommended=bot.chosen.power;
            power=fminf(recommended,power+.028f);
            if(power>=recommended){
                const float deviation[]={.045f,.017f,.0038f};
                angle=dest+s.rng.noise()*deviation[settings.skill];
                power=bound(power+s.rng.noise()*.026f,.16f,1.f);
                fire();
            }
        }
    }
    void placement(const Input& in){
        auto& w=game.w;V p=w.striker().p;
        if(in.hit(press)){
            if(game.inZone(p)&&w.clear(p,w.cueId)){game.hand=Fixed;prepare();release=true;}
            else status("МЕСТО ЗАНЯТО",65);
            return;
        }
        V next=p+V{float(in.dx()),float(in.dy())}*.65f;
        next.x=bound(next.x,-edgeX,edgeX);
        next.y=bound(next.y,-edgeY,edgeY);
        if(game.hand==Kitchen)next.y=fmaxf(next.y,47);
        if(game.hand==HalfCircle){
            next.y=fmaxf(next.y,52);next=V{0,52}+inside(next-V{0,52},16.98f);
        }
        if(id==Circle)next=inside(next,ringR);
        w.striker().p=next;
    }
    void assist(){
        option=(option+1)%plans.size;const Plan& choice=plans.options[option];
        angle=choice.angle;recommended=choice.power;spin=lift=0;
        s.sound(Click,530);
    }
    void aim(const Input& in){
        if(charging||in.on(press)){
            if(in.on(press)){
                charging=charging%288+1;
                // Tap plays the suggested pace. Holding sweeps the entire meter.
                if(charging<=16)power=recommended;
                else{
                    float t=(charging-17)/135.f;
                    power=.035f+.965f*(1.f-fabsf(t-1.f));
                }
            }else fire();
            return;
        }
        if(in.hit(Variant)&&game.changeCue()){prepare();s.sound(Click,701);}
        if(in.aux&Focus){
            for(int j=1;j<=game.w.n;j++){
                int k=(focus+j)%game.w.n;
                if(game.legal(k)){focus=k;break;}
            }
            plans.build(game,focus);option=-1;assist();
        }
        if(game.w.pockets==6&&id!=OnePocket){
            for(int i=0;i<6;i++)if(in.hit(Key1<<i)){
                game.called=game.called==i?-1:i;plans.build(game,focus);
                option=-1;assist();
                if(game.called<0)status("ЛЮБАЯ ЛУЗА",57);else{value("ЛУЗА",i+1);message=57;}
            }
        }
        if(in.hit(Up)){focus=-1;plans.build(game);assist();}
        if(in.aux&SpinL)spin=larger(spin-1,-2);
        if(in.aux&SpinR)spin=smaller(spin+1,2);
        if(in.aux&Follow)lift=smaller(lift+1,2);
        if(in.aux&DrawBack)lift=larger(lift-1,-2);
        if(in.aux&Center)spin=lift=0;
        int dir=in.dx();
        if(dir){sideTimer=smaller(70,sideTimer+1);option=-1;}else sideTimer=0;
        float rate=dir*(sideTimer<=12?.59f:sideTimer<36?1.31f:2.73f);
        if(sense&&settings.imu&&!locked&&fabsf(in.twist)>1.05f){
            static const float gain[]={.45f,.85f,1.35f,2.1f};
            rate+=(settings.axis?1.f:-1.f)*gain[settings.gain]*in.twist*tau/360.f;
        }
        angle=angleWrap(angle+rate*step*(in.on(Down)?.14f:1.f));
    }
    void menu(Input in){
        if(in.on(Left|Right))repeat=repeat%600+1;else repeat=0;
        if(in.hit(Left|Right)||(repeat>=45&&repeat%16==0)){
            id=(id+styles+in.dx())%styles;message=0;s.sound(Click,478+id*13);
        }
        if(in.hit(Up|Down)){
            settings.format=(settings.format+3+in.dy())%3;needsSave=true;
            s.sound(Click,715);message=0;
        }
        if(in.hit(Variant)){
            settings.skill=(settings.skill+1)%3;needsSave=true;
            settings.format=Robot;s.sound(Click,801);
        }
        if(in.hit(press)){start(id,true);return;}
        for(int i=0;i<9;i++)if(in.hit(Key1<<i)){start(i);return;}
    }
    void tick(Input in){
        ++clock;if(s.flash>0)--s.flash;if(message>0)--message;if(resetTimer>0)--resetTimer;
        options(in);
        if(page==Guide){
            if(in.hit(Left|Right|Up|Down))helpPage=(helpPage+(in.hit(Left|Up)?2:1))%3;
            if(in.hit(Help|press|Exit)){page=prior;release=in.on(press);message=0;}
            return;
        }
        if(in.hit(Help)){
            prior=page;page=Guide;helpPage=0;message=charging=0;return;
        }
        if(page==Menu){menu(in);return;}
        if(in.hit(Exit)){page=Menu;message=repeat=0;s.sound(Click,330);return;}
        if(in.hit(Undo)&&canUndo&&game.format==Practice){
            game=backup;canUndo=false;page=Play;prepare();angle=aimBack;
            result=charging=0;status("УДАР ОТМЕНЕН",65);return;
        }
        if(in.hit(Reset)){
            if(resetTimer||page==End){start(id,in.on(press));return;}
            resetTimer=188;status("ЕЩЕ R ДЛЯ СБРОСА",188);charging=0;return;
        }
        if(page==End){
            if(result)--result;
            else if(in.hit(press))start(id,true);
            return;
        }
        if(in.hit(Pause)||(page==Paused&&in.hit(press))){
            page=page==Paused?Play:Paused;release=in.on(press);charging=0;
            s.sound(Click,405);return;
        }
        if(page==Paused)return;
        if(release){if(!in.on(press))release=false;in.held&=~press;in.tap&=~press;}
        if(game.w.moving){if(game.w.tick(&s))finish();return;}
        if(result>0){
            if(in.hit(press)){result=message=0;release=true;}else --result;
            return;
        }
        if(game.machine()){playBot();return;}
        if(game.hand){placement(in);return;}
        aim(in);
    }
    void render(Screen& d,const Input& in)const;
};
} // namespace cue
#include "Display.h"
