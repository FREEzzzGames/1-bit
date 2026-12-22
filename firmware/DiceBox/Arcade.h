#pragma once
#include "Yatzy.h"
#include "Dice.h"

namespace dice {
enum Page {Home,Tray,Presets,Builder,DigitsEdit,HistoryList,Detail,Options,Guide,
           Setup,ContinueMenu,Replace,NameEdit,Turn,Pick,CrossOut,Sheet,Final};
constexpr int rootRows=6;
constexpr const char* mainItems[]={"ЯЦЫ","БЫСТРЫЕ КОСТИ","ГОТОВЫЕ НАБОРЫ","КОНСТРУКТОР","ИСТОРИЯ","НАСТРОЙКИ"};
struct Settings {
    uint32_t version=0x44425832u;
    uint8_t volume=2,light=2,led=1,shake=1,speed=0,theme=0;
    uint8_t occupied=0;
    uint16_t record[2]={};
    Table lobby;
    Spec saved[slots];
    Match game;
    bool valid()const{
        if(version!=0x44425832u||volume>4||light>3||led>1||shake>2||speed>2||theme>5||
           occupied>63||!lobby.valid()||!game.valid())return false;
        for(auto& q:saved)if(!q.valid()||q.rule>Under)return false;
        return true;
    }
};
struct Arcade {
    Settings settings;
    Session s;
    Shake shaker;
    Rng rng,mind,cosmetic;
    Toss toss;
    History log;
    Spec plan,draft;
    Throw rolled;
    Page page=Home,previous=Home,backTo=Home,trayBack=Home,editBack=Home;
    int frame=0,repeat=0,root=0,line=0,preset=0,age=0,slot=0,option=0,guide=0;
    int changeField=0,row=0,digitCount=0,typed=0,section=0,seatName=0,inspect=0;
    int wait=0,decision=-1,delayBot=0,lastCell=-1,notice=0,battery=-1;
    char nameBuffer[7]={};
    uint32_t locks=0;
    bool result=false,sensor=false,needsSave=false;
    const char* note="";
    void boot(uint32_t seed){
        if(!settings.valid()){settings=Settings{};needsSave=true;}
        rng.state=seed;mind.state=seed^0xe04a9c5bu;cosmetic.state=seed^0x44335354;
        page=Home;s.a=colors[settings.theme];
    }
    bool busy()const{return toss.active();}
    bool naming()const{return page==NameEdit;}
    void typeLetter(char c){
        if(!naming())return;
        int n=strlen(nameBuffer);
        if(n<6){nameBuffer[n]=c;nameBuffer[n+1]=0;}
    }
    void status(const char* txt){note=txt;notice=84;}
    void click(){s.sound(Tock,522,6,s.a);}
    void home(){page=Home;notice=0;repeat=0;s.a=colors[settings.theme];}
    void enterTray(const Spec& p,Page from){
        plan=p;result=false;locks=0;page=Tray;trayBack=from;
        section=0;notice=0;toss=Toss{};
    }
    void beginRoll(int n,uint32_t keep){
        toss.start(settings.speed,n,keep,cosmetic.next());
        s.sound(settings.speed==2?Tock:Chips,392+cosmetic.pick(120),0,s.a);notice=0;
    }
    void roll(){
        if(locks==((1u<<plan.count())-1)){status("X СНЯТЬ УДЕРЖАНИЕ");return;}
        rolled.roll(plan,rng,locks);log.add(rolled);result=true;
        beginRoll(plan.count(),locks);
    }
    void trayKeys(Input in,int dx,int dy){
        if(in.hit(Exit)){page=trayBack;return;}
        if(in.hit(Edit)){
            draft=plan.rule<=Under?plan:make(1,6);changeField=0;page=Builder;editBack=Tray;return;
        }
        if(in.hit(Stats)&&result){page=Detail;backTo=Tray;inspect=0;return;}
        if(in.hit(Tab)&&result){section=wrap(section+1,(plan.count()+7)/8);return;}
        if(in.hit(Clear)){locks=0;return;}
        int num=in.digit();
        if(num&&result&&num+section*8<=plan.count()){
            locks^=1u<<(num+section*8-1);click();return;
        }
        if(in.hit(press)||in.shake){roll();return;}
        bool basic=plan.count()==plan.part[0].count&&plan.rule==Sum;
        if(dx||dy){
            if(!basic){status("E НАСТРОИТЬ НАБОР");return;}
            if(dx)plan.part[0].side=nextSize(plan.part[0].side,dx);
            if(dy)plan.part[0].count=bound(plan.count()-dy,1,maxDice);
        }else if(in.hit(Plus|Minus)){
            if(plan.rule>=Versus){status("ФИКСИРОВАННЫЙ НАБОР");return;}
            plan.mod=bound(int(plan.mod)+(in.hit(Plus)?1:-1),-999,999);plan.fix();
        }else return;
        locks=0;result=false;section=0;
    }
    static constexpr int fields=12;
    int maxGroup(int n)const{return maxDice-draft.count()+draft.part[n].count;}
    void change(int d,bool unit=false){
        if(changeField<8){
            int i=changeField/2;auto& p=draft.part[i];
            if(!(changeField%2))p.count=bound(int(p.count)+d,int(!i),maxGroup(i));
            else p.side=unit?bound(int(p.side)+d,2,1000):nextSize(p.side,d);
        }else if(changeField==8)draft.rule=Rule(wrap(int(draft.rule)+d,Under+1));
        else if(changeField==9)draft.arg=bound(int(draft.arg)+d,1,draft.maxArg());
        else if(changeField==10)draft.mod=bound(int(draft.mod)+d,-999,999);
        else slot=wrap(slot+d,slots);
        draft.fix();
    }
    void numeric(Input in){
        if(in.hit(Exit)){page=Builder;return;}
        if(in.hit(Clear)){digitCount=typed=0;return;}
        int n=in.digit();
        if(n||in.hit(Up|Down)){
            if(!n)n=in.hit(Up)?9:0;
            if(digitCount<5){++digitCount;typed=typed*10+n;}
        }
        if(in.hit(press)){
            if(digitCount){
                if(changeField<8){
                    int j=changeField/2;
                    if(changeField%2)draft.part[j].side=bound(typed,2,1000);
                    else draft.part[j].count=bound(typed,int(!j),maxGroup(j));
                }else if(changeField==9)draft.arg=bound(typed,1,draft.maxArg());
                else if(changeField==10)draft.mod=bound(typed*(draft.mod<0?-1:1),-999,999);
                draft.fix();
            }
            page=Builder;
        }
    }
    void buildKeys(Input in,int dx,int dy){
        if(in.hit(Exit)){page=editBack;return;}
        if(dy)changeField=wrap(changeField+dy,fields);
        if(dx)change(dx);
        if(in.hit(Plus|Minus))change(in.hit(Plus)?1:-1,true);
        if(in.hit(Clear)){draft=Spec{};changeField=0;}
        if(in.hit(New)&&changeField!=8&&changeField!=11){
            typed=0;digitCount=0;page=DigitsEdit;return;
        }
        if(in.hit(SaveKey)){
            settings.saved[slot]=draft;settings.occupied|=1u<<slot;needsSave=true;
            status("НАБОР СОХРАНЕН");s.sound(Chime,690,2,s.a);
        }
        if(in.hit(press)){
            if(editBack==Tray)enterTray(draft,trayBack);else enterTray(draft,Builder);
        }
    }
    void showSheet(Page from){
        backTo=from;page=Sheet;inspect=settings.game.over()?settings.game.top():settings.game.seat();
    }
    void lobby(){line=0;page=Setup;}
    void newMatch(){
        auto& m=settings.game;
        m.begin(settings.lobby);lastCell=-1;needsSave=true;
        openTurn();
    }
    void openTurn(){
        page=Turn;delayBot=38;decision=-1;notice=0;wait=0;
        s.a=colors[settings.game.seat()];toss=Toss{};
    }
    void gotoGame(){
        if(settings.game.started){page=ContinueMenu;option=0;}
        else lobby();
    }
    void setupKeys(Input in,int dx,int dy){
        auto& t=settings.lobby;
        if(in.hit(Exit)){if(settings.game.started)gotoGame();else home();return;}
        if(dy)line=wrap(line+dy,2+t.seats);
        if(dx){
            if(!line)t.seats=1+wrap(t.seats-1+dx,4);
            else if(line==1)t.shortGame^=1;
            else t.role[line-2]=wrap(t.role[line-2]+dx,4);
            needsSave=true;
        }
        if(in.hit(New)&&line>=2){
            if(t.role[line-2]){status("ИМЯ ТОЛЬКО ДЛЯ ЛЮДЕЙ");return;}
            seatName=line-2;nameBuffer[0]=0;page=NameEdit;return;
        }
        if(in.hit(press)){
            if(settings.game.started&&!settings.game.over()){page=Replace;option=0;}
            else newMatch();
        }
    }
    void gameRoll(){
        auto& m=settings.game;
        if(!m.roll(rng))return;
        beginRoll(5,m.locks);needsSave=true;
        decision=-1;delayBot=29;
    }
    void choose(){
        auto& m=settings.game;
        if(!m.throws)return;
        page=Pick;row=Planner(m).scoreChoice(3);
    }
    void commit(int i){
        auto& m=settings.game;
        int player=m.seat(),bonus=m.cards[player].bonus();
        if(!m.record(i))return;
        needsSave=true;lastCell=i;decision=-1;
        s.sound(Chime,i==Five&&m.cards[player].mark[i]?924:630,2,colors[player]);
        if(m.cards[player].bonus()>bonus||i==Five)s.sound(Chime,829,3,lemon);
        if(m.over()){
            int k=m.table.shortGame;
            for(int j=0;j<m.table.seats;j++)if(!m.table.role[j])
                settings.record[k]=maxI(settings.record[k],m.cards[j].total());
            page=Final;s.a=colors[m.top()];s.sound(Chime,932,1,lemon);
        }else{
            openTurn();wait=15;delayBot=59;
        }
    }
    void botStep(bool fast){
        auto& m=settings.game;
        if(!fast&&delayBot>0){--delayBot;return;}
        int level=m.table.role[m.seat()];Planner planAI(m);
        if(!m.throws){gameRoll();return;}
        if(decision<0){
            int held=planAI.chooseHold(level,mind);
            if(held==31)decision=planAI.scoreChoice(level);
            else {m.locks=held;decision=Cells;}
            delayBot=34;return;
        }
        if(decision==Cells)gameRoll();else commit(decision);
    }
    void gameKeys(Input in,int dx,int dy){
        auto& m=settings.game;
        if(in.hit(Exit)){home();return;}
        if(in.hit(Stats)){showSheet(Turn);return;}
        if(wait>0){--wait;return;}
        if(m.bot()){botStep(in.on(press));return;}
        int num=in.digit();
        if(num&&num<=5&&m.toggle(num-1)){click();needsSave=true;return;}
        if(in.hit(Clear)){m.locks=0;needsSave=true;return;}
        if(m.throws&&(in.hit(AcceptKey)||dx||dy)){choose();return;}
        if(in.hit(press)||(in.shake&&(m.throws||m.table.seats==1))){
            if(m.throws==3||m.locks==31)choose();
            else gameRoll();
        }
    }
    void tick(Input in){
        if(++frame>600000)frame=0;
        if(notice>0)--notice;
        if(s.flash>0)--s.flash;
        if(busy()){
            toss.advance(s);
            if(!busy()){
                if(page==Turn&&settings.game.points(Five))s.sound(Chime,932,3,lemon);
                else if(page==Tray&&plan.rule==Sum&&plan.count()==1&&plan.part[0].side==20&&rolled.total-plan.mod==20)
                    s.sound(Chime,932,3,lemon);
            }
            return;
        }
        if(page==NameEdit){
            if(in.hit(Exit)){
                int n=strlen(nameBuffer);
                if(n)nameBuffer[n-1]=0;else page=Setup;
                return;
            }
            if(in.hit(Fire)){page=Setup;return;}
            if(in.hit(AcceptKey)){
                memcpy(settings.lobby.names[seatName],nameBuffer,7);
                page=Setup;needsSave=true;click();
            }
            return;
        }
        if(page==DigitsEdit){numeric(in);return;}
        if(in.hit(Help)){
            if(page==Guide)page=previous;
            else{previous=page;page=Guide;guide=(previous==Turn||previous==Pick||previous==Setup)?1:0;}
            click();return;
        }
        if(in.hit(Sound|Light|Change|Tab|Speed)&&!(in.hit(Tab)&&page==Tray)){
            if(in.hit(Sound)){settings.volume=(settings.volume+1)%5;status(settings.volume?"ЗВУК ВКЛ":"ЗВУК ВЫКЛ");}
            if(in.hit(Light)){settings.light=(settings.light+1)%4;status("ЯРКОСТЬ");}
            if(in.hit(Change)){settings.theme=(settings.theme+1)%6;status(palette[settings.theme]);}
            if(in.hit(Tab)){settings.shake=(settings.shake+1)%3;status(!sensor?"НЕТ ДАТЧИКА":settings.shake?"ВСТРЯХИВАНИЕ ВКЛ":"ВСТРЯХИВАНИЕ ВЫКЛ");}
            if(in.hit(Speed)){settings.speed=(settings.speed+1)%3;status(settings.speed==0?"ПЛАВНО":settings.speed==1?"БЫСТРО":"МГНОВЕННО");}
            needsSave=true;click();
        }
        if(page==Turn||page==Pick||page==CrossOut)s.a=colors[settings.game.seat()];
        else if(page!=Final)s.a=colors[settings.theme];
        int dx=0,dy=0;
        if(in.on(Left|Right|Up|Down)){
            if(in.hit(Left|Right|Up|Down)){repeat=23;dx=in.dx();dy=in.dy();}
            else if(repeat>0&&--repeat==0){repeat=6;dx=in.dx();dy=in.dy();}
        }else repeat=0;
        int dir=dy?dy:dx;
        bool ok=in.hit(press),back=in.hit(Exit);
        if((dir||ok||back)&&page!=Turn&&page!=Tray)click();
        auto& m=settings.game;
        switch(page){
            case Home:
                root=wrap(root+dir,rootRows);
                if(ok){
                    if(!root)gotoGame();
                    if(root==1)enterTray(make(1,6),Home);
                    if(root==2){page=Presets;preset=0;}
                    if(root==3){page=Builder;editBack=Home;changeField=0;}
                    if(root==4){if(log.size){page=HistoryList;age=0;}else status("ПОКА НЕТ БРОСКОВ");}
                    if(root==5){page=Options;line=0;}
                }
                break;
            case Setup:setupKeys(in,dx,dy);break;
            case ContinueMenu:
                option=wrap(option+dir,3);
                if(back)home();
                else if(ok){
                    if(!option){if(m.over())page=Final;else openTurn();}
                    else if(option==1)showSheet(ContinueMenu);
                    else lobby();
                }
                break;
            case Replace:
                if(dir)option^=1;
                if(back||(ok&&!option))lobby();
                else if(ok)newMatch();
                break;
            case Turn:gameKeys(in,dx,dy);break;
            case Pick:
                if(back){page=Turn;break;}
                if(in.hit(Stats)){showSheet(Pick);break;}
                if(dir)do{row=m.first()+wrap(row-m.first()+dir,m.rounds());}while(!m.can(row));
                if(ok){if(!m.points(row))page=CrossOut;else commit(row);}
                break;
            case CrossOut:
                if(back||in.hit(Fire))page=Pick;
                else if(in.hit(AcceptKey))commit(row);
                break;
            case Sheet:
                inspect=wrap(inspect+dir,m.table.seats);
                if(back||ok||in.hit(Stats))page=backTo;
                break;
            case Final:
                if(in.hit(Stats)||ok)showSheet(Final);
                else if(in.hit(New))lobby();
                else if(back)home();
                break;
            case Tray:trayKeys(in,dx,dy);break;
            case Presets:
                if(back){home();break;}
                preset=wrap(preset+dir,readyCount+slots);
                if(ok){
                    if(preset<readyCount)enterTray(ready[preset].plan,Presets);
                    else if(settings.occupied&(1u<<(preset-readyCount)))enterTray(settings.saved[preset-readyCount],Presets);
                    else {slot=preset-readyCount;draft=Spec{};page=Builder;changeField=0;editBack=Presets;}
                }
                break;
            case Builder:buildKeys(in,dx,dy);break;
            case HistoryList:
                if(back){home();break;}
                age=wrap(age+dir,log.size);
                if(ok){backTo=HistoryList;inspect=0;page=Detail;}
                break;
            case Detail:{
                const auto& t=backTo==Tray?rolled:log.get(age);
                inspect=wrap(inspect+dir,(t.spec.count()+7)/8);
                if(back||in.hit(Stats))page=backTo;
                else if(ok){
                    if(backTo==HistoryList){enterTray(t.spec,HistoryList);rolled=t;result=true;}
                    else page=Tray;
                }
                break;
            }
            case Guide:
                guide=wrap(guide+dir,4);
                if(back||ok)page=previous;
                break;
            case Options:
                if(back){home();break;}
                line=wrap(line+dy,6);
                if(ok||dx){
                    int d=dx?dx:1;
                    if(!line)settings.theme=wrap(settings.theme+d,6);
                    if(line==1)settings.volume=wrap(settings.volume+d,5);
                    if(line==2)settings.light=wrap(settings.light+d,4);
                    if(line==3)settings.speed=wrap(settings.speed+d,3);
                    if(line==4)settings.shake=wrap(settings.shake+d,3);
                    if(line==5)settings.led^=1;
                    needsSave=true;click();
                }
                break;
            default:break;
        }
    }
    void render(Screen& b,Input in)const;
};
}
#include "Display.h"
