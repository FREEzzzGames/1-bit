#pragma once
#include "Arcade.h"
namespace arcade {
inline void footer(Screen& b,const char* s,Ink c=fog){
    b.box(0,222,W,18,navy);b.center(228,s,c);
}
inline void header(Screen& b,const char* title,const char* side,Ink c){
    b.box(0,0,W,17,navy);b.box(0,0,3,17,c);b.text(6,5,title,ice);label(b,130,5,side,c);
}
inline void actionButton(Screen& b,const char* text,Ink c){
    tile(b,7,196,121,22,dim(c,13),3);tile(b,7,194,121,21,c,3);
    b.center(201,text,black);
}
inline void big(Screen& b,int y,const char* txt,Ink c){
    b.center(y+2,txt,dim(c,12),2);b.center(y,txt,c,2);
}
inline void background(Screen& b,int frame,Ink c){
    b.clear(black);
    for(int j=0;j<20;j++)b.box(0,20+j*10,W,10,dim(c,j<10?j/2:(19-j)/2));
    stars(b,frame);
}
inline const char* gameName(int j){return j==count?"МАРАФОН":games[j].name;}
inline Ink accent(int j){return j==count?gold:games[j].color;}
inline void cabinetView(Screen& b,const Arcade& g){
    // Downsample the actual board render into the cabinet monitor.
    static Ink demo[90*136];
    g.scene.paint(b);
    for(int y=0;y<136;y++)for(int x=0;x<90;x++)
        demo[y*90+x]=b.pix[b.offset((3*x+1)/2,18+(3*y+1)/2)];
    int k=g.id,t=g.frame;
    Ink c=games[k].color;
    background(b,t,c);
    b.box(0,0,W,15,navy);b.text(4,4,"ARCADE 10",ice);char txt[40];
    snprintf(txt,sizeof(txt),"%02d / 10",k+1);label(b,130,4,txt,c);
    for(int j=0;j<10;j++)b.box(3+13*j,16,11,2,j==k?c:steel);
    big(b,22,gameName(k),c);
    tile(b,18,40,99,137,dim(c,24),4);
    tile(b,19,41,97,135,black,4);
    for(int j=0;j<132;j++)for(int i=0;i<90;i++)b.dot(22+i,43+j,demo[(j+2)*90+i]);
    for(int s:{-1,1}){
        int x=67+s*(57+(t/18)%2);
        for(int i=0;i<3;i++){
            b.line(x-s*4,i+102,x,107+i,c);
            b.line(x,107+i,x-s*4,i+112,c);
        }
        for(int i=0;i<5;i++){
            b.box(67+s*53-1,56+i*6,3,3,dim(c,9+i*3));
            b.box(67+s*53-1,134+i*6,3,3,dim(c,21-i*3));
        }
    }
    const auto& m=g.settings.records[g.skill()][k];
    snprintf(txt,sizeof(txt),"РЕКОРД %lu",(unsigned long)m.best);
    b.center(182,m.best&&g.age/160%2?txt:games[k].genre,ice);
    actionButton(b,"SPACE  ИГРАТЬ",c);
    const char* hints[]={"9/0 ЛИСТАТЬ  H ПОМОЩЬ","T СПИСОК   C МАРАФОН","R РЕКОРДЫ   O ОПЦИИ"};
    footer(b,hints[t/160%3]);
}
inline void liveView(Screen& b,const Arcade& g){
    const auto& sc=g.scene;const auto& w=sc.w;Ink a=w.accent();char txt[48];
    sc.paint(b);
    b.box(0,0,W,17,black);
    b.text(4,5,"+",a);snprintf(txt,sizeof(txt),"%06d",w.score);b.text(11,5,txt,ice);
    if(g.tour)snprintf(txt,sizeof(txt),"%02d С",high(0,(roundTicks-w.t+59)/60));
    else snprintf(txt,sizeof(txt),"У%02d",w.level);
    b.center(5,txt,g.tour?lemon:a,1,73);
    for(int i=0;i<3;i++)heart(b,103+10*i,5,i<w.lives?coral:steel);
    const char* hints[]={"SPACE  ОГОНЬ   9/0 ,/L","9/0 ,/L   SPACE ТУРБО",",/L    SPACE  ПУСК","9 ВРАЩАТЬ  SPACE ВНИЗ","9/0  ,/L    ДО ПИРСОВ","SPACE  ИМПУЛЬС",",/L     SPACE  СМЭШ",",/L  ПРЫГАЙ ВЫШЕ","9 ГАЗ  0 ТОРМОЗ  ,/L","9/0 ,/L   SPACE ОГОНЬ"};
    if(g.tour){
        snprintf(txt,sizeof(txt),"ЭТАП %02d   %d/1000",g.id+1,g.stagePoints());footer(b,txt,a);
        b.meter(0,222,W,2,g.stagePoints()*.001f,a);
    }else if(w.age>170&&w.age%400>=290)footer(b,"P ПАУЗА    H ПРАВИЛА",fog);
    else if(g.id==5){snprintf(txt,sizeof(txt),"SPACE  ИМПУЛЬС X%d",sc.circuit.charge);footer(b,txt,a);}
    else if(g.id==9){snprintf(txt,sizeof(txt),"ЦЕЛИ %d/%d SPACE ОГОНЬ",sc.tanks.kills,sc.tanks.goal);footer(b,txt,a);}
    else footer(b,hints[g.id],a);
    if(w.event!=Running&&w.eventTime>=10){
        Ink c=w.event==Advance?mint:coral;
        tile(b,8,97,119,38,c,4);tile(b,9,98,117,36,black,4);
        b.center(105,w.event==Crash?"ПОПЫТКА ПОТЕРЯНА":w.event==Advance?"УРОВЕНЬ ПРОЙДЕН":"ИГРА ОКОНЧЕНА",c);
        snprintf(txt,sizeof(txt),w.event==Crash?"ОСТАЛОСЬ %d":"СЧЁТ %d",w.event==Crash?w.lives:w.score);
        b.center(120,txt,ice);
    }
}
inline void listView(Screen& b,const Arcade& g){
    bool scores=g.page==Ranking;
    int n=scores?11:10;
    header(b,scores?"РЕКОРДЫ":"ВСЕ ИГРЫ",skills[g.skill()],gold);
    for(int i=0;i<n;i++){
        int y=26+i*(scores?14:17);bool pick=i==g.selection;
        Ink c=accent(i);
        if(pick)tile(b,2,y-3,131,13,c);
        b.number(12,y,i+1,pick?black:dull,1,2);
        b.text(24,y,gameName(i),pick?black:c);
        if(scores){
            char v[20];snprintf(v,sizeof(v),"%lu",(unsigned long)g.settings.records[g.skill()][i].best);
            label(b,129,y,v,pick?black:ice);
        }else if(pick)b.text(119,y,">",black);
    }
    if(scores){
        auto& m=g.settings.records[g.skill()][g.selection];char v[40];
        snprintf(v,sizeof(v),"ИГР %lu  МИН %lu",(unsigned long)m.runs,(unsigned long)(m.seconds/60));
        b.center(181,v,fog);
        snprintf(v,sizeof(v),"ОЧКОВ %llu",(unsigned long long)m.points);
        b.center(195,v,ice);
        if(g.selection!=10){snprintf(v,sizeof(v),"ЛУЧШИЙ УРОВЕНЬ %lu",(unsigned long)m.level);b.center(209,v,gold);}
    }else b.center(206,"SPACE  НАЧАТЬ",lemon);
    footer(b,scores?"9/0 ВЫБОР    Q НАЗАД":"9/0   H ПОМОЩЬ   Q ЗАЛ");
}
inline void summaryView(Screen& b,const Arcade& g){
    Ink c=g.tour?gold:accent(g.id);char v[48];
    background(b,g.frame,c);
    if(g.page==Final){
        header(b,"МАРАФОН",g.record?"РЕКОРД":"ФИНИШ",gold);
        snprintf(v,sizeof(v),"%d/10000",g.cupTotal);big(b,24,v,gold);
        for(int i=0;i<10;i++){
            int y=48+i*14;b.text(5,y,gameName(i),accent(i));
            snprintf(v,sizeof(v),"%d",g.cup[i]);label(b,128,y,v,ice);
            b.meter(5,y+9,124,2,g.cup[i]/1000.f,accent(i));
        }
        actionButton(b,"SPACE  ПОВТОР",c);footer(b,"Q  В МЕНЮ");return;
    }
    bool pause=g.page==Paused;
    header(b,gameName(g.id),skills[g.skill()],c);
    big(b,41,pause?"ПАУЗА":g.tour?"ИТОГ ЭТАПА":g.record?"РЕКОРД!":"ФИНИШ",c);
    b.center(78,"СЧЁТ",fog);b.number(67,94,g.scene.w.score,ice,2);
    if(g.tour){
        snprintf(v,sizeof(v),"ЗАЧЁТ %d / 1000",g.stagePoints());b.center(121,v,lemon);
        snprintf(v,sizeof(v),"СУММА %d",g.cupTotal);b.center(137,v,ice);
        if(!pause){b.center(156,"ДАЛЬШЕ",fog);b.center(170,gameName(g.id+1),accent(g.id+1));}
    }else{
        snprintf(v,sizeof(v),"РЕКОРД %lu",(unsigned long)g.settings.records[g.skill()][g.id].best);
        b.center(124,v,lemon);
        snprintf(v,sizeof(v),"УРОВЕНЬ %d",g.scene.w.level);b.center(140,v,ice);
        snprintf(v,sizeof(v),"ВРЕМЯ %d:%02d",g.scene.w.t/3600,g.scene.w.t/60%60);b.center(155,v,fog);
    }
    if(pause)b.center(176,"H  ПРАВИЛА",c);
    actionButton(b,pause?"SPACE  ПРОДОЛЖИТЬ":g.tour?"SPACE  ДАЛЬШЕ":"SPACE  ЕЩЁ РАЗ",c);
    footer(b,g.tour?"Q  ВЫЙТИ ИЗ МАРАФОНА":"Q  В МЕНЮ");
}
inline void Arcade::render(Screen& b)const{
    b.clear(black);Ink c=accent(id);char txt[44];
    switch(page){
      case Hall:cabinetView(b,*this);break;
      case Play:liveView(b,*this);break;
      case Rules:
        header(b,"ПРАВИЛА",skills[skill()],c);
        big(b,28,gameName(id),c);
        for(int j=0;j<8;j++)b.center(57+16*j,games[id].help[j],j%3==0?c:ice);
        b.center(190,"P ПАУЗА   M ЗВУК",fog);
        b.center(205,origin==Paused?"SPACE ПРОДОЛЖИТЬ":"SPACE НАЧАТЬ",lemon);
        footer(b,"Q  НАЗАД");break;
      case Catalog:case Ranking:listView(b,*this);break;
      case Options:
        header(b,"НАСТРОЙКИ","ARCADE 10",c);
        for(int i=0;i<parameters;i++){
            int y=31+23*i;
            if(opt==i)tile(b,3,y-6,129,19,c);
            b.text(7,y,labels[i],i==opt?black:ice);label(b,127,y,settings.value(i),i==opt?black:c);
        }
        if(battery>=0){snprintf(txt,sizeof(txt),"ЗАРЯД %d%%",battery);b.center(171,txt,lemon);}
        b.center(186,"I/K  ГРОМКОСТЬ",ice);b.center(200,"9/0  ,/L  ИЗМЕНИТЬ",fog);
        footer(b,"Q  НАЗАД");break;
      case Tour:
        background(b,frame,gold);header(b,"ARCADE 10",skills[skill()],gold);
        big(b,37,"МАРАФОН",gold);b.center(66,"10 ИГР ПОДРЯД",ice);
        b.center(84,"ДО 45 СЕКУНД НА ИГРУ",ice);b.center(102,"ДО 1000 ЗА ЭТАП",lemon);
        b.center(120,"ЖИЗНИ ВОССТАНОВЯТСЯ",fog);b.center(136,"В НАЧАЛЕ КАЖДОЙ ИГРЫ",fog);
        snprintf(txt,sizeof(txt),"РЕКОРД %lu",(unsigned long)settings.records[skill()][10].best);
        b.center(165,txt,gold);actionButton(b,"SPACE  СТАРТ",gold);footer(b,"Q  В МЕНЮ");break;
      default:summaryView(b,*this);break;
    }
    if(notice>0)footer(b,message,gold);
}
} // namespace arcade
