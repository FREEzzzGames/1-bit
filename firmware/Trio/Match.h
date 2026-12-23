#pragma once
#include "Music.h"
namespace trio {
constexpr float mid=70,leftLine=11,rightLine=229,top=23,bottom=117,post=18;
inline int side(int i){return i/3;}
inline int signFor(int team){return 1-team*2;}
inline float attack(int team,float x){return team?240-x:x;}
inline int partner(int i){return i%3==1?i+1:i-1;}
inline V limit(V p,float n){return p.len2()>n*n?p.unit()*n:p;}
inline float away(V a,V b){return (a-b).len();}
inline float laneDist(V a,V b,V p){
    V u=b-a;float k=bound((p-a).dot(u)/fmaxf(u.len2(),1.f),0.f,1.f);
    return away(a+u*k,p);
}
enum Phase {Ready,Live,Goal,Half,SpotReady,SpotFly,SpotCall,End};
struct Actor {
    int id=0,rest=0,stun=0,slide=0,burst=0,dribble=0,anim=0,dash=0,kick=0;
    float energy=1;
    V pos,v,face;
    const Pro& pro()const{return roster[id];}
};
struct Ball {
    V pos,v;
    int owner=-1,last=-1,flight=0,to=-1,protect=0,hold=0;
    float curve=0;bool strike=false;
};
struct Stat{int score=0,shots=0,passes=0,complete=0,saves=0,tackles=0,time=0;};
struct Pose{uint8_t x[7],y[7],action[6];int8_t active;};
struct Match {
    Actor men[6];Ball b;Stat stats[2];
    int club[2]={},plan[2]={},focus=2,charge=0,skill=1,period=0,halfTicks=0,ticks=0,time=0;
    int startTeam=0,scorer=-1,scoredFor=0,assist=-1,assistAge=0,goalAssist=-1;
    int timer=0,freezeSwitch=0,aim=0,dive=0,penRound=0,pen[2]={};
    int press=0,rush=0;
    int receiverRun=-1,runTicks=0,hitPost=0;
    bool watch=false,knockout=false,replay=true,spotGoal=false;
    Phase phase=Ready;
    uint16_t goals[40]={},assists[40]={};
    float legs[10]={};
    Rng rng;Bus* audio=nullptr;
    Pose film[52];int cursor=0,stored=0;
    void sound(Voice v,int f,int c=6){if(audio)audio->emit(v,f,c);}
    int ownerSide()const{return b.owner>=0?side(b.owner):-1;}
    int winner()const{
        int d=stats[0].score-stats[1].score;if(!d)d=pen[0]-pen[1];
        return d>0?0:d<0?1:-1;
    }
    void enter(Phase p){phase=p;timer=0;}
    void form(const Settings& s){
        for(int i=0;i<6;i++){
            int t=side(i),k=i%3,slot=k?((t||watch)?k:s.starters[club[t]][k-1]):0;
            men[i].id=club[t]*5+slot;
            men[i].energy=legs[t*5+slot];
        }
    }
    void kickOff(int team){
        startTeam=team;focus=team?1:2;charge=press=rush=freezeSwitch=0;
        assist=-1;runTicks=0;cursor=stored=0;hitPost=0;
        for(int i=0;i<6;i++){
            Actor& a=men[i];
            a.kick=a.rest=a.stun=a.slide=a.dribble=a.burst=a.dash=a.anim=0;
            float x=i%3==0?21:i%3==1?69:side(i)==team?114:89;
            float y=i%3==0?mid:i%3==1?(side(i)?42:98):side(i)==team?mid:side(i)?93:47;
            a.pos={attack(side(i),x),y};a.v={0,0};a.face={float(signFor(side(i))),0};
        }
        b=Ball{};b.owner=team*3+2;b.pos={120,mid};b.protect=22;
        enter(Ready);
    }
    void begin(int home,int foe,const Settings& s,int diff,int duration,bool cup,uint32_t seed,bool cpu=false){
        static constexpr Match fresh{};*this=fresh;
        rng.state=seed?seed:12029;club[0]=home;club[1]=foe;
        watch=cpu;plan[0]=cpu?clubs[home].tactic:s.plan;plan[1]=clubs[foe].tactic;
        halfTicks=duration*60;time=halfTicks;skill=diff;knockout=cup;replay=s.get(Replays);
        for(auto& val:legs)val=1;
        form(s);kickOff(0);
    }
    void restart(const Settings& s){
        if(phase!=Half)return;
        for(int i=0;i<6;i++)legs[side(i)*5+men[i].id%5]=men[i].energy;
        for(auto& e:legs)e=fminf(1.f,e+.36f);
        form(s);period=1;time=halfTicks;plan[0]=watch?plan[0]:s.plan;kickOff(1);
    }
    Pose pose()const{
        Pose f{};
        for(int i=0;i<6;i++){
            const auto& a=men[i];f.x[i]=ir(a.pos.x);f.y[i]=ir(a.pos.y);
            f.action[i]=(a.face.x<0?1:0)|(a.v.len2()>.05f?2:0)|((a.anim/6%2)*4)|
                        (a.kick?8:0)|(a.slide||a.dash?16:0)|(a.stun?32:0)|(a.burst?64:0);
        }
        f.x[6]=ir(b.pos.x);f.y[6]=ir(b.pos.y);f.active=focus;return f;
    }
    void capture(){film[cursor]=pose();cursor=(cursor+1)%52;stored=low(52,stored+1);}
    Pose playback()const{
        if(!stored)return pose();
        return film[mod(cursor-stored+bound((timer-46)/3,0,stored-1),52)];
    }
    void score(int t){
        scoredFor=t;scorer=b.last>=0?men[b.last].id:-1;
        if(scorer>=0&&scorer/5!=club[t])scorer=-1;
        goalAssist=-1;
        if(scorer>=0){
            goals[scorer]++;
            if(assist>=0&&assist!=scorer&&assist/5==club[t]&&assistAge<360){assists[assist]++;goalAssist=assist;}
        }
        stats[t].score++;capture();charge=0;
        sound(Chime,t?555:880,6);sound(Crowd,365,7);sound(Drum,110,5);
        enter(Goal);
    }
    void take(int i,int guard=8){
        if(b.to==i&&b.last>=0&&side(b.last)==side(i)&&!b.strike){
            stats[side(i)].complete++;assist=men[b.last].id;assistAge=0;
        }else if(b.last<0||side(b.last)!=side(i)||b.strike)assist=-1;
        b.owner=i;b.last=i;b.hold=0;b.strike=false;b.to=-1;b.protect=guard;b.v={0,0};b.curve=0;
        charge=0;
        if(i==1||i==2){focus=i;freezeSwitch=0;}
    }
    float corridor(int i,V to)const{
        int j=(1-side(i))*3;
        return fminf(laneDist(men[i].pos,to,men[j+1].pos),laneDist(men[i].pos,to,men[j+2].pos));
    }
    void release(int i,V target,float speed,bool strike,int to,float curve=0){
        auto& a=men[i];a.kick=10;
        V dir=(target-a.pos).unit();
        if(dir.len2()<.5f)dir={float(signFor(side(i))),0};
        a.face=dir;
        b.pos=a.pos+dir*4.6f;b.pos.x=bound(b.pos.x,leftLine+1,rightLine-1);
        b.pos.y=bound(b.pos.y,top+1,bottom-1);
        b.v=dir*speed+a.v*.085f;b.strike=strike;b.owner=-1;b.flight=0;b.last=i;
        b.to=to;b.curve=curve;b.hold=0;b.protect=0;charge=0;
        sound(Drum,strike?185:295,5);if(strike)sound(Slide,530,7);
    }
    void passTo(int i,int j,bool lead){
        Actor& a=men[i];Actor& dest=men[j];int t=side(i),d=signFor(t);
        V target=dest.pos+dest.v*(away(a.pos,dest.pos)*.18f);
        if(lead){target.x+=d*24;target.y+=(dest.pos.y<mid?-6:6);}
        float err=(100-a.pro().pass)*.079f+(1-a.energy)*2;
        target.x=bound(target.x+rng.noise()*err,23.f,217.f);
        target.y=bound(target.y+rng.noise()*err,29.f,111.f);
        float speed=bound(1.42f+.011f*away(target,a.pos)+.0065f*a.pro().pass,2.4f,3.55f);
        if(lead)speed*=.88f;
        release(i,target,speed,false,j);stats[t].passes++;
        receiverRun=i;runTicks=lead?38:61;
        if(!t){focus=j;freezeSwitch=34;}
    }
    void shoot(int i,float power,float targetY,bool cpu){
        auto& a=men[i];int t=side(i);float dist=229-attack(t,a.pos.x);
        float err=.45f+(100-a.pro().shot)*.097f+dist*.017f+power*1.35f+(1-a.energy)*3;
        if(cpu)err+=watch?2.f:(2-skill)*2.8f;
        targetY+=rng.noise()*err;
        float speed=2.28f+power*1.34f+(a.pro().shot-60)*.019f;
        float curve=(targetY-mid)*-.00032f*signFor(t);
        release(i,{attack(t,229),targetY},speed,true,-1,curve);
        stats[t].shots++;
    }
    int outlet(int keeper)const{
        int j=keeper+1;
        float a=corridor(keeper,men[j].pos),b0=corridor(keeper,men[j+1].pos);
        return (a+2<b0)?j+1:j;
    }
    void tackle(int i,V dir){
        auto& a=men[i];if(a.rest||a.stun||a.slide)return;
        if(dir.len2()<.5f)dir=(b.pos-a.pos).unit();
        a.slide=9;a.rest=50;a.face=dir;a.energy=fmaxf(.05f,a.energy-.055f);
        sound(Slide,1090,7);
    }
    void trick(int i,int sy){
        auto& a=men[i];if(a.rest||a.energy<.13f)return;
        if(!sy)sy=a.pos.y>mid?-1:1;
        a.face=V{signFor(side(i))*.7f,float(sy)}.unit();a.burst=10;a.rest=65;
        a.energy-=.11f;b.protect=10;sound(Pip,690);
    }
    void user(Input in){
        if(b.owner==0){
            if(in.hit(Pass|Lead|Shot)){int j=in.dy()<0?(men[1].pos.y<men[2].pos.y?1:2):in.dy()>0?(men[1].pos.y>men[2].pos.y?1:2):outlet(0);
                passTo(0,j,in.hit(Lead));}
            return;
        }
        if(b.owner==focus){
            if(in.hit(Pass|Lead)){passTo(focus,partner(focus),in.hit(Lead));return;}
            if(in.hit(Skill))trick(focus,in.dy());
            if(in.hit(Shot)&&!charge)charge=1;
            if(charge){
                if(in.on(Shot)&&charge<36)++charge;
                else{
                    float ty0=in.dy()?mid+12.3f*in.dy():mid+(men[3].pos.y>=mid?-8.f:8.f);
                    shoot(focus,.16f+.84f*charge/36.f,ty0,false);
                }
            }
        }else{
            charge=0;
            if(in.hit(Pass)){focus=partner(focus);freezeSwitch=95;sound(Pip,575);}
            if(in.hit(Shot))tackle(focus,in.dir());
            if(in.on(Lead))press=9;
            if(in.on(Skill))rush=12;
            if(!freezeSwitch&&b.to<0&&away(men[focus].pos,b.pos)>away(men[partner(focus)].pos,b.pos)+28)
                focus=partner(focus);
        }
    }
    void decisions(int i){
        if(b.owner!=i||i%3==0)return;
        auto& a=men[i];int t=side(i),j=partner(i),g=(1-t)*3;
        int brain=watch?1:skill;
        float x=attack(t,a.pos.x),y=a.pos.y,dist=229-x;
        float nearest=fminf(away(a.pos,men[g+1].pos),away(a.pos,men[g+2].pos));
        float aimY=mid+(men[g].pos.y>mid?-12.f:12.f);
        if(b.hold<16-brain*4)return;
        bool open=corridor(i,{attack(t,229),aimY})>5;
        int delta=int(attack(t,men[j].pos.x)-x);
        if((dist<72&&fabsf(y-mid)<40&&open&&b.hold>=26-brain*7)||(dist<36&&b.hold>12)||dist<18){
            shoot(i,.45f+brain*.13f+fabsf(rng.noise())*.25f,aimY,true);return;
        }
        if((nearest<21||delta>14||(!open&&dist<86)||b.hold>127)&&corridor(i,men[j].pos)>6&&b.hold>19){
            if(nearest<15||rng.pick(12)==0){passTo(i,j,delta>0&&x<151);return;}
        }
        if(nearest<14&&rng.pick(31-brain*10)==0)trick(i,a.pos.y<mid?1:-1);
    }
    V fieldTarget(int i,bool& sprint)const{
        const auto& a=men[i];int t=side(i),j=partner(i),g=(1-t)*3;
        float d=float(signFor(t)),x=attack(t,a.pos.x),bx=attack(t,b.pos.x),y=a.pos.y;
        V target={};int style=plan[t];
        if(b.owner==i){
            float aimY=mid+(y>mid?10:-10);
            int k=away(men[g+1].pos,a.pos)<away(men[g+2].pos,a.pos)?g+1:g+2;
            V opp=men[k].pos;
            if(away(opp,a.pos)<32&&attack(t,opp.x)>x-3)aimY=bound(y+(opp.y>y?-26.f:26.f),33.f,107.f);
            if(x>193)aimY=mid;
            target={attack(t,222),aimY};sprint=x<152&&a.energy>.32f;
        }else if(b.owner<0&&b.to==i){
            V lead=b.pos+b.v*7;
            target=lead;if(away(b.pos,a.pos)<14)target=b.pos;
            sprint=true;
        }else if(ownerSide()==t||(b.owner<0&&b.to>=0&&side(b.to)==t)){
            float ny=b.pos.y>=mid?35:105;
            if(fabsf(b.pos.y-mid)<12)ny=y<mid?35:105;
            float nx=bx+(style==Counter?50:34);
            if(b.owner%3==0)nx=i%3==1?68:123;
            else if(runTicks&&receiverRun==i){nx=fmaxf(x+18,nx);sprint=true;}
            else if(bx>157)nx=bx>198?169:202;
            if(bx>156)ny=mid+(ny-mid)*.85f;
            target={attack(t,bound(nx,40.f,210.f)),ny};
        }else{
            float da=away(a.pos,b.pos),dj=away(men[j].pos,b.pos);
            bool chase=da<dj||(da==dj&&i<j);
            if(!t&&!watch)chase=press||(da+12<dj&&da<43)||(b.owner<0&&da<dj);
            if(chase){
                float ahead=bound(da*.17f,1.f,10.f);
                target=b.pos+(b.owner<0?b.v:men[b.owner].v)*ahead;
                if(b.owner>=0)target.x-=d*1.5f;
                sprint=a.energy>.22f&&(da>18||style==Press||press);
            }else{
                float nx=bound(bx*(style==Press?.79f:style==Counter?.42f:.58f),30.f,155.f);
                float ny=mid+(b.pos.y-mid)*.26f;
                int mark=b.owner==g+1?g+2:g+1;
                if(attack(t,men[mark].pos.x)<nx+40){
                    nx=bound(attack(t,men[mark].pos.x)-10,26.f,nx+13);
                    ny=men[mark].pos.y*.62f+b.pos.y*.38f;
                }
                target={attack(t,nx),ny};
            }
        }
        target.x=bound(target.x,15.f,225.f);target.y=bound(target.y,26.f,114.f);
        return target-a.pos;
    }
    void keeper(int i){
        auto& a=men[i];int team=side(i);
        float bx=attack(team,b.pos.x),ballY=b.pos.y;
        if(b.owner==i){
            a.v={0,0};a.face={float(signFor(team)),0};
            if(b.hold>(team||watch?38:98))passTo(i,outlet(i),false);
            return;
        }
        float x=bx<50?25:18;
        if(team==0&&rush)x=bound(bx,18.f,49.f);
        if(b.owner<0&&!b.strike&&bx<36)x=bx;
        float y=mid+bound((ballY-mid)*.45f,-14.f,14.f);
        int reflex=a.pro().def;
        if(b.owner<0&&b.strike&&b.v.x*signFor(team)<0&&b.flight>=high(5,18-reflex/10)){
            float n=(bx-x)/fabsf(b.v.x);
            if(n<16&&n>0){
                y=bound(ballY+b.v.y*n,mid-post,mid+post);
                if(n<8&&fabsf(y-a.pos.y)>3&&!a.rest){a.dash=9;a.rest=35;}
            }
        }else if(bx<38)y=bound(ballY,48.f,92.f);
        float speed=.26f+reflex*.0038f+(a.dash?.48f:0.f);
        if(team&&!watch)speed*=.86f+.12f*skill;
        a.v=limit(V{attack(team,bound(x,16.f,50.f)),y}-a.pos,speed);
        a.pos=a.pos+a.v;a.face={float(signFor(team)),0};if(a.v.len2()>.1f)++a.anim;
    }
    void move(int i,Input in){
        auto& a=men[i];
        for(auto p:{&a.rest,&a.stun,&a.slide,&a.burst,&a.kick,&a.dash})if(*p)--*p;
        if(!i||i==3){keeper(i);return;}
        bool human=!watch&&i==focus;
        bool sprint=human&&in.on(Run);
        V desired=human?in.dir():fieldTarget(i,sprint);
        if(human&&b.owner<0&&b.to==i&&desired.len2()==0)desired=fieldTarget(i,sprint);
        if(!human&&b.owner>=0&&ownerSide()!=side(i)&&!a.rest&&!a.stun&&away(b.pos,a.pos)<13){
            if(rng.pick(watch||!side(i)?16:28-skill*9)==0)tackle(i,(b.pos-a.pos).unit());
        }
        if(a.stun){a.v=a.v*.68f;}
        else if(a.slide||a.burst){a.v=a.face*(a.slide?1.52f:1.75f);}
        else{
            if(desired.len2()<.16f)desired={0,0};
            sprint=sprint&&desired.len2()>.5f&&a.energy>.09f;
            auto& p=a.pro();
            float speed=(.48f+p.pace*.0041f)*(.77f+.23f*a.energy)*(sprint?1.43f:1);
            if(b.owner==i)speed*=.76f+p.craft*.0017f;
            if(!human&&side(i)&&!watch)speed*=.82f+.115f*skill;
            if(human&&charge)speed*=.69f;
            a.v=a.v+limit(limit(desired,1.f)*speed-a.v,.096f+p.craft*.001f);
            if(a.v.len2()>.06f)a.face=a.v.unit();
            a.energy=bound(a.energy+(sprint?-(.0063f-.000036f*p.engine):a.v.len2()<.03f?.0023f:.00090f),0.f,1.f);
        }
        if(a.v.len2()>.1f)a.anim+=sprint?2:1;
        a.pos=a.pos+a.v;
    }
    void bodies(){
        for(int i=0;i<6;i++)for(int j=i+1;j<6;j++){
            auto& a=men[i];auto& u=men[j];V diff=u.pos-a.pos;
            if(diff.len2()>=64)continue;
            float n=diff.len();V correction=(n<.001f?V{0,1}:diff.unit())*((8-n)*.5f);
            a.pos=a.pos-correction;u.pos=u.pos+correction;
        }
        for(int i=0;i<6;i++){
            auto& p=men[i].pos;p.x=bound(p.x,15.f,225.f);p.y=bound(p.y,28.f,114.f);
            if(i%3==0){p.x=attack(side(i),bound(attack(side(i),p.x),16.f,50.f));p.y=bound(p.y,46.f,94.f);}
        }
    }
    void dribble(){
        int i=b.owner;auto& a=men[i];
        if(b.protect)--b.protect;
        ++b.hold;
        float length=i%3==0?4.f:4.7f+(a.v.len2()>.80f?1.7f:0.f)+.55f*sinf(a.anim*.36f);
        V to=a.pos+a.face*length;
        b.pos=b.pos+limit(to-b.pos,2.7f);b.pos.x=bound(b.pos.x,leftLine+1,rightLine-1);b.pos.y=bound(b.pos.y,top+1,bottom-1);
        if(b.protect||i%3==0)return;
        int from=(1-side(i))*3;
        for(int j=from;j<from+3;j++){
            auto& e=men[j];if(e.stun)continue;
            float dist=away(b.pos,e.pos);bool slide=e.slide!=0;
            float radius=j==from?7.2f:slide?9.f:4.2f;
            if(dist>radius||(!slide&&j!=from&&e.rest>22))continue;
            int chance=slide?80+e.pro().def-a.pro().craft:12+(e.pro().def-a.pro().craft)/3;
            if(slide)e.slide=0;
            if(j==from||rng.pick(100)<chance){
                a.stun=slide?13:7;a.burst=0;e.rest=12;
                stats[side(j)].tackles++;take(j,15);sound(Drum,125,5);return;
            }
        }
    }
    void freeBall(){
        ++b.flight;float rot=b.curve;
        b.v=V{b.v.x-b.v.y*rot,b.v.y+b.v.x*rot}*(b.strike?.993f:.988f);
        b.curve*=.972f;
        for(int sub=0;sub<3;sub++){
            b.pos=b.pos+b.v*(1.f/3);
            if(b.pos.y<top||b.pos.y>bottom){
                b.pos.y=bound(b.pos.y,top,bottom);b.v.y*=-.79f;b.curve*=-.6f;sound(Drum,126,5);
            }
            if(b.pos.x<leftLine+3||b.pos.x>rightLine-3){
                int net=b.pos.x<120?0:1;
                V postPos={attack(net,leftLine),mid+(b.pos.y>=mid?post:-post)};
                V r=b.pos-postPos;
                if(r.len2()<9&&b.v.dot(r)<0){
                    V n=r.unit();b.pos=postPos+n*3.f;b.v=(b.v-n*(2*b.v.dot(n)))*.86f;
                    b.curve=0;hitPost=13;sound(Chime,1320,7);
                }
                if(b.pos.x<=leftLine||b.pos.x>=rightLine){
                    if(fabsf(b.pos.y-mid)<post-1){score(1-net);return;}
                    b.pos.x=bound(b.pos.x,leftLine+.1f,rightLine-.1f);b.v.x*=-.74f;
                    b.strike=false;b.to=-1;b.curve=0;sound(Drum,122,5);
                }
            }
            for(int i=0;i<6;i++){
                auto& a=men[i];bool keeper0=i%3==0;
                if(a.stun||(b.last==i&&b.flight<9))continue;
                if(keeper0&&b.last>=0&&side(i)==side(b.last)&&b.flight<18)continue;
                float r=keeper0?5.3f+(a.dash?1.1f:0):b.to==i?7:4.15f;
                if((b.pos-a.pos).len2()>r*r)continue;
                if(keeper0&&b.strike){
                    stats[side(i)].saves++;sound(Drum,310,5);
                    if(b.v.len2()>9&&rng.pick(100)>a.pro().def-48){
                        b.v={signFor(side(i))*1.6f,(b.pos.y>=a.pos.y?1.f:-1.f)*1.8f};
                        b.last=i;b.to=-1;b.strike=false;b.flight=0;b.curve=0;assist=-1;return;
                    }
                }
                if(!keeper0&&b.strike&&b.v.len2()>8){
                    b.v=b.v*(-.42f);b.v.y+=rng.noise()*1.34f;b.strike=false;
                    b.to=-1;b.last=i;b.flight=0;b.curve=0;assist=-1;sound(Drum,263,5);return;
                }
                take(i);sound(Drum,306,5);return;
            }
        }
        if(b.v.len2()<.04f){b.v={0,0};b.to=-1;b.strike=false;}
    }
    void nextSpot(){
        int t=penRound%2;
        aim=dive=0;
        for(int i=0;i<6;i++)men[i].v={0,0};
        men[3*(1-t)].pos={attack(t,223),mid};
        men[3*t+2].pos={attack(t,179),mid};
        b=Ball{};b.pos={attack(t,186),mid};
        enter(SpotReady);
    }
    void endPeriod(){
        charge=0;sound(Pip,1700);sound(Chime,890,7);
        if(!period)enter(Half);
        else if(knockout&&winner()<0)nextSpot();
        else enter(End);
    }
    void penalty(Input in){
        int t=penRound%2;
        if(phase==SpotReady){
            if(in.dy())aim=in.dy();
            if(in.dx())aim=0;
            if((timer>12&&in.hit(Shot|Pass))||timer>=300||(watch&&timer==34)){
                if(watch)aim=rng.pick(3)-1;
                int cpu=rng.pick(3)-1;
                if(t){dive=aim;aim=cpu;}else dive=cpu;
                men[t*3+2].kick=8;enter(SpotFly);sound(Drum,220);
            }
        }else if(phase==SpotFly){
            float q=low(22,timer)/22.f;int k=3*(1-t);
            men[k].pos.y=mid+13*dive*fminf(1,q*1.14f);
            b.pos={attack(t,186+q*(aim==dive?35:45)),mid+aim*q*13};
            if(timer>=22){
                spotGoal=aim!=dive;pen[t]+=spotGoal;++penRound;
                enter(SpotCall);sound(Crowd,spotGoal?399:530,5);sound(spotGoal?Chime:Fault,spotGoal?1030:235,7);
            }
        }else if(timer>65||(timer>16&&in.hit(Pass))){
            int remA=high(0,3-(penRound+1)/2),remB=high(0,3-penRound/2);
            if((penRound<=6&&(pen[0]>pen[1]+remB||pen[1]>pen[0]+remA))||
               (penRound>=6&&!(penRound%2)&&pen[0]!=pen[1]))enter(End);
            else nextSpot();
        }
    }
    void tick(Input in){
        ++timer;
        if(phase==Half||phase==End)return;
        if(phase==SpotReady||phase==SpotCall||phase==SpotFly){penalty(in);return;}
        if(phase==Ready){
            if(timer>=70||(timer>10&&in.hit(Pass|Shot|Run|Up|Down|Left|Right))){
                enter(Live);sound(Pip,1780,7);
            }
            return;
        }
        if(phase==Goal){
            if(timer==14||timer==27)sound(Chime,timer==14?1010:1350,6);
            if(timer>=55+(replay?stored*3:15)||(timer>12&&in.hit(Pass|Shot))){
                if(time<=0)endPeriod();else kickOff(1-scoredFor);
            }
            return;
        }
        ++ticks;++assistAge;
        for(auto p:{&press,&rush,&freezeSwitch,&runTicks,&hitPost})if(*p)--*p;
        if(!watch)user(in);
        if(b.owner>=0&&(watch||ownerSide()==1))decisions(b.owner);
        for(int i=0;i<6;i++)move(i,in);
        bodies();
        if(b.owner>=0){stats[ownerSide()].time++;dribble();}else freeBall();
        if(ticks%2==0&&phase==Live)capture();
        if(--time<=0&&phase==Live)endPeriod();
    }
};
} // namespace trio
