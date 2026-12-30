#include <cassert>
#include <cstdio>
#include <set>
#include <string>
#include "App.h"

using namespace tide;
static App app;
static auto &g=app.game;
static bool keys[128];

static void rosters() {
    std::set<std::string> moves;
    static_assert(sizeof(app.pix)==64800);
    for (int id=0;id<12;id++) {
        const auto &hero=roster[id];
        moves.insert(hero.passive);
        assert(length(hero.passive)<=38);
        for (auto &skill:hero.skill) {
            assert(length(skill.description)<=38 && skill.cooldown>0);
            moves.insert(skill.description);
        }
        for (int tier=0;tier<3;tier++) {
            g.begin(id,tier,11+id+tier);
            assert(g.me==id/4 && g.h[g.me].hero==id);
            for (int j=0;j<6;++j) {
                assert(g.h[j].hero/4==j%3 && g.u[j].side==j/3);
                assert(g.h[j].hero!=g.h[(j+3)%6].hero);
                assert(g.u[j].alive());
            }
            for (int j=towers;j<cores;++j) {
                assert(g.u[j].kind==Tower && g.u[j].alive());
                assert(g.open(j)==((j-towers)%3==0));
            }
            assert(!g.open(24) && !g.open(25));
        }
    }
    assert(moves.size()==48);
    puts("12 heroes, 48 distinct descriptions, 36 starting formations");
}
static void skills() {
    for (int id=0;id<12;++id) for (int slot=0;slot<3;slot++) {
        g.begin(id,1,id+731);
        int i=g.me;
        int target=i+3;
        g.u[i].p={-10,0};
        g.u[target].p={10,0};
        g.cast(i,2,{});
        assert(!g.h[i].cd[2]);
        g.reward(i,0,350);
        assert(g.h[i].level>=4);
        g.cast(i,slot,{});
        int cd=g.h[i].cd[slot];
        assert(cd>0);
        g.cast(i,slot,{});
        assert(g.h[i].cd[slot]==cd);
        for (int k=0;k<100;k++) g.magic();
        bool hit=g.u[target].hp<g.u[target].maxHp;
        bool buff=g.h[i].barrier || g.h[i].haste || g.h[i].bonus;
        bool moved=g.u[i].p.x!=-10 || g.u[i].p.y!=0;
        assert(hit || buff || moved);
    }
    for (int id=0;id<12;++id) {
        g.begin(id,1,id+55);
        int i=g.me;
        auto &a=g.u[i];
        auto &s=g.h[i];
        a.p={-32,0};
        g.u[i+3].p={32,0};
        auto &b=g.u[i+3];
        int hp=b.hp;
        a.hp-=120;
        for (int n=0;n<3;n++) g.strike(i,i+3);
        switch (id) {
        case Thorn:
            for (int n=0;n<4;++n) g.hit(i+3,i,1);
            assert(s.barrier>0);
            break;
        case Rune: assert(a.hp>a.maxHp-120); break;
        case Bran:
            a.hp=200;
            g.hit(i+3,i,100);
            assert(a.hp==125);
            break;
        case Sai:
            s.cd[0]=200;
            g.hit(i,i+3,9000);
            assert(s.cd[0]<200);
            break;
        case Iris:
            g.spellHit(i,i+3,10);
            assert(b.dotTimer>0);
            break;
        case Neva: assert(b.root>0); break;
        case Volt:
            g.u[3].p={40,0};
            for (int n=0;n<3;n++) g.strike(i,i+3);
            assert(g.u[3].hp<g.u[3].maxHp);
            break;
        case Aira:
            g.cast(i,1,{});
            assert(s.haste>0);
            break;
        case Sola: assert(hp-b.hp==a.power*4); break;
        case Moss: assert(b.dotTimer>0 && b.dotSource==i); break;
        case Veya: assert(a.attack<a.delay); break;
        case Kest: assert(hp-b.hp>a.power*3); break;
        }
    }
    puts("36 active skills and ultimates, 12 passive effects");
}
static void objectives() {
    g.begin(3,1,920);
    int target=tower(1,0,1);
    g.hit(g.me,target,99999);
    assert(g.u[target].hp==g.u[target].maxHp);
    g.hit(g.me,25,99999);
    assert(g.winner<0);
    for (int i=0;i<3;i++) g.hit(g.me,tower(1,0,i),99999);
    assert(g.open(25));
    g.hit(g.me,25,99999);
    assert(g.winner==0);
    g.begin(5,1,11);
    g.time=firstTurtle-2;
    g.tick({});
    assert(!g.u[shell].alive());
    g.tick({});
    assert(g.u[shell].alive() && !g.u[crown].alive());
    g.u[g.me].p={0,65};
    g.hit(g.me,shell,10000);
    assert(!g.u[shell].alive() && g.u[shell].nextSpawn-g.time==sec(95));
    for (int i=0;i<3;++i) assert(g.h[i].barrier>0);
    g.time=firstLord-1;
    g.tick({});
    assert(g.u[crown].alive() && g.u[shell].alive());
    assert(g.u[crown].p.y==-g.u[shell].p.y);
    g.u[g.me].p={0,-66};
    g.hit(g.me,crown,10000);
    assert(!g.u[crown].alive() && g.u[crown].nextSpawn-g.time==sec(140));
    int titans=0;
    for (int i=army;i<capacity;++i) if (g.u[i].kind==Titan && g.u[i].alive()) ++titans;
    assert(titans==1);
    g.hit(3,g.me,9000);
    assert(!g.u[g.me].alive());
    g.time=g.u[g.me].nextSpawn-1;
    g.tick({});
    assert(g.u[g.me].alive() && near(g.u[g.me].p,base(0),3));
    puts("Tower order, base immunity, victory, boss timers and rewards, respawn");
}
static void controls() {
    app.render();
    for (int k=0;k<12;++k) {
        assert(app.pick==k);
        app.key('h');
        app.render();
        app.key('h');
        app.key('d');
        if (k%4==3) app.key('s');
    }
    app.key('3');
    app.key(10);
    assert(app.page==Play && g.difficulty==2);
    keys['d']=true;
    float start=g.u[g.me].p.x;
    for (int j=0;j<55;++j) app.update(keys);
    assert(g.u[g.me].p.x>start+45);
    keys['d']=false;
    app.key('b');
    for (int j=0;j<sec(3);++j) app.update(keys);
    assert(near(g.u[g.me].p,base(0),5));
    int before=g.time;
    for (char key:std::string("pthe")) {
        app.key(key);
        app.update(keys);
        assert(g.time==before);
        app.render();
        app.key(key);
        assert(app.page==Play);
    }
    app.key('e');
    g.h[g.me].gold=500;
    app.key('1');
    app.key('1');
    assert(g.h[g.me].bought==2 && !g.buy(g.me,0) && !g.h[g.me].gold);
    app.key('e');
    app.key('p');
    app.key('q');
    app.render();
    app.key(10);
    assert(app.page==Select);
    puts("Selector, guide, movement, recall, pause, map and shop");
}
static void play(int pick,int difficulty) {
    app.pick=pick;
    app.tier=difficulty;
    app.key(10);
    int me=g.me;
    auto &a=g.u[me];
    int maxAlive=0;
    for (int t=0;t<sec(1200) && g.winner<0;++t) {
        // Navigate like a user. The two friendly bots and three opponents use production AI.
        Point dest=lanePoint(me,a.p.x+30);
        if (a.p.x>285) dest=base(1);
        int victim=g.choose(me,a.range,true);
        keys[' ']=true;
        keys['d']=victim<0;
        keys['w']=victim<0 && dest.y<a.p.y-4;
        keys['s']=victim<0 && dest.y>a.p.y+4;
        if (t%8==0 && g.choose(me,60,false)>=0) app.key("jkl"[t/8%3]);
        auto &s=g.h[me];
        if (s.bought<6 && t%hz==0) g.buy(me,builds[me][s.bought]);
        app.update(keys);
        if (t%hz==0) {
            int active=0;
            for (int i=0;i<capacity;++i) {
                auto &b=g.u[i];
                assert(b.hp>=0 && b.hp<=b.maxHp);
                if (b.alive()) {
                    assert(fabsf(b.p.x)<=420 && fabsf(b.p.y)<=159);
                    ++active;
                }
            }
            maxAlive=larger(maxAlive,active);
        }
        if (t%79==0) app.render();
    }
    printf("Hero %d tier %d at %ds, winning side %d, peak %d units\n",
           pick,difficulty,g.time/hz,g.winner,maxAlive);
    assert(g.winner>=0 && app.page==Results && maxAlive<capacity);
    assert(!g.u[cores+1-g.winner].alive() && g.turretKills[g.winner]>=3);
    app.render();
    app.key(10);
    assert(app.page==Select);
}
int main() {
    rosters();
    skills();
    objectives();
    controls();
    for (int i=0;i<12;++i) play(i,i%3);
    puts("TIDEFALL OK");
}
