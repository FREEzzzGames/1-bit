#pragma once
#include "Skills.h"
namespace tide {
inline void Match::walk(int i,Point move) {
    auto &a=u[i];
    if (a.stun || a.root || move.lengthSquared()<.01f) return;
    float speed=float(a.speed)/hz;
    if (a.slow) speed*=.54f;
    if (i<6 && h[i].haste) speed*=1.32f;
    a.p=onMap(a.p+move*speed);
    if (fabsf(move.x)>.1f && !a.swing) a.facing=move.x>0?1:-1;
}

inline void Match::defense(int i) {
    Unit &a=u[i];
    if (a.attack) return;
    int j=a.aggro;
    if (j>=0 && (!opposing(i,j) || !near(a.p,u[j].p,a.range))) j=-1;
    if (a.wild()) {
        a.aggro=j;
        if (j<0) {
            if (time%hz==0) heal(i,a.maxHp/12,false);
        } else {
            strike(i,j);
            if (a.kind==Lord) {
                for (int k=0;k<6;++k) if (k!=j && u[k].alive() && near(u[k].p,a.p,44))
                    hit(i,k,a.power/2);
                pulse(a.p,44,lilac);
            }
        }
        return;
    }
    a.aggro=j;
    if (j<0) {
        int best=100000;
        for (int k=0;k<capacity;++k) {
            if ((k>=towers && k<army) || !opposing(i,k) || !near(a.p,u[k].p,a.range)) continue;
            int rank=(k<6?10000:0)+int((u[k].p-a.p).lengthSquared());
            if (rank<best) { best=rank; j=k; }
        }
    }
    if (j>=0) strike(i,j);
}
inline void Match::troop(int i) {
    Unit &a=u[i];
    if (a.stun) return;
    int enemy=1-a.side;
    int obj=front(enemy,a.lane);
    int target=-1, best=100000;
    const int sight=a.range+13;
    if (near(a.p,u[obj].p,sight)) {
        target=obj;
        best=(a.kind==Siege || a.kind==Titan || u[obj].kind==Core)?-1:3600;
    }
    for (int j=0;j<capacity && best>=0;++j) {
        if ((j>=towers && j<army) || !opposing(i,j) || !near(a.p,u[j].p,sight)) continue;
        int rank=int((u[j].p-a.p).lengthSquared())+(j<6?950:0);
        if (rank<best) { target=j; best=rank; }
    }
    if (target>=0) {
        if (near(a.p,u[target].p,a.range)) {
            if (!a.attack) strike(i,target);
        } else walk(i,(u[target].p-a.p).unit());
        return;
    }
    int sign=dir(a.side);
    float ahead=a.p.x+sign*16.f;
    Point goal=(ahead-u[obj].p.x)*sign>=0?u[obj].p:lanePoint(a.lane,ahead);
    if (u[obj].kind==Core && a.p.x*sign>293) goal=u[obj].p;
    walk(i,(goal-a.p).unit());
}
inline void Match::orders() {
    // Reconsider lanes periodically. A threatened core takes priority over river fights.
    for (int side=0;side<2;++side) {
        int main=cores+side;
        bool threat=open(main) && seek(main,u[main].p,110,false,false,-1,false)>=0;
        int pit=u[crown].alive()?crown:(u[shell].alive()?shell:-1);
        int vulnerable=weakestLane(1-side);
        int tier=side?difficulty:1;
        for (int i=side*3;i<side*3+3;++i) {
            auto &s=h[i];
            Unit &a=u[i];
            s.order=-1;
            if (threat) { s.order=main; continue; }
            if (!a.alive() || s.retreat) continue;
            int home=front(side,a.lane);
            int prey=front(1-side,vulnerable);
            if (seek(home,u[home].p,78,false,false,-1,false)>=0 && !covered(prey)) continue;
            if (prey>=cores && covered(prey)) { s.order=prey; continue; }
            if (pit>0 && a.hp*2>a.maxHp && fabsf(a.p.x)<230) {
                bool closeLane=(a.lane==1 || a.lane==(pit==crown?0:2));
                bool joins=closeLane || (tier==2 && pit==crown);
                if (tier==0 && a.lane==1 && time%sec(30)>sec(9)) joins=false;
                if (joins) s.order=pit;
            } else if (tier && time>=sec(120) && covered(prey) && a.lane==1) {
                s.order=prey;
            }
        }
    }
}
inline void Match::bot(int i) {
    auto &a=u[i];
    auto &s=h[i];
    int tier=a.side?difficulty:1;
    if (s.bought<6 && time%15==i) buy(i,builds[a.lane][s.bought]);
    if (a.stun || s.recall) return;
    if (time>=s.nextThink) {
        s.nextThink=time+(tier==0?14:tier==1?7:4)+randomInt(3);
        int sign=dir(a.side);
        int enemy=1-a.side;
        Point home=base(a.side);
        if (a.hp*100<a.maxHp*(tier==0?10:tier==1?22:29)) s.retreat=true;
        if (a.hp*10>a.maxHp*9) s.retreat=false;
        int goalTower=front(enemy,a.lane);
        Point goal=lanePoint(a.lane,a.p.x+sign*24.f);
        if ((goal.x-u[goalTower].p.x)*sign>0 || a.p.x*sign>292) goal=u[goalTower].p;
        if (s.order>=0 && u[s.order].alive()) goal=u[s.order].p;
        int target=seek(i,a.p,84,true,false,-1,false);
        bool inPit=s.order>=shell && u[s.order].alive();
        if (inPit && near(a.p,goal,80)) {
            if (target<0 || target>=6 || !near(a.p,u[target].p,a.range+8) ||
                u[s.order].hp<270) target=s.order;
        }
        int danger=-1;
        if (tier>0 || a.hp*2<a.maxHp) {
            for (int j=towers;j<shell;++j) {
                auto &t=u[j];
                if (t.side!=enemy || !t.alive() || !near(t.p,a.p,t.range+8)) continue;
                if (!covered(j) || (t.aggro==i && a.hp*3<a.maxHp*2)) {
                    danger=j;
                    break;
                }
            }
        }
        int baseId=cores+enemy;
        bool siege=open(baseId) && near(a.p,u[baseId].p,97) &&
            (covered(baseId) || u[baseId].hp<440);
        if (siege) {
            target=baseId;
            goal=near(a.p,u[baseId].p,a.range-2)?a.p:u[baseId].p;
        } else if (s.retreat) {
            goal=home;
            if (near(a.p,home,26)) goal=a.p;
            if (tier && !s.danger && !near(a.p,home,135) && target<0) s.recall=sec(3);
        } else if (danger>=0) {
            Point away=(a.p-u[danger].p).unit();
            goal=near(a.p,u[danger].p,u[danger].range+3) ? a.p+away*14 : a.p;
            if (target>=towers && target<shell) target=-1;
        } else if (target>=0) {
            Unit &b=u[target];
            int ideal=a.range-3;
            if (near(a.p,b.p,ideal)) {
                goal=a.p;
                if (tier==2 && target<6 && a.range>40 && near(a.p,b.p,ideal-12))
                    goal=a.p+(a.p-b.p).unit()*10;
            } else goal=b.p;
        }
        s.focus=target;
        s.wish=(goal-a.p).unit();
        if (target>=0 && !u[target].building()) {
            int chance=tier==0?45:tier==1?78:100;
            for (int k=2;k>=0;--k) {
                if (s.cd[k] || (k==2 && s.level<4)) continue;
                if (!near(a.p,u[target].p,s.type().skill[k].reach)) continue;
                bool important=target<6 || target==shell || target==crown || u[target].kind==Titan;
                if (k==2 && !important) continue;
                if (k==1 && !important && tier>0) continue;
                if (k==2 && (s.hero==Kest || s.hero==Sai) && u[target].hp*3>u[target].maxHp*2) continue;
                if (k==1 && (s.hero==Sola || s.hero==Neva) && !near(a.p,u[target].p,40)) continue;
                if (k==1 && s.hero==Aira && a.hp*4>a.maxHp*3) continue;
                if (s.retreat && k!=1) continue;
                if (int(randomInt(100))<chance) { cast(i,k,s.wish); break; }
            }
        }
    }
    if (!a.alive() || s.recall) return;
    walk(i,s.wish);
    if (!a.attack && s.focus>=0 && opposing(i,s.focus) && open(s.focus)
        && near(a.p,u[s.focus].p,a.range)) {
        strike(i,s.focus);
        if (tier==0) a.attack+=4;
    }
}
inline void Match::separate() {
    // Keep silhouettes and health bars readable. Heroes can slide around a blocker.
    for (int i=0;i<6;++i) {
        if (!u[i].alive()) continue;
        for (int j=i+1;j<6;++j) {
            if (!u[j].alive()) continue;
            Point d=u[j].p-u[i].p;
            if (d.lengthSquared()>=18*18) continue;
            float dist=d.norm();
            Point normal=dist>.01f?d*(1.f/dist):Point{1,0};
            Point shift=normal*((18-dist)*.5f);
            if (fabsf(normal.y)<.06f && (i==me || j==me)) shift.y=.7f;
            u[i].p=onMap(u[i].p-shift);
            u[j].p=onMap(u[j].p+shift);
        }
    }
    for (int i=army;i<capacity;++i) {
        if (!u[i].alive()) continue;
        for (int j=0;j<i;++j) {
            if ((j>=6 && j<army) || !u[j].alive()) continue;
            Point d=u[i].p-u[j].p;
            int gap=j<6?11:8;
            if (d.lengthSquared()>=gap*gap) continue;
            float dist=d.norm();
            Point step=dist>.01f?d*(1.f/dist):Point{0,1};
            step=step*((gap-dist)*(j<6?.65f:.4f));
            if (fabsf(d.y)<.1f) step.y=(i%2?.6f:-.6f);
            u[i].p=onMap(u[i].p+step);
            if (j>=army) u[j].p=onMap(u[j].p-step);
        }
    }
}
inline void Match::tick(Input input) {
    if (winner>=0) return;
    ++time;
    dec(textTime);
    for (auto &f:effects) dec(f.life);
    if ((time-1)%wavePeriod==0) wave();
    for (int id=shell;id<=crown;++id)
        if (!u[id].alive() && time>=u[id].nextSpawn) monster(id);
    for (int i=0;i<capacity;++i) {
        auto &a=u[i];
        if (i<6) {
            auto &s=h[i];
            for (int &v:s.cd) dec(v);
            dec(s.guard); dec(s.rage); dec(s.haste); dec(s.danger);
            dec(s.barrierTime); dec(s.combo); dec(s.passiveWait); dec(s.bonus);
            if (!s.barrierTime) s.barrier=0;
            if (!s.combo && s.hero==Veya) s.counter=0;
            if (time%hz==0) reward(i,3,2);
            if (!a.alive() && time>=a.nextSpawn) {
                a.p=base(a.side);
                a.restore();
                s.nextThink=time;
                s.barrier=0;
                s.counter=0;
                shield(i,a.maxHp/4,sec(3));
                if (i==me) lock=-1;
            }
            if (a.alive() && time%10==0) {
                if (near(a.p,base(a.side),30) && !s.danger) heal(i,a.maxHp/9,false);
                else if (!s.danger) heal(i,a.maxHp/100,false);
            }
        }
        if (!a.alive()) continue;
        dec(a.attack); dec(a.stun); dec(a.root); dec(a.slow); dec(a.flash); dec(a.swing);
        if (a.dotTimer>0 && --a.dotTimer%hz==0) hit(a.dotSource,i,a.dotPower);
    }
    if (time>=nextPlan) {
        nextPlan=time+hz;
        orders();
    }
    if (lock>=0 && (!opposing(me,lock) || !near(u[me].p,u[lock].p,124))) lock=-1;
    for (int n=0;n<6 && winner<0;++n) {
        int i=(time+n)%6;
        Unit &a=u[i];
        if (!a.alive()) continue;
        auto &s=h[i];
        if (i==me) {
            if (input.lock) cycleLock();
            if (input.recall) s.recall=s.recall?0:sec(3);
            if (input.move.lengthSquared()>0 || input.attack || input.farm) s.recall=0;
            if (!a.stun) {
                walk(i,input.move);
                for (int j=0;j<3;++j) if (input.spell[j]) {
                    if (j==2 && s.level<4) notify("УЛЬТА С 4 УРОВНЯ",amber);
                    else cast(i,j,input.move);
                }
                if (a.alive() && !a.attack && (input.attack || input.farm)) {
                    int id=choose(i,a.range,true,input.farm);
                    if (id>=0) strike(i,id);
                }
            }
        } else bot(i);
        if (s.recall && !--s.recall && a.alive()) {
            pulse(a.p,15,cyan);
            a.p=base(a.side);
            s.wish={};
            s.focus=-1;
            pulse(a.p,24,cyan);
        }
    }
    magic();
    for (int i=towers;i<army && winner<0;++i) if (u[i].alive()) defense(i);
    for (int n=0;n<capacity-army && winner<0;++n) {
        int i=army+(n+time)%(capacity-army);
        if (u[i].alive()) troop(i);
    }
    separate();
}
}

