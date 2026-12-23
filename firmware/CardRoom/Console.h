#pragma once
#include "Table.h"
namespace room {
inline const char* actionText(Action a,const Round& r){
    switch(a){
      case Hit:return "КАРТА";
      case Stand:return "СТОП";
      case DoubleBet:return "X2";
      case Split:return "СПЛИТ";
      case Surrender:return "СДАТЬСЯ";
      case Skip:return "НЕТ";
      case Insure:return "ДА";
      case Call:return r.owed()?"КОЛЛ":"ЧЕК";
      case Raise:return r.inStreet?"РЕЙЗ":"СТАВКА";
      case Fold:return "ПАС";
      case ContinueBet:return "ИГРАТЬ";
      case Rematch:return "РЕВАНШ";
      case Stay:return "ОТКРЫТЬ";
      default:return "";
    }
}
inline void answer(Screen& b,int x,int y,int w,int h,Ink a,int num,const char* name,bool sel){
    tile(b,x,y,w,h,sel?a:steel,2);
    char s[32];snprintf(s,sizeof(s),"%d %s",num,name);
    b.center(y+(h-7)/2,s,sel?night:ice,1,x+w/2);
}
inline void controlsView(Screen& b,const Arcade& g){
    auto& r=g.hand();auto a=g.table().accent;char v[58]={};
    if(r.state==Divide||r.state==Exchange){
        bool split=r.state==Divide;
        if(!split)snprintf(v,sizeof(v),"ОСТАВИТЬ %d  МЕНЯТЬ %d",countBits(r.pick),5-countBits(r.pick));
        else if(countBits(r.pick)==2){
            Partition p;p.build(r.me,r.pick);
            if(!p.legal())strcpy(v,"ПЯТЬ СЛАБЕЕ ДВУХ");
            else snprintf(v,sizeof(v),"%s / %s",fiveNames[category(p.big)],category(p.small)?"ПАРА":ranks[topRank(p.small)]);
        }else strcpy(v,"ВЫБЕРИ МЛАДШУЮ РУКУ");
        b.center(164,v,lemon);
        b.center(178,split?"1-7 ВЫБОР   B АВТО":"1-5 ОСТАВИТЬ КАРТЫ",ice);
        tile(b,6,192,123,24,a);
        b.center(201,split?"SPACE  ВСКРЫТИЕ":r.pick==31?"SPACE  ОСТАВИТЬ":"SPACE  ОБМЕНЯТЬ",night);
        footer(b,",/L КУРСОР   0 ВЫБОР");return;
    }
    Choices c=r.options();int n=c.n;
    switch(r.state){
      case Insurance:snprintf(v,sizeof(v),"СТРАХОВКА ЗА %d?",r.base/2);break;
      case BlackMove:snprintf(v,sizeof(v),"ВАШ ХОД   %d ИЗ 21",r.active().black());break;
      case Street:
        if(r.owed())snprintf(v,sizeof(v),"КОЛЛ %d  РЕЙЗ %d",r.owed(),r.owed()+r.streetUnit());
        else snprintf(v,sizeof(v),"%s  СТАВКА %d",r.botNote==1?"БОТ ЧЕК":"ВАШ ХОД",r.streetUnit());
        if(!r.canRaise())snprintf(v,sizeof(v),"КОЛЛ %d   ИЛИ ПАС",r.owed());
        break;
      case Ante:snprintf(v,sizeof(v),"ДОБАВИТЬ %d ОЧКОВ?",r.id==Trio?r.base:r.base*2);break;
      case GapMove:strcpy(v,"ТРЕТЬЯ БУДЕТ МЕЖДУ?");break;
      case TieWar:
        if(n==1)strcpy(v,"НЕ ХВАТАЕТ НА РЕВАНШ");
        else snprintf(v,sizeof(v),"РЕВАНШ ЗА %d?",r.base);
        break;
      default:break;
    }
    if(n<=2){
        b.center(171,v,lemon);
        for(int i=0;i<n;++i)answer(b,3+i*66,190,n==1?129:63,26,a,i+1,actionText(c.a[i],r),g.focus==i);
    }else if(n==3&&r.state==Street){
        b.center(171,v,lemon);
        for(int i=0;i<3;i++)answer(b,2+i*44,190,42,26,a,i+1,actionText(c.a[i],r),g.focus==i);
    }else{
        int dy=n==5?19:22;
        for(int i=0;i<n;++i){
            bool single=i==n-1&&n%2;
            answer(b,3+i%2*66,164+i/2*dy,single?129:63,dy-2,a,i+1,actionText(c.a[i],r),g.focus==i);
        }
    }
    footer(b,g.age/150%2?",/L ВЫБОР  SPACE OK":"ЦИФРА  ХОД  H  ПОМОЩЬ");
}
inline void bottom(Screen& b,const Arcade& g){
    const Round& r=g.hand();Ink a=g.table().accent;
    char v[60];
    if(g.busy()){
        b.center(174,"РАЗДАЧА",a);
        b.meter(18,193,99,4,float(g.phase)/g.duration,a);footer(b,"SPACE  БЫСТРЕЕ");return;
    }
    if(r.live()){controlsView(b,g);return;}
    bool end=r.state==Ended;
    if(end){
        Ink tone=r.net()>0?mint:r.net()<0?peach:lemon;
        const char* msg=r.reason==Normal?(r.net()>0?"ПОБЕДА":r.net()==0?"ВОЗВРАТ":r.total?"ЧАСТЬ":"ПРОИГРЫШ"):verdicts[r.reason];
        if(g.id==Pai)msg=r.net()>0?"ОБЕ ВАШИ":r.net()<0?"ОБЕ ДИЛЕРА":"ПО ОДНОЙ";
        if(r.reason==DealerNatural&&r.net()==0)msg=r.cover?"СТРАХОВКА":"НИЧЬЯ";
        snprintf(v,sizeof(v),"%s  %+d",msg,r.net());b.center(164,v,tone);
        snprintf(v,sizeof(v),"СТАВКА %d  ПРИЗ %d",r.fee,r.total);b.center(177,v,fog);
    }else if(!g.twoSides()){
        if(g.id==Texas)snprintf(v,sizeof(v),"БЛАЙНДЫ %d / %d",g.fee()/2,g.fee());
        else if(g.id==Trio||g.id==Stud)snprintf(v,sizeof(v),"С ИГРОЙ ДО %d",minCost(g.id,g.fee()));
        else if(g.id==BlackJack)strcpy(v,"БЛЭКДЖЕК 3 К 2");
        else strcpy(v,g.table().blurb);
        b.center(166,v,lemon);
        b.center(178,",/L  РАЗМЕР СТАВКИ",fog);
    }else{
        for(int i=0;i<3;i++){
            int x=2+44*i;
            tile(b,x,165,42,17,i==g.side()?a:steel,2);
            b.center(170,sideName(g.id,i),i==g.side()?night:ice,1,x+21);
        }
    }
    tile(b,3,191,51,27,steel,3);b.text(6,201,"<",a);b.text(46,201,">",a);
    b.number(28,201,g.fee(),ice);
    tile(b,57,191,75,27,a,3);
    b.center(195,"SPACE",night,1,94);b.center(206,end?"ЕЩЁ РАЗ":"РАЗДАТЬ",night,1,94);
    if(g.twoSides()){
        snprintf(v,sizeof(v),"9/0  НА %s  Q ЗАЛ",sideName(g.id,g.side()));footer(b,v,a);
    }else footer(b,g.age/210%2?"T СТАТ.   H ПРАВИЛА":"9/0 СТОЛ   Q ВЫХОД");
}
inline void face(Screen& b,const Arcade& g){
    auto& r=g.hand();Ink a=g.table().accent;char v[42];
    header(b,g.table().name,a,g.id+1,machineCount);
    snprintf(v,sizeof(v),"%llu ОЧ.",ULong(g.bank()));b.text(4,20,v,paper);
    if(r.live()||g.busy())snprintf(v,sizeof(v),"В ИГРЕ %d",r.fee);
    else if(r.state==Ended)snprintf(v,sizeof(v),"N%lu",(unsigned long)g.settings.life.rec[g.id].rounds);
    else strcpy(v,"H ?");
    label(b,130,20,v,a);
    felt(b,g);Layout layout(b,g);layout.render();bottom(b,g);
}
} // namespace room
