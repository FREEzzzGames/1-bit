#pragma once
#include "Art.h"
namespace summit {
inline void label(Screen& b,int x,int y,const char* s,Ink c){b.text(x-b.length(s)*6+1,y,s,c);}
inline void header(Screen& b,const char* name,Ink a,int i=0,int n=0){
    b.box(0,0,W,18,depth);b.box(0,0,3,18,a);b.text(7,6,name,bright);
    if(n){char s[20];snprintf(s,sizeof(s),"%d/%d",i,n);label(b,130,6,s,a);}
    else {gem(b,118,9,2,dim(a,16));gem(b,126,9,3,a);}
}
inline void footer(Screen& b,const char* txt,Ink c=faint){
    b.box(0,223,W,17,depth);b.center(228,txt,c);
}
inline void row(Screen& b,int y,int h,const char* txt,bool selected,Ink a,const char* val=nullptr){
    if(selected){
        strip(b,3,y,129,h,a,4);b.text(8,y+(h-7)/2,">",sky);
    }else{
        b.box(15,y+h-1,111,1,steel);b.dot(9,y+h/2,quiet);
    }
    b.text(17,y+(h-7)/2,txt,selected?sky:bright);
    if(val)label(b,126,y+(h-7)/2,val,selected?sky:a);
}
inline void title(Screen& b,const Arcade& g,Ink a,int t){
    topScene(b,t,a);
    const char* names[]={"ИГРАТЬ","ПАРТИЯ","НАСТРОЙКИ","СТАТИСТИКА","КАК ИГРАТЬ"};
    const char* vals[]={g.settings.value(Size),g.settings.get(Mode)?"ТРЕН.":"КУБОК",g.settings.get(Vol)?"":"БЕЗ ЗВ.","","H"};
    for(int i=0;i<5;i++)row(b,119+20*i,19,names[i],g.root==i,a,vals[i]);
    footer(b,"9/0 ВЫБОР    SPACE OK");
}
inline void settingsPage(Screen& b,const Arcade& g,Ink a){
    bool game=g.page==Rules;
    header(b,game?"ПАРТИЯ":"НАСТРОЙКИ",a);
    for(int i=0;i<7;i++)
        row(b,24+22*i,21,game?ruleNames[i]:optNames[i],g.cursor==i,a,g.settings.value(i+(game?0:ruleCount)));
    static constexpr const char* hints[][2]={
        {"КУБОК ДО ОШИБКИ","ТРЕНИРОВКА БЕЗ ВЫЛЕТА"},
        {"5, 10 ИЛИ 15 ЗАДАНИЙ","ФИНАЛ НА МИЛЛИОН"},
        {"ОДНА ТЕМА ИЛИ ВСЕ 10","В БАЗЕ 3000 ВОПРОСОВ"},
        {"РОСТ ОТ ПРОСТОГО","К ТРУДНОМУ ИЛИ ФИКС."},
        {"ВРЕМЯ НА ОДИН ОТВЕТ","НА ПАУЗЕ ЧАСЫ СТОЯТ"},
        {"НЕСГОРАЕМЫЕ СУММЫ","ДЕЙСТВУЮТ В КУБКЕ"},
        {"СОВЕТ БЫВАЕТ НЕВЕРНЫМ","ТОЧНО - ВСЕГДА ВЕРНО"},
        {"ДВА ШАГА ДАЮТ ВРЕМЯ","ИЗМЕНИТЬ ВЫБОР"},
        {"ТРИ МЕЛОДИИ","ИЛИ БЕЗ МУЗЫКИ"},
        {"СИГНАЛЫ КНОПОК","И ОТВЕТОВ"},
        {"K ТИШЕ    I ГРОМЧЕ","M ВЫКЛЮЧИТЬ ЗВУК"},
        {"ЧЕТЫРЕ УРОВНЯ","V СМЕНА ЯРКОСТИ"},
        {"АКЦЕНТ И ПОДСВЕТКА","ВЫБРАННОГО ОТВЕТА"},
        {"БЛЕСК И ОЖИДАНИЕ","ПЕРЕД ПРОВЕРКОЙ"}};
    const auto& s=hints[g.cursor+(game?0:ruleCount)];
    b.center(183,s[0],a);b.center(195,s[1],faint);
    b.center(211,"9/0 СТРОКА  ,/L ВЫБОР",bright);
    footer(b,"P ИГРАТЬ    Q МЕНЮ");
}
inline void numbersPage(Screen& b,const Arcade& g,Ink a){
    header(b,"СТАТИСТИКА",a,g.manual+1,2);
    auto& s=g.settings;char txt[40];
    if(!g.manual){
        award(b,g.settings.get(Motion)?g.frame:0,a);
        snprintf(txt,sizeof(txt),"ПОБЕДЫ %lu / %lu",(unsigned long)s.wins,(unsigned long)s.games);
        b.center(88,txt,bright);
        snprintf(txt,sizeof(txt),"ЛУЧШАЯ СЕРИЯ %lu",(unsigned long)s.personal);b.center(102,txt,a);
        b.center(124,"РЕКОРДЫ КУБКА",faint);
        for(int i=0;i<3;i++){
            int y=146+i*16;
            b.text(10,y,steps[i],bright);b.text(26,y,"ВОПР.",faint);label(b,124,y,money[s.best[i]],a);
        }
        snprintf(txt,sizeof(txt),"ЗАРЯД %d%%",g.battery);
        b.center(205,g.battery<0?"FREEzzz":txt,quiet);
    }else{
        for(int i=0;i<nTopics;i++){
            int y=28+19*i;
            b.text(6,y,topics[i],bright);
            if(s.seen[i])snprintf(txt,sizeof(txt),"%lu%%",(unsigned long)(uint64_t(s.right[i])*100/s.seen[i]));
            else strcpy(txt,"-");
            label(b,129,y,txt,a);
            b.meter(6,y+11,124,2,s.seen[i]?float(s.right[i])/s.seen[i]:0,a);
        }
    }
    footer(b,",/L СТРАНИЦА  Q НАЗАД");
}
inline void guide(Screen& b,const Arcade& g,Ink a){
    const char* titles[]={"КУБОК","ОТВЕТЫ","ПОДСКАЗКИ","НАСТРОЙКА","ЗВУК И ЭКРАН"};
    header(b,titles[g.manual],a,g.manual+1,5);
    static constexpr const char* pages[][12]={
        {"ЦЕЛЬ  1 000 000 ОЧКОВ","ОТВЕЧАЙ БЕЗ ОШИБОК","В КАЖДОМ ВОПРОСЕ","ОДИН ВЕРНЫЙ ОТВЕТ","ОШИБКА ОСТАВЛЯЕТ","ПОСЛЕДНИЙ ПОРОГ","X  ЗАБРАТЬ ОЧКИ","ДО ВЫБОРА ОТВЕТА","T  ЛЕСТНИЦА ПРИЗОВ","ТРЕНИРОВКА","ОШИБКИ НЕ МЕШАЮТ","ДОЙТИ ДО КОНЦА"},
        {"A B C D  ВАРИАНТ","ИЛИ ЛИСТАЙ 9 И 0","SPACE  ВЫБРАТЬ","ЕЩЁ РАЗ SPACE","ПОДТВЕРЖДАЕТ ОТВЕТ","Q  ПЕРЕДУМАТЬ","P  ПАУЗА","H  СПРАВКА","ENTER  КАК SPACE","ПОСЛЕ ПАРТИИ","РАЗБОР ОТВЕТОВ","ЛИСТАЙ ПО ОДНОМУ"},
        {"1  ПОПОЛАМ","УБИРАЕТ ДВА ЛИШНИХ","ОТВЕТА","2  ПОМОЩЬ ЗАЛА","ПОКАЖЕТ ГОЛОСА","В ПРОЦЕНТАХ","3  ЗВОНОК ДРУГУ","ОН ПРЕДЛОЖИТ ОТВЕТ","ЗАЛ И ДРУГ ВИРТУАЛЬНЫ","И МОГУТ ОШИБАТЬСЯ","КАЖДАЯ ПОДСКАЗКА","ОДИН РАЗ ЗА ИГРУ"},
        {"В МЕНЮ ПАРТИЯ","ВЫБЕРИ ПРАВИЛА","И ТЕМУ ВОПРОСОВ","9/0  ПЕРЕЙТИ К СТРОКЕ",",/L  ИЗМЕНИТЬ","P  НАЧАТЬ ПАРТИЮ","СОВЕТЫ ТОЧНО","БЕЗ ОШИБОК ДРУГА","И БОЛЬШИНСТВА ЗАЛА","ВРЕМЯ НЕ ИДЁТ","ВО ВРЕМЯ ПОДСКАЗОК","И НА ПАУЗЕ"},
        {"K / I  ГРОМКОСТЬ","M  ТИШИНА","V  ЯРКОСТЬ","МУЗЫКА И СИГНАЛЫ","МЕНЯЮТСЯ ОТДЕЛЬНО","В НАСТРОЙКАХ","БАЗА ЗАДАНИЙ","3000 ВОПРОСОВ","10 ТЕМ  3 УРОВНЯ","РЕКОРДЫ ОСТАЮТСЯ","В ПАМЯТИ УСТРОЙСТВА","FREEzzz  SUMMIT"}};
    for(int i=0;i<12;i++)b.center(29+16*i,pages[g.manual][i],i%3==0?a:bright);
    footer(b,",/L СТРАНИЦА  H НАЗАД");
}
inline void showHints(Screen& b,const Contest& r,bool allowed,Ink a){
    for(int i=0;i<3;i++){
        bool avail=allowed&&!(r.used&(1<<i));
        int x=3+44*i;
        const char* txt[]={"50:50","ЗАЛ","ДРУГ"};
        strip(b,x,193,41,20,avail?steel:depth);
        b.number(x+4,200,i+1,avail?a:quiet);b.box(x+8,198,1,11,avail?quiet:steel);
        b.center(200,txt[i],avail?bright:quiet,1,x+25);
        if(!avail)b.box(x+3,203,35,1,quiet);
    }
}
inline void play(Screen& b,const Arcade& g,Ink a,int t){
    const Contest& r=g.run;bool review=g.page==Review;
    int pos=review?g.review:r.index;
    const Attempt& trial=r.list[pos];const Card& card=trial.card();
    bool reveal=review||g.page==Feedback;
    bool lock=g.page==Pending||g.page==Confirm;
    char v[52];
    snprintf(v,sizeof(v),"%02d/%02d",pos+1,review?r.played():r.total);
    b.text(4,5,v,faint);
    b.center(5,topics[card.topic],a,1,70);
    if(review)b.text(113,5,"ЛОГ",faint);
    else if(r.seconds){
        snprintf(v,sizeof(v),"%d",(r.remaining+59)/60);label(b,130,5,v,r.remaining<=300?fail:bright);
    }else{for(int j=0;j<3;j++)b.box(114+6*j,9-j*2,4,3+j*2,j<=card.tier?a:steel);}
    if(r.practice)snprintf(v,sizeof(v),"ВЕРНО %d",r.correctCount);
    else snprintf(v,sizeof(v),"%s",money[r.prize(pos+1)]);
    b.center(18,v,bright,2);
    int dots=r.total,space=8;
    for(int i=0;i<dots;i++){
        int x=67+space*i-(dots-1)*space/2;
        Ink c=i<pos?(r.list[i].ok()?success:fail):i==pos?a:quiet;
        if(r.checkpoint(i+1,g.settings.get(Steps)))gem(b,x,39,3,i<=pos?c:amber);
        else b.box(x-2,38,5,i==pos?3:2,c);
    }
    Lines question;question.wrapText(card.q,21,5);
    question.show(b,67,67,bright,10);
    if(!review&&r.seconds&&!reveal)b.meter(4,92,127,2,float(r.remaining)/(60*r.seconds),r.remaining<=300?fail:a);
    for(int i=0;i<4;i++){
        int y=96+24*i;
        bool select=i==r.choice&&!review;
        bool hidden=!review&&!r.active(i)&&!reveal;
        Ink bg=depth,fg=bright,ink=faint;
        if(hidden){bg=sky;fg=quiet;ink=quiet;}
        else if(reveal){
            if(i==trial.correct){bg=success;fg=ink=sky;}
            else if(i==trial.answer){bg=fail;fg=ink=sky;}
            else fg=ink=faint;
        }else if(select){
            bg=lock?mix(a,bright,4+abs((t%40)-20)):a;
            fg=ink=sky;
        }
        if(!hidden)strip(b,2,y,131,22,bg,4);
        else b.box(7,y+11,121,1,steel);
        if(!hidden){
            b.text(8,y+8,letters[i],ink);
            b.box(18,y+4,1,14,(fg==sky)?dim(bg,20):steel);
            Lines answer;answer.wrapText(trial.label(i),17,2);answer.show(b,75,y+11,fg,9);
        }
    }
    if(reveal){
        b.center(200,trial.ok()?"ВЕРНО":trial.answer<0?"ВРЕМЯ ВЫШЛО":"ОШИБКА",trial.ok()?success:fail,1);
        if(!review&&!r.practice){
            snprintf(v,sizeof(v),"%s %s",trial.ok()?"СЧЁТ":"ОСТАЛОСЬ",money[trial.ok()?r.earned:r.floorSlot]);
            b.center(212,v,faint);
        }else if(r.practice)b.center(212,"ТРЕНИРОВКА",faint);
        footer(b,review?",/L ЛИСТАТЬ  Q НАЗАД":r.outcome!=NoResult?"SPACE  ИТОГИ":"SPACE  ДАЛЬШЕ",bright);
    }else if(g.page==Confirm){
        b.center(202,"ЭТО ВАШ ОТВЕТ?",a);footer(b,"SPACE ДА    Q ИЗМЕНИТЬ",bright);
    }else if(g.page==Pending){
        b.center(202,"ОТВЕТ ПРИНЯТ",a);
        b.meter(7,220,121,2,bound(float(g.age)/(32+pos*2),0.f,1.f),a);
    }else{
        showHints(b,r,g.settings.get(Hints),a);
        footer(b,r.practice?"A-D ОТВЕТ    P ПАУЗА":"A-D ОТВЕТ   X ЗАБРАТЬ");
    }
}
inline void helpScreen(Screen& b,const Arcade& g,Ink a,int t){
    const Contest& r=g.run;bool poll=g.page==Poll;
    header(b,poll?"ПОМОЩЬ ЗАЛА":"ЗВОНОК ДРУГУ",a);
    Lines question;question.wrapText(r.now().card().q,21,5);
    question.show(b,67,48,bright);
    int progress=g.settings.get(Motion)?bound(g.age,0,45):45;
    if(poll){
        int mx=0;for(int u:r.votes)mx=high(mx,u);
        for(int i=0;i<4;i++){
            int h=r.votes[i]*progress*86/45/high(mx,1),x=19+32*i;
            Ink c=r.votes[i]==mx?a:lavender;
            strip(b,x-10,177-h,21,h+1,c,0);
            b.box(x-10,177-h,21,1,bright);
            char v[12];snprintf(v,sizeof(v),"%d%%",r.votes[i]*progress/45);
            b.center(166-h,v,c,1,x);
            b.center(186,letters[i],r.active(i)?bright:quiet,1,x);
        }
        b.center(205,"100 ГОЛОСОВ",faint);
    }else{
        for(int x=0;x<37;x++){
            int h=2+int(fabsf(sinf(t*.09f+x*.58f)*sinf(x*.17f))*(progress<45?8:18));
            b.box(12+x*3,104-h,2,2*h,x>7&&x<28?a:quiet);
        }
        if(progress<45)b.center(155,"НАБИРАЮ...",bright);
        else{
            b.center(133,r.confident?"Я УВЕРЕН":"МНЕ КАЖЕТСЯ",faint);
            strip(b,9,147,117,43,steel);
            b.center(151,letters[r.advice],a,2);
            Lines ans;ans.wrapText(r.now().label(r.advice),17,2);ans.show(b,67,177,bright,9);
        }
        b.center(204,"ВИРТУАЛЬНЫЙ ДРУГ",faint);
    }
    footer(b,"SPACE  К ВОПРОСУ",bright);
}
inline void ladder(Screen& b,const Arcade& g,Ink a){
    auto& r=g.run;header(b,"ЛЕСТНИЦА",a);
    int dy=r.total==15?13:r.total==10?18:26;
    int y=23+(195-r.total*dy)/2;
    for(int i=r.total;i>=1;i--,y+=dy){
        bool now=i==r.index+1;
        bool saved=r.checkpoint(i,g.settings.get(Steps));
        Ink c=now?sky:saved?amber:i<=r.index?success:faint;
        if(now)strip(b,6,y-2,123,12,a);
        b.number(20,y,i,c,1,2);
        if(saved)gem(b,39,y+3,3,c);
        if(r.practice&&i<=r.index)label(b,121,y,r.list[i-1].ok()?"ВЕРНО":"ОШИБКА",r.list[i-1].ok()?success:fail);
        else label(b,121,y,r.practice?"ВОПРОС":money[r.prize(i)],c);
    }
    footer(b,"SPACE  К ВОПРОСУ");
}
inline void ending(Screen& b,const Arcade& g,Ink a,int t){
    auto& r=g.run;
    bool won=r.outcome==Win;
    if(won){
        for(int j=0;j<82;j++){
            int x=(j*71+int(sinf(t*.07f+j)*6)+10)%W;
            int y=(j*37+t/(1+j%4))%225;
            b.box(x,y,j%2+1,3,j%3?amber:success);
        }
    }
    const char* names[]={"","МИЛЛИОН!","ИГРА ОКОНЧЕНА","ВРЕМЯ ВЫШЛО","ПРИЗ ВЗЯТ","ТРЕНИРОВКА"};
    header(b,names[r.outcome],a);
    award(b,t,a);
    char v[48];
    if(r.practice)snprintf(v,sizeof(v),"%d / %d",r.correctCount,r.total);
    else strcpy(v,money[r.payout]);
    b.center(87,v,won?amber:bright,2);
    snprintf(v,sizeof(v),"ВЕРНО %d ИЗ %d",r.correctCount,r.played());b.center(111,v,faint);
    int used=(r.used&1)+((r.used>>1)&1)+((r.used>>2)&1);
    snprintf(v,sizeof(v),"ПОДСКАЗКИ %d/3",used);b.center(126,r.best?"ЛИЧНЫЙ РЕКОРД":v,a);
    const char* items[]={"ЕЩЁ ПАРТИЯ","РАЗБОР ОТВЕТОВ","ГЛАВНОЕ МЕНЮ"};
    for(int j=0;j<3;j++)row(b,145+j*25,22,items[j],g.cursor==j,a);
    footer(b,"9/0 ВЫБОР    SPACE OK");
}
inline void Arcade::render(Screen& b)const{
    b.clear(sky);
    Ink a=accents[settings.get(Theme)];
    int t=settings.get(Motion)?frame:0;
    switch(page){
      case Home:title(b,*this,a,t);break;
      case Rules:case Options:settingsPage(b,*this,a);break;
      case Records:numbersPage(b,*this,a);break;
      case Manual:guide(b,*this,a);break;
      case Review:case Ask:case Confirm:case Pending:case Feedback:play(b,*this,a,t);break;
      case Poll:case Phone:helpScreen(b,*this,a,t);break;
      case Ladder:ladder(b,*this,a);break;
      case Paused:{
        header(b,"ПАУЗА",a);
        b.center(28,run.practice?"ТРЕНИРОВКА":"НАБРАНО ОЧКОВ",faint);
        if(run.practice)b.number(67,44,run.correctCount,bright,2);
        else b.center(44,money[run.earned],bright,2);
        char v[48];snprintf(v,sizeof(v),"ПОРОГ %s",money[run.floorSlot]);
        b.center(67,run.practice?"БЕЗ ВЫЛЕТА":v,a);
        const char* names[]={"ПРОДОЛЖИТЬ","ЛЕСТНИЦА","ЗАБРАТЬ ОЧКИ","КАК ИГРАТЬ","ПОКИНУТЬ ИГРУ"};
        for(int j=0;j<5;j++)row(b,87+j*23,22,names[j],j==cursor,a);
        b.center(209,"I/K  ЗВУК   V  СВЕТ",faint);footer(b,"P  ПРОДОЛЖИТЬ");break;
      }
      case Withdraw:
        header(b,"ВЫХОД ИЗ ИГРЫ",a);award(b,t,a);
        b.center(91,"ЗАБРАТЬ",bright);b.center(110,money[run.earned],a,2);
        b.center(138,"И ЗАВЕРШИТЬ ПАРТИЮ?",bright);
        b.center(177,"SPACE  ЗАБРАТЬ",a);b.center(197,"Q  ОСТАТЬСЯ",faint);
        footer(b,"РЕШЕНИЕ ЗА ВАМИ");break;
      case Results:ending(b,*this,a,t);break;
    }
    if(notice>0)footer(b,message,amber);
}
} // namespace summit
