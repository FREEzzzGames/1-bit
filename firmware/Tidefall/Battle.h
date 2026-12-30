#pragma once
#include "Roster.h"
#include <stdio.h>
#include <new>

namespace tide {
enum Kind { Champion, Tower, Core, Turtle, Lord, Guard, Archer, Siege, Titan };
enum FxKind { Bolt, Pulse, Slash, Hit, Heal, Fall, Blip };
enum ZoneKind { Spin, Eruption, Meteors, Blizzard, Gravity, Trap, Toxic, Barrage };
enum MissileKind { Fire, Spear, Orb, Fan, Sun, Pin, Hammer };
enum Sound { Silent, Swing, Arrow, Hurt, Cast, Level, Ultimate, Break, Slain, Boss, Win, Loss };
constexpr int towers=6, cores=24, shell=26, crown=27, army=28, capacity=124;
constexpr int tower(int side,int lane,int rank) { return towers+side*9+lane*3+rank; }
constexpr int firstTurtle=sec(55), firstLord=sec(150);
constexpr int campRadius=76;
constexpr int wavePeriod=sec(14);

struct Unit {
    Point p;
    Kind kind=Guard;
    int side=0, lane=0, hp=0, maxHp=0, power=0, range=0, delay=0, speed=0;
    int attack=0, stun=0, root=0, slow=0, flash=0, swing=0, facing=1;
    int dotTimer=0, dotSource=-1, dotPower=0, nextSpawn=0, aggro=-1;
    bool alive() const { return hp>0; }
    bool building() const { return kind==Tower || kind==Core; }
    bool wild() const { return kind==Lord || kind==Turtle; }
    void restore() {
        hp=maxHp;
        attack=stun=root=slow=flash=swing=dotTimer=0;
        aggro=-1;
    }
};
struct ChampionState {
    int hero=0, level=1, xp=0, gold=0, gear[6]={}, bought=0;
    int kills=0, deaths=0, assists=0, lastHit[6]={};
    int cd[3]={}, barrier=0, barrierTime=0, haste=0, guard=0, rage=0;
    int counter=0, combo=0, passiveWait=0, bonus=0, recall=0, danger=0;
    int nextThink=0, focus=-1, order=-1;
    bool retreat=false;
    Point wish={};
    const Hero &type() const { return roster[hero]; }
    int threshold() const { return 64+level*14; }
    int cooldown(int slot) const {
        return sec(type().skill[slot].cooldown)*(100-12*gear[3])/100;
    }
};
struct Fx {
    Point a,b;
    Color color;
    int life=0, total=0, amount=0;
    FxKind kind=Pulse;
};
struct Zone {
    int owner=0, life=0, radius=0, power=0, gap=0, wait=0;
    Point p;
    ZoneKind kind=Spin;
};
struct Missile {
    int owner=0, left=0, power=0, radius=0;
    Point p,v;
    MissileKind kind=Fire;
    uint32_t touched[4]={};
};
struct Input {
    Point move;
    bool attack=false, farm=false, recall=false, lock=false;
    bool spell[3]={};
};
struct Match {
    Unit u[capacity];
    ChampionState h[6];
    Zone zones[18];
    Missile shots[32];
    Fx effects[60];
    int fxIndex=0, time=0, me=0, difficulty=1, winner=-1, lock=-1;
    int score[2]={}, bossKills[2]={}, turretKills[2]={};
    int nextPlan=0, textTime=0, priority=0;
    uint32_t rng=1;
    char banner[90]={};
    Color noticeColor=paper;
    Sound sound=Silent;

    uint32_t randomInt(uint32_t n) {
        rng=rng*1664525u+1013904223u;
        return uint32_t((uint64_t(rng)*n)>>32);
    }
    void notify(const char *msg,Color c,int value=1) {
        if (value<priority && textTime>0) return;
        snprintf(banner,sizeof banner,"%s",msg);
        textTime=value>1 ? 55 : 32;
        priority=value;
        noticeColor=c;
    }
    void cue(Sound s) { if (s>sound) sound=s; }
    void fx(FxKind kind,Point a,Point b,Color c,int ticks,int n=0) {
        effects[fxIndex]={a,b,c,ticks,ticks,n,kind};
        fxIndex=(fxIndex+1)%60;
    }
    void pulse(Point p,int radius,Color color,int ticks=9) {
        fx(Pulse,p,p,color,ticks,radius);
    }
    void stats(int i) {
        auto &s=h[i];
        auto &a=u[i];
        const Hero &r=s.type();
        int old=a.maxHp;
        a.maxHp=r.health+(s.level-1)*60+s.gear[1]*240;
        if (a.alive()) a.hp+=a.maxHp-old;
        a.power=r.power*(100+(s.level-1)*7+18*s.gear[0])/100;
        a.speed=r.speed+s.gear[2]*7;
        a.delay=r.delay*100/(100+18*s.gear[4]);
        a.range=r.range;
    }
    void reward(int i,int gold,int xp) {
        auto &s=h[i];
        s.gold+=gold;
        s.xp+=xp;
        while (s.level<12 && s.xp>=s.threshold()) {
            s.xp-=s.threshold();
            ++s.level;
            stats(i);
            if (i==me) {
                cue(Level);
                notify(s.level==4 ? "L / УЛЬТА ГОТОВА" : "УРОВЕНЬ +1",amber);
                pulse(u[i].p,19,amber);
            }
        }
        if (s.level==12) s.xp=s.threshold();
    }
    bool buy(int i,int item) {
        auto &s=h[i];
        if (item<0 || item>=6 || s.bought>=6 || s.gear[item]>=2 ||
            s.gold<market[item].cost) return false;
        s.gold-=market[item].cost;
        ++s.gear[item];
        ++s.bought;
        stats(i);
        if (i==me) cue(Level);
        return true;
    }
    int front(int side,int lane) const {
        for (int n=0;n<3;++n) {
            int id=tower(side,lane,n);
            if (u[id].alive()) return id;
        }
        return cores+side;
    }
    bool open(int id) const {
        const Unit &a=u[id];
        if (a.kind==Tower) return front(a.side,a.lane)==id;
        if (a.kind==Core) {
            for (int l=0;l<3;++l) if (front(a.side,l)==id) return true;
            return false;
        }
        return true;
    }
    bool covered(int id) const {
        const Unit &a=u[id];
        for (int k=army;k<capacity;++k)
            if (u[k].alive() && u[k].side!=a.side && near(a.p,u[k].p,a.range+5)) return true;
        return false;
    }
    void monster(int id) {
        auto &a=u[id];
        bool lord=id==crown;
        a.side=2;
        a.kind=lord ? Lord : Turtle;
        a.p={0,lord?-66.f:66.f};
        a.maxHp=(lord?2650:1480)+time/sec(3)*5;
        a.power=(lord?87:49)+time/sec(12);
        a.range=campRadius;
        a.delay=lord?23:27;
        a.restore();
        notify(lord ? "ЛОРД НА РЕКЕ" : "ЧЕРЕПАХА НА РЕКЕ",lord?lilac:lime,2);
        pulse(a.p,30,amber,16);
        cue(Boss);
    }
    void soldier(int side,int lane,Kind kind,int pos=0) {
        int i=army;
        while (i<capacity && u[i].alive()) ++i;
        if (i==capacity) return;
        Unit &a=u[i];
        a=Unit{};
        a.kind=kind;
        a.side=side;
        a.facing=dir(side);
        a.lane=lane;
        a.p=lanePoint(lane,(-380.f-pos*10)*dir(side));
        int growth=time/sec(40);
        bool cannon=kind==Siege, archer=kind==Archer;
        a.maxHp=(cannon ? 380 : archer ? 168 : 235)+growth*21;
        a.power=(cannon ? 43 : archer ? 25 : 19)+growth*3;
        a.delay=cannon?30:24;
        a.range=cannon?54:archer?45:15;
        a.speed=30;
        if (front(1-side,lane)==cores+1-side && !archer) {
            a.maxHp+=cannon?460:110;
            a.power+=cannon?44:15;
        }
        if (kind==Titan) {
            a.maxHp=2750+growth*190;
            a.power=165+growth*8;
            a.p=lanePoint(lane,-dir(side)*86.f);
            a.delay=23;
            a.range=30;
            a.speed=33;
        }
        a.restore();
    }
    void wave() {
        int n=(time-1)/wavePeriod;
        for (int s=0;s<2;++s) for (int l=0;l<3;++l) {
            soldier(s,l,Guard);
            soldier(s,l,Guard,1);
            soldier(s,l,Archer,2);
            if (n%3==2 || time>=sec(300) || front(1-s,l)==cores+1-s) soldier(s,l,Siege,3);
        }
    }
    void begin(int selected,int tier,uint32_t seed) {
        // Recreate in place: the whole match is larger than the Arduino task stack.
        this->~Match();
        new (this) Match();
        rng=seed;
        me=selected/4;
        difficulty=tier;
        for (int side=0;side<2;++side) {
            auto &b=u[cores+side];
            b.kind=Core;
            b.side=side;
            b.p=base(side);
            b.maxHp=2200;
            b.power=137;
            b.range=72;
            b.delay=21;
            b.restore();
            for (int lane=0;lane<3;++lane) {
                int i=3*side+lane;
                Unit &a=u[i];
                int pick=lane*4+randomInt(4);
                if (i==me) pick=selected;
                if (side && pick==h[lane].hero) pick=lane*4+(pick+1+int(randomInt(3)))%4;
                h[i].hero=pick;
                a.side=side;
                a.kind=Champion;
                a.lane=lane;
                a.facing=dir(side);
                a.p=lanePoint(lane,-364.f*dir(side));
                stats(i);
                a.restore();
                for (int n=0;n<3;++n) {
                    Unit &t=u[tower(side,lane,n)];
                    t.kind=Tower;
                    t.side=side;
                    t.lane=lane;
                    t.p=lanePoint(lane,-dir(side)*(108.f+92.f*n));
                    t.maxHp=1500+n*230;
                    t.power=118+n*14;
                    t.range=74;
                    t.delay=22;
                    t.restore();
                }
            }
        }
        u[shell].nextSpawn=firstTurtle;
        u[crown].nextSpawn=firstLord;
    }
    void shield(int i,int hp,int life) {
        auto &s=h[i];
        s.barrier=smaller(s.barrier+hp,u[i].maxHp*55/100);
        s.barrierTime=larger(s.barrierTime,life);
        pulse(u[i].p,14,cyan);
    }
    void heal(int i,int hp,bool show=true) {
        Unit &a=u[i];
        if (!a.alive() || a.hp>=a.maxHp) return;
        int n=smaller(a.maxHp-a.hp,hp);
        a.hp+=n;
        if (show && n>=18) fx(Heal,a.p,a.p,lime,13,n);
    }
    int weakestLane(int side) const {
        int weakest=1, best=100000;
        for (int l=0;l<3;++l) {
            int left=0;
            for (int n=0;n<3;++n) left+=u[tower(side,l,n)].hp;
            if (left<best) { best=left; weakest=l; }
        }
        return weakest;
    }
    void death(int id,int attacker) {
        auto &a=u[id];
        int side=u[attacker].side;
        int owner=attacker<6 ? attacker : -1;
        a.hp=0;
        fx(Fall,a.p,a.p,teamColor(a.side),14,a.building()?30:13);
        if (lock==id) lock=-1;
        if (owner>=0 && h[owner].hero==Sai) {
            for (int &v:h[owner].cd) v=larger(0,v-(id<6?sec(4):sec(1)));
        }
        if (id<6) {
            auto &dead=h[id];
            ++dead.deaths;
            dead.recall=dead.barrier=dead.barrierTime=0;
            dead.guard=dead.rage=dead.bonus=dead.haste=0;
            dead.focus=dead.order=-1;
            dead.retreat=false;
            a.nextSpawn=time+sec(5+dead.level+smaller(12,time/sec(55)));
            if (side>=2 || owner<0) {
                int last=0;
                for (int k=0;k<6;++k) if (dead.lastHit[k]>last && time-dead.lastHit[k]<sec(6)) {
                    owner=k;
                    last=dead.lastHit[k];
                }
            }
            if (owner>=0) {
                ++score[u[owner].side];
                ++h[owner].kills;
                reward(owner,125,75);
                for (int i=0;i<6;++i) if (i!=owner && dead.lastHit[i]>0 && time-dead.lastHit[i]<sec(6)) {
                    ++h[i].assists;
                    reward(i,55,40);
                }
            }
            for (int &v:dead.lastHit) v=0;
            char line[80];
            snprintf(line,sizeof line,"%s / %s",dead.type().name,a.side?"ПОВЕРЖЕН":"ПОГИБАЕТ");
            notify(line,a.side?cyan:coral,2);
            cue(Slain);
        } else if (a.kind==Core) {
            winner=1-a.side;
            cue(winner?Loss:Win);
        } else if (a.kind==Tower) {
            ++turretKills[side];
            for (int i=side*3;i<side*3+3;++i) reward(i,68,35);
            notify(side?"НАША БАШНЯ ПАЛА":"БАШНЯ ВРАГА ПАЛА",teamColor(side),2);
            cue(Break);
        } else if (a.wild()) {
            bool lord=id==crown;
            a.nextSpawn=time+sec(lord?140:95);
            ++bossKills[side];
            for (int i=side*3;i<side*3+3;++i) {
                reward(i,lord?100:80,lord?90:65);
                if (!lord && u[i].alive()) shield(i,u[i].maxHp/4,sec(40));
            }
            if (lord) {
                int lane=weakestLane(1-side);
                soldier(side,lane,Titan);
                char line[80];
                const char *names[]={"ВЕРХ","ЦЕНТР","НИЗ"};
                snprintf(line,sizeof line,"%s ЛОРД / %s",side?"ИХ":"НАШ",names[lane]);
                notify(line,teamColor(side),3);
            } else notify(side?"ЩИТ У ВРАГА":"ЩИТ ЧЕРЕПАХИ",teamColor(side),3);
            cue(Boss);
        } else {
            for (int i=side*3;i<side*3+3;++i) {
                if (i==owner || (u[i].alive() && near(u[i].p,a.p,106)))
                    reward(i,(i==owner?32:17)+(a.kind==Siege?18:0),a.kind==Titan?95:30);
            }
        }
    }
    bool opposing(int from,int to) const {
        return u[to].alive() && u[from].side!=u[to].side;
    }
    bool canHit(int from,int to) const {
        return opposing(from,to) && !u[to].building() &&
            (!u[to].wild() || (from<6 && near(u[from].p,u[to].p,campRadius)));
    }
    void hit(int from,int id,int amount,bool reflectable=true) {
        auto &a=u[id];
        auto &b=u[from];
        if (!opposing(from,id) || winner>=0 || !open(id)) return;
        if (a.building()) {
            if (!covered(id)) amount=larger(1,amount/6);
            if (a.kind==Core && time>sec(300)) {
                amount+=amount*smaller(6,(time-sec(300))/sec(45)+1)/2;
            }
            if (b.kind==Siege || b.kind==Titan) amount=amount*3/2;
        }
        if (a.wild()) {
            if (from>=6 || !near(a.p,b.p,campRadius)) return;
            a.aggro=from;
        }
        int bounce=0;
        if (id<6) {
            auto &s=h[id];
            s.recall=0;
            s.danger=sec(4);
            if (from<6) {
                s.lastHit[from]=time;
                for (int j=towers;j<shell;++j)
                    if (u[j].alive() && u[j].side==a.side && near(b.p,u[j].p,u[j].range))
                        u[j].aggro=from;
            }
            if (s.hero==Thorn && !s.passiveWait && ++s.counter>=4) {
                shield(id,a.maxHp/10,sec(4));
                s.counter=0;
                s.passiveWait=sec(6);
            }
            if (s.guard) {
                amount=amount*55/100;
                if (reflectable && !b.building() && b.alive()) bounce=amount*2/3;
            }
            if (s.hero==Bran && a.hp*5<a.maxHp*2) amount=amount*3/4;
            int blocked=smaller(amount,s.barrier);
            amount-=blocked;
            s.barrier-=blocked;
            if (id==me && amount>35) cue(Hurt);
        }
        a.flash=3;
        if (amount>0) {
            a.hp-=amount;
            if (from==me || id==me || a.wild())
                fx(Hit,a.p,a.p,id==me?coral:paper,12,amount);
            if (a.hp<=0) death(id,from);
        }
        if (bounce>0) hit(id,from,bounce,false);
    }
    int seek(int from,Point center,int range,bool structures,bool farming=false,
             int except=-1,bool monsters=true) const {
        int result=-1;
        int best=10000000;
        for (int j=0;j<capacity;++j) {
            const auto &a=u[j];
            if (j==except || !opposing(from,j) || !near(a.p,center,range)) continue;
            if (a.building() && (!structures || !open(j))) continue;
            if (a.wild() && (!monsters || from>=6 || !near(a.p,u[from].p,campRadius))) continue;
            if (a.wild() && from==me && fabsf(a.p.y-u[from].p.y)>47) continue;
            int rank=j<6?0:a.wild()?1:a.kind==Titan?2:a.building()?4:3;
            if (farming) rank=a.building()?0:a.wild()?1:j<6?3:2;
            int weight=rank*50000+int((a.p-center).lengthSquared())+a.hp*2;
            if (weight<best) { best=weight; result=j; }
        }
        return result;
    }
    int choose(int i,int reach,bool structures,bool farm=false) const {
        int selected=i==me ? lock : h[i].focus;
        if (!farm && selected>=0 && opposing(i,selected) && near(u[i].p,u[selected].p,reach)
            && (structures || !u[selected].building()) && open(selected)
            && (!u[selected].wild() || near(u[i].p,u[selected].p,campRadius))) return selected;
        return seek(i,u[i].p,reach,structures,farm,-1,i==me || h[i].order>=shell);
    }
    void cycleLock() {
        for (int j=lock+1;j<army;++j) {
            if (j>=6 && j<shell) continue;
            if (opposing(me,j) && near(u[me].p,u[j].p,115)) {
                lock=j;
                return;
            }
        }
        lock=-1;
        notify("АВТОЦЕЛЬ",dim);
    }
    void strike(int i,int id);
    void spellHit(int i,int id,int damage,int stun=0,int slow=0,int root=0);
    void area(int i,Point p,int radius,int damage,int stun=0,int slow=0,bool pull=false);
    void shoot(int i,Point aim,MissileKind kind,int distance,int power,int radius);
    void zone(int i,ZoneKind kind,Point center,int radius,int power,int duration,int gap,int wait);
    void cast(int i,int slot,Point move);
    void magic();
    void orders();
    void bot(int i);
    void walk(int i,Point direction);
    void troop(int i);
    void separate();
    void defense(int i);
    void tick(Input input);
};
}

