#pragma once
#include "Music.h"
namespace room {

constexpr int dataPages=7,manualPages=5;
struct Arcade {
    Settings settings;
    Ledger session;
    Round prior;
    Rng rng;
    Bus s;
    Score score;
    Page page=Hall,origin=Hall;
    int id=0,frame=0,age=0,phase=0,duration=0,focus=0,repeat=0;
    int scope=hallId,sheet=0,history=0,order=0,opt=0,help=0,subsec[10]={},idle=0;
    int battery=-1,notice=0,lastVolume=4,savedAge=0;
    bool live=false,needsSave=false,speaker=false,urgent=false,exportRequested=false,appendRequested=false;
    char message[72]={};
    void status(const char* txt){
        snprintf(message,sizeof(message),"%s",txt);notice=105;
    }
    void value(const char* title,int n){
        snprintf(message,sizeof(message),"%s %d",title,n);notice=95;
    }
    int fee()const{return settings.fee(id);}
    bool sound()const{return settings.get(Volume)&&settings.get(Effects);}
    void click(int freq=783){if(sound())s.emit(Pip,freq,7);}
    void go(Page p){page=p;age=0;repeat=0;notice=0;}
    void boot(uint32_t seed){
        if(!settings.valid()){settings=Settings{};needsSave=true;}
        if(settings.get(Volume))lastVolume=settings.get(Volume);
        rng.state=seed?seed:12029;
        session=Ledger{};session.start=session.peak=settings.bank;
        id=settings.last;
        if(hand().live()){go(Play);status("РАЗДАЧА ПРОДОЛЖЕНА");}
        else {hand()=Round{};go(Hall);}
    }
    bool busy()const{return phase<duration;}
    const Table& table()const{return games[id];}
    Round& hand(){return settings.hand;}
    const Round& hand()const{return settings.hand;}
    const Ledger& book()const{return live?session:settings.life;}
    const Meter& data()const{return book().rec[scope];}
    bool twoSides()const{return id==Banco||id==Dragon;}
    int side()const{return twoSides()?settings.sides[id==Dragon]:0;}
    uint64_t bank()const{
        return settings.bank-(hand().live()?hand().fee:(busy()?hand().total:0));
    }
    void select(int delta){
        if(hand().live())return;
        id=wrap(id+delta,machineCount);hand()=Round{};focus=0;
        age=0;notice=0;click(555+id*57);
    }
    void option(int p,int dir){
        int next=settings.get(p)+dir;
        settings.param[p]=p==Volume?bound(next,0,8):wrap(next,limits[p]);
        if(p==Volume&&settings.get(Volume))lastVolume=settings.get(Volume);
        if(p==Volume||p==Soundtrack||p==Effects)score.silence(s);
        click(833);needsSave=true;
    }
    void chime(){
        if(sound()){
            if(hand().state==Ended)score.chime(s,hand().net()<0?0:hand().units());
            else click(660);
        }
    }
    void transition(){
        auto& r=hand();
        needsSave=urgent=true;
        if(r.state==Ended){
            settings.put(session);
            appendRequested=settings.get(Journal);
        }
        notice=age=focus=phase=0;score.spark=140;
        int cards=r.me.n+r.rival.n+r.other.n+r.board.n;
        duration=prior.state==Idle?20+low(12,cards)*4:r.state==Ended?46:27;
        if(r.state==Ended&&id==BlackJack)duration+=high(0,r.rival.n-4)*4;
        if(settings.get(Pace)==2){duration=0;chime();}
        else if(sound())s.emit(Slip,860,6);
    }
    void beginHand(){
        if(busy()||hand().live())return;
        if(settings.bank<uint64_t(stakes[0])){go(Refill);return;}
        if(settings.bank<uint64_t(minCost(id,fee()))){
            value("НУЖНО ОЧКОВ",minCost(id,fee()));click(370);return;
        }
        prior=Round{};settings.last=id;
        hand().start(id,fee(),settings.bank,side(),settings.get(Skill),!(settings.life.rec[id].rounds%2),rng);
        transition();
    }
    void animate(bool quick){
        if(!busy())return;
        int before=phase;phase=quick?duration:low(duration,phase+(settings.get(Pace)?3:1));
        if(!busy())chime();
        else if(sound()&&phase/9!=before/9)s.emit(Slip,720+(phase/9%4)*95,5+(phase/9%2));
    }
    void choose(Action a){
        auto& r=hand();
        if(!r.live()||busy())return;
        prior=r;
        if(!r.act(a)){
            if(r.state==Divide)status(countBits(r.pick)!=2?"ВЫБЕРИ ДВЕ КАРТЫ":"УСИЛЬ РУКУ ИЗ ПЯТИ");
            click(360);return;
        }
        transition();
    }
    void play(Input in,int dx,int dy){
        auto& r=hand();
        int num=numKey(in.tap);
        if(in.hit(Exit)){
            if(r.live())go(Concede);
            else {go(Hall);needsSave=true;click(414);}
            return;
        }
        if(!r.live()){
            if(dx){
                settings.rate[id]=uint8_t(bound(settings.rate[id]+dx,0,stakeCount-1));
                needsSave=true;click(600+settings.rate[id]*112);
            }
            if(twoSides()&&(dy||(num>=0&&num<3))){
                settings.sides[id==Dragon]=num>=0?num:wrap(side()+dy,3);
                r=Round{};needsSave=true;click(780);
            }else if(dy){
                select(dy);settings.last=id;needsSave=true;
            }
            if(in.hit(Fire))beginHand();
            return;
        }
        if(r.state==Exchange||r.state==Divide){
            const int n=r.state==Exchange?5:7;
            if(dx){focus=wrap(focus+dx,n);click();}
            if(r.state==Divide&&in.hit(AutoSet)){
                r.pick=house(r.me);click(840);needsSave=true;notice=0;
            }
            if((num>=0&&num<n)||in.hit(Up|Down)){
                if(num>=0&&num<n)focus=num;
                uint8_t mask=1<<focus;
                if(n==7&&!(mask&r.pick)&&countBits(r.pick)==2)status("СНАЧАЛА СНИМИ ВЫБОР");
                else {r.pick^=mask;click((r.pick&mask)?980:570);needsSave=true;notice=0;}
                return;
            }
            if(in.hit(Fire))choose(n==5?Replace:Confirm);
            return;
        }
        Choices c=r.options();int dir=dy?dy:dx;
        if(dir&&c.n){focus=wrap(focus+dir,c.n);click();}
        if(num>=0&&num<c.n)choose(c.a[num]);
        else if(in.hit(Fire)&&focus<c.n)choose(c.a[focus]);
    }
    void show(Page p){
        if(page==Play||page==Hall){origin=page;savedAge=age;}
        if(p==Data){scope=origin==Play?id:hallId;sheet=0;live=false;}
        if(p==Log)history=0;
        if(p==Rules||p==Manual)help=0;
        if(p==Ranking){order=0;live=false;}
        if(p==Options)opt=0;
        go(p);click(940);
    }
    void close(){
        go(origin);age=savedAge;click(465);
    }
    int64_t rankKey(int k)const{
        auto& m=book().rec[k];
        return order==0?int64_t(m.rounds):order==1?m.net():order==2?int64_t(m.biggest):m.bestUnits;
    }
    void ranking(int out[10])const{
        for(int i=0;i<10;++i){
            int j=i;
            while(j>0&&rankKey(out[j-1])<rankKey(i)){out[j]=out[j-1];--j;}
            out[j]=i;
        }
    }
    void controls(Input in){
        if(++frame>600000)frame=0;
        if(age<500000)++age;
        if(notice>0)--notice;
        if(in.tap)idle=0;
        else if(idle<3601)++idle;
        if(page==Play&&(busy()||idle<3600)&&++subsec[id]>=60){
            subsec[id]=0;session.clockTick(id);settings.life.clockTick(id);
        }
        if(in.hit(Quieter|Louder|Mute)){
            if(in.hit(Mute)){
                settings.param[Volume]=settings.get(Volume)?0:lastVolume;
                score.silence(s);needsSave=true;
            }else option(Volume,in.hit(Louder)?1:-1);
            value("ГРОМКОСТЬ",settings.get(Volume));
        }
        if(in.hit(Speed)){option(Pace,1);status(speedNames[settings.get(Pace)]);}
        if(page==Play&&busy()){
            animate(in.hit(Fire|Exit));return;
        }
        bool ok=in.hit(Fire),back=in.hit(Exit);
        int dx=0,dy=0;
        if(in.on(Up|Down|Left|Right)){
            if(in.hit(Up|Down|Left|Right)){repeat=23;dx=in.dx();dy=in.dy();}
            else if(repeat>0&&--repeat==0){repeat=9;dx=in.dx();dy=in.dy();}
        }else repeat=0;
        int dir=dy?dy:dx;
        if(page==Concede){
            if(back){hand().giveUp();settings.put(session);needsSave=urgent=true;appendRequested=settings.get(Journal);go(Hall);}
            else if(ok)go(Play);
            return;
        }
        if(page!=Refill){
            if(in.hit(Stats)){if(page==Data)close();else show(Data);return;}
            if(in.hit(Rank)){if(page==Ranking)close();else show(Ranking);return;}
            if(in.hit(History)){if(page==Log)close();else show(Log);return;}
            if(in.hit(Info)){if(page==Rules)close();else show(Rules);return;}
            if(in.hit(Setup)){if(page==Options)close();else show(Options);return;}
            if(in.hit(Guide)){if(page==Manual)close();else show(Manual);return;}
        }
        if((page==Data||page==Log||page==Ranking)&&in.hit(Export)){exportRequested=true;return;}
        if(dir&&page!=Play&&page!=Hall)click(735);
        switch(page){
          case Hall:
            if(dir)select(dir);
            if(ok){
                go(Play);hand()=Round{};focus=0;settings.last=id;needsSave=true;click(1110);
            }
            break;
          case Play:play(in,dx,dy);break;
          case Concede:break;
          case Refill:
            if(back){go(Hall);break;}
            if(ok){
                settings.refill(session);settings.rate[id]=0;needsSave=true;
                hand()=Round{};go(Play);status("НОВАЯ СЕРИЯ +10000");
            }
            break;
          case Data:
            if(in.hit(Switch))live=!live;
            if(dx)sheet=wrap(sheet+dx,dataPages);
            if(dy)scope=wrap(scope+dy,machineCount+1);
            if(ok||back)close();
            break;
          case Ranking:
            if(in.hit(Switch))live=!live;
            if(dir)order=wrap(order+dir,4);
            if(ok||back)close();
            break;
          case Rules:case Manual:
            if(dir)help=wrap(help+dir,page==Rules?3:manualPages);
            if(ok||back)close();
            break;
          case Log:
            if(settings.historySize()&&dir)history=wrap(history+dir,settings.historySize());
            if(ok||back)close();
            break;
          case Options:
            if(dy)opt=wrap(opt+dy,parameters);
            if(dx||ok)option(opt,dx?dx:1);
            if(back)close();
            break;
        }
    }
    void tick(Input in){controls(in);score.update(s,settings,id,page==Play&&busy());}
    void render(Screen& b)const;
};
} // namespace room
#include "Display.h"
