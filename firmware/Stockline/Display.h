#pragma once
#include "Arcade.h"

namespace stock {
inline void backdrop(Screen& b){
    b.clear(coal);
    for(int i=1;i<200;i+=10)b.line(i,13,i-58,119,panel);
}
inline void header(Screen& b,const char* name,int ix=0,int n=0){
    b.box(0,0,W,17,steel);
    b.box(0,0,4,17,flame);b.text(9,5,name,ice);
    if(n){char str[24];snprintf(str,sizeof(str),"%02d/%02d",ix,n);b.text(101,5,str,sun);}
    else checks(b,108,4,6,2,4,gray,panel);
}
inline void footer(Screen& b,const char* text){
    b.box(0,224,W,16,panel);b.box(0,224,W,1,steel);
    b.center(229,text,cloud);
}
inline void row(Screen& b,int y,const char* title,const char* v,bool active,int h=16,bool go=false){
    Ink color=active?sun:steel;
    b.box(4,y,127,h,active?color:go?flame:panel);
    if(active)slant(b,4,y,4,h,coal);
    int dy=y+(h-7)/2;
    if(v){
        b.text(10,dy,title,active?coal:gray);
        b.text(126-b.length(v)*6,dy,v,active?coal:ice);
    }else b.center(dy,title,active?coal:ice);
    if(go){
        Ink flag=active?coal:ice;
        checks(b,11,y+h/2-3,4,2,3,flag,active?sun:flame);
        checks(b,111,y+h/2-3,4,2,3,flag,active?sun:flame);
    }
}
inline void gauge(Screen& b,int y,const char* title,int value,Ink c){
    b.text(7,y,title,cloud);
    for(int i=0;i<10;i++)b.box(61+i*7,y,5,7,i<value?c:steel);
}
inline void sideView(Screen& b,int x,int y,int id,int team,int ticks){
    // Wide fenders, cut-out wheel wells, cage, NASCAR-style door numerals.
    auto& t=teams[team];
    b.box(x+3,y+28,110,4,coal);b.box(x+16,y+30,91,3,coal);
    for(int j=0;j<13;j++){
        int l=31-j*2,r=72+j*2;
        b.box(x+l,y+j,r-l,1,t.body);
        if(j>2){
            b.box(x+l+5,y+j,r-l-11,1,visor);
            b.box(x+41-j/3,y+j,2,1,grid);b.box(x+55,y+j,2,1,cloud);
            b.box(x+62+j*2,y+j,3,1,rgb(60,85,110));
        }
    }
    b.box(x+31,y,41,2,ice);
    for(int j=0;j<18;j++){
        int left=(j<4?3:1),right=smaller(115,96+j*3);
        b.box(x+left,y+12+j,right-left,1,j<14?t.body:dim(t.body,21));
        if(j<2)b.box(x+left,y+12+j,right-left,1,mix(t.body,ice,12));
        b.box(x+12+(16-j)*2,y+12+j,8,1,t.trim);
        b.box(x+21+(16-j)*2,y+12+j,3,1,t.trim);
        b.box(x+67+j,y+12+j,4,1,t.trim);
    }
    b.box(x,y+7,15,3,coal);b.box(x+3,y+9,4,4,coal);b.box(x+1,y+15,6,5,hot);
    b.box(x+100,y+16,9,3,ice);b.box(x+107,y+21,8,5,visor);
    b.box(x+97,y+21,8,2,t.trim);b.box(x+31,y+28,53,2,coal);
    b.box(x+5,y+24,11,2,t.stripe);b.box(x+3,y+28,111,2,coal);
    b.box(x+70,y+13,7,2,visor);
    b.box(x+39,y+15,7,3,ice);b.box(x+39,y+19,7,3,hot);
    b.box(x+39,y+23,7,3,steel);
    for(int z:{24,90}){
        int l=x+z;b.disc(l,y+26,11,coal);b.ring(l,y+26,8,steel);b.disc(l,y+26,5,gray);
        b.disc(l,y+26,4,grid);b.disc(l,y+26,2,t.trim);
        for(int k=0;k<4;k++){
            V spoke=polar(k*quarter+ticks*.33f,4);
            b.box(l+int(spoke.x),y+26+int(spoke.y),2,2,ice);
        }
    }
    char n[8];snprintf(n,sizeof(n),"%02d",roster[id].no);
    fastText(b,x+48,y+13,n,contrast(t.body));
}
inline void homeScreen(Screen& b,const Arcade& g){
    auto &s=g.settings;
    int tick=g.frame;
    b.clear(coal);b.text(6,4,"FREEZZZ",ice);
    checks(b,52,4,8,2,3,flame);
    b.text(87,4,"ADV",gray);
    if(g.battery>=0){b.rect(109,4,18,7,gray);b.box(127,6,2,3,gray);
        b.box(111,6,bound(g.battery*14/100,0,14),3,g.battery<=15?hot:mint);}
    for(int j=0;j<45;j++)b.box(0,15+j,W,1,mix(rgb(39,42,78),rgb(255,87,41),j*32/45));
    b.disc(101,50,16,sun);
    for(int j=0;j<3;j++)b.box(85,51+j*3,34,1,flame);
    for(int n=0;n<19;n++){
        int x=(n*9+171-(tick/9)%171)%171-18;
        int h=6+(n*71)%18;
        b.box(x,65-h,10,h,steel);
        for(int i=0;i<3;i++)b.box(x+2,68-h+4*i,5,1,i==0?muted:gray);
    }
    b.box(0,61,W,6,grid);b.box(0,62,W,2,ice);
    for(int i=0;i<6;i++)b.box(i*28-(tick*2)%28,62,12,2,flame);
    b.box(0,67,W,28,rgb(57,60,78));b.box(0,71,W,2,gray);
    for(int i=0;i<5;i++)b.box(i*38-(tick*3)%38,86,24,2,cloud);
    b.box(0,94,W,2,flame);
    slant(b,-4,17,126,21,coal);
    fastText(b,6,21,"STOCKLINE",ice);
    for(int i=0;i<3;i++)slant(b,117+i*6,17,4,21,i==0?flame:i==1?sun:ice);
    sideView(b,9,51+(tick%19==0),s.pilot,s.team,tick);
    const char* names[]={s.cup.active&&s.cup.done<rounds?"ПРОДОЛЖИТЬ СЕЗОН":modes[0],modes[1],modes[2],modes[3],"ОБА ЗАЧЕТА","УПРАВЛЕНИЕ"};
    for(int i=0;i<6;i++)row(b,101+20*i,names[i],nullptr,g.home==i,18);
    footer(b,"9/0 ВЫБОР   SPACE OK");
}
inline void setupScreen(Screen& b,const Arcade& g){
    backdrop(b);
    header(b,modes[g.mode]);
    auto& s=g.settings;auto& venue=g.race.track.venue();
    if(g.mode==Duel){
        b.box(1,19,64,48,steel);b.box(70,19,64,48,steel);
        portrait(b,32,20,s.pilot,s.team);portrait(b,102,20,s.rival,s.other);
        b.box(0,68,W,29,coal);slant(b,56,36,19,16,flame);b.center(41,"VS",ice);
        b.center(71,teams[s.team].name,ice,1,32);b.center(71,teams[s.other].name,ice,1,102);
    }else{
        mapTrack(b,g.race.track,40,49,66,42,sun,true);
        b.center(82,venue.name,ice,1,40);
        if(g.mode!=Single){
            tinyHelmet(b,91,31,s.pilot);
            b.number(111,28,roster[s.pilot].no,ice,1,2);
        }
        showCar(b,108,g.mode==Single?20:43,s.team,s.pilot);
    }
    Field f[8];int rows=g.fields(f);
    int height=rows==8?17:rows>=6?19:20;
    int top=221-height*rows;
    b.box(0,top-3,W,224-top,coal);
    if(g.mode!=Duel){
        if(g.mode==Season){b.center(102,"10 ЭТАПОВ",gray,1,40);b.center(116,"20 МАШИН",gray,1,40);}
        if(g.mode==Practice)b.center(108,"БЕЗ ЛИМИТА",gray,1,40);
    }
    char laps[8];snprintf(laps,sizeof(laps),"%d",s.laps);
    const char* vals[]={nullptr,roster[s.pilot].name,teams[s.team].name,roster[s.rival].name,teams[s.other].name,venue.name,laps,levels[s.level]};
    for(int n=0;n<rows;n++){
        int y=top+height*n;
        row(b,y,labels[f[n]],vals[f[n]],g.selected==n,height-2,!n);
    }
    footer(b,"9/0  SPACE OK  Q НАЗАД");
}
inline void pickerScreen(Screen& b,const Arcade& g){
    backdrop(b);const auto& cfg=g.settings;Field f=g.field;
    int k=g.item;header(b,labels[f],k+1,g.options());
    if(f==TrackPick){
        auto& course=g.race.track;auto& v=course.venue();
        b.center(25,v.name,ice,2);
        b.box(4,46,127,81,v.lawn);
        mapTrack(b,course,67,86,108,62,ice,true);
        b.center(135,v.style,sun);
        char desc[48];snprintf(desc,sizeof(desc),"%d M  /  %d M",ir(course.length),v.width);
        b.center(149,desc,cloud);snprintf(desc,sizeof(desc),"ВИРАЖ %d  ЗАЦЕП %d",v.bank,v.grip);
        b.center(162,desc,gray);
        char tm[20];fmtTime(tm,sizeof(tm),cfg.best[k].time);
        b.box(4,179,127,28,steel);b.text(9,189,"РЕКОРД",gray);b.text(70,189,tm,ice);
    }else if(f==LapPick||f==LevelPick){
        checks(b,7,31,20,2,6,steel);
        if(f==LapPick){
            b.number(67,63,k+1,sun,4);
            mapTrack(b,g.race.track,67,143,97,62,ice,true);
            b.center(190,g.race.track.venue().name,ice);
        }else{
            b.center(65,levels[k],sun,2);
            for(int j=0;j<4;j++)slant(b,14+j*26,114-j*6,19,25+j*6,j<=k?flame:steel);
            b.center(156,"ТЕМП СОПЕРНИКОВ",cloud);
            const char* hint[]={"ДЛЯ ОСВОЕНИЯ ТРАСС","ПЛОТНАЯ БОРЬБА","ПОЗДНЕЕ ТОРМОЖЕНИЕ","МИНИМУМ ОШИБОК"};
            b.center(182,hint[k],ice);
        }
    }else{
        bool ai=f==OtherPick||f==RivalPick;
        bool chooseDriver=f==DriverPick||f==RivalPick;
        int pilot=chooseDriver?k:ai?cfg.rival:cfg.pilot;
        int team=chooseDriver?(ai?cfg.other:cfg.team):k;
        auto& d=roster[pilot];auto& car=teams[team];
        b.box(3,22,129,85,steel);
        for(int j=0;j<7;j++)slant(b,7+j*15,23,7,83,dim(car.body,13));
        b.box(3,104,129,3,car.body);
        portrait(b,36,30,pilot,team);showCar(b,101,24,team,pilot);
        const char* title=chooseDriver?d.name:car.name;
        b.center(115,title,ice,2);
        if(chooseDriver){
            b.center(138,tiers[d.tier],sun,1,36);b.center(138,car.name,cloud,1,101);
            gauge(b,154,"РУЛЬ",d.control,sun);gauge(b,168,"ТОРМОЗ",d.nerve,flame);
            gauge(b,182,"РЕСУРС",d.feel,cyan);
        }else{
            gauge(b,137,"СКОРОСТЬ",car.speed,sun);gauge(b,151,"РАЗГОН",car.power,flame);
            gauge(b,165,"ЗАЦЕП",car.grip,acid);gauge(b,179,"ТОРМОЗ",car.brake,cyan);
        }
        for(int i=0;i<g.options();i++)b.box(8+(chooseDriver?6:12)*i,199,chooseDriver?4:9,4,i==k?ice:chooseDriver?roster[i].helmet:teams[i].body);
    }
    b.center(212,"< ,   ВЫБОР   L >",sun);
    footer(b,"SPACE OK    Q НАЗАД");
}
inline void resumeScreen(Screen& b,const Arcade& g){
    auto& cup=g.settings.cup;
    bool end=cup.done==rounds;auto& tr=g.race.track;
    backdrop(b);header(b,end?"ИТОГИ СЕЗОНА":"ЭТАП",end?rounds:cup.done+1,rounds);
    b.center(24,tr.venue().name,ice,2);
    b.box(3,47,129,70,tr.venue().lawn);
    mapTrack(b,tr,67,81,104,53,ice,true);
    b.text(6,125,roster[cup.pilot].name,ice);b.text(6,139,teams[cup.team].name,cyan);
    if(cup.done){
        for(int i=0;i<2;++i){
            int id=i?cup.team:cup.pilot;
            int y=125+i*14;
            b.text(73,y,"P",sun);b.number(89,y,cup.standing(id,i),sun,1,2);
            b.number(116,y,cup.value(id,i),ice,1,3);
        }
    }else b.text(82,132,levels[cup.level],sun);
    const char* txt[]={end?"ПОБЕДИТЕЛИ":"НА СТАРТ","ОБА ЗАЧЕТА","НОВЫЙ СЕЗОН"};
    for(int i=0;i<3;i++)row(b,157+i*22,txt[i],nullptr,g.option==i,20,i==0);
    footer(b,"SPACE OK    Q МЕНЮ");
}
inline void raceHud(Screen& b,const Arcade& g){
    auto& r=g.race;auto& p=r.cars[0];
    int lap=larger(1,p.lap+1);
    char str[48];
    b.box(0,0,W,22,coal);
    if(r.mode!=Practice){
        slant(b,-8,0,49,19,sun);
        snprintf(str,sizeof(str),"P%d",r.rank);fastText(b,1,2,str,coal);
        snprintf(str,sizeof(str),"%d/%d",smaller(lap,r.target),r.target);
        b.text(48,7,str,ice);
    }else{
        b.text(4,7,"КРУГ",gray);b.number(46,7,lap%1000,sun);
    }
    uint32_t elapsed=uint32_t(uint64_t(r.ticks)*1000/60);
    fmtTime(str,sizeof(str),p.finish?p.finish:elapsed-p.lineTime);
    b.text(79,7,str,ice);
    b.box(0,20,W,2,grid);
    b.box(0,20,ir((p.lap<0?0:r.track.local(p.s)*r.track.inv/256)*W),2,flame);
    b.box(1,24,46,26,panel);
    mapTrack(b,r.track,24,37,39,20,gray,false);
    for(int i=r.count-1;i>=0;i--){
        auto& c=r.cars[i];
        V q=mapPos(r.track,r.track.get(c.s).c,24,37,39,20);
        if(i==0){b.disc(ir(q.x),ir(q.y),3,coal);b.disc(ir(q.x),ir(q.y),2,sun);}
        else if(i==r.order[0]||r.mode==Duel)b.disc(ir(q.x),ir(q.y),2,hot);
        else b.dot(ir(q.x),ir(q.y),ice);
    }
    if(!r.lights&&!p.finish){
        if(r.tip.curve!=0){
            bool urgent=p.v>r.tip.speed+.5f;
            Ink bg=urgent?hot:r.tip.speed<p.v+7?sun:coal;
            Ink fg=contrast(bg);
            b.box(91,24,43,26,bg);
            b.center(27,urgent?"ТОРМОЗ":"ВИРАЖ",fg,1,112);
            snprintf(str,sizeof(str),"%s %d",r.tip.curve<0?"<":">",ir(3.6f*r.tip.speed));b.center(39,str,fg,1,112);
        }else if(r.mode==Practice){
            fmtTime(str,sizeof(str),g.settings.best[r.track.id].time);
            b.box(77,25,57,13,coal);b.text(81,28,str,sun);
        }
        if(r.lapFlash>0){
            fmtTime(str,sizeof(str),p.last);b.box(22,56,91,16,coal);
            b.text(26,60,g.flashRecord?"BEST":"КРУГ",g.flashRecord?acid:cloud);b.text(59,60,str,ice);
        }
        if(r.ticks<53){
            slant(b,42,58,43,20,acid);fastText(b,54,61,"GO",coal);
        }
    }else if(r.lights){
        b.box(12,58,111,57,coal);b.center(64,r.track.venue().name,ice);
        for(int j=0;j<3;j++){
            b.disc(44+j*23,86,9,steel);b.disc(44+j*23,86,7,r.lights<=150-j*60?hot:grid);
        }
        b.center(102,"9 ГАЗ  0 ТОРМОЗ",sun);
    }else{
        b.box(10,73,115,40,coal);b.center(79,"ФИНИШ",sun,2);
        b.center(100,"ЖДЕМ СОПЕРНИКОВ",ice);
    }
    // Rear proximity marks warn the player before changing lanes.
    for(int j=1;j<r.count;++j)if(!r.cars[j].finish){
        float gap=r.gap(0,j);
        if(gap< -9&&gap> -23){
            int x=bound(67+ir(3*(r.cars[j].d-p.d)),6,128);
            for(int i=0;i<4;i++)b.box(x-i,195+i,2*i+1,1,hot);
        }
    }
    b.box(0,200,W,40,coal);
    for(int j=0;j<22;j++)b.box(2+j*6,201,5,3,p.rpm()>j*390?(j>18?hot:j>13?sun:mint):steel);
    snprintf(str,sizeof(str),"%03d",ir(p.v*3.6f));fastText(b,3,208,str,ice);
    b.text(44,215,"КМ/Ч",gray);
    slant(b,75,206,18,18,steel);b.number(85,208,p.gear,sun,2);
    b.text(102,209,"ШИНЫ",gray);b.meter(101,219,28,4,1-p.wear,p.wear>.7f?hot:mint);
    Ink color=p.wall?hot:p.slipstream>.24f?cyan:p.skid>.6f?sun:gray;
    b.box(2,228,131,12,steel);
    if(r.lights)b.center(230,", ВЛЕВО    L ВПРАВО",ice);
    else{
        const char* msg=p.wall?"УДАР":p.skid>.58f?"СНОС":p.slipstream>.24f?"ДРАФТ":g.settings.assist?"ПОМОЩЬ":"СПОРТ";
        b.text(6,230,msg,color);
        if(r.mode==Duel){
            float lead=p.s-r.cars[1].s;
            snprintf(str,sizeof(str),"%+d M",rounded(lead));b.center(230,str,ice,1,71);
        }else{
            b.text(49,230,teams[p.team].name,ice);
        }
        b.meter(103,231,25,5,p.brake>0?p.brake:p.gas,p.brake>0?hot:acid);
    }
}
inline void pausePanel(Screen& b,const Arcade& g){
    b.box(4,34,127,162,coal);checks(b,4,34,31,2,4,ice);
    b.center(52,"ПАУЗА",sun,2);
    char tm[20];fmtTime(tm,sizeof(tm),g.race.cars[0].best);
    b.text(9,78,"КРУГ",gray);b.text(69,78,tm,ice);
    fmtTime(tm,sizeof(tm),g.settings.best[g.race.track.id].time);
    b.text(9,91,"РЕКОРД",gray);b.text(69,91,tm,sun);
    const char* opts[]={"ПРОДОЛЖИТЬ","ЗАНОВО","ВЫЙТИ ИЗ ГОНКИ"};
    for(int i=0;i<3;i++)row(b,110+i*22,opts[i],nullptr,g.option==i,20);
    b.center(182,"P НАЗАД   H ПОМОЩЬ",cloud);
}
inline void resultScreen(Screen& b,const Arcade& g){
    bool board=g.page==Standings,constructors=board&&g.book;
    const auto& cup=g.settings.cup;auto& r=g.race;
    backdrop(b);
    if(board){
        header(b,constructors?"КОНСТРУКТОРЫ":"ПИЛОТЫ",cup.done,rounds);
        b.center(25,"< ,   ЗАЧЕТ   L >",sun);
    }else{
        header(b,"ФИНИШ",r.rank,r.count);
        char tm[20];fmtTime(tm,sizeof(tm),r.cars[0].best);
        b.text(6,24,"ЛУЧШИЙ КРУГ",gray);b.text(78,24,tm,sun);
    }
    int total=board?(constructors?makes:drivers):r.count;
    for(int j=0;j<10;j++){
        int n=j+g.offset;if(n>=total)break;
        int idx=board?cup.at(n+1,constructors):r.cars[r.order[n]].pilot;
        int team=board?(constructors?idx:cup.teamFor(idx)):r.cars[r.order[n]].team;
        bool you=board?idx==(constructors?cup.team:cup.pilot):!r.order[n];
        int y=39+16*j;
        b.box(2,y,131,15,you?sun:panel);
        b.box(2,y,3,15,teams[team].body);
        b.number(13,y+4,n+1,you?coal:n<3?sun:gray,1,2);
        if(!constructors)tinyHelmet(b,28,y+7,idx);
        else {
            b.box(23,y+2,10,11,teams[team].body);
            b.box(26,y+2,3,11,teams[team].trim);
        }
        b.text(38,y+4,constructors?teams[idx].name:roster[idx].name,you?coal:ice);
        int score=board?cup.value(idx,constructors):award[n];
        if(board||g.mode==Season)b.number(119,y+4,score,you?coal:cyan);
        else b.number(119,y+4,roster[idx].no,you?coal:cyan,1,2);
    }
    if(!board&&r.mode==Duel){
        char str[32];
        for(int j=0;j<2;j++){
            int i=r.order[j];
            fmtTime(str,sizeof(str),r.cars[i].finish);
            b.text(9,87+j*14,teams[r.cars[i].team].name,cloud);
            b.text(74,87+j*14,str,ice);
        }
        cupArt(b,67,131);b.center(178,r.rank==1?"ПОБЕДА":"ПОРАЖЕНИЕ",sun,2);
    }
    if(board){
        char label[64];int id=constructors?cup.team:cup.pilot;
        snprintf(label,sizeof(label),"МЕСТО %d  ОЧКИ %d",cup.standing(id,constructors),cup.value(id,constructors));
        b.center(208,label,sun);
    }else{
        char tm[24];fmtTime(tm,sizeof(tm),r.cars[0].finish);
        b.text(6,208,g.mode==Season?"T ЗАЧЕТЫ":"R РЕСТАРТ",cyan);b.text(74,208,tm,ice);
    }
    footer(b,board?"9/0 СПИСОК   Q НАЗАД":"9/0 СПИСОК   SPACE >");
}
inline void victory(Screen& b,const Cup& cup){
    backdrop(b);header(b,"ИТОГИ СЕЗОНА");
    int best=cup.at(1,false),top=cup.at(1,true);
    cupArt(b,67,25);
    int winner=0;
    for(int p=0;p<drivers;++p)if(cup.teamFor(p)==top&&(cup.teamFor(winner)!=top||cup.points[p]>cup.points[winner]))winner=p;
    portrait(b,36,65,best,cup.teamFor(best));showCar(b,101,58,top,winner);
    b.center(150,"ЧЕМПИОН",sun);b.center(162,roster[best].name,ice,2);
    b.center(186,"КУБОК КОНСТРУКТОРОВ",sun);b.center(199,teams[top].name,ice,2);
    footer(b,"T ЗАЧЕТЫ   SPACE >");
}
inline void helpScreen(Screen& b,const Arcade& g){
    backdrop(b);header(b,"УПРАВЛЕНИЕ",g.guide+1,3);
    if(g.guide==0){
        b.center(27,"КЛАВИШИ СЛЕВА",sun);
        b.box(6,43,123,89,steel);
        b.box(95,50,27,73,coal);b.box(99,55,19,62,grid);
        for(int i=0;i<5;i++)b.box(108,58+i*12,1,7,gray);
        b.box(105,92,7,13,hot);b.box(106,94,5,3,visor);
        const char* keys[][4]={{"M","K","O","9"},{",","L","P","0"},{".",";","","-"}};
        for(int i=0;i<3;i++)for(int j=0;j<4;j++){
            int x=11+j*20,y=54+i*22;
            bool hl=i==1||(!i&&j==3);
            Ink bg=(i==1&&j==2)?gray:!hl?grid:j!=3?sun:i?hot:mint;
            b.box(x,y,18,19,bg);b.center(y+6,keys[i][j],hl?coal:gray,1,x+9);
        }
        b.text(7,143,"9  ГАЗ",mint);b.text(68,143,"0  ТОРМОЗ",flame);
        b.text(7,158,",  ВЛЕВО",sun);b.text(68,158,"L  ВПРАВО",sun);
        b.text(7,175,"P  ПАУЗА    Q  НАЗАД",ice);
        b.text(7,191,"9/0 ЛИСТАТЬ МЕНЮ",gray);b.text(7,206,"SPACE / ENTER  ВЫБОР",gray);
    }else{
        const char* hints[][11]={
            {"ДЕРЖИ 9 НА СТАРТЕ","НА ВИРАЖЕ СЛЕДИ ЗА","СКОРОСТЬЮ СПРАВА","КРАСНЫЙ  ТОРМОЗИ","СИНИЙ  ДРАФТ ЗА АВТО","СНОС И УДАРЫ СТИРАЮТ","ШИНЫ И ГАСЯТ ТЕМП","A  ПОМОЩЬ РУЛЯ","M  ГРОМКОСТЬ","B  ЯРКОСТЬ   F  LED","P  ПАУЗА  R  РЕСТАРТ"},
            {"10 ТРАСС  20 ПИЛОТОВ","ВЫБИРАЙ ЛЮБУЮ МАРКУ","СОСТАВ НА ВЕСЬ СЕЗОН","T  ЗАЧЕТЫ  ,/L  СМЕНА","В КУБКЕ СУММА ОЧКОВ","ОБОИХ ПИЛОТОВ МАРКИ","ПРИ РАВЕНСТВЕ ПОБЕДЫ","СЕЗОН СОХРАНЯЕТСЯ","ПОСЛЕ КАЖДОГО ЭТАПА","ДУЭЛЬ С БОТОМ 1 НА 1","СВОБОДНЫЙ БЕЗ ЛИМИТА"}
        };
        for(int j=0;j<11;j++)b.center(29+j*17,hints[g.guide-1][j],j%4==0?sun:ice);
    }
    footer(b,"< ,  СТР  L >   H OK");
}
inline void Arcade::render(Screen& b,Input)const{
    switch(page){
        case Home:homeScreen(b,*this);break;
        case Setup:setupScreen(b,*this);break;
        case Picker:pickerScreen(b,*this);break;
        case Resume:resumeScreen(b,*this);break;
        case Play:case Paused:
            raceScene(b,race);raceHud(b,*this);
            if(page==Paused)pausePanel(b,*this);
            break;
        case Finish:case Standings:resultScreen(b,*this);break;
        case Podium:victory(b,settings.cup);break;
        case Guide:helpScreen(b,*this);break;
        case Confirm:
            backdrop(b);header(b,"НОВЫЙ СЕЗОН");
            cupArt(b,67,48);b.center(100,"ЗАМЕНИТЬ ТЕКУЩИЙ",ice);b.center(116,"СЕЗОН?",sun);
            row(b,149,"НАЗАД",nullptr,!option,21);row(b,176,"НАЧАТЬ ЗАНОВО",nullptr,option,21);
            footer(b,"SPACE OK    Q НАЗАД");break;
    }
    if(notice>0){b.box(0,222,W,18,sun);b.center(227,note,coal);}
}
} // namespace stock
