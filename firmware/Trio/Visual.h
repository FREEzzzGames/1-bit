#pragma once
#include "Trio.h"
#include "Art.h"
namespace trio {
inline void header(Screen& b,const char* main,const char* sub){
    b.clear(ink);b.box(0,0,240,15,navy);b.box(0,0,4,15,lime);
    b.text(8,4,main,ice);label(b,234,4,sub,lime);
}
inline void footer(Screen& b,const char* s,Ink c=fog){
    b.box(0,122,240,13,navy);b.center(125,s,c);
}
inline void athlete(Screen& b,int t){
    // Stadium lights, terracing and a player striking a volley.
    for(int y=0;y<122;y++){
        int x=136-y/4;
        b.box(x,y,240-x,1,mix(grape,navy,y*22/122));
        b.box(x-4,y,2,1,lime);
        if(y%5==1)b.box(x+3,y,240-x,1,dim(grape,23));
    }
    for(int i=0;i<30;i++){
        int x=139+mod(i*43+t/4,103),y=(i*47)%92;
        b.box(x,y,2+i%13,1,i%3?lavender:ice);
    }
    for(int j=0;j<3;j++)for(int i=0;i<6;i++)b.box(204+i*6,7+5*j,4,3,j==2?lavender:ice);
    for(int j=0;j<6;j++)for(int i=0;i<31;i++){
        int x=117+i*4,y=85+j*4-(x-117)/12;
        b.box(x,y,4,4,navy);b.box(x,y,2,2,(i*7+j)%5?steel:lavender);
    }
    strip(b,111,105,135,17,aqua,4);b.box(114,111,126,2,ice);
    strip(b,127,116,77,4,ink);strip(b,161,111,46,3,navy);
    auto limb=[&](int x,int y,int u,int v,int r,Ink c){
        V a{float(x),float(y)},q{float(u),float(v)};b.tube(a,q,r+1,ink);b.tube(a,q,r,c);
    };
    Ink skin=complexions[1],shade=dim(skin,18);
    // Far arm in shadow, bent support leg and studded boots.
    limb(173,43,186,55,4,dim(lime,16));limb(186,55,201,49,3,shade);
    tile(b,199,43,7,9,skin);b.box(197,48,4,5,ice);
    limb(155,76,151,90,7,navy);limb(151,90,141,104,5,shade);
    limb(146,97,135,111,4,ice);limb(134,111,144,114,4,orange);
    b.box(131,115,17,2,ink);b.box(142,112,4,1,ice);
    // Upper body.
    limb(154,72,168,45,13,dim(lime,19));limb(163,61,170,45,11,lime);
    for(int j=0;j<27;j++){
        int x=157-j/2;b.box(x,40+j,21,1,j<20?lime:dim(lime,28));b.box(x,40+j,4,1,dim(lime,17));
    }
    limb(159,44,142,38,5,lime);limb(142,38,130,48,3,skin);
    tile(b,126,45,7,8,skin);b.box(138,35,3,9,ice);b.box(126,45,6,3,mix(skin,ice,9));
    b.line(143,35,158,40,ice);b.line(143,36,158,41,ice);
    title(b,159,46,"7",ink,2);b.box(173,45,4,4,grape);b.box(174,49,2,1,grape);b.box(174,46,2,2,ice);
    // Hair, brow, eye, ear and collar.
    limb(170,38,175,29,5,skin);b.box(167,39,11,2,ink);
    tile(b,164,11,25,24,ink,5);tile(b,167,15,21,20,skin,4);
    b.box(184,21,4,11,dim(skin,27));b.box(182,29,7,2,shade);b.box(184,24,6,3,skin);
    b.line(179,19,186,21,ink);b.line(180,19,186,20,ink);b.box(181,22,6,3,ice);b.box(184,22,2,3,ink);b.box(183,30,5,1,ink);
    b.box(171,26,4,7,shade);b.box(172,31,9,4,shade);
    tile(b,162,9,27,10,ink);b.box(162,14,11,13,ink);
    for(int i=0;i<5;i++)b.disc(163+i*6,11-i%3*2,4,ink);
    b.box(167,10,10,2,steel);b.box(164,13,16,1,steel);b.box(162,14,7,1,lavender);
    b.box(170,21,4,5,skin);b.box(169,26,2,2,ice);
    // Kicking leg.
    limb(153,73,170,79,8,ink);limb(165,76,181,83,7,skin);
    limb(151,72,164,76,9,navy);b.line(146,77,164,83,lime);b.line(146,78,164,84,lime);
    limb(182,83,203,77,5,skin);limb(189,81,204,76,5,ice);
    b.box(192,75,3,11,grape);b.box(196,74,2,12,grape);
    limb(207,76,212,67,4,orange);b.box(207,69,4,2,ice);b.box(206,72,5,1,ice);b.line(210,79,217,67,ink);
    int dy=ir(sinf(t*.058f)*2);ballArt(b,222,51+dy,12,t/3);
}
inline void homeView(Screen& b,const Game& g){
    b.clear(ink);athlete(b,g.frame);
    b.text(9,4,"FREEzzz",fog);b.text(57,4,"CITY CUP",lime);
    title(b,6,16,"TRIO",grape,3);title(b,6,14,"TRIO",ice,3);title(b,84,20,"3x3",lime,2);
    for(int i=0;i<6;i++){
        int y=43+i*13;bool sel=i==g.menu;
        if(sel){strip(b,3,y-3,104,12,lime);b.text(95,y,">",ink);}
        b.text(11,y,homeItems[i],sel?ink:i<3?ice:fog);
        if((i==1&&g.settings.league.live)||(i==2&&g.settings.cup.live))b.box(80,y+2,4,4,sel?grape:lime);
    }
    footer(b,"W/S ВЫБОР    J СТАРТ    H УПРАВЛЕНИЕ");
}
inline void chooseView(Screen& b,const Game& g){
    header(b,modes[g.mode],levels[g.settings.get(Level)]);
    char t[68];
    if(g.mode==Friendly){
        for(int i=0;i<2;i++){
            int c=i?g.awayTeam:g.home,x=i?179:60;bool sel=g.row==i;
            tile(b,x-51,20,102,79,sel?steel:navy,3);b.box(x-50,96,100,2,sel?lime:steel);
            b.center(24,i?"СОПЕРНИК":"ВАШ КЛУБ",sel?lime:fog,1,x);
            shield(b,x,53,c,2);
            if(sel){b.text(x-44,48,"<",lime,2);b.text(x+34,48,">",lime,2);}
            b.center(76,clubs[c].name,ice,1,x);
            snprintf(t,sizeof(t),"%s  %d",clubs[c].city,clubRate(c));b.center(87,t,fog,1,x);
        }
        strip(b,107,48,24,14,grape);b.center(51,"VS",ice);
    }else{
        int c=g.home;
        tile(b,6,21,228,76,navy);shield(b,53,57,c,3);
        b.text(13,50,"<",lime,2);b.text(84,50,">",lime,2);
        b.text(104,29,clubs[c].city,fog);b.text(104,43,clubs[c].name,ice,2);
        snprintf(t,sizeof(t),"СИЛА  %d    %02d/08",clubRate(c),c+1);b.text(104,65,t,lemon);
        b.text(104,80,g.mode==Cup?"НА ВЫБЫВАНИЕ":"14 ТУРОВ",aqua);
    }
    snprintf(t,sizeof(t),"T СОСТАВ     L ТАКТИКА  %s",plans[g.tactic()]);b.center(107,t,lime);
    footer(b,g.mode==Friendly?"W/S СТОРОНА  A/D КЛУБ  J МАТЧ  Q НАЗАД":"A/D КЛУБ     J НАЧАТЬ     Q НАЗАД");
}
inline void teamView(Screen& b,const Game& g){
    auto& c=clubs[g.home];auto& start=g.settings.starters[g.home];
    const auto& p=roster[g.home*5+g.picked];char txt[96];
    header(b,c.name,g.fromLineup==Home?"A/D  СМЕНИТЬ КЛУБ":plans[g.tactic()]);
    for(int i=0;i<5;i++){
        auto& a=roster[g.home*5+i];bool selected=i==g.picked;int y=24+15*i;
        const char* role=i==0?"ВР":i==start[0]?"ЗЩ":i==start[1]?"ФР":"--";
        if(selected)strip(b,3,y-3,91,13,lime);
        snprintf(txt,sizeof(txt),"%s %02d %s",role,a.no,a.name);b.text(8,y,txt,selected?ink:role[0]=='-'?fog:ice);
    }
    if(g.fromLineup==Break){
        int stamina=ir(g.match.legs[g.picked]*100);
        for(int j=0;j<3;j++)if(g.match.men[j].id%5==g.picked)stamina=ir(g.match.men[j].energy*100);
        snprintf(txt,sizeof(txt),"СИЛЫ %d%%",stamina);b.text(9,104,txt,lemon);
    }else b.text(9,104,"W/S  ИГРОК",aqua);
    tile(b,100,18,135,42,navy,3);portrait(b,120,38,g.home*5+g.picked);
    b.text(143,23,p.first,fog);b.text(143,35,p.name,ice);b.text(143,47,roles[g.picked],lime);
    const char* fields[]={"СКОРОСТЬ","УДАР","ПАС","ТЕХНИКА",g.picked?"ОТБОР":"РЕАКЦИЯ","ВЫНОСЛ."};
    int vals[]={p.pace,p.shot,p.pass,p.craft,p.def,p.engine};
    for(int j=0;j<6;j++){
        int y=63+10*j;b.text(103,y,fields[j],fog);b.meter(157,y+1,57,5,vals[j]*.01f,vals[j]>=90?lime:sky);b.number(226,y,vals[j],ice);
    }
    footer(b,g.picked?"J В ЗАЩИТУ  K В АТАКУ  L ТАКТИКА  Q":"ВРАТАРЬ В ИГРЕ     Q НАЗАД");
}
inline void leagueTable(Screen& b,const Season& s){
    int order[8];ranking(s,order);b.text(6,19,"#  КЛУБ",fog);
    const char* head[]={"И","В","Н","П","ГЗ","ГП","О"};
    constexpr int col[]={92,111,130,149,173,196,222};
    for(int j=0;j<7;j++)b.center(19,head[j],j==6?lime:fog,1,col[j]);
    for(int i=0;i<8;i++){
        int j=order[i],y=30+i*10;auto& m=s.table[j];bool sel=j==s.club;
        Ink c=sel?ink:ice;
        if(sel)b.box(2,y-1,236,10,lime);
        b.number(8,y,i+1,c);b.box(15,y,4,7,clubs[j].kit);b.text(24,y,clubs[j].name,c);
        int val[]={m.played(),m.w,m.d,m.l,m.gf,m.ga,m.pts()};
        for(int k=0;k<7;k++)b.number(col[k],y,val[k],sel?ink:k==6?lime:fog);
    }
}
inline void bracket(Screen& b,const Season& s){
    for(int j=0;j<3;j++){
        int n=4>>j,x=5+80*j;
        b.center(20,stages[j],sky,1,x+31);
        for(int i=0;i<n;i++){
            int y=31+(i*2+1)*(38/n)-8;
            bool known=s.round>=j,done=s.round>j;
            auto& g=s.games[j][i];b.box(x,y-1,66,18,navy);
            for(int r=0;r<2;r++){
                int a=r?g.b:g.a,yy=y+r*9;
                if(!known){b.text(x+6,yy,"---",steel);continue;}
                bool won=done&&a==g.win;
                b.box(x+1,yy,3,7,clubs[a].kit);b.text(x+8,yy,clubs[a].tag,a==s.club?lime:won?lemon:ice);
                if(done){b.number(x+43,yy,r?g.y:g.x,ice);if(won)b.text(x+57,yy,">",lemon);}
            }
            if(j<2){
                int y2=y+8+(i%2?-1:1)*(38/n);
                b.line(x+66,y+8,x+72,y+8,steel);b.line(x+72,y+8,x+72,y2,steel);b.line(x+72,y2,x+79,y2,steel);
            }
        }
    }
}
inline void statsLeague(Screen& b,const Season& s){
    int ids[40];leaders(s,ids);
    b.text(7,21,"ИГРОК",fog);b.text(118,21,"КЛУБ",fog);b.text(174,21,"ГОЛ  ПАС",lime);
    for(int i=0;i<7;i++){
        int k=ids[i],y=33+10*i;
        if(!s.goals[k]&&!s.assists[k]){if(!i)b.center(60,"СТАТИСТИКА ПОСЛЕ МАТЧА",fog);break;}
        auto& p=roster[k];char txt[52];snprintf(txt,sizeof(txt),"%s %s",p.first,p.name);
        b.text(7,y,txt,k/5==s.club?lime:ice);b.text(118,y,clubs[k/5].tag,clubs[k/5].kit);
        b.number(182,y,s.goals[k],ice);b.number(214,y,s.assists[k],sky);
    }
}
inline void fixtures(Screen& b,const Season& s,Mode m,int round){
    char txt[64];if(m==League)snprintf(txt,sizeof(txt),"<   ТУР %02d / 14   >",round+1);
    else snprintf(txt,sizeof(txt),"%s",stages[round]);
    b.center(22,txt,lemon);
    for(int i=0;i<fixtureCount(m,round);i++){
        auto& g=s.games[round][i];int y=38+i*17;
        shield(b,15,y+3,g.a);shield(b,224,y+3,g.b);
        b.text(32,y,clubs[g.a].name,g.a==s.club?lime:ice);
        label(b,206,y,clubs[g.b].name,g.b==s.club?lime:ice);
        if(round<s.round){
            snprintf(txt,sizeof(txt),"%d - %d",g.x,g.y);
            if(m==Cup&&g.x==g.y)b.text(g.win==g.a?89:145,y,"+",gold);
        }else snprintf(txt,sizeof(txt),"VS");
        b.center(y,txt,sky);
    }
}
inline void hubView(Screen& b,const Game& g){
    auto& s=g.league();int opp=opponent(s,g.mode);
    char t[80];if(g.mode==League)snprintf(t,sizeof(t),"ЛИГА  %d/14",s.round);else snprintf(t,sizeof(t),"КУБОК  %s",stages[s.round]);
    const char* tabs[]={g.mode==League?"ТАБЛИЦА":"СЕТКА","МАТЧИ","СНАЙПЕРЫ"};
    header(b,t,tabs[g.tab]);
    if(g.tab==2)statsLeague(b,s);
    else if(g.tab==1)fixtures(b,s,g.mode,g.roundView);
    else if(g.mode==League)leagueTable(b,s);
    else bracket(b,s);
    if(s.done(g.mode))snprintf(t,sizeof(t),"ЧЕМПИОН  %s     N  НОВЫЙ ТУРНИР",clubs[s.champion].name);
    else if(opp<0)snprintf(t,sizeof(t),"ВЫ ВЫБЫЛИ   J  ИТОГИ РАУНДА");
    else snprintf(t,sizeof(t),"J  %s - %s    L  %s",clubs[s.club].tag,clubs[opp].tag,plans[g.tactic()]);
    b.center(112,t,lime);
    footer(b,s.done(g.mode)?"W/S  СТРАНИЦЫ   J  ИТОГИ   Q  МЕНЮ":g.age/160%2?"N НОВЫЙ ТУРНИР  H ПОМОЩЬ  Q МЕНЮ":"W/S СТРАНИЦЫ   T СОСТАВ   Q МЕНЮ");
}
inline void spots(Screen& b,const Match& m,int k,int t){
    bool result=m.phase==SpotCall,defend=(m.penRound-int(result))%2;
    arena(b,k,t);header(b,"СЕРИЯ ПЕНАЛЬТИ",result?m.spotGoal?"ГОЛ!":"СЕЙВ!":defend?"ВЫ В ВОРОТАХ":"ВАШ УДАР");
    b.box(0,15,W,107,navy);
    int cx=120,dx=46;
    for(int y=15;y<70;y++)b.box(0,y,W,1,mix(ink,grape,(y-15)*12/55));
    for(int i=0;i<118;i++)b.box(i*2,53-i%4*3,1,7,dim(i%3?sky:lemon,8+(i*3+t/6)%16));
    b.box(0,58,240,64,rgb(20,123,78));
    for(int j=0;j<5;j++)b.box(0,64+j*12,240,6,rgb(26,136,83));
    b.box(47,24,147,48,ink);
    for(int i=0;i<23;i++)b.box(53+i*6,27,1,43,steel);
    for(int i=0;i<8;i++)b.box(49,26+i*6,143,1,steel);
    b.box(45,23,150,3,ice);b.box(45,24,3,50,ice);b.box(192,24,3,50,ice);b.box(0,72,240,1,ice);
    b.line(53,73,17,121,ice);b.line(186,73,222,121,ice);
    int who=defend?0:1,keeper=m.club[who]*5;
    float f=result?1.f:m.phase==SpotFly?m.timer/22.f:0;
    int sideAim=defend&&m.phase!=SpotReady?m.dive:m.aim;
    b.rect(cx+dx*sideAim-13,37,27,25,lime);
    int gx=cx+ir(m.dive*dx*f);
    player(b,gx,68,keeper,0,gold,ink,true);
    if(f>0)b.box(gx-8,59,17,3,gold);
    int shotX=cx+ir(dx*m.aim*f),shotY=104-ir(51*f);
    ballArt(b,shotX,shotY,ir(6-3*f),t/3);
    b.text(6,24,"ВЫ",lime);b.number(14,37,m.pen[0],ice,2);
    b.text(214,24,"CPU",orange);b.number(222,37,m.pen[1],ice,2);
    if(result){strip(b,86,80,67,13,ink);b.center(83,m.spotGoal?"ГОЛ":"ОТБИТ",lime);}
    else if(m.phase==SpotReady)b.meter(39,118,162,2,1-m.timer/300.f,lemon);
    footer(b,"W ЛЕВО  S ПРАВО  A/D ЦЕНТР   K ОК");
}
inline void report(Screen& b,const Game& g){
    auto& m=g.match;auto& a=m.stats[0];auto& r=m.stats[1];char t[72];
    bool half=g.page==Break;
    const char* heading=half?"ПЕРЕРЫВ":m.winner()==0?"ПОБЕДА":m.winner()==1?"ПОРАЖЕНИЕ":"НИЧЬЯ";
    header(b,heading,modes[g.mode]);
    shield(b,21,36,g.home);shield(b,218,36,g.awayTeam);
    b.text(34,32,clubs[g.home].name,lime);label(b,205,32,clubs[g.awayTeam].name,ice);
    snprintf(t,sizeof(t),"%d-%d",a.score,r.score);b.center(25,t,ice,2);
    b.box(4,49,232,1,steel);
    int total=high(1,a.time+r.time),pct=a.time*100/total;
    const char* labels0[]={"УДАРЫ","ТОЧНЫЕ ПАСЫ","ОТБОРЫ","СЕЙВЫ","ВЛАДЕНИЕ %"};
    int x[]={a.shots,a.complete,a.tackles,a.saves,pct},y[]={r.shots,r.complete,r.tackles,r.saves,100-pct};
    for(int i=0;i<5;i++){
        int yy=55+i*10;
        b.center(yy,labels0[i],fog);b.number(15,yy,x[i],ice);b.number(224,yy,y[i],ice);
        int n=high(1,x[i]+y[i]);int p=x[i]*48/n;
        b.box(28,yy+2,48,3,steel);b.box(76-p,yy+2,p,3,lime);
        b.box(164,yy+2,48,3,steel);b.box(164,yy+2,y[i]*48/n,3,sky);
    }
    if(half){snprintf(t,sizeof(t),"T СОСТАВ   L ТАКТИКА   %s",plans[g.tactic()]);b.center(110,t,lime);}
    else if(m.penRound){snprintf(t,sizeof(t),"ПЕНАЛЬТИ  %d - %d",m.pen[0],m.pen[1]);b.center(110,t,lemon);}
    else{
        int best=-1;
        for(int i=0;i<40;i++)if(m.goals[i]&&(best<0||m.goals[i]*2+m.assists[i]>m.goals[best]*2+m.assists[best]))best=i;
        if(best>=0){snprintf(t,sizeof(t),"%s %s   ГОЛЫ %d  ПАСЫ %d",roster[best].first,roster[best].name,m.goals[best],m.assists[best]);b.center(110,t,lime);}
    }
    footer(b,half?"J ВТОРОЙ ТАЙМ    Q ВЫХОД":g.mode==Friendly?"J РЕВАНШ    Q МЕНЮ":"J ПРОДОЛЖИТЬ    Q ТУРНИР");
}
inline void options(Screen& b,const Game& g){
    char t[48];snprintf(t,sizeof(t),"ЗАРЯД %d%%",g.battery);
    header(b,"НАСТРОЙКИ",g.battery>=0?t:"TRIO");
    for(int i=0;i<parameters;i++){
        int y=22+i*12,v=g.settings.get(i);bool sel=i==g.row;
        if(sel)strip(b,5,y-3,228,12,lime);
        b.text(12,y,labels[i],sel?ink:ice);
        const char* val=t;
        if(i==Arena)val=arenas[v];
        else if(i==Level)val=levels[v];
        else if(i==Duration)snprintf(t,sizeof(t),"%d СЕК",seconds[v]);
        else if(i==Soundtrack)val=music[v];
        else if(i==Replays)val=v?"ДА":"НЕТ";
        else snprintf(t,sizeof(t),"%d",v+(i==Light));
        label(b,225,y,val,sel?ink:sky);
    }
    b.center(109,"УРОВЕНЬ И ТАЙМ ДЛЯ НОВЫХ ТУРНИРОВ",fog);
    footer(b,"W/S ВЫБОР    A/D ИЗМЕНИТЬ    Q НАЗАД");
}
inline void manual(Screen& b,int n){
    const char* h[]={"АТАКА  1/4","ЗАЩИТА  2/4","СОСТАВ  3/4","ТУРНИРЫ  4/4"};
    const char* lines[][8]={
        {"ВЫ АТАКУЕТЕ ВПРАВО  >>>","WASD  ДВИЖЕНИЕ   E  РЫВОК","J  ПАС В НОГИ И ЗАБЕГАНИЕ","L  ПЕРЕДАЧА НА ХОД","I + W/S  ФИНТ В СТОРОНУ","ДЕРЖИТЕ K ДЛЯ СИЛЫ УДАРА","W/S  УГОЛ  ОТПУСТИТЕ K ДЛЯ УДАРА","БЕЗ W/S  АВТОВЫБОР УГЛА"},
        {"J  СМЕНИТЬ АКТИВНОГО ИГРОКА","K  ОТБОР В НАПРАВЛЕНИИ БЕГА","L  ПОЗВАТЬ ПАРТНЁРА В ПРЕССИНГ","I  ВЫЗВАТЬ ВРАТАРЯ НА ВЫХОД","МЯЧ У ВРАТАРЯ  J ИЛИ L  ПАС","БОРТА ОТРАЖАЮТ МЯЧ","P  ПАУЗА    M  ЗВУК","J  ПРОПУСТИТЬ ПОВТОР"},
        {"В КЛУБЕ 5 ИГРОКОВ   НА ПОЛЕ 3","T  СОСТАВ ДО МАТЧА И В ПЕРЕРЫВЕ","W/S  ВЫБРАТЬ ФУТБОЛИСТА","J  В ЗАЩИТУ     K  В АТАКУ","ВРАТАРЬ ИГРАЕТ САМ","L  МЕНЯЕТ ТАКТИКУ В МЕНЮ И ПАУЗЕ","ОТДЫХ ВОССТАНАВЛИВАЕТ СИЛЫ","E  РЫВОК БЫСТРЕЕ УТОМЛЯЕТ"},
        {"ЛИГА  14 ТУРОВ  3/1/0 ОЧКОВ","ПРИ РАВЕНСТВЕ  РАЗНИЦА МЯЧЕЙ","КУБОК  ТРИ РАУНДА НА ВЫБЫВАНИЕ","НИЧЬЯ  ПО ТРИ ПЕНАЛЬТИ И ДО ПОБЕДЫ","W/S  УГЛЫ    A/D  ЦЕНТР    K  ОК","W/S В ТУРНИРЕ  МАТЧИ И СНАЙПЕРЫ","ПОСЛЕ МАТЧА ТУР СОХРАНЯЕТСЯ","N  НАЧАТЬ НОВЫЙ ТУРНИР"}
    };
    header(b,"КАК ИГРАТЬ",h[n]);
    for(int j=0;j<8;j++)b.text(7,22+j*12,lines[n][j],j%3==0?lime:ice);
    footer(b,"A/D СТРАНИЦЫ    J ДАЛЬШЕ    Q НАЗАД");
}
inline void trophy(Screen& b,int x,int y,int t){
    for(int i=0;i<22;i++){
        int k=(t/2+19*i)%94;Ink c=i%3==0?gold:i%3==1?sky:lavender;
        b.box(4+(i*71)%230,17+k,2,3,c);
    }
    for(int d:{-1,1}){b.ring(x+d*16,y-7,10,gold);b.ring(x+d*16,y-7,9,lemon);}
    for(int j=0;j<25;j++){
        int w=18-j*j/37;b.box(x-w,y-19+j,w*2+1,1,gold);b.box(x-w+1,y-19+j,w,1,lemon);
    }
    b.box(x-3,y+3,7,12,gold);tile(b,x-12,y+13,25,5,lemon);tile(b,x-18,y+17,37,7,steel);
    b.box(x-9,y+19,18,3,gold);b.box(x-14,y-18,3,10,ice);b.box(x-18,y-20,37,2,ice);
}
inline void Game::render(Screen& b)const{
    char t[96];
    switch(page){
      case Home:homeView(b,*this);break;
      case Choose:chooseView(b,*this);break;
      case Lineup:teamView(b,*this);break;
      case Hub:hubView(b,*this);break;
      case Rules:manual(b,helpPage);break;
      case Options:options(b,*this);break;
      case Score:case Break:report(b,*this);break;
      case Play:
        if(match.phase==SpotReady||match.phase==SpotCall||match.phase==SpotFly)spots(b,match,settings.get(Arena),frame);
        else board(b,match,settings.get(Arena),frame);
        break;
      case Paused:
        board(b,match,settings.get(Arena),frame);
        tile(b,25,23,191,91,ink,4);b.center(31,"ПАУЗА",lime,2);
        b.center(54,clubs[home].name,ice);
        snprintf(t,sizeof(t),"L ТАКТИКА  %s",plans[tactic()]);b.center(69,t,sky);
        b.center(84,"H УПРАВЛЕНИЕ    M ЗВУК",fog);b.center(98,"J В ИГРУ    Q ВЫХОД",ice);
        break;
      case Totals:{
        auto& m=settings;header(b,"МОИ ИТОГИ","ВСЕ МАТЧИ");trophy(b,49,62,frame);
        b.box(87,17,153,100,ink);
        const char* names[]={"ИГРЫ","ПОБЕДЫ","НИЧЬИ","ПОРАЖЕНИЯ","ГОЛЫ","ПРОПУЩЕНО","ТИТУЛЫ ЛИГИ","КУБКИ"};
        uint32_t values[]={m.played,m.won,m.draws,m.played-m.won-m.draws,m.goals,m.against,m.leagues,m.cups};
        for(int i=0;i<8;i++){
            int y=23+i*12;b.text(96,y,names[i],fog);snprintf(t,sizeof(t),"%lu",(unsigned long)values[i]);label(b,225,y,t,i>5?gold:ice);
        }
        footer(b,"Q  НАЗАД");break;}
      case Honours:
        header(b,modes[mode],league().champion==home?"ВЫ ЧЕМПИОНЫ!":"ПОБЕДИТЕЛЬ");trophy(b,120,48,frame);
        b.box(41,77,159,38,ink);b.center(80,clubs[league().champion].name,gold,2);b.center(101,clubs[league().champion].city,ice);
        footer(b,"J ТУРНИР    N НОВЫЙ СЕЗОН");break;
      case Replace:case Leave:
        header(b,"ПОДТВЕРЖДЕНИЕ",modes[mode]);b.center(36,page==Leave?"ПОКИНУТЬ МАТЧ?":"НОВЫЙ ТУРНИР?",ice,2);
        b.center(70,page==Leave?"ЭТОТ МАТЧ НЕ СОХРАНИТСЯ":"ПРИ СТАРТЕ СТАРЫЙ ТУРНИР СОТРЁТСЯ",orange);
        footer(b,"J ДА    Q ОТМЕНА");break;
      case Simulate:
        header(b,"РЕЗУЛЬТАТЫ",modes[mode]);b.center(50,"МАТЧИ ТУРА",ice,2);
        b.meter(40,81,160,4,rivals.n?float(rivals.sims[0].ticks)/(2*rivals.sims[0].halfTicks):1,lime);
        break;
    }
    if(notice>0)footer(b,message,lemon);
}
} // namespace trio
