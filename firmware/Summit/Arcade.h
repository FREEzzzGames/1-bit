#pragma once
#include "Contest.h"
#include "Music.h"
namespace summit {
struct Arcade {
    Settings settings;
    Rng rng;
    Contest run;
    Score score;
    Bus s;
    Page page=Home,previous=Home;
    int frame=0,age=0,root=0,cursor=0,manual=0,review=0,repeat=0,notice=0,battery=-1;
    int lastVolume=4;
    bool needsSave=false,speaker=false;
    const char* message="";
    char valueText[48]={};
    void go(Page next){
        page=next;age=0;notice=0;repeat=0;
    }
    void boot(uint32_t seed){
        if(!settings.valid()){settings=Settings{};needsSave=true;}
        if(settings.get(Vol))lastVolume=settings.get(Vol);
        rng.state=seed?seed:12029;
        go(Home);root=0;
    }
    void status(const char* txt){message=txt;notice=80;}
    void info(const char* name,int n){
        snprintf(valueText,sizeof(valueText),"%s %d",name,n);status(valueText);
    }
    void beep(int hz=756){
        if(settings.get(Fx)&&settings.get(Vol))s.emit(Pip,hz,7);
    }
    void option(int id,int dx){
        int next=settings.get(id)+dx;
        settings.param[id]=id==Vol?bound(next,0,8):wrap(next,cycles[id]);
        if(id==Vol&&settings.get(Vol))lastVolume=settings.get(Vol);
        if(id==Music||id==Vol||id==Fx)score.silence(s);
        if(id!=Music)beep(907);
        needsSave=true;
    }
    void deal(){
        if(!run.deal(settings,rng)){go(Home);status("ОШИБКА БАЗЫ");return;}
        go(Ask);
    }
    void start(){
        run.start(settings);deal();score.start(Intro,s);
    }
    void finish(){
        run.close(settings);needsSave=true;go(Results);cursor=0;
        if(run.outcome==Win)score.start(Gold,s);
        if(run.outcome==Take||run.outcome==Exercise)score.start(Collected,s);
    }
    void commit(bool overtime=false){
        run.list[run.index].answer=overtime?-1:run.choice;
        go(Pending);score.start(Commit,s);
    }
    void accept(){
        if(settings.get(Check)){go(Confirm);beep(990);}
        else commit();
    }
    void hint(int i){
        if(!settings.get(Hints)){status("БЕЗ ПОДСКАЗОК");return;}
        if(run.used&(1<<i)){status("УЖЕ ИСПОЛЬЗОВАНО");beep(410);return;}
        bool sure=settings.get(Hints)==2;
        if(!i){run.split(rng);score.start(Less,s);return;}
        if(i==1){run.poll(rng,sure);go(Poll);score.start(Crowd,s);}
        else {run.call(rng,sure);go(Phone);score.start(PhoneRing,s);}
    }
    void cash(){
        if(run.practice||!run.earned){status(run.practice?"ЭТО ТРЕНИРОВКА":"ПОКА НЕТ ОЧКОВ");beep(350);return;}
        go(Withdraw);beep();
    }
    void controls(Input in){
        if(++frame>480000)frame=0;
        if(age<500000)++age;
        if(notice>0)--notice;
        if(in.hit(Quieter|Louder|Mute)){
            if(in.hit(Mute)){
                settings.param[Vol]=settings.get(Vol)?0:lastVolume;
                score.silence(s);needsSave=true;
            }else option(Vol,in.hit(Louder)?1:-1);
            info("ГРОМКОСТЬ",settings.get(Vol));
        }
        if(in.hit(Bright)){option(Light,1);info("ЯРКОСТЬ",settings.get(Light)+1);}
        bool ok=in.hit(Fire),back=in.hit(Exit);
        int dx=0,dy=0;
        if(in.on(Up|Down|Left|Right)){
            if(in.hit(Up|Down|Left|Right)){repeat=23;dx=in.dx();dy=in.dy();}
            else if(repeat>0&&--repeat==0){repeat=8;dx=in.dx();dy=in.dy();}
        }else repeat=0;
        int dir=dy?dy:dx;
        if(in.hit(GuideKey)&&(page==Home||page==Manual||page==Paused||page==Ask)){
            if(page==Manual)go(previous);
            else {previous=page;go(Manual);manual=0;score.silence(s);}
            return;
        }
        if((page==Ask||page==Confirm)&&run.seconds){
            if(--run.remaining<=0){commit(true);return;}
            if(run.remaining<=300&&run.remaining%60==0)beep(1150);
        }
        switch(page){
          case Home:
            if(dir){root=wrap(root+dir,5);beep();}
            if(ok){
                cursor=manual=0;previous=Home;
                if(!root)start();
                else{go(root==1?Rules:root==2?Options:root==3?Records:Manual);beep(1005);}
            }
            break;
          case Rules:case Options:{
            bool rules=page==Rules;
            if(back){go(Home);root=0;beep(500);break;}
            if(dy){cursor=wrap(cursor+dy,rules?ruleCount:optionCount);beep();}
            if(dx||ok)option(cursor+(rules?0:ruleCount),dx?dx:1);
            if(in.hit(Pause))start();
            break;
          }
          case Records:case Manual:
            if(back||ok){go(page==Records?Home:previous);break;}
            if(dir){manual=wrap(manual+dir,page==Records?2:5);beep();}
            break;
          case Ask:
            if(in.hit(Exit|Pause)){go(Paused);cursor=0;score.silence(s);break;}
            if(in.hit(Cash)){cash();break;}
            if(in.hit(Table)){go(Ladder);beep();break;}
            if(in.hit(Half|Vote|Call)){hint(in.hit(Half)?0:in.hit(Vote)?1:2);break;}
            if(dir){run.roll(dir);beep(622+run.choice*75);}
            for(int j=0;j<4;j++)if(in.hit(PickA<<j)){
                if(run.active(j)){run.choice=j;accept();}
                else {beep(340);status("ВАРИАНТ УБРАН");}
                return;
            }
            if(ok)accept();
            break;
          case Confirm:
            if(back||in.hit(Pause)){go(Ask);beep(450);break;}
            if(dir){go(Ask);run.roll(dir);beep();break;}
            if(ok||in.hit(PickA<<run.choice)){commit();break;}
            for(int j=0;j<4;j++)if(in.hit(PickA<<j)&&run.active(j)){run.choice=j;beep();}
            break;
          case Pending:
            if(age>=(settings.get(Motion)?(run.now().answer<0?15:32+run.index*2):4)){
                run.reveal(settings);
                go(Feedback);score.start(run.now().ok()?Good:Bad,s);
                needsSave=true;
            }
            break;
          case Feedback:
            if((ok||back)&&age>5){
                if(run.outcome!=NoResult)finish();
                else {++run.index;deal();beep(870);}
            }
            break;
          case Poll:case Phone:case Ladder:
            if(back||ok||in.hit(Table)||(page==Poll&&in.hit(Vote))||(page==Phone&&in.hit(Call))){
                go(Ask);score.silence(s);beep();
            }
            break;
          case Withdraw:
            if(back){go(Ask);break;}
            if(ok){run.outcome=Take;finish();}
            break;
          case Paused:
            if(back||in.hit(Pause)){go(Ask);break;}
            if(dir){cursor=wrap(cursor+dir,5);}
            if(ok){
                if(cursor==0)go(Ask);
                else if(cursor==1)go(Ladder);
                else if(cursor==2)cash();
                else if(cursor==3){previous=Paused;manual=0;go(Manual);}
                else {go(Home);root=0;needsSave=true;}
            }
            break;
          case Results:
            if(back){go(Home);root=0;break;}
            if(dir){cursor=wrap(cursor+dir,3);beep();}
            if(ok){
                if(!cursor)start();
                else if(cursor==1){review=0;go(Review);}
                else {go(Home);root=0;}
            }
            break;
          case Review:
            if(back||ok){go(Results);break;}
            if(dir){review=wrap(review+dir,run.played());beep();}
            break;
        }
    }
    void tick(Input in){
        controls(in);
        int tension=0;
        if(page==Ask||page==Confirm){
            if(run.index*3>=run.total)tension=1;
            if(run.index*3>=run.total*2||page==Confirm||(run.seconds&&run.remaining<=300))tension=2;
        }
        score.update(s,settings,page,tension);
    }
    void render(Screen& b)const;
};
} // namespace summit
#include "Display.h"
