#pragma once
#include "Music.h"
namespace rift {
constexpr int floorY=117;
enum Phase {Intro,Active,Stagger,Finale,After,Done};
enum Drill{Still,Cover,Spar};
struct Fighter{
    int id=0,dir=1,hp=100,tail=100,energy=0,wind=100,block=100;
    int stun=0,down=0,immune=0,blockTime=0,flash=0,stepTime=0,walk=0;
    int hitCount=0,damage=0,comboWait=0,chain=0,airHits=0;
    int lastDown=0,command=0,commandAge=0,wait=0,age=0,lastHit=0,guardAge=0;
    int poseTime=0,parry=0;
    Move move=Idle,queued=Idle;
    bool guarding=false,duck=false,running=false,fall=false,contact=false;
    float x=0,y=0,vx=0,vy=0;
    const Character& who()const{return cast[id];}
    bool air()const{return y>0||vy>0;}
    bool prone()const{return down||fall;}
    bool free()const{return !prone()&&!stun&&!blockTime&&move==Idle;}
    int lead(Move a)const{return moves[a].start+((a==Heavy||a==Wheel)?(8-who().speed)/2:0);}
    bool active()const{return move!=Idle&&age>=lead(move)&&age<lead(move)+moves[move].active;}
    int reach()const{return moves[move].range+who().span;}
    void halt(){
        move=Idle;age=0;lastHit=0;contact=false;chain=0;guarding=running=false;
    }
    void queue(Input in){
        if(lastDown)--lastDown;
        if(commandAge>0&&!--commandAge)command=0;
        if(in.hit(Down))lastDown=19;
        if(lastDown&&in.hit(Left|Right)){
            command=in.dx()*dir;commandAge=15;lastDown=0;
        }
        if(wait>0&&!--wait)queued=Idle;
        if(!in.hit(buttonsMask))return;
        if(air()&&!fall)queued=in.hit(Knee|Boot)?AirKick:AirJab;
        else if(in.hit(Power))queued=Storm;
        else if(in.hit(Grip))queued=Throw;
        else if(in.hit(First)||(command==1&&in.hit(Jab)))queued=who().one;
        else if(in.hit(Second)||(command==-1&&in.hit(Strong)))queued=who().two;
        else if(in.hit(Jab))queued=in.on(Down)?Body:Straight;
        else if(in.hit(Strong))queued=in.on(Down)?Launcher:Heavy;
        else if(in.hit(Knee))queued=in.on(Down)?LowKick:QuickKick;
        else queued=in.on(Down)?Trip:Wheel;
        command=lastDown=commandAge=0;wait=12;
    }
};
struct Orb{
    Move mode=Idle;float x=0,height=0,speed=0;int time=0;
    bool live()const{return mode!=Idle;}
};
struct Spark{float x=0,y=0,vx=0,vy=0;int age=0;Ink c=0;};
struct Impact{int attack=-1;Move move=Idle;bool ranged=false;};
struct Mind{
    int think=0,guard=0,duck=0,sequence=0,delay=0;
    uint32_t walk=0;
    Input choose(const Fighter& me,const Fighter& foe,const Orb& threat,int skill,Rng& rng){
        float dist=fabsf(me.x-foe.x);
        uint32_t front=walkKey(me.dir),back=walkKey(-me.dir);
        if(guard){--guard;return {Guard|(duck?uint32_t(Down):0u),0};}
        if(delay>0){--delay;return {walk,0};}
        if(me.stun||me.down||me.fall){sequence=0;walk=0;return {};}
        if(me.move!=Idle){
            if(me.contact&&!me.wait&&me.age>=me.lead(me.move)+2&&me.chain<3&&me.move<=QuickKick&&sequence){
                --sequence;
                return {0,me.chain<2?uint32_t(Strong):uint32_t(Boot)};
            }
            return {};
        }
        if(think>0){--think;return {walk,0};}
        think=high(3,14-skill*3)+rng.pick(8);
        walk=0;sequence=0;
        int n=rng.pick(100);
        bool incoming=threat.live()&&fabsf(threat.x-me.x)<85;
        if((incoming||(dist<58&&foe.move!=Idle))&&rng.pick(100)<22+skill*20){
            if(!incoming&&dist<41&&foe.move!=Throw&&foe.move!=Reversal&&me.who().two==Reversal&&
               rng.pick(100)<14+skill*19)return {0,Second};
            bool low=threat.mode==Faultline||(!incoming&&moves[foe.move].lane==LowHit);
            if(incoming&&n<22)return {front,Up};
            guard=9+rng.pick(14);duck=low?1:0;think=0;
            return {Guard|(low?uint32_t(Down):0u),0};
        }
        if(me.air())return dist<50&&me.vy<.8f?Input{0,Boot}:Input{};
        if(n<15-skill*4)return {};
        bool ranged=me.who().one==Bolt||me.who().one==Blast||me.who().one==Faultline;
        if(dist>54){
            if(n<35&&(ranged||dist<93||me.who().one==Warp))return {0,First};
            if(n>=85&&me.who().two!=Reversal)return {0,Second};
            walk=front|(dist>81?uint32_t(Run):0u);
            if(dist>60&&dist<120&&n>=62&&n<=78)return {walk,Up};
            return {walk,0};
        }
        think=4+rng.pick(9);
        if(me.energy>=100&&n<62)return {0,Power};
        if(dist<26&&((foe.guarding&&n<72)||n>89))return {0,Grip};
        if(foe.air()&&dist<42)return {Down,Strong};
        if(n<19){walk=back;return {back,0};}
        if(n<32){guard=rng.pick(12)+6;duck=rng.pick(2);return {Guard,0};}
        if(n>85)return {0,me.who().two==Reversal||rng.pick(2)?uint32_t(First):uint32_t(Second)};
        if(n<43)return {Down,Boot};
        if(n<51)return {front,Up};
        if(dist>40){
            if(n<61){walk=front;return {front,0};}
            return {0,n<75?uint32_t(Boot):uint32_t(Knee)};
        }
        sequence=rng.pick(4)<skill?2:rng.pick(2);
        if(n<66)return {0,Jab};
        if(n<73)return {Down,Strong};
        return {0,n<80?uint32_t(Knee):uint32_t(Strong)};
    }
};
struct Combat{
    Fighter f[2];
    Orb shot[2];
    Mind brain[2];
    Rng rng,cosmetic;
    Bus* bus=nullptr;
    Mode mode=Duel;
    Phase phase=Intro;
    int stage=0,skill=1,goal=2,round=1,limit=60,clock=0,age=0,tickNo=0,hold=0,shake=0,
        victor=-1,wins[2]={},best[2]={},inflicted[2]={},finishDelay=0,drill=0,resetIn=0;
    bool voices=true,particles=true,superFlash=false,sealed=false,sudden=false;
    Spark trail[52];int spark=0;
    void sound(Voice v,int p,int ch){if(bus)bus->emit(v,p,ch);}
    void voice(int id){if(voices)sound(Say,id,7);}
    void enter(Phase p){phase=p;age=0;}
    void startRound(int carried=100){
        for(int i=0;i<2;i++){
            int id=f[i].id,energy=f[i].energy;static constexpr Fighter fresh{};
            f[i]=fresh;f[i].id=id;f[i].x=i?172:68;f[i].dir=i?-1:1;
            f[i].energy=mode==Training?100:energy;
            shot[i]=Orb{};brain[i]=Mind{};
        }
        f[0].hp=f[0].tail=carried;
        hold=shake=resetIn=0;victor=-1;clock=limit*60;superFlash=sealed=sudden=false;
        for(auto& q:trail)q.age=0;
        enter(mode==Training?Active:Intro);
    }
    void begin(Mode m,int a,int b,int arena,int level,int target,int seconds,uint32_t seed,int hp=100){
        static constexpr Combat fresh{};*this=fresh;
        mode=m;skill=level;goal=m==Survival?1:target;limit=seconds;stage=arena;
        f[0].id=a;f[1].id=b;rng.state=seed?seed:32911;startRound(hp);
    }
    void spray(float x,float y,Ink c,int n,int d=0){
        if(!particles)return;
        for(int i=0;i<n;i++){
            auto& q=trail[spark++];if(spark==52)spark=0;
            float sx=cosmetic.noise()*2.9f,sy=cosmetic.noise()*2.4f;
            q={x,y,sx+d*1.25f,sy-.84f,9+cosmetic.pick(18),i%4?c:ice};
        }
    }
    void effects(){
        if(shake)--shake;
        for(auto& q:trail)if(q.age){
            q.x+=q.vx;q.y+=q.vy;q.vy+=.18f;--q.age;
            if(q.y>floorY){q.y=floorY;q.vy*=-.42f;q.vx*=.8f;}
        }
    }
    bool cancel(const Fighter& a,Move next)const{
        if(!a.contact||a.chain>=4||a.age<a.lead(a.move)+2)return false;
        if(a.move==Straight||a.move==Body)return next!=Throw&&next!=Reversal;
        if(a.move==QuickKick||a.move==LowKick||a.move==Heavy)
            return next==Launcher||next==Trip||next==Wheel||next>=Bolt;
        return false;
    }
    bool command(int i,Move m){
        auto& a=f[i];
        if(m==Idle||a.stun||a.blockTime||a.down||a.fall)return false;
        if(a.air()&&m!=AirJab&&m!=AirKick)return false;
        if(!a.air()&&(m==AirJab||m==AirKick))return false;
        if((m==Bolt||m==Blast||m==Faultline)&&shot[i].live())return false;
        if(m==Storm&&a.energy<100)return false;
        bool link=a.move!=Idle;
        if(link&&!cancel(a,m))return false;
        a.chain=link?a.chain+1:1;a.move=m;a.age=0;a.wait=0;a.queued=Idle;
        a.contact=false;a.lastHit=0;a.guarding=false;a.running=false;
        a.duck=m==Trip||m==Body||m==LowKick||m==Launcher;
        if(m==Storm){
            if(mode!=Training)a.energy=0;
            hold=7;superFlash=true;shake=4;voice(9);spray(a.x,floorY-31,a.who().light,22);
        }
        if(m==Reversal)sound(Bell,740,5);
        if(m==Warp){a.immune=12;spray(a.x,floorY-25,a.who().light,23);}
        if(m>=Bolt&&m!=Reversal)sound(Shock,497+20*a.id,4);
        return true;
    }
    void animate(int i,Input in){
        auto& a=f[i];auto& rival=f[1-i];
        for(auto p:{&a.stun,&a.immune,&a.blockTime,&a.flash,&a.parry,&a.comboWait})if(*p)--*p;
        if(!a.comboWait)a.hitCount=a.damage=0;
        if(a.tail>a.hp&&tickNo%2==0)--a.tail;
        if(a.down){
            if(!--a.down){a.immune=9;a.airHits=0;}
            a.vx*=.72f;return;
        }
        if(a.free()&&!a.air())a.dir=rival.x>=a.x?1:-1;
        a.running=false;
        if(a.free()){
            a.guarding=in.on(Guard|SpaceKey)&&!a.air()&&a.block>0;
            a.duck=in.on(Down)&&!a.air();
            a.guardAge=a.guarding?a.guardAge+1:0;
        }
        if(a.wait)command(i,a.queued);
        if(a.free()&&!a.air()){
            float speed=.69f+.044f*a.who().speed;
            int dx=in.dx();
            if(a.duck||a.guarding)dx=0;
            a.running=in.on(Run)&&dx==a.dir&&a.wind>=2;
            if(a.running)speed*=1.96f;
            if(dx!=a.dir)speed*=.82f;
            a.vx=approach(a.vx,dx*speed,.46f);
            if(in.hit(Up)&&!a.guarding){
                a.duck=false;a.vy=4.52f;a.vx=dx*(a.running?2.16f:1.55f);
                sound(Swish,560,5);
            }
            if(dx)a.stepTime=(a.stepTime+(a.running?2:1))%720;
            a.walk=dx;
        }else if(!a.air()){
            a.walk=0;a.vx*=a.stun||a.blockTime?.68f:.50f;
        }
        if(a.running)a.wind=high(0,a.wind-2);
        else if(tickNo%2==0)a.wind=low(100,a.wind+1);
        if(!a.guarding&&!a.blockTime&&tickNo%2==0)a.block=low(100,a.block+1);
        if(a.move!=Idle){
            ++a.age;Move m=a.move;int lead=a.lead(m);int dt=a.age-lead;
            if(dt==-2&&m<Throw)sound(Swish,m==Wheel?690:910,4);
            if(m==Launcher&&dt>=-2)a.duck=false;
            if(m==Warp&&dt==-2){
                a.x=bound(rival.x+rival.dir*(-26.f),16.f,224.f);
                if(fabsf(a.x-rival.x)<19)a.x=rival.x+rival.dir*26.f;
                a.dir=a.x<rival.x?1:-1;spray(a.x,floorY-30,a.who().light,18);
            }
            if(dt==0){
                if(m==Arc)a.vy=3.15f;
                if(m==Bolt||m==Faultline||m==Blast){
                    auto& q=shot[i];
                    q.mode=m;q.x=a.x+19*a.dir;q.height=moves[m].height;
                    q.speed=a.dir*(m==Bolt?3.05f:m==Faultline?2.45f:2.6f);q.time=0;
                    sound(Shock,758,4);
                }
            }
            if(a.active()){
                if(m==Drive||m==Storm)a.vx=a.dir*(m==Drive?3.2f:3.85f);
                if(m==Spiral)a.vx=a.dir*1.1f;
                if(m==Arc)a.vx=a.dir*1.5f;
                if(m==Reversal&&a.parry)a.vx=a.dir*1.2f;
            }else if(dt<0&&(m==Heavy||m==Wheel||m==QuickKick))a.vx=.78f*a.dir;
            if(a.age>=lead+moves[m].active+moves[m].recover)a.halt();
        }
        a.x+=a.vx;
        if(a.air()){
            a.y+=a.vy;a.vy-=.26f;
            if(a.y<=0){
                a.y=a.vy=0;a.vx*=.3f;a.airHits=0;
                if(a.fall){
                    a.fall=false;a.down=21;a.stun=0;
                    shake=high(shake,4);spray(a.x,floorY-2,fog,6);sound(Drum,99,5);
                }
                if(a.move==AirJab||a.move==AirKick)a.halt();
            }
        }
        a.x=bound(a.x,14.f,226.f);a.poseTime=(a.poseTime+1)%1440;
    }
    void separate(){
        auto& a=f[0];auto& b=f[1];
        if(a.down||b.down||fabsf(a.y-b.y)>22)return;
        float delta=b.x-a.x,dist=fabsf(delta);
        if(dist>=20)return;
        int d=delta==0?a.dir:(delta>0?1:-1);
        float shift=(20-dist)*.5f;
        a.x=bound(a.x-shift*d,14.f,226.f);b.x=bound(b.x+shift*d,14.f,226.f);
        if(fabsf(b.x-a.x)<19.99f){
            if(a.x<=14||a.x>=226)b.x=a.x+20*d;
            else a.x=b.x-20*d;
        }
    }
    bool touches(int attacker,Move move,bool projectile)const{
        const Fighter& a=f[attacker];const Fighter& b=f[1-attacker];
        if(b.down||b.immune||b.airHits>=3||b.hp==0)return false;
        auto& spec=moves[move];
        float dy=0;
        if(projectile){
            auto& q=shot[attacker];if(fabsf(q.x-b.x)>12)return false;
            dy=q.height-b.y;
        }else{
            float gap=(b.x-a.x)*a.dir;
            if(gap<-3||gap>spec.range+a.who().span)return false;
            if(move==Throw)return !b.air()&&!b.stun&&!b.blockTime;
            dy=spec.height+a.y-b.y;
        }
        if(spec.lane==High&&b.duck&&b.y==0&&!b.fall)return false;
        float highBox=b.duck?37.f:63.f;
        if(move==Launcher||move==Arc)return dy>=-8&&dy<highBox+21;
        if(spec.lane==Overhead)return dy>=-5&&dy<highBox+21;
        return dy>=-3&&dy<highBox+4;
    }
    bool multi(Move m)const{return m==Spiral||m==Storm;}
    void hit(int i,Move m,bool projectile=false,bool riposte=false){
        auto& a=f[i];auto& b=f[1-i];auto& spec=moves[m];
        if(b.hp==0)return;
        int dir=projectile?(shot[i].speed>0?1:-1):a.dir;
        if(!projectile)a.lastHit=a.age;
        if(!projectile&&!riposte&&b.move==Reversal&&b.active()&&!b.contact&&m!=Throw){
            b.parry=10;b.contact=true;a.halt();hit(1-i,Reversal,false,true);return;
        }
        bool guard=b.guarding&&m!=Throw&&
            !(spec.lane==LowHit&&!b.duck)&&!(spec.lane==Overhead&&b.duck);
        float px=b.x-dir*6,py=floorY-b.y-bound(float(spec.height),7.f,b.duck?35.f:54.f);
        if(guard){
            bool perfect=b.guardAge>0&&b.guardAge<=5;
            if(!perfect)b.block=high(0,b.block-(spec.force+5));
            if(b.block||perfect){
                b.blockTime=perfect?4:9;b.vx=dir*(perfect?.35f:1.4f);
                if(m>=Bolt&&!perfect)b.hp=high(1,b.hp-1);
                b.energy=low(100,b.energy+(perfect?9:3));
                hold=3;shake=2;sound(Bell,perfect?812:415,5);spray(px,py,opal,12,dir);
                return;
            }
            b.guarding=false;b.stun=30;
        }
        if(!projectile){
            a.contact=true;
            if(m==Straight||m==Body||m==Heavy||m==QuickKick)a.x=bound(a.x+2.6f*a.dir,14.f,226.f);
        }
        bool finalBlow=multi(m)&&a.age>=a.lead(m)+10;
        int power=spec.force+(finalBlow?3:0);
        int amount=high(2,(power*(100+(a.who().strength-7)*4-(b.who().armor-7)*3)+50)/100);
        if(a.comboWait&&a.hitCount>=2)amount=high(2,amount*(a.hitCount>=4?55:78)/100);
        amount=low(amount,b.hp);
        b.hp-=amount;
        ++a.hitCount;a.damage+=amount;a.comboWait=32;
        best[i]=high(best[i],a.hitCount);inflicted[i]+=amount;
        b.hitCount=b.comboWait=b.damage=0;
        b.halt();b.duck=false;b.wait=0;b.queued=Idle;b.flash=6;
        b.stun=high(b.stun,spec.stun);b.vx=dir*spec.push*.78f;
        int lift=finalBlow?5:spec.lift;
        if(!b.hp)lift=high(lift,4);
        if(lift||b.air()){
            if(b.air())++b.airHits;
            b.fall=true;b.vy=lift>5?4.65f:lift>2?3.20f:lift?1.9f:1.3f;
            b.vx=dir*(m==Throw?3.1f:m==Launcher||m==Arc?1.08f:1.65f);
            if(m==Throw){
                // Switch sides when there's landing room behind the thrower.
                float landing=a.x-dir*21;
                if(landing>=14&&landing<=226){b.x=landing;b.vx=-dir*3.f;b.dir=dir;a.dir=-dir;}
            }
        }
        if(m!=Storm)a.energy=low(100,a.energy+7+amount/2);
        b.energy=low(100,b.energy+amount+3);
        if(mode==Training)f[0].energy=100;
        shake=amount>10?8:4;hold=multi(m)?3:amount>10?7:4;
        sound(amount>=9?Crash:Punch,amount>=9?126+rng.pick(36):175+rng.pick(55),5);
        sound(Drum,125,6);
        spray(px,py,m>=Bolt?a.who().light:amber,amount>10?19:12,dir);
    }
    void collide(){
        for(int i=0;i<2;i++)if(shot[i].live()){
            auto& q=shot[i];q.x+=q.speed;++q.time;
            if(q.x<-8||q.x>248||q.time>145)q.mode=Idle;
        }
        if(shot[0].live()&&shot[1].live()&&fabsf(shot[0].x-shot[1].x)<11&&fabsf(shot[0].height-shot[1].height)<15){
            spray(shot[0].x,floorY-shot[0].height,opal,21);shot[0].mode=shot[1].mode=Idle;
            hold=4;shake=4;sound(Shock,314,6);
        }
        for(int i=0;i<2;i++)if(shot[i].live()&&touches(i,shot[i].mode,true)){
            hit(i,shot[i].mode,true);shot[i].mode=Idle;
            if(!f[1-i].hp)return;
        }
        int first=tickNo&1;
        for(int n=0;n<2;n++){
            int i=n^first;auto& a=f[i];Move m=a.move;
            if(m==Idle||m==Reversal||m==Bolt||m==Blast||m==Faultline||!a.active())continue;
            if(a.lastHit&&(!multi(m)||a.age-a.lastHit<6))continue;
            if(touches(i,m,false))hit(i,m);
        }
    }
    void resolve(int v){
        victor=v;++wins[v];hold=0;
        for(int i=0;i<2;i++){
            shot[i].mode=Idle;f[i].halt();f[i].duck=false;f[i].blockTime=f[i].stun=f[i].down=0;
            f[i].y=f[i].vx=f[i].vy=0;f[i].fall=false;
            f[i].dir=f[i].x<=f[1-i].x?1:-1;
        }
        if(wins[v]>=goal&&!f[1-v].hp){
            enter(Stagger);finishDelay=64+rng.pick(44);voice(5);sound(Crash,94,5);
        }else{enter(After);voice(5);}
    }
    void tick(Input p,Input second={},bool demo=false){
        ++age;effects();
        if(phase==Done)return;
        if(phase==Intro){
            if(age==1&&(round<=3||round==goal*2-1))voice(round>=goal*2-1&&round>1?3:round-1);
            if(age==63){voice(4);sound(Drum,116,5);}
            if(age>=89)enter(Active);
            return;
        }
        if(phase==Stagger){
            Input in=victor?second:p;
            bool cpu=demo||(victor&&mode!=Versus);
            if(age>10&&((!cpu&&in.hit(Power|First|Second))||(cpu&&age==finishDelay))){
                sealed=true;enter(Finale);voice(8);sound(Shock,302,5);
            }else if(age>204)enter(After);
            return;
        }
        if(phase==Finale){
            auto& v=f[victor];auto& loser=f[1-victor];
            if(age==36||age==58){shake=10;sound(Crash,92,5);spray(loser.x,83,v.who().light,39);}
            if(age>=35&&age<85&&age%3==0)spray(loser.x,83,v.who().color,5);
            if(age>=104)enter(After);
            return;
        }
        if(phase==After){
            if(age==17&&wins[victor]>=goal)voice(victor==0||mode==Versus?6:7);
            if(age>=89||(age>35&&p.hit(Jab|SpaceKey))){
                if(wins[victor]>=goal)enter(Done);else{++round;startRound();}
            }
            return;
        }
        if(mode==Training){
            if(p.hit(Reset)){startRound();return;}
            if(p.hit(Bot))drill=(drill+1)%3;
            if(resetIn){if(!--resetIn)startRound();return;}
        }
        Input input[2]={p,second};
        for(int i=0;i<2;i++){
            if(demo||(i&&mode!=Versus)){
                if(mode==Training&&drill!=Spar)input[i]=drill==Cover?Input{Guard,0}:Input{};
                else if(!hold)input[i]=brain[i].choose(f[i],f[1-i],shot[1-i],demo?2:skill,rng);
            }
            if(!hold||input[i].tap)f[i].queue(input[i]);
        }
        if(hold>0){--hold;return;}
        ++tickNo;superFlash=false;
        animate(0,input[0]);animate(1,input[1]);separate();collide();
        if(mode==Training){
            if(!f[0].hp||!f[1].hp)resetIn=54;
            return;
        }
        if(!f[0].hp||!f[1].hp){resolve(f[0].hp>0?0:1);return;}
        if(!sudden&&--clock<=0){
            if(f[0].hp==f[1].hp){sudden=true;voice(11);}
            else resolve(f[0].hp>f[1].hp?0:1);
        }else if(sudden&&f[0].hp!=f[1].hp)resolve(f[0].hp>f[1].hp?0:1);
    }
};
} // namespace rift
