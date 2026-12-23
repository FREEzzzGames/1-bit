#pragma once
#include "Console.h"
#include "Guide.h"
namespace room {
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
    constexpr const char* pages[]={"ИТОГ","РАЗДАЧИ","СРЕДНИЕ","РЕКОРДЫ","ДЕТАЛИ","БАЗА","ВЫПЛАТЫ"};
    header(b,pages[g.sheet],a,g.sheet+1,dataPages);
    b.text(5,25,machineName(g.scope),a);label(b,130,25,g.live?"СЕАНС":"ВСЁ ВРЕМЯ",ice);
    b.box(5,39,125,1,dim(a,15));char v[36];
    switch(g.sheet){
      case 0:
        numberItem(b,0,"РАЗДАЧИ",m.rounds);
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
        numberItem(b,7,"ПЛЮС ИЛИ НОЛЬ",m.won+m.push);break;
      case 2:
        ratioItem(b,0,"СТАВКА",m.bet,m.rounds,false);
        ratioItem(b,1,"ВЫПЛАТА",m.paid,m.rounds,false);
        ratioItem(b,2,"ПЛЮС ПОБЕДЫ",m.gains,m.won,false);
        ratioItem(b,3,"МИНУС ПОТЕРИ",m.losses,m.lost(),false);
        if(m.rounds)snprintf(v,sizeof(v),"%+.2f",double(m.net())/m.rounds);else strcpy(v,"-");
        lineItem(b,4,"ЗА РАЗДАЧУ",v);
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
        for(int i=0;i<6;i++)numberItem(b,i,details[g.scope][i],m.stats[i],i?ice:a);
        b.center(170,"СЧЁТЧИКИ СТОЛА",a);
        break;
      case 5:case 6:{
        bool fees=g.sheet==5;
        int n=fees?stakeCount:8;
        for(int i=0;i<n;++i){
            uint32_t val=fees?m.byStake[i]:m.bins[i];
            if(fees)snprintf(v,sizeof(v),"%d ОЧК.",stakes[i]);
            numberItem(b,i,fees?v:buckets[i],val);
            b.meter(6,61+i*18,123,3,m.rounds?float(val)/m.rounds:0,a);
        }
        if(fees)b.center(170,"ЧИСЛО РАЗДАЧ",a);
        break;
      }
    }
    b.center(195,"9/0 СТОЛ  X СЕАНС",a);b.center(209,",/L ЛИСТАТЬ  E CSV",fog);
    footer(b,"R ТОП  J ЛОГ  Q НАЗАД");
}
inline void rankingView(Screen& b,const Arcade& g){
    header(b,"МОЙ ТОП 10",gold);
    const char* sort[]={"РАЗДАЧИ","ИТОГ","ПРИЗ","МАКС. X"};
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
    if(!n){b.center(98,"ПОКА НЕТ РАЗДАЧ",fog);footer(b,"Q  НАЗАД");return;}
    auto& e=s.recent(cur);char str[40];
    b.text(6,24,games[e.id()].name,games[e.id()].accent);
    snprintf(str,sizeof(str),"N%lu",(unsigned long)(s.life.rec[hallId].rounds-cur));label(b,130,24,str,ice);
    numberItem(b,0,"СТАВКА",e.spent);numberItem(b,1,"ВЫПЛАТА",e.paid);
    signedItem(b,2,"ИТОГ",e.net());numberItem(b,3,"БАЛАНС",e.balance,c);
    numberItem(b,4,"РЕШЕНИЙ",e.moves);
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
    b.center(191,"БАЛАНС ПО РАЗДАЧАМ",fog);b.center(207,",/L ВЫБОР    E CSV",gold);
    footer(b,"Q  НАЗАД");
}

inline void settingsView(Screen& b,const Arcade& g,Ink a){
    header(b,"НАСТРОЙКИ",a);
    for(int j=0;j<parameters;j++){
        bool sel=g.opt==j;
        int y=22+19*j;
        if(sel)tile(b,4,y,127,18,a);
        b.text(9,y+7,labels[j],sel?night:ice);
        label(b,126,y+7,g.settings.value(j),sel?night:a);
    }
    if(g.opt==Journal){b.center(184,"CARDROOM/ROUNDS.CSV",a);b.center(196,"КАЖДАЯ РАЗДАЧА",fog);}
    else if(g.opt==Volume||g.opt==Soundtrack||g.opt==Effects){
        b.center(184,g.speaker?"K / I  ГРОМКОСТЬ":"НЕТ ЗВУКОВОГО ВЫХОДА",a);b.center(196,"M  ТИШИНА",fog);
    }else{
        char v[40];snprintf(v,sizeof(v),"ЗАРЯД %d%%",g.battery);
        b.center(184,g.battery>=0?v:"FREEzzz",a);b.center(196,"F  ТЕМП РАЗДАЧИ",fog);
    }
    b.center(211,"9/0 РЯД  ,/L НАСТРОИТЬ",ice);
    footer(b,"Q  НАЗАД");
}
inline void Arcade::render(Screen& b)const{
    b.clear(night);Ink a=table().accent;
    switch(page){
      case Hall:picker(b,*this);break;
      case Play:face(b,*this);break;
      case Rules:ruleView(b,*this,a);break;
      case Options:settingsView(b,*this,a);break;
      case Manual:helpView(b,*this,a);break;
      case Data:statView(b,*this);break;
      case Log:logView(b,*this);break;
      case Ranking:rankingView(b,*this);break;
      case Concede:
        header(b,"ВЫЙТИ ИЗ ИГРЫ?",a);
        art.draw(b,backCard,46,38,42,58,a);
        b.center(115,"СТАВКА БУДЕТ ПОТЕРЯНА",peach);
        b.number(67,136,hand().fee,gold,2);b.center(170,"SPACE  ВЕРНУТЬСЯ",ice);
        b.center(192,"Q  СДАТЬСЯ И ВЫЙТИ",a);footer(b,"ПОДТВЕРЖДЕНИЕ");
        break;
      case Refill:
        header(b,"КОНЕЦ СЕРИИ",a);
        chip(b,67,59,19,gold);
        b.center(105,"МЕНЬШЕ 20 ОЧКОВ",fog);b.center(123,"+10000",gold,2);
        b.center(156,"НАЧАТЬ НОВУЮ СЕРИЮ?",ice);
        b.center(179,"ИСТОРИЯ СОХРАНИТСЯ",fog);
        footer(b,"SPACE  ДА     Q  ЗАЛ");
        break;
    }
    if(notice>0)footer(b,message,gold);
}
} // namespace room
