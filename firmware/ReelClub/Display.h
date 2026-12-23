#pragma once
#include "Cabinet.h"
namespace reel {
inline void lineItem(Screen& b,int j,const char* name,const char* val,Ink c=ice){
    int y=50+18*j;
    b.text(6,y,name,fog);label(b,129,y,val,c);b.box(6,y+12,123,1,panel);
}
inline void numberItem(Screen& b,int j,const char* name,uint64_t val,Ink c=ice){
    char v[32];snprintf(v,sizeof(v),"%llu",ULong(val));lineItem(b,j,name,v,c);
}
inline void signedItem(Screen& b,int j,const char* name,int64_t val){
    char v[32];snprintf(v,sizeof(v),"%+lld",SLong(val));lineItem(b,j,name,v,val<0?peach:mint);
}
inline void ratioItem(Screen& b,int j,const char* name,uint64_t x,uint64_t n,bool percent=true){
    char v[32];
    if(!n)strcpy(v,"-");
    else snprintf(v,sizeof(v),percent?"%.2f%%":"%.1f",double(x)*(percent?100.:1.)/n);
    lineItem(b,j,name,v);
}
inline void timeItem(Screen& b,int j,uint32_t sec){
    char v[24];snprintf(v,sizeof(v),"%lu:%02u:%02u",(unsigned long)sec/3600,unsigned(sec/60%60),unsigned(sec%60));
    lineItem(b,j,"ВРЕМЯ",v);
}
inline void statView(Screen& b,const Arcade& g){
    Ink a=g.scope==hallId?gold:games[g.scope].accent;
    auto& m=g.data();auto& book=g.book();
    constexpr const char* pages[]={"ИТОГ","РАУНДЫ","СРЕДНИЕ","РЕКОРДЫ","БОНУСЫ","СТАВКИ","ВЫПЛАТЫ"};
    header(b,pages[g.sheet],a,g.sheet+1,dataPages);
    b.text(5,25,machineName(g.scope),a);label(b,130,25,g.live?"СЕАНС":"ВСЁ ВРЕМЯ",ice);
    b.box(5,39,125,1,dim(a,15));char v[36];
    switch(g.sheet){
      case 0:
        numberItem(b,0,"РАУНДЫ",m.rounds);
        numberItem(b,1,"СТАВКИ",m.bet);
        numberItem(b,2,"ВЫПЛАТЫ",m.paid);
        signedItem(b,3,"ИТОГ",m.net());
        ratioItem(b,4,"ВОЗВРАТ",m.paid,m.bet);
        numberItem(b,5,"БАЛАНС ЗАЛА",g.settings.bank,a);
        numberItem(b,6,"СТАРТОВ",1+book.refills);
        timeItem(b,7,m.seconds);break;
      case 1:
        numberItem(b,0,"В ПЛЮС",m.won,mint);
        numberItem(b,1,"В НОЛЬ",m.push);
        numberItem(b,2,"В МИНУС",m.lost(),peach);
        ratioItem(b,3,"ДОЛЯ ПОБЕД",m.won,m.rounds);
        ratioItem(b,4,"С ВЫПЛАТОЙ",m.positive,m.rounds);
        numberItem(b,5,"ВЕСЬ ПЛЮС",m.gains,mint);
        numberItem(b,6,"ВЕСЬ МИНУС",m.losses,peach);
        numberItem(b,7,"СОВПАДЕНИЯ",m.combos);break;
      case 2:
        ratioItem(b,0,"СТАВКА",m.bet,m.rounds,false);
        ratioItem(b,1,"ВЫПЛАТА",m.paid,m.rounds,false);
        ratioItem(b,2,"ПЛЮС ПОБЕДЫ",m.gains,m.won,false);
        ratioItem(b,3,"МИНУС ПОТЕРИ",m.losses,m.lost(),false);
        if(m.rounds)snprintf(v,sizeof(v),"%+.2f",double(m.net())/m.rounds);else strcpy(v,"-");
        lineItem(b,4,"ЗА РАУНД",v);
        ratioItem(b,5,"СЕК. НА ХОД",m.seconds,m.rounds,false);
        numberItem(b,6,"ПУСТЫХ",m.bins[0]);numberItem(b,7,"ЧАСТИЧНЫХ",m.bins[1]);break;
      case 3:
        numberItem(b,0,"МАКС. ПРИЗ",m.biggest,gold);
        snprintf(v,sizeof(v),"X%lu.%lu",(unsigned long)m.bestUnits/10,(unsigned long)m.bestUnits%10);
        lineItem(b,1,"МАКС. X",v,a);
        numberItem(b,2,"ПИК ЗАЛА",book.peak,gold);
        signedItem(b,3,"СЕРИЯ",m.streak);
        numberItem(b,4,"ПОДРЯД +",m.maxRun,mint);
        numberItem(b,5,"ПОДРЯД -",m.maxDry,peach);
        numberItem(b,6,"СУПЕР 10X+",m.bins[6]+m.bins[7]);
        numberItem(b,7,"МЕГА 50X+",m.bins[7]);break;
      case 4:
        numberItem(b,0,"ОСОБЫЕ",m.extras,a);ratioItem(b,1,"ЧАСТОТА",m.extras,m.rounds);
        numberItem(b,2,"БОНУС-ХОДЫ",m.freeSpins);
        numberItem(b,3,"ПОВТОРЫ",m.repeats);
        numberItem(b,4,"КАСКАДЫ",m.cascades);
        numberItem(b,5,"КОМБИНАЦИИ",m.combos);
        numberItem(b,6,"ВРАЩЕНИЙ",uint64_t(m.rounds)+m.freeSpins+m.repeats);
        ratioItem(b,7,"ОСОБЫЙ 1 ИЗ",m.rounds,m.extras,false);break;
      case 5:case 6:{
        bool fees=g.sheet==5;
        int n=fees?stakeCount:8;
        for(int i=0;i<n;++i){
            uint32_t val=fees?m.byStake[i]:m.bins[i];
            if(fees)snprintf(v,sizeof(v),"%d ОЧК.",stakes[i]);
            numberItem(b,i,fees?v:buckets[i],val);
            b.meter(6,61+i*18,123,3,m.rounds?float(val)/m.rounds:0,a);
        }
        if(fees)b.center(170,"ЧИСЛО РАУНДОВ",a);
        break;
      }
    }
    b.center(195,"9/0 АВТОМАТ  X СЕАНС",a);b.center(209,",/L ЛИСТАТЬ  E CSV",fog);
    footer(b,"R ТОП  J ЛОГ  Q НАЗАД");
}
inline void rankingView(Screen& b,const Arcade& g){
    header(b,"МОЙ ТОП 10",gold);
    const char* sort[]={"РАУНДЫ","ИТОГ","ПРИЗ","МАКС. X"};
    b.text(5,24,g.live?"СЕАНС":"ВСЁ ВРЕМЯ",fog);label(b,130,24,sort[g.order],gold);
    int order[10];g.ranking(order);
    for(int j=0;j<10;j++){
        int id=order[j],y=41+16*j;
        auto c=games[id].accent;
        if(!j)tile(b,2,y-3,131,14,games[id].night);
        b.number(10,y,j+1,j==0?gold:fog);b.text(21,y,games[id].name,c);
        char v[24];int64_t val=g.rankKey(id);
        if(g.order==3)snprintf(v,sizeof(v),"%.1f",val/10.);
        else snprintf(v,sizeof(v),"%lld",SLong(val));
        label(b,130,y,v,ice);
    }
    b.center(208,",/L РЕЙТИНГ  X СЕАНС",gold);footer(b,"E CSV   Q НАЗАД");
}
inline void logView(Screen& b,const Arcade& g){
    auto& s=g.settings;Ink c=gold;
    int n=s.historySize(),cur=g.history;
    header(b,"ЖУРНАЛ",c,cur+1,n);
    if(!n){b.center(98,"ПОКА НЕТ РАУНДОВ",fog);footer(b,"Q  НАЗАД");return;}
    auto& e=s.recent(cur);char str[40];
    b.text(6,24,games[e.id].name,games[e.id].accent);
    snprintf(str,sizeof(str),"N%lu",(unsigned long)(s.life.rec[hallId].rounds-cur));label(b,130,24,str,ice);
    numberItem(b,0,"СТАВКА",stakes[e.rate]);numberItem(b,1,"ВЫПЛАТА",e.paid);
    signedItem(b,2,"ИТОГ",e.net());numberItem(b,3,"БАЛАНС",e.balance,c);
    numberItem(b,4,"ЭТАПОВ",1+e.extra);
    uint64_t lo=e.balance,hi=lo;
    for(int i=0;i<n;i++){uint64_t v=s.recent(i).balance;if(v>hi)hi=v;if(v<lo)lo=v;}
    int lastX=0,lastY=0;
    for(int i=n-1;i>=0;--i){
        auto v=s.recent(i).balance;
        int x=128-121*i/high(n-1,1),y=180-int((v-lo)*36/(hi==lo?1:hi-lo));
        b.box(x,y,1,181-y,grid);if(i+1<n)b.line(lastX,lastY,x,y,mint);
        lastX=x;lastY=y;
    }
    int x=128-121*cur/high(n-1,1),y=180-int((e.balance-lo)*36/(hi==lo?1:hi-lo));
    b.disc(x,y,3,c);b.dot(x,y,ice);
    b.center(191,"БАЛАНС ПО РАУНДАМ",fog);b.center(207,",/L ВЫБОР    E CSV",gold);
    footer(b,"Q  НАЗАД");
}

inline void helpView(Screen& b,const Arcade& g,Ink a){
    static constexpr const char* text[][12]={
      {"REEL CLUB","10 ИГР  10000 ОЧКОВ","ОБЩИЙ БАЛАНС","9/0  СМЕНА АВТОМАТА","SPACE  ВХОД И ПУСК",",/L  РАЗМЕР СТАВКИ","ПОВТОРНЫЙ SPACE","УСКОРЯЕТ ПРОКРУТКУ","Q  ВЫЙТИ В ЗАЛ","H  ПРАВИЛА И ПРИЗЫ","G  ЭТА СПРАВКА","P  НАСТРОЙКИ"},
      {"СТАВКА ЗА ВЕСЬ ХОД","ВКЛЮЧАЕТ ВСЕ ЛИНИИ","ОЧКИ БЕЗ ОБМЕНА","ПРИЗЫ УЖЕ ВКЛЮЧАЮТ","ВОЗВРАТ СТАВКИ","ЗЕЛЁНЫЙ ИТОГ - ПЛЮС","МЕНЬШЕ 10 ОЧКОВ","SPACE  НОВАЯ СЕРИЯ","СТАТИСТИКА ОСТАНЕТСЯ","F  СКОРОСТЬ","K/I  ГРОМКОСТЬ","M  БЕЗ ЗВУКА"},
      {"T  СТАТИСТИКА","ЗАЛ ИЛИ АВТОМАТ","9/0  СМЕНА АВТОМАТА",",/L  ПОКАЗАТЕЛИ","X  СЕАНС ИЛИ ВСЁ","СЕАНС ДО ВЫКЛЮЧЕНИЯ","ВОЗВРАТ В ПРОЦЕНТАХ","ВЫПЛАТЫ / СТАВКИ","ПОБЕДА - ПРИЗ ВЫШЕ","СТАВКИ ЗА ХОД","БОНУС ВХОДИТ","В ТОТ ЖЕ РАУНД"},
      {"R  МОЙ ТОП 10",",/L  СОРТИРОВКА","J  ИСТОРИЯ И ГРАФИК","ПОСЛЕДНИЕ 32 ИГРЫ","E  ЭКСПОРТ CSV","НА КАРТУ MICROSD","ПАПКА REELCLUB","ЖУРНАЛ SD ВКЛЮЧАЕТСЯ","В НАСТРОЙКАХ","ЗАПИСЬ КАЖДОГО ХОДА","В ROUNDS.CSV","С МОМЕНТА ВКЛЮЧЕНИЯ"},
      {"ПОЛОСЫ СТАТИСТИКИ","ПОКАЗЫВАЮТ ДОЛЮ","ОТ ВСЕХ РАУНДОВ","ЧАСТЬ  МЕНЬШЕ СТАВКИ","РОВНО  ВОЗВРАТ","1-2X  ВЫШЕ 1 ДО 2","2-5X  ОТ 2 ДО 5","5-10X  ОТ 5 ДО 10","ВЕРХНЯЯ ГРАНИЦА","ВСЕГДА ИСКЛЮЧАЕТСЯ","СУПЕР ОТ 10X","МЕГА ОТ 50X"}
    };
    header(b,"СПРАВКА",a,g.help+1,manualPages);
    for(int i=0;i<12;i++)b.center(29+16*i,text[g.help][i],i%3==0?a:ice);
    footer(b,",/L ЛИСТАТЬ  Q НАЗАД");
}
inline void ruleView(Screen& b,const Arcade& g,Ink a){
    const auto& m=games[g.id];
    header(b,m.name,a,g.help+1,3);
    const char* cap[]={"ТРИ В РЯД","ТРИ В РЯД","ТРИ В РЯД","ПЯТЬ НА ПОЛЕ","ТРИ В РЯД","ПЯТЬ НА ПОЛЕ","ТРИ В РЯД","ЧЕТЫРЕ ВМЕСТЕ","ЗА ТРИ ПОДРЯД","ТРИ В РЯД"};
    if(g.help==0){
        constexpr const char* detail[][9]={
         {"ОДНА ЛИНИЯ ПО ЦЕНТРУ","ТРИ РАВНЫХ ЗНАКА","ПРИЗЫ НА СТРАНИЦЕ 2","ДВА ПЕРВЫХ РАВНЫ","X4 ЗА ПАРУ СЛЕВА","ПЕРВАЯ ВИШНЯ X1","БЕРЁТСЯ ОДИН ПРИЗ","ОТ ТРОЙКИ ДО ВИШНИ","ОСОБЫЙ ХОД - ТРОЙКА"},
         {"ТРИ ГОРИЗОНТАЛИ","НУЖНЫ ТРИ ПОДРЯД","ГОЛУБОЙ АЛМАЗ","ЗАМЕНЯЕТ ЛЮБОЙ ЗНАК","И ДАЁТ X2 НА ЛИНИИ","ДАЖЕ С ДВУМЯ АЛМАЗАМИ","ТРИ АЛМАЗА X50","ОСОБЫЙ ХОД","АЛМАЗ В КОМБИНАЦИИ"},
         {"ТРИ РЯДА И ДИАГОНАЛИ","ВЫПЛАТЫ СКЛАДЫВАЮТСЯ","ОТ ТРЁХ КОЛЁС","В ЛЮБОМ МЕСТЕ","ЗАПУСКАЮТ РОЗЫГРЫШ","ВОСЕМЬ СЕКТОРОВ","X1 X2 X2 X3","X5 X7 X10 X50","ВЫБОР СЛУЧАЙНЫЙ"},
         {"СОБЕРИ ПЯТЬ ЗНАКОВ","ОДНОГО ВИДА ГДЕ УГОДНО","КАЖДАЯ МОЛНИЯ","ДОБАВЛЯЕТ ЕДИНИЦУ","К ОБЩЕМУ МНОЖИТЕЛЮ","СЕМЬ ОДИНАКОВЫХ","ДАЮТ ДВА БОНУС-ХОДА","БЕЗ НОВОЙ СТАВКИ","ПОВТОРНОГО БОНУСА НЕТ"},
         {"ПЯТЬ ЛИНИЙ СЛЕВА","ТРИ И БОЛЬШЕ ПОДРЯД","СКРЕЩЁННЫЕ КЛИНКИ","ЗАПОЛНЯЮТ СТОЛБЕЦ","И ЗАМЕНЯЮТ ЗНАКИ","ДУЭЛЬ ДАЁТ X2 ИЛИ X3","ЗА ЛИНИЮ С КЛИНКАМИ","ЧЕТЫРЕ ДАЮТ X3","ПЯТЬ ДАЮТ X12 К БАЗЕ"},
         {"ОТ ПЯТИ ОДИНАКОВЫХ","В ЛЮБОЙ ТОЧКЕ ПОЛЯ","ОНИ ИСЧЕЗАЮТ","НОВЫЕ ПАДАЮТ СВЕРХУ","КАСКАД ПОВЫШАЕТ X","ОТ X1 ДО X5","ДО ВОСЬМИ ПОЛЕЙ","ЗА ОДИН РАУНД","ВЫПЛАТЫ СУММИРУЮТСЯ"},
         {"ПЯТЬ ЛИНИЙ СЛЕВА","ТРИ И БОЛЬШЕ ПОДРЯД","ЧЕТЫРЕ X3  ПЯТЬ X12","ЯКОРЬ СОБИРАЕТ","ВЕСЬ ЖЕМЧУГ ОДИН РАЗ","ЦИФРА 1 ДАЁТ X0.5","ЦИФРА 2 ДАЁТ X1","ДОБАВЛЯЕТСЯ К ЛИНИЯМ","ОСОБЫЙ ХОД - СБОР"},
         {"ОТ ЧЕТЫРЁХ ОДИНАКОВЫХ","СОЕДИНЁННЫХ СТОРОНАМИ","ЗА КАЖДЫЙ ЛИШНИЙ ЗНАК","ЕЩЁ ОДИН БАЗОВЫЙ ПРИЗ","ОЧИЩЕННАЯ КЛЕТКА","УДВОИТ НОВУЮ ГРУППУ","X2 ТОЛЬКО ОДИН РАЗ","ДО ВОСЬМИ ПОЛЕЙ","ЗА ОДИН РАУНД"},
         {"ЗНАК В ЛЮБОМ РЯДУ","ОТ ТРЁХ КОЛОНОК","ПОДРЯД СЛЕВА","КОПИИ УМНОЖАЮТ ПУТИ","ЗА ЧЕТЫРЕ X3 К БАЗЕ","ТРИ СИЯНИЯ ВЕЗДЕ","ДАЮТ ТРИ БОНУС-ХОДА","СО СТОПКОЙ ЗНАКОВ","БЕЗ ПОВТОРА БОНУСА"},
         {"ПЯТЬ ЛИНИЙ СЛЕВА","ТРИ И БОЛЬШЕ ПОДРЯД","ЧЕТЫРЕ X3 К БАЗЕ","ТРИ ПЕЧАТИ И БОЛЬШЕ","ФИКСИРУЮТСЯ НА ПОЛЕ","ТРИ ПОВТОРА БЕСПЛАТНО","НОВАЯ ПЕЧАТЬ ДАЁТ 3","X0.8 ЗА КАЖДУЮ ПЕЧАТЬ","ЗА ВСЕ 12 СРАЗУ X100"}
        };
        atlas.art[m.n-1].draw(b,67,41,38);
        for(int i=0;i<9;i++)b.center(67+i*17,detail[g.id][i],i%3==0?a:ice);
    }else if(g.help==1){
        b.center(24,cap[g.id],a);
        for(int k=0;k<m.n;k++){
            int y=43+21*k;atlas.art[k].draw(b,23,y,20);
            char v[40];
            if(m.prize[k]){
                snprintf(v,sizeof(v),"X%d.%d",m.prize[k]/10,m.prize[k]%10);
                b.text(42,y-3,v,ice);
                snprintf(v,sizeof(v),"%d",m.prize[k]*g.fee()/10);label(b,121,y-3,v,a);
            }else b.text(42,y-3,"БОНУС",a);
        }
        char v[44];snprintf(v,sizeof(v),"ПРИ СТАВКЕ %d",g.fee());b.center(209,v,fog);
    }else{
        int lines=g.id==0?1:g.id==1?3:(g.id==2||g.id==4||g.id==6||g.id==9)?5:0;
        if(lines){
            b.center(30,"АКТИВНЫЕ ЛИНИИ",a);
            for(int j=0;j<lines;j++){
                int y=52+29*j;b.number(15,y-3,j+1,a);
                for(int x=0;x<m.w;x++){
                    for(int k=0;k<3;k++){
                        b.box(33+18*x,y-9+7*k,14,5,paths[j][x]==k?a:steel);
                    }
                }
            }
        }else if(g.id==3||g.id==5){
            const int coeff[]={1,2,4,8,16};
            b.center(40,"ЧИСЛО ЗНАКОВ",a);
            for(int i=0;i<5;i++){
                char v[42];snprintf(v,sizeof(v),"%d%s   X%d",5+i,i==4?"+":" ",coeff[i]);
                b.center(62+i*24,v,ice,2);
            }
            b.center(188,"УМНОЖАЕТ БАЗОВЫЙ ПРИЗ",a);
        }else{
            bool ways=g.id==8;
            b.center(34,ways?"ПРИМЕР ПУТЕЙ":"ПРИМЕР ГРУППЫ",a);
            for(int x=0;x<4;x++)for(int y=0;y<3;y++){
                int px=30+25*x,py=65+25*y;
                tile(b,px-11,py-11,23,23,steel);
                if(ways?(x==0?y!=1:x==1?true:x==2&&y==2):(x==1||(x==2&&y==1)))
                    atlas.art[0].draw(b,px,py,21);
            }
            b.center(144,ways?"2 X 3 X 1 = 6":"4 ЗНАКА",a);
            b.center(162,ways?"ШЕСТЬ ВЫПЛАТ":"ОДНА ВЫПЛАТА",ice);
            b.center(181,ways?"ЗА ТРИ ПОДРЯД":"ДИАГОНАЛЬ НЕ СЧИТАЕМ",fog);
        }
        b.center(207,"ОДНА ОБЩАЯ СТАВКА",a);
    }
    footer(b,",/L ЛИСТАТЬ  Q НАЗАД");
}

inline void settingsView(Screen& b,const Arcade& g,Ink a){
    header(b,"НАСТРОЙКИ",a);
    for(int j=0;j<parameters;j++){
        bool sel=g.opt==j;
        int y=24+22*j;
        if(sel)tile(b,4,y,127,20,a);
        b.text(9,y+7,labels[j],sel?night:ice);
        label(b,126,y+7,g.settings.value(j),sel?night:a);
    }
    if(g.opt==Journal){b.center(184,"REELCLUB/ROUNDS.CSV",a);b.center(196,"ЗАПИСЬ КАЖДОГО ХОДА",fog);}
    else if(g.opt==Volume||g.opt==Soundtrack||g.opt==Effects){
        b.center(184,g.speaker?"K / I  ГРОМКОСТЬ":"НЕТ ЗВУКОВОГО ВЫХОДА",a);b.center(196,"M  ТИШИНА",fog);
    }else{
        char v[40];snprintf(v,sizeof(v),"ЗАРЯД %d%%",g.battery);
        b.center(184,g.battery>=0?v:"FREEzzz",a);b.center(196,"F  БЫСТРАЯ ПРОКРУТКА",fog);
    }
    b.center(211,"9/0 РЯД  ,/L НАСТРОИТЬ",ice);
    footer(b,"Q  НАЗАД");
}
inline void Arcade::render(Screen& b)const{
    b.clear(night);atlas.choose(id);Ink a=cabinet().accent;
    switch(page){
      case Hall:picker(b,*this);break;
      case Play:face(b,*this);break;
      case Rules:ruleView(b,*this,a);break;
      case Options:settingsView(b,*this,a);break;
      case Manual:helpView(b,*this,a);break;
      case Data:statView(b,*this);break;
      case Log:logView(b,*this);break;
      case Ranking:rankingView(b,*this);break;
      case Refill:
        header(b,"КОНЕЦ СЕРИИ",a);
        atlas.art[0].draw(b,67,61,54);
        b.center(105,"МЕНЬШЕ 10 ОЧКОВ",fog);b.center(123,"+10000",gold,2);
        b.center(156,"НАЧАТЬ НОВУЮ СЕРИЮ?",ice);
        b.center(179,"ИСТОРИЯ СОХРАНИТСЯ",fog);
        footer(b,"SPACE  ДА     Q  ЗАЛ");
        break;
    }
    if(notice>0)footer(b,message,gold);
}
} // namespace reel
