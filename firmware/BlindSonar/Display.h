#pragma once
#include "Arcade.h"
#include "Instruments.h"

namespace sonar {
inline void backdrop(Screen& b,int t,Ink a){
    b.clear(voidSea);
    for(int y=0;y<H;y+=12)b.box(0,y,W,1,dim(a,2));
    for(int x=7;x<W;x+=12)b.box(x,0,1,H,dim(a,2));
    Rng r;
    for(int i=0;i<42;i++){
        int x=r.pick(W),y=wrap(r.pick(240)-t/(9+r.pick(5)),240);
        b.dot(x,y,dim(a,3+r.pick(8)));
    }
}
inline void bar(Screen& b,const char* txt,Ink a,int num=0,int limit=0){
    b.box(0,0,W,18,ledge);b.box(0,0,3,18,a);b.text(7,6,txt,ice);
    if(limit){char v[24];snprintf(v,sizeof(v),"%d/%d",num,limit);b.text(132-b.length(v)*6,6,v,a);}
    else for(int i=0;i<5;i++)b.box(112+i*4,11-i,2,2+i,dim(a,9+i*5));
}
inline void footer(Screen& b,const char* str,Ink c=fog){
    b.box(0,222,W,18,ledge);b.center(228,str,c);
}
inline void choice(Screen& b,int y,int h,const char* name,bool hi,Ink a,const char* val=nullptr){
    int mid=y+(h-7)/2;
    if(hi){roundBox(b,4,y,127,h,a);chevron(b,11,y+h/2,1,voidSea);}
    else {b.box(9,y+h/2,4,1,bluegray);b.box(18,y+h-1,107,1,dim(bluegray,16));}
    b.text(19,mid,name,hi?voidSea:milk);
    if(val)b.text(127-b.length(val)*6,mid,val,hi?voidSea:a);
}
inline void heading(Screen& b,int y,const char* text,Ink a){
    int z=b.length(text)>10?1:2;
    b.center(y+2,text,dim(a,7),z);b.center(y,text,a,z);
}
inline void menu(Screen& b,const Arcade& g,Ink a){
    seascape(b,g.frame,a);
    const char* names[]={"СОЛО","ДВА ИГРОКА","ШКОЛА СОНАРА","ИНСТРУКЦИЯ","НАСТРОЙКИ"};
    for(int j=0;j<5;++j){
        char txt[24]={};
        if(j<2)snprintf(txt,sizeof(txt),"%d/12",g.settings.cleared(j));
        if(j==2)snprintf(txt,sizeof(txt),"%d/6",int(g.settings.quizBest));
        if(j==3)snprintf(txt,sizeof(txt),"H");
        if(j==4&&g.battery>=0)snprintf(txt,sizeof(txt),"%d%%",g.battery);
        choice(b,121+20*j,19,names[j],j==g.root,a,txt);
    }
    footer(b,"9/0 ВЫБОР   SPACE OK");
}
inline void rankMarks(Screen& b,int rank,int y){
    for(int j=0;j<3;j++){
        int x=47+20*j;
        Ink c=rank>j?warning:bluegray;
        for(int k=0;k<6;k++){
            b.line(x-6+k,y+3-k,x-k/2,y-k/2,c);
            b.line(x+6-k,y+3-k,x+k/2,y-k/2,c);
        }
        b.box(x-5,y+5,11,1,c);
    }
}
inline void selectScreen(Screen& b,const Arcade& g,Ink a){
    int i=g.selected;auto& m=atlas[i];auto& r=g.settings.best[g.mode][i];
    bar(b,g.mode==Solo?"СОЛО":"ЭКИПАЖ",a,i+1,levels);
    heading(b,27,m.name,ice);
    char str[64];
    snprintf(str,sizeof(str),"ГЛУБИНА %d М",m.depth);b.center(49,str,a);
    for(int j=0;j<levels;j++){
        int h=6+j*2;
        Ink c=j==i?a:g.settings.best[g.mode][j].rank?warning:bluegray;
        b.box(8+j*10,66,8,h,c);if(j==i)b.box(8+j*10,62,8,2,ice);
    }
    b.center(99,m.feature,fog);
    if(r.rank){
        rankMarks(b,r.rank,116);snprintf(str,sizeof(str),"РЕКОРД  %d ХОДОВ",int(r.moves));b.center(129,str,ice);
    }else{
        b.center(119,"ЦЕЛЬ",fog);b.center(132,"ДОЙТИ ДО МАЯКА",milk);
    }
    b.box(5,146,125,1,bluegray);
    b.center(154,"9 ХОД   ,/L ПОВОРОТ",ice);
    b.center(168,"SPACE СКАН  ENTER ЦЕЛЬ",ice);
    b.center(185,g.mode==Solo?"ДИНАМИК ИЛИ НАУШНИКИ":"НАУШНИКИ ДЛЯ ВТОРОГО",a);
    b.center(203,g.remix?"T  СЛУЧАЙНЫЙ РАЗВОРОТ":"T  ИСХОДНЫЙ МАРШРУТ",fog);
    footer(b,",/L ВЫБОР  SPACE СТАРТ",ice);
}
inline void checkScreen(Screen& b,const Arcade& g,Ink a){
    bar(b,"ДВА ИГРОКА",a);
    b.ring(67,63,26,a);b.ring(67,63,25,a);b.box(37,64,61,30,voidSea);
    for(int k:{-1,1}){
        roundBox(b,62+24*k,59,11,23,a);b.box(66+24*k,62,2,17,voidSea);
    }
    b.center(91,"3.5 MM",warning);
    b.center(111,"ШТУРМАН В НАУШНИКАХ",ice);b.center(124,"НЕ СМОТРИТ НА ЭКРАН",fog);
    b.center(141,"КАПИТАН ВЕДЕТ ЛОДКУ",ice);b.center(154,"И НАЗЫВАЕТ КУРС",fog);
    b.center(175,g.tune.active()?"ЗВУКОВАЯ ПРОБА":"SPACE ПРОВЕРИТЬ ЗВУК",a);
    char v[44];snprintf(v,sizeof(v),"K / I  ГРОМКОСТЬ %d",int(g.settings.volume));
    b.center(197,v,fog);footer(b,"ENTER СТАРТ   Q НАЗАД");
}
inline void soloPanel(Screen& b,const Arcade& g,Ink a){
    auto& d=g.dive;
    b.box(0,176,W,64,voidSea);
    b.box(4,176,127,1,dim(a,15));
    if(d.act==Receiving&&d.packet.kind==Fan){
        const char* label[]={"ЛЕВО","НОС","ПРАВО"};
        int n=(maxi(0,d.packet.tick-1))/Pattern::slot;
        for(int i=0;i<3;i++){
            int x=5+i*43;roundBox(b,x,181,39,14,n==i?a:ledge);
            b.center(185,label[i],i==n?voidSea:fog,1,x+19);
        }
        b.center(202,"4 СТЕНА  2 ШАГ  1 ПУТЬ",fog);
    }else if(d.act==Receiving&&d.packet.kind==Locator){
        b.center(184,"СЧИТАЙ ЗВОНКИ",a);
        b.center(202,"1 С   2 В   3 Ю   4 З",ice);
    }else{
        const char* action="ОСТАНОВКА";
        if(d.act==Sailing||d.coast)action="МАЛЫЙ ХОД";
        if(d.act==Turning)action="ПОВОРОТ";
        if(d.act==Rebound)action="УДАР";
        if(d.act==Receiving)action=d.hull?d.anchor==d.map.targets?"СТЫКОВКА":"МАЯК ВЗЯТ":"АВАРИЯ";
        b.text(6,185,action,d.act==Rebound?alarm:a);
        for(int j=0;j<3;j++)b.box(93+12*j,185,9,7,d.hull>j?(d.hull>1?a:alarm):bluegray);
        char v[48];snprintf(v,sizeof(v),"МАЯК %d/%d",mini(d.anchor+1,d.map.targets),d.map.targets);
        b.text(6,202,v,ice);
        b.text(82,202,d.autoFan?"АВТОСКАН":"ВРУЧНУЮ",fog);
    }
    footer(b,"SPACE СКАН  ENTER ЦЕЛЬ");
}
inline void pausePanel(Screen& b,const Arcade& g,Ink a){
    bar(b,"ПАУЗА",a);
    heading(b,29,atlas[g.selected].name,ice);
    b.center(55,g.mode==Solo?"СОЛО":"ЭКИПАЖ",a);
    char v[48];snprintf(v,sizeof(v),"КОРПУС %d/3   ХОДЫ %d",g.dive.hull,g.dive.moves);
    b.center(71,v,fog);
    const char* items[]={"ПРОДОЛЖИТЬ","НАЧАТЬ ЗАНОВО","МАРШРУТЫ","ГЛАВНОЕ МЕНЮ"};
    for(int i=0;i<4;i++)choice(b,95+24*i,21,items[i],i==g.option,a);
    b.center(202,"H  СИГНАЛЫ И КЛАВИШИ",a);footer(b,"9/0 ВЫБОР   SPACE OK");
}
inline void report(Screen& b,const Arcade& g,Ink a){
    auto& d=g.dive;bool ok=d.result==Surface;
    bar(b,g.mode==Solo?"СОЛО":"ЭКИПАЖ",a,g.selected+1,levels);
    heading(b,30,ok?"СТЫКОВКА":"АВАРИЯ",ok?a:alarm);
    if(ok)rankMarks(b,d.stars(),58);
    else b.center(57,"КОРПУС РАЗРУШЕН",alarm);
    char v[48];
    snprintf(v,sizeof(v),"ХОДЫ %d  /  ЦЕЛЬ %d",d.moves,d.map.par);b.center(79,v,ice);
    snprintf(v,sizeof(v),"СКАН %d  ПЕЛЕНГ %d",d.scans,d.fixes);b.center(94,v,fog);
    snprintf(v,sizeof(v),"КОРПУС %d/3  %d:%02d",d.hull,d.ticks/3600,d.ticks/60%60);b.center(109,v,fog);
    b.center(127,g.newBest?"ЛИЧНЫЙ РЕКОРД":atlas[g.selected].name,warning);
    for(int i=0;i<3;i++){
        const char* items[]={ok?(g.selected==levels-1?"ЗАВЕРШИТЬ":"ДАЛЬШЕ"):"ПОВТОРИТЬ",ok?"ПОВТОРИТЬ":"ДРУГОЙ РАЗВОРОТ","МАРШРУТЫ"};
        choice(b,147+i*24,21,items[i],i==g.option,a);
    }
    footer(b,"SPACE OK    Q МЕНЮ");
}
inline void audioSchool(Screen& b,const Arcade& g,Ink a){
    auto& e=g.ear;int k=e.lesson;
    bar(b,"ШКОЛА СОНАРА",a,k+1,schoolCount);
    b.center(31,k<4?"ДАЛЬНОСТЬ":k<8?"ТРИ СЕКТОРА":"ПЕЛЕНГ МАЯКА",a);
    if(k<4){
        constexpr int range[]={0,1,2,5};
        int d=range[k];char v[40];
        snprintf(v,sizeof(v),"%d М",d*10);heading(b,56,d?v:"СТЕНА",ice);
        int right=41+15*d;
        for(int i=0;i<5;i++)b.box(right+i*3,84+i*2,2,47-i*3,dim(warning,31-4*i));
        b.box(14,101,15,7,ice);b.disc(29,104,4,ice);b.box(21,97,5,4,ice);
        for(int i=0;i<d;i++)b.box(38+i*15,104,10,1,a);
        if(e.demo){
            int q=ir((right-34)*float(e.ping.elapsed)/gap(float(d)));
            b.box(34+q,96,1,17,a);
        }
        b.center(139,"БЛИЖЕ К СТЕНЕ",fog);b.center(153,"ВЫШЕ И ЧАЩЕ ЩЕЛЧКИ",ice);
    }else if(k<8){
        const char* labels[]={"ЛЕВО","НОС","ПРАВО"};
        for(int i=0;i<3;i++){
            int d=exercises[k-4][i],n=d==0?4:d==1?2:1,x=5+i*43;
            bool live=e.packet.active()&&i==maxi(0,e.packet.tick-1)/Pattern::slot;
            roundBox(b,x,51,39,68,live?a:ledge);
            b.center(59,labels[i],live?voidSea:ice,1,x+19);
            b.number(x+19,76,n,live?voidSea:d?signal:warning,2);
            b.center(102,d==0?"СТЕНА":d==1?"ШАГ":"ПУТЬ",live?voidSea:ice,1,x+19);
        }
        b.center(132,"4 ЧАСТЫХ  СТЕНА",warning);
        b.center(145,"2 СРЕДНИХ  1 ХОД",milk);
        b.center(158,"1 НИЗКИЙ  2+ ХОДА",a);
    }else{
        int dir=k-8;
        heading(b,56,compass[dir],ice);
        for(int i=0;i<4;i++){
            int x=28+26*i;
            b.ring(x,94,8,i<=dir?a:bluegray);
            if(i<=dir)b.disc(x,94,5,(e.packet.tick>12+20*i&&e.packet.tick<26+20*i)?ice:a);
            b.center(109,cardinal[i],i==dir?warning:fog,1,x);
        }
        b.center(134,"СЧИТАЙ ВЫСОКИЙ ЗВОН",milk);b.center(151,"МАЯК ЗВУЧИТ СКВОЗЬ ЛЕД",fog);
    }
    b.center(182,"SPACE СЛУШАТЬ СНОВА",a);
    b.center(200,"ENTER ТЕСТ НА СЛУХ",ice);footer(b,",/L ПРИМЕР   Q НАЗАД");
}
inline void earTest(Screen& b,const Arcade& g,Ink a){
    const auto& e=g.ear;
    bar(b,"ТЕСТ НА СЛУХ",a,mini(6,e.question+1),6);
    if(e.question>=6){
        b.center(53,"ВЕРНЫХ ОТВЕТОВ",ice);b.number(67,78,e.correct,a,4);
        char v[32];snprintf(v,sizeof(v),"РЕКОРД  %d/6",int(g.settings.quizBest));b.center(129,v,warning);
        b.center(162,e.correct==6?"МОЖНО НЫРЯТЬ":"ПОПРОБУЙ ЕЩЕ",ice);footer(b,"SPACE  В ШКОЛУ");return;
    }
    bool beacon=e.question%2;
    b.center(34,beacon?"ГДЕ МАЯК?":"ГДЕ ПРОХОД?",ice);
    b.center(54,beacon?"СЧИТАЙ ЗВОНКИ":"НАЙДИ НИЗКИЙ ЩЕЛЧОК",fog);
    const char* sectors[]={"СЛЕВА","ПРЯМО","СПРАВА"};
    for(int i=0;i<(beacon?4:3);i++){
        const char* label=beacon?compass[i]:sectors[i];
        choice(b,78+i*25,22,label,e.candidate==i,e.answered&&e.candidate!=e.solution?alarm:a,
               e.answered&&i==e.solution?"OK":nullptr);
    }
    b.center(186,e.answered?(e.candidate==e.solution?"ВЕРНО":"ОШИБКА"):"SPACE ПОВТОР",warning);
    b.center(205,e.answered?"ENTER ДАЛЬШЕ":"ENTER ОТВЕТ",ice);footer(b,"9/0 ВЫБОР   Q НАЗАД");
}
inline void manual(Screen& b,const Arcade& g,Ink a){
    const char* sections[]={"СОЛО","ЭХО","МАЯК","ЭКИПАЖ","ПРАВИЛА"};
    bar(b,sections[g.help],a,g.help+1,5);
    static const char* texts[][12]={
        {"ДИНАМИК ИЛИ НАУШНИКИ","ПРОЙДИ ВСЕ МАЯКИ","9   ВПЕРЕД НА 10 М","ДЕРЖИ 9 ДО РАЗВИЛКИ","0   СТОП ПОСЛЕ ШАГА",",   НАЛЕВО НА 90","L   НАПРАВО НА 90","R   РАЗВОРОТ НА 180","SPACE  ТРИ СЕКТОРА","ENTER  ПЕЛЕНГ МАЯКА","X  АВТООБЗОР В СОЛО","P  ПАУЗА    H  ПОМОЩЬ"},
        {"ЭХО ВСЕГДА ПО КУРСУ","ВЫШЕ И ЧАЩЕ  БЛИЖЕ","SPACE  ОБЗОР БОРТОВ","СЛЕВА  НОС  СПРАВА","ПОСЛЕ ГЛУХОГО СТУКА","СЧИТАЙ ЩЕЛЧКИ","4 ЧАСТЫХ  СТЕНА","2 СРЕДНИХ  ОДИН ХОД","1 НИЗКИЙ  ДВА И БОЛЕЕ","ЗАТЕМ СНОВА ЭХО НОСА","0  ПРЕРВАТЬ ОБЗОР","ПРОБУЙ В ШКОЛЕ"},
        {"ENTER  ВЫЗОВ МАЯКА","СЧИТАЙ ЗВОНКИ","1  СЕВЕР   000","2  ВОСТОК  090","3  ЮГ      180","4  ЗАПАД   270","ЭТО СТОРОНА СВЕТА","МАЯК СЛЫШНО СКВОЗЬ ЛЕД","ОБХОД ИЩИ ПО ЭХУ","АККОРД  ТОЧКА ВЗЯТА","СНОВА ВЫЗОВИ МАЯК","ДОЙДИ ДО ПОСЛЕДНЕГО"},
        {"НУЖНЫ НАУШНИКИ 3.5 ММ","КАПИТАН ВИДИТ КУРС","И УПРАВЛЯЕТ ЛОДКОЙ","ШТУРМАН СЛЫШИТ ЭХО","И НЕ СМОТРИТ НА ЭКРАН","КАПИТАН НАЗЫВАЕТ КУРС","ШТУРМАН ПРОСИТ СКАН","И КОМАНДУЕТ ПОВОРОТ","ИЛИ ЧИСЛО ХОДОВ","ГОВОРИТЕ КОРОТКО","I / K  ГРОМЧЕ И ТИШЕ","M  ТИШИНА И ПАУЗА"},
        {"ВРЕМЯ НЕ ОГРАНИЧЕНО","КОРПУС ДЕРЖИТ 2 УДАРА","ТРЕТИЙ УДАР  АВАРИЯ","ГЛУХИЕ УДАРЫ ПОСЛЕ","ОСТАТОК ПРОЧНОСТИ","ТРИ ЗНАКА ЗА МАРШРУТ","БЕЗ УДАРОВ И КРЮКОВ","T  РАЗВОРОТ МАРШРУТА","B  ЯРКОСТЬ ЭКРАНА","Q  НАЗАД ИЛИ ПАУЗА","РЕКОРДЫ СОХРАНЯЮТСЯ","ДЛЯ РЕЖИМОВ ОТДЕЛЬНО"}
    };
    for(int i=0;i<12;i++)b.center(28+i*16,texts[g.help][i],i%3==0?a:milk);
    footer(b,",/L СТРАНИЦА  H НАЗАД");
}
inline void configScreen(Screen& b,const Arcade& g,Ink a){
    const auto& c=g.settings;bar(b,"НАСТРОЙКИ",a);
    const char* labels[]={"ГРОМКОСТЬ","ЯРКОСТЬ","В РЕЙСЕ","СОЛО СКАН","ЭКРАН"};
    char v[12],u[12];snprintf(v,sizeof(v),"%d/8",c.volume);snprintf(u,sizeof(u),"%d/4",c.light+1);
    const char* names[]={"МЯТА","ЯНТАРЬ","БЕЛЫЙ"};
    const char* values[]={v,u,c.dimDive?"50%":"100%",c.autoScan?"АВТО":"ВРУЧНУЮ",names[c.theme]};
    for(int i=0;i<5;i++)choice(b,30+24*i,22,labels[i],i==g.option,a,values[i]);
    b.center(159,g.speaker?"X  ПРОВЕРКА ЗВУКА":"НЕТ АУДИОВЫХОДА",warning);
    b.center(178,"K ТИШЕ    I ГРОМЧЕ",fog);
    b.center(202,"9/0 РЯД  ,/L ВЫБОР",milk);footer(b,"Q  ГЛАВНОЕ МЕНЮ");
}
inline void Arcade::render(Screen& b,Input)const{
    Ink a=tint[settings.theme];
    if(page==Play){
        compassFeed(b,dive.courseDegrees(),frame,a);
        if(mode==Crew)return;
        soloPanel(b,*this,a);
    }else{
        backdrop(b,frame,a);
        switch(page){
            case Home:sonar::menu(b,*this,a);break;
            case Select:selectScreen(b,*this,a);break;
            case AudioCheck:checkScreen(b,*this,a);break;
            case Paused:pausePanel(b,*this,a);break;
            case Results:report(b,*this,a);break;
            case School:audioSchool(b,*this,a);break;
            case Guide:manual(b,*this,a);break;
            case Drill:earTest(b,*this,a);break;
            case Options:configScreen(b,*this,a);break;
            default:break;
        }
    }
    if(notice>0)footer(b,message,warning);
}
} // namespace sonar
