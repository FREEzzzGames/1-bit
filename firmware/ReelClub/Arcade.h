#pragma once
#include "Music.h"
namespace reel {
enum Motion {Still,Rolling,Showing,Finished};
constexpr int dataPages=7,manualPages=5;
struct Arcade {
    Settings settings;
    Ledger session;
    Round round;
    Field attract,prior;
    Rng rng;
    Bus s;
    Score score;
    Page page=Hall,origin=Hall;
    Motion motion=Still;
    int id=0,frame=0,age=0,phase=0,pos=0,shown=0,stopped=0,repeat=0;
    int scope=hallId,sheet=0,history=0,order=0,opt=0,help=0,subsec[10]={},idle=0;
    int battery=-1,notice=0,lastVolume=4,savedAge=0;
    bool live=false,needsSave=false,speaker=false,accelerate=false,exportRequested=false,appendRequested=false;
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
        id=settings.last;openCabinet();go(Hall);
    }
    bool busy()const{return motion==Rolling||motion==Showing;}
    const Machine& cabinet()const{return games[id];}
    const Field& field()const{return motion==Still?attract:round.frames[pos];}
    const Field& previous()const{return pos?round.frames[pos-1]:prior;}
    const Ledger& book()const{return live?session:settings.life;}
    const Meter& data()const{return book().rec[scope];}
    uint64_t bank()const{return settings.bank-(busy()?round.total:0);}
    void openCabinet(){
        motion=Still;shown=phase=pos=stopped=0;idle=0;
        Rng demo{uint32_t(id+1)*318403u};
        attract=Field{};attract.fill(demo,id);
        for(int x=0;x<cabinet().w;x++)attract.icon[cell(x,1)]=uint8_t((x+1)%6);
        for(int k=0;k<25;k++)if(attract.icon[k]!=6)attract.value[k]=0;
        if(!id){attract.icon[1]=0;attract.icon[6]=6;attract.icon[11]=4;}
    }
    void select(int delta){
        id=wrap(id+delta,machineCount);openCabinet();
        age=0;notice=0;click(555+id*57);
    }
    void option(int p,int dir){
        int next=settings.get(p)+dir;
        settings.param[p]=p==Volume?bound(next,0,8):wrap(next,limits[p]);
        if(p==Volume&&settings.get(Volume))lastVolume=settings.get(Volume);
        if(p==Volume||p==Soundtrack||p==Effects)score.silence(s);
        click(833);needsSave=true;
    }
    void beginRoll(){
        if(busy())return;
        if(settings.bank<uint64_t(stakes[0])){go(Refill);return;}
        if(settings.bank<uint64_t(fee())){status("УМЕНЬШИТЕ СТАВКУ");click(370);return;}
        prior=field();
        // One independent draw and one settlement per deliberate button press.
        // Animation, audio, battery checks and speed options never consume this RNG.
        round.build(id,fee(),rng);
        settings.last=id;
        settings.put(round,session);
        needsSave=true;appendRequested=settings.get(Journal);
        pos=shown=phase=stopped=notice=0;accelerate=false;motion=Rolling;
        score.spark=140;
        if(sound()){s.emit(Drum,162,5);s.emit(Pip,540,6);}
    }
    int rollLength()const{
        switch(field().kind){
          case SpinWheel:return 132;
          case Expand:return 51;
          case Collect:return 57;
          case Fall:return 32;
          case Respin:return 32;
          case SpinFree:return 62;
          default:return 92;
        }
    }
    int glide(int x)const{
        int len=rollLength();
        return len-(cabinet().w-1-x)*(field().kind==Base?10:field().kind==SpinFree?6:3);
    }
    void animate(){
        if(motion==Still)return;
        if(motion==Finished){if(phase<6000)++phase;return;}
        int pace=accelerate?8:(1<<settings.get(Pace));phase+=pace;
        const auto& f=field();
        if(motion==Rolling){
            while(stopped<cabinet().w&&phase>=glide(stopped)){
                if(sound()&&f.kind!=SpinWheel&&f.kind!=Collect)s.emit(Pip,650+100*stopped,5+(stopped%2));
                ++stopped;
            }
            if(f.kind==SpinWheel&&phase/7!=(phase-pace)/7)click(580+(phase/7%3)*120);
            if(phase<rollLength())return;
            phase=0;shown+=int(f.pay);
            if(pos+1==round.n){
                motion=Finished;
                if(sound())score.chime(s,round.units);
            }else{
                motion=Showing;
                if(sound()&&(f.pay||f.glow))s.emit(Chime,f.pay?739:523,5);
            }
        }else if(phase>=(f.kind==Respin?13:38)){
            ++pos;phase=stopped=0;motion=Rolling;
        }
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
            if(in.hit(Fire|Exit))accelerate=true;
            animate();return;
        }
        bool ok=in.hit(Fire),back=in.hit(Exit);
        int dx=0,dy=0;
        if(in.on(Up|Down|Left|Right)){
            if(in.hit(Up|Down|Left|Right)){repeat=23;dx=in.dx();dy=in.dy();}
            else if(repeat>0&&--repeat==0){repeat=9;dx=in.dx();dy=in.dy();}
        }else repeat=0;
        int dir=dy?dy:dx;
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
                go(Play);openCabinet();settings.last=id;needsSave=true;click(1110);
            }
            break;
          case Play:
            animate();
            if(back){go(Hall);needsSave=true;click(414);break;}
            if(dy){select(dy);settings.last=id;needsSave=true;}
            if(dx){
                int was=fee();
                settings.rate[id]=uint8_t(bound(settings.rate[id]+dx,0,stakeCount-1));
                if(fee()!=was&&motion==Finished){
                    attract=round.frames[0];attract.mask=attract.glow=attract.lines=0;
                    motion=Still;shown=phase=pos=stopped=0;
                }
                needsSave=true;click(622+settings.rate[id]*112);
            }
            if(ok)beginRoll();
            break;
          case Refill:
            if(back){go(Hall);break;}
            if(ok){
                settings.refill(session);settings.rate[id]=0;needsSave=true;
                openCabinet();go(Play);status("НОВАЯ СЕРИЯ +10000");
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
} // namespace reel
#include "Display.h"
