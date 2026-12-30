#pragma once
#include "View.h"

namespace tide {
enum Page { Select, Play, Guide, Pause, Shop, Map, Results, Leave };
struct App: View {
    Match game;
    Page page=Select,previous=Select;
    Input queued;
    int pick=0,tier=1,item=0,frameNo=0,shopTimer=0;
    bool muted=false;
    const char *shopMessage="";
    uint32_t seed=1;
    void change(Page next) {
        queued=Input{};
        page=next;
    }
    void purchase() {
        auto &s=game.h[game.me];
        if (game.buy(game.me,item)) shopMessage="КУПЛЕНО";
        else if (s.bought==6) shopMessage="СУМКА ПОЛНА";
        else if (s.gear[item]>=2) shopMessage="ЛИМИТ ВЕЩИ";
        else shopMessage="МАЛО ЗОЛОТА";
        shopTimer=32;
    }
    void key(char k) {
        if (k=='m') { muted=!muted; return; }
        bool ok=k==10 || k==13;
        bool back=k==8;
        if (page==Select) {
            if (k=='a') pick=pick/4*4+(pick+3)%4;
            if (k=='d') pick=pick/4*4+(pick+1)%4;
            if (k=='w') pick=(pick+8)%12;
            if (k=='s') pick=(pick+4)%12;
            if (k>='1' && k<='3') tier=k-'1';
            if (k=='h') { previous=Select; change(Guide); }
            if (ok) {
                game.begin(pick,tier,++seed);
                change(Play);
            }
            game.cue(Arrow);
            return;
        }
        if (page==Guide) {
            if (back || k=='h' || ok || k=='p') change(previous);
            return;
        }
        if (page==Results) {
            if (ok || back) change(Select);
            return;
        }
        if (page==Leave) {
            if (ok) change(Select);
            if (back || k=='p') change(Pause);
            return;
        }
        if (page==Shop) {
            if (k=='e' || back || k=='p') { change(Play); return; }
            if (k>='1' && k<='6') { item=k-'1'; purchase(); return; }
            if (k=='w' || k=='a') item=(item+5)%6;
            if (k=='s' || k=='d') item=(item+1)%6;
            if (ok) purchase();
            return;
        }
        if (page==Map) {
            if (k==9 || k=='t' || back || ok || k=='p') change(Play);
            return;
        }
        if (k=='h') { previous=page; change(Guide); return; }
        if (page==Pause) {
            if (k=='q') change(Leave);
            if (k=='p' || ok || back) change(Play);
            return;
        }
        if (k=='e') {
            auto &s=game.h[game.me];
            item=s.bought<6?builds[game.me][s.bought]:0;
            shopTimer=0;
            change(Shop);
        } else if (k==9 || k=='t') change(Map);
        else if (k=='p' || back) change(Pause);
        else if (k=='b') queued.recall=true;
        else if (k=='u') queued.lock=true;
        else if (k==' ') queued.attack=true;
        else if (k=='i') queued.farm=true;
        else if (k>='j' && k<='l') queued.spell[k-'j']=true;
    }
    void update(const bool *keys) {
        ++frameNo;
        dec(shopTimer);
        if (page!=Play) return;
        queued.move={float(keys['d']-keys['a']),float(keys['s']-keys['w'])};
        if (queued.move.lengthSquared()>1) queued.move=queued.move*.70710678f;
        queued.attack=queued.attack || keys[' '];
        queued.farm=queued.farm || keys['i'];
        game.tick(queued);
        queued=Input{};
        if (game.winner>=0) change(Results);
    }
    void vista(Color c) {
        grad(0,81,0x0b102b,blend(c,0x192139,150));
        grad(81,54,blend(c,0x0e2842,205),ink);
        for (int i=0;i<62;i++) {
            int value=(i*127+frameNo*2)%180;
            dot((i*97)%240,(i*787)%67,blend(paper,0x111f39,value));
        }
        disc(52,55,34,blend(c,0x172b46,135));
        disc(52,55,31,blend(c,0x29304d,142));
        ring(52,55,31,blend(c,paper,88));
        for (int j=0;j<20;++j) {
            int x=(j*49+frameNo/5)%126-30;
            span(x,31+(j*21)%46,4+(j*111)%25,blend(c,0x34406a,169));
        }
        for (int j=0;j<2;++j) for (int i=0;i<240;++i) {
            int n=abs((i+15*j)%69-35)+abs((i+52)%43-23)/2;
            int y=81-n/2-j*6;
            box(i,y,1,84-y,j?0x182446:0x31415a);
        }
        for (int j=0;j<40;++j) {
            int w=1+(j*17)%19;
            int x=52+(j*347+frameNo/4)%47-24;
            span(x-w/2,84+(j*43)%37,w,blend(c,navy,130+j%9*13));
        }
        for (int k:{0,87}) {
            for (int i=0;i<4;i++) {
                int x=k+i*5;
                int y=70-i*3;
                box(x-1,y,5,20,ink);
                gem(x+1,y,4,8,ink);
                dot(x+1,y+4,amber);
            }
        }
        gem(48,100,48,9,ink);
        span(21,93,57,0x60708c);
        box(21,94,57,13,0x12182c);
        box(29,95,41,2,0x283347);
    }
    void selection() {
        const Hero &r=roster[pick];
        vista(r.hue);
        hero(48,93,pick,1,(frameNo/13)%3,0,false,3);
        box(101,0,139,112,ink);
        text(108,7,"TIDEFALL",paper,2,2);
        text(205,13,"3X3",r.hue);
        text(108,30,roles[pick/4],dim);
        text(108,46,r.name,r.hue,2);
        for (int k=0;k<4;k++) {
            int id=pick/4*4+k;
            int x=109+31*k;
            box(x,66,26,25,navy);
            hero(x+11,88,id,1,0,0,false);
            if (pick==id) frame(x,66,26,25,r.hue);
        }
        label(108,99,amber,"1-3  %s",tiers[tier]);
        center(50,101,"A D / ГЕРОЙ",paper);
        box(0,112,240,23,0x111a31);
        text(6,115,"W S / ЛИНИЯ",dim);
        text(6,125,"H / НАВЫКИ",dim);
        box(144,115,91,17,r.hue);
        center(189,120,"ENTER В БОЙ",ink);
    }
    void title(const char *msg,Color c) {
        grad(0,135,0x17233c,ink);
        text(6,5,msg,c);
        span(5,16,230,edge);
    }
    void guide() {
        auto &r=roster[pick];
        title("НАВЫКИ",r.hue);
        right(234,5,r.name,paper);
        for (int k=-1;k<3;++k) {
            int y=21+(k+1)*25;
            Color c=k==2?amber:k<0?r.hue:cyan;
            if (k<0) text(6,y,"ПАССИВНЫЙ НАВЫК",c);
            else label(6,y,c,"%c / %d С%s",'J'+k,r.skill[k].cooldown,k==2?" / С 4 УРОВНЯ":"");
            text(6,y+10,k<0?r.passive:r.skill[k].description,paper);
        }
        center(120,124,"H / НАЗАД",dim);
    }
    void pauseMenu() {
        title("ПАУЗА",amber);
        right(234,5,muted?"M / ЗВУК ВЫКЛ":"M / ЗВУК ВКЛ",dim);
        const char *keys[]={"WASD","SPACE","J K L","U / I","E / B","T / H","Q"};
        const char *actions[]={"ДВИЖЕНИЕ","АТАКА / УДЕРЖИВАЙ","НАВЫКИ / УЛЬТА С УР. 4",
          "СМЕНА ЦЕЛИ / АТАКА БАШНИ","МАГАЗИН / ВОЗВРАТ НА БАЗУ","КАРТА / НАВЫКИ","ВЫЙТИ ИЗ МАТЧА"};
        for (int i=0;i<7;++i) {
            text(8,23+13*i,keys[i],cyan);
            text(55,23+13*i,actions[i],paper);
        }
        center(120,122,"P / ПРОДОЛЖИТЬ",amber);
    }
    void shop() {
        auto &s=game.h[game.me];
        title("МАГАЗИН",amber);
        label(66,5,paper,"%d/6",s.bought);
        label(142,5,amber,"%d ЗОЛОТА",s.gold);
        for (int i=0;i<6;++i) {
            int y=23+i*14;
            if (i==item) box(3,y-3,234,13,0x254466);
            label(6,y,i==item?paper:cyan,"%d %s",i+1,market[i].name);
            text(59,y,market[i].bonus,paper);
            label(183,y,s.gold>=market[i].cost?amber:dim,"%d",market[i].cost);
            label(214,y,dim,"X%d",s.gear[i]);
        }
        if (shopTimer) center(120,109,shopMessage,amber);
        else center(120,109,"1-6 КУПИТЬ / ДО ДВУХ КОПИЙ",dim);
        center(120,123,"ENTER КУПИТЬ    E В БОЙ",paper);
    }
    void summary(bool ended) {
        const auto &g=game;
        Color c=ended?teamColor(g.winner):amber;
        title(ended?(g.winner==0?"ПОБЕДА":"ПОРАЖЕНИЕ"):"КАРТА",c);
        label(82,5,paper,"%02d:%02d",g.time/sec(60),g.time/hz%60);
        label(149,5,cyan,"%d",g.score[0]);
        text(169,5,"/",dim);
        label(181,5,coral,"%d",g.score[1]);
        map(g,5,23,112,59,true);
        for (int i=0;i<6;++i) {
            auto &s=g.h[i];
            int y=23+i*14+(i>=3?5:0);
            text(124,y,s.type().name,i==g.me?amber:teamColor(i/3));
            label(165,y,paper,"%d/%d/%d",s.kills,s.deaths,s.assists);
        }
        label(6,89,paper,"БАШНИ %d/%d",g.turretKills[0],g.turretKills[1]);
        label(6,102,paper,"БОССЫ %d/%d",g.bossKills[0],g.bossKills[1]);
        span(5,115,230,edge);
        center(120,122,ended?"ENTER / ВЫБОР ГЕРОЯ":"T / ВЕРНУТЬСЯ В БОЙ",c);
    }
    void render() {
        switch(page) {
        case Select: selection(); break;
        case Guide: guide(); break;
        case Play: field(game); break;
        case Shop: shop(); break;
        case Pause: pauseMenu(); break;
        case Map: summary(false); break;
        case Results: summary(true); break;
        case Leave:
            title("ВЫЙТИ ИЗ МАТЧА?",coral);
            center(120,55,"ENTER / ВЫЙТИ К ГЕРОЯМ",paper);
            center(120,79,"P / ОСТАТЬСЯ",cyan);
            break;
        }
    }
};
}

