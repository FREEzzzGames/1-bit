#pragma once
#include "Battle.h"
namespace tide {
inline void Match::strike(int i,int id) {
    Unit &a=u[i], &b=u[id];
    int damage=a.power;
    a.attack=a.delay;
    a.swing=5;
    a.facing=b.p.x<a.p.x?-1:1;
    Color c=teamColor(a.side);
    if (i<6) {
        auto &s=h[i];
        c=s.type().hue;
        if (s.rage) a.attack=a.attack*2/3;
        if (!b.building()) {
            switch(s.hero) {
            case Rune:
                if (++s.counter==3) { s.counter=0; heal(i,a.maxHp/12); }
                break;
            case Sai:
                if (s.rage) heal(i,damage/2);
                break;
            case Neva:
                if (++s.counter==3) {
                    if (!b.wild()) b.root=25;
                    s.counter=0;
                    pulse(b.p,10,cyan);
                }
                break;
            case Volt:
                if (++s.counter==3) {
                    int j=seek(i,b.p,38,false,false,id,false);
                    if (j>=0) {
                        fx(Bolt,b.p,u[j].p,amber,5);
                        hit(i,j,damage);
                    }
                    s.counter=0;
                }
                break;
            case Sola:
                if (++s.counter==3) { damage*=2; s.counter=0; }
                if (s.bonus) { damage+=a.power; s.bonus=0; }
                break;
            case Moss:
                b.dotTimer=sec(3);
                b.dotPower=damage/4;
                b.dotSource=i;
                break;
            case Veya:
                s.counter=smaller(5,s.counter+1);
                s.combo=sec(2);
                a.attack=larger(6,a.attack-s.counter);
                break;
            case Kest:
                if (!near(a.p,b.p,48)) damage+=damage/3;
                break;
            default: break;
            }
            if (s.gear[5]) heal(i,damage*s.gear[5]/10);
        }
        if (i==me) cue(a.range>30?Arrow:Swing);
    }
    if (a.kind==Titan && !b.building()) {
        area(i,b.p,24,damage,6);
        return;
    }
    fx(a.range>=35?Bolt:Slash,a.p,b.p,c,6);
    hit(i,id,damage);
}
inline void Match::spellHit(int i,int id,int damage,int stun,int slow,int root) {
    if (!canHit(i,id)) return;
    auto &b=u[id];
    if (!b.wild() && b.kind!=Titan) {
        b.stun=larger(b.stun,stun);
        b.slow=larger(b.slow,slow);
        b.root=larger(b.root,root);
    }
    if (i<6 && h[i].hero==Iris) {
        b.dotSource=i;
        b.dotPower=u[i].power/3;
        b.dotTimer=sec(3);
    }
    hit(i,id,damage);
}
inline void Match::area(int i,Point p,int radius,int damage,int stun,int slow,bool pull) {
    pulse(p,radius,i<6?h[i].type().hue:amber);
    for (int j=0;j<capacity;++j) {
        auto &b=u[j];
        if (!near(p,b.p,radius) || !canHit(i,j)) continue;
        if (pull && !b.wild() && b.kind!=Titan) b.p=approach(b.p,p,18);
        spellHit(i,j,damage,stun,slow);
    }
}
inline void Match::shoot(int i,Point aim,MissileKind kind,int distance,int power,int radius) {
    for (auto &m:shots) if (m.left<=0) {
        m=Missile{};
        m.owner=i;
        m.p=u[i].p;
        m.v=aim*7;
        m.kind=kind;
        m.left=(distance+6)/7;
        m.power=power;
        m.radius=radius;
        return;
    }
}
inline void Match::zone(int i,ZoneKind kind,Point center,int radius,int power,int duration,int gap,int wait) {
    for (auto &z:zones) if (!z.life) {
        z={i,duration,radius,power,gap,wait,center,kind};
        return;
    }
}
inline void Match::cast(int i,int slot,Point move) {
    Unit &a=u[i];
    auto &s=h[i];
    if (!a.alive() || a.stun || s.cd[slot] || (slot==2 && s.level<4)) return;
    int reach=s.type().skill[slot].reach;
    int target=choose(i,reach,false);
    Point aim=target<0?move:(u[target].p-a.p).unit();
    if (aim.lengthSquared()<0.1f) aim={float(a.facing),0};
    Point dest=target<0?onMap(a.p+aim*smaller(reach,52)):u[target].p;
    const int power=a.power;
    auto dash=[&](Point goal,int distance) {
        if (a.root) return;
        Point old=a.p;
        a.p=onMap(approach(a.p,goal,distance));
        fx(Bolt,old,a.p,s.type().hue,9);
    };
    auto nearbyShield=[&](int fraction,int amount) {
        for (int k=a.side*3;k<a.side*3+3;++k) if (u[k].alive() && near(u[k].p,a.p,reach)) {
            shield(k,u[k].maxHp*fraction/100,sec(6));
            if (amount) heal(k,amount);
        }
    };
    bool strikeTarget=(s.hero==Sai && slot!=1) || (s.hero==Volt && slot==0)
        || (s.hero==Moss && slot==0) || (s.hero==Veya && slot==0)
        || (s.hero==Kest && slot!=0);
    if (strikeTarget && target<0) {
        if (i==me) notify("НЕТ ЦЕЛИ",dim);
        return;
    }
    s.recall=0;
    s.cd[slot]=s.cooldown(slot);
    a.swing=6;
    if (fabsf(aim.x)>0.1f) a.facing=aim.x<0?-1:1;
    if (i==me) cue(slot==2?Ultimate:Cast);
    fx(Blip,a.p,dest,s.type().hue,7,slot+1);
    switch(s.hero) {
    case Thorn:
        if (!slot) { dash(dest,42); area(i,a.p,23,power*2,19); }
        else if (slot==1) { s.guard=sec(3); shield(i,power,sec(3)); }
        else area(i,a.p,44,power*4,32,28,true);
        break;
    case Rune:
        if (!slot) area(i,a.p,33,power*2+power/3);
        else if (slot==1) {
            Point old=a.p;
            dash(dest+aim*10,62);
            for (int j=0;j<capacity;++j) {
                if (!canHit(i,j)) continue;
                Point d=a.p-old, v=u[j].p-old;
                float t=bound((d.x*v.x+d.y*v.y)/larger(1.f,d.lengthSquared()),0.f,1.f);
                if (near(old+d*t,u[j].p,13)) spellHit(i,j,power*2,0,20);
            }
        } else zone(i,Spin,a.p,36,power,66,13,0);
        break;
    case Bran:
        if (!slot) shoot(i,aim,Hammer,reach,power*2,13);
        else if (slot==1) { dash(dest,53); area(i,a.p,24,power*2,16,30); }
        else { nearbyShield(32,0); area(i,a.p,32,power*2,12); }
        break;
    case Sai:
        if (!slot) {
            auto &b=u[target];
            fx(Bolt,a.p,b.p,lilac,10);
            if (!b.wild() && b.kind!=Titan) b.p=approach(b.p,a.p,45);
            spellHit(i,target,power*2,14);
        } else if (slot==1) {
            s.rage=sec(4);
            s.haste=sec(3);
        } else {
            int missing=u[target].maxHp-u[target].hp;
            spellHit(i,target,power*2+smaller(power*4,missing/3));
            pulse(dest,23,lilac);
        }
        break;
    case Iris:
        if (!slot) shoot(i,aim,Fire,reach,power*3,9);
        else if (slot==1) zone(i,Eruption,dest,24,power*3,15,20,13);
        else zone(i,Meteors,dest,32,power*2,60,14,3);
        break;
    case Neva:
        if (!slot) shoot(i,aim,Spear,reach,power*3,10);
        else if (slot==1) {
            area(i,a.p,30,power*2,0,55);
            Point d=move.lengthSquared()>0?move:aim*(-1);
            dash(a.p+d*35,35);
        } else zone(i,Blizzard,dest,33,power+power/2,70,15,0);
        break;
    case Volt:
        if (!slot) {
            Point start=a.p;
            int visited[4]={-1,-1,-1,-1};
            for (int n=0;n<4 && target>=0;++n) {
                visited[n]=target;
                Point end=u[target].p;
                fx(Bolt,start,end,amber,10);
                spellHit(i,target,power*(7-n)/2);
                start=end;
                target=-1;
                float best=42*42;
                for (int j=0;j<capacity;++j) {
                    if (!canHit(i,j)) continue;
                    bool used=false;
                    for (int k:visited) if (j==k) used=true;
                    float dist=(u[j].p-start).lengthSquared();
                    if (!used && dist<best) { target=j; best=dist; }
                }
            }
        } else if (slot==1) {
            dash(dest,40);
            area(i,a.p,25,power*2,9);
        } else {
            for (int j=0;j<capacity;++j) if (canHit(i,j) && near(a.p,u[j].p,reach)) {
                fx(Bolt,u[j].p+Point{-7,-55},u[j].p,amber,11);
                spellHit(i,j,power*6,15);
            }
        }
        break;
    case Aira:
        s.haste=sec(2);
        if (!slot) shoot(i,aim,Orb,reach,power*3,9);
        else if (slot==1) nearbyShield(10,power*2);
        else zone(i,Gravity,dest,36,power+power/2,59,12,0);
        break;
    case Sola:
        if (!slot) {
            for (int k=-1;k<=1;++k) {
                Point d={aim.x-aim.y*k*.27f,aim.y+aim.x*k*.27f};
                shoot(i,d.unit(),Fan,reach,power+power/2,7);
            }
        } else if (slot==1) {
            dash(a.p-aim*31,31);
            s.bonus=sec(5);
            a.attack=0;
        } else shoot(i,aim,Sun,reach,power*5,12);
        break;
    case Moss:
        if (!slot) {
            auto &b=u[target];
            bool poisoned=b.dotTimer && b.dotSource==i;
            if (poisoned) b.dotTimer=0;
            area(i,dest,19,power*(poisoned?4:2),0,20);
        } else if (slot==1) zone(i,Trap,dest,15,power*2,sec(10),1,6);
        else zone(i,Toxic,dest,34,power,sec(4),13,0);
        break;
    case Veya:
        if (!slot) {
            for (int k=-1;k<=1;k+=2) {
                fx(Bolt,a.p+Point{0,k*3.f},dest,cyan,8);
                spellHit(i,target,power*3/2);
            }
        } else if (slot==1) {
            Point d=move.lengthSquared()>0 ? move : Point{-aim.y,aim.x};
            dash(a.p+d*34,34);
            s.haste=sec(2);
            a.attack=0;
        } else zone(i,Barrage,a.p,76,power,sec(3),8,0);
        break;
    case Kest:
        if (!slot) shoot(i,aim,Pin,reach,power*2,7);
        else if (slot==1) {
            Unit &b=u[target];
            fx(Bolt,a.p,dest,amber,9);
            if (!b.wild() && b.kind!=Titan) b.p=onMap(b.p+aim*32);
            spellHit(i,target,power+power/2,9,38);
        } else {
            int missing=u[target].maxHp-u[target].hp;
            fx(Bolt,a.p,dest,paper,12);
            pulse(dest,20,coral);
            spellHit(i,target,power*3+smaller(power*3,missing/4));
        }
        break;
    }
}
inline void Match::magic() {
    for (auto &m:shots) if (m.left>0) {
        --m.left;
        m.p=m.p+m.v;
        for (int j=0;j<capacity;++j) {
            const uint32_t mask=1u<<(j%32);
            if ((m.touched[j/32]&mask) || !canHit(m.owner,j) || !near(u[j].p,m.p,m.radius)) continue;
            m.touched[j/32]|=mask;
            if (m.kind==Fire) area(m.owner,m.p,22,m.power);
            else {
                int slow=(m.kind==Hammer || m.kind==Spear)?39:0;
                spellHit(m.owner,j,m.power,0,slow,m.kind==Pin?24:0);
                if (m.kind==Orb) heal(m.owner,m.power/2);
            }
            if (m.kind==Fire || m.kind==Fan || m.kind==Orb) {
                m.left=0;
                break;
            }
        }
    }
    for (auto &z:zones) if (z.life>0) {
        --z.life;
        int i=z.owner;
        if (z.kind==Spin || z.kind==Barrage) {
            if (!u[i].alive()) { z.life=0; continue; }
            z.p=u[i].p;
        }
        if (z.wait>0) { --z.wait; continue; }
        z.wait=z.gap-1;
        switch(z.kind) {
        case Spin:
            if (seek(i,z.p,z.radius,false)>=0) heal(i,z.power/2);
            area(i,z.p,z.radius,z.power);
            break;
        case Eruption: area(i,z.p,z.radius,z.power,23); break;
        case Meteors:
            fx(Bolt,z.p+Point{14,-49},z.p,amber,8);
            area(i,z.p,z.radius,z.power,0,15);
            break;
        case Blizzard: area(i,z.p,z.radius,z.power,z.life<15?29:0,26); break;
        case Gravity: area(i,z.p,z.radius,z.power,z.life<12?19:0,15,true); break;
        case Trap:
            for (int j=0;j<capacity;++j) if (canHit(i,j) && near(u[j].p,z.p,z.radius)) {
                spellHit(i,j,z.power,0,0,44);
                pulse(z.p,z.radius,lime);
                z.life=0;
                break;
            }
            break;
        case Toxic: area(i,z.p,z.radius,z.power,0,21); break;
        case Barrage: {
            int id=choose(i,z.radius,false);
            if (id>=0 && !u[i].stun) {
                fx(Bolt,z.p,u[id].p,cyan,5);
                spellHit(i,id,z.power);
            }
            break;
        }
        }
    }
}
}

