#pragma once
#include "Art.h"
namespace cue {
inline void cover(Screen& d,const Arcade& a,Ink felt){
    int id=a.id;const auto& card=book[id];
    d.text(6,7,"CUE CLUB",amber);
    d.number(98,7,id+1,ice,1,2);d.text(106,7,"/24",gray);
    trim(d,2,21,131,91,felt);weave(d,12,31,111,71,felt);
    for(int x:{20,42,67,92,114})for(int y:{25,107})d.disc(x,y,1,ivory);
    int centre[]={8,9,10,7,8,14,1,5,8,3,0,0,0,1,7,6,2,0,1,2,3,2,0,0};
    int left=id>=FreePyr?1:3,right=id>=FreePyr?2:11;
    if(id==Snooker||id==SixRed){left=4;right=1;}
    if(id==Bumper)left=5;
    float t=.23f*sinf(a.clock*.015f);
    shade(d,36,55,18,colorOf(id,left),striped(id,left),id<=ThreeBall&&id!=Blackball?left:0,.35f+t);
    shade(d,98,55,18,colorOf(id,right),striped(id,right),id<=ThreeBall&&id!=Blackball?right:0,-.55f+t);
    int c=centre[id];shade(d,67,74,24,colorOf(id,c),striped(id,c),id<FreePyr||id==Classic?c:0,.4f+t);
    d.center(117,family(id),gray);
    d.center(131,card.title,ivory,2);
    d.center(153,card.goal,amber);
    d.center(170,rivals[a.settings.format],ice);
    d.text(4,170,"E",teal);d.text(125,170,"Z",teal);
    if(a.settings.format==Robot){
        char b[40];snprintf(b,sizeof(b),"V  %s",levels[a.settings.skill]);d.center(183,b,gray);
    }else d.center(183,a.settings.format==Local?"ХОДИТЕ ПО ОЧЕРЕДИ":"U  ОТМЕНИТЬ УДАР",gray);
    capsule(d,67,207,9,39,amber);d.center(204,"ПРОБЕЛ  ИГРАТЬ",coal);
    d.center(226,"A D СТОЛЫ   H ПОМОЩЬ",ivory);
}
inline void manual(Screen& d,const Arcade& a,const Input& in){
    d.center(8,book[a.id].title,ivory,2);
    d.box(8,29,119,1,grid);
    if(a.helpPage==0){
        d.center(39,book[a.id].goal,amber);d.center(55,book[a.id].rule,ice);
        d.center(69,book[a.id].note,ice);d.center(89,"КОРОТКИЕ ПРАВИЛА",gray);
        d.center(107,"A D  ПРИЦЕЛ",teal);d.center(122,"Z  ТОЧНО   E  СОВЕТ",ivory);
        d.center(137,"ПОВОРОТ  НАВЕДЕНИЕ",ivory);
        d.center(152,"ПРОБЕЛ  УДАР",amber);
        d.center(167,"УДЕРЖИВАЙ ДЛЯ СИЛЫ",ivory);
        d.center(182,"P  ПАУЗА    Q  МЕНЮ",gray);
        char b[50];snprintf(b,sizeof(b),"ПОБЕД %d  СЕРИЯ %d",int(a.settings.wins[a.id]),int(a.settings.series[a.id]));d.center(199,b,teal);
    }else if(a.helpPage==1){
        const char* text[]={"Y  СЛЕДУЮЩАЯ ЦЕЛЬ","V  СМЕНА БИТКА","1-6  ЛУЗА ПО РЯДАМ","W S  НАКАТ И ОТТЯЖКА","J L  ВИНТ  O СБРОС","F  ЛИНИИ  N НОМЕРА","С РУКИ  A D E Z","ПРОБЕЛ  ПОСТАВИТЬ","U  ОТМЕНА В ТРЕНИР.","R ДВАЖДЫ  РЕСТАРТ"};
        for(int i=0;i<10;i++)d.center(40+i*17,text[i],i%3?ivory:amber);
    }else{
        const char* text[]={"T  ГИРОСКОП ВКЛ ВЫКЛ","G  ЧУВСТВИТЕЛЬНОСТЬ","I  ОБРАТНЫЙ ПОВОРОТ","K  КАЛИБРОВКА","X  ЗАМОК ПРИЦЕЛА","C  СУКНО  B ЯРКОСТЬ","M  ЗВУК   0 LED"};
        for(int i=0;i<7;i++)d.center(40+i*16,text[i],i%3?ivory:amber);
        d.center(161,!a.sense?"НЕТ ДАТЧИКА":a.settings.imu?"ГИРОСКОП ВКЛ":"ГИРОСКОП ВЫКЛ",teal);
        d.box(23,188,89,1,gray);d.disc(67+int(bound(in.twist,-85.f,85.f)*.5f),188,3,amber);
    }
    for(int i=0;i<3;i++)d.box(45+16*i,214,13,2,a.helpPage==i?amber:grid);
    d.center(225,"A D ЛИСТАТЬ  H НАЗАД",gray);
}
inline void balls(Screen& d,const Arcade& a){
    auto& w=a.game.w;int r=ir(w.r);
    for(int i=0;i<w.n;i++)if(w.active(i)){
        V p=w.ball[i].p;
        if(w.ball[i].v.len2()>6400)stroke(d,p,p-w.ball[i].v*.022f,dim(colorOf(w.mode,i),16));
        d.disc(ir(68+p.x),ir(121+p.y),r,dim(coal,15));
    }
    for(int i=0;i<w.n;i++)if(w.active(i)){
        const auto& b=w.ball[i];miniBall(d,w.mode,i,b.p,r,b.roll);
        if(a.settings.labels&&!w.moving&&i>0&&w.mode!=Bumper&&w.mode!=Circle){
            int digit=w.snooker()?a.game.value(i):i;
            int x=ir(67+b.p.x),y=ir(120+b.p.y);
            int len=digit>9?7:3;
            d.box(x-len/2,y-2,len,5,coal);
            constexpr uint16_t glyph[]={31599,11415,29671,29647,23497,31183,31215,29257,31727,31695};
            for(int j=0;j<=int(digit>9);j++){
                int k=j==0&&digit>9?1:digit%10;
                for(int bit=0;bit<15;bit++)if(glyph[k]&(1<<(14-bit)))d.dot(x-len/2+4*j+bit%3,y-2+bit/3,ice);
            }
        }
    }
}
inline int sightLine(Screen& d,const Arcade& a){
    auto& m=a.game;auto& w=m.w;
    if(w.moving||a.result||!w.active(w.cueId))return -1;
    V p=w.striker().p,n=polar(a.angle);
    if(m.hand){
        bool ok=w.clear(p,w.cueId)&&m.inZone(p);
        d.ring(ir(p.x+67),ir(p.y+120),7,ok?teal:red);return -1;
    }
    Ray ray;ray.trace(w,p,n,w.cueId);
    int target=ray.object;
    if(a.settings.guide){
        Ink c=target>=0&&!m.legal(target)&&w.mode!=Bumper?red:ivory;
        stroke(d,p,ray.pos,mix(c,coal,8));
        dotPath(d,p,ray.pos,c,5);
        if(target>=0)d.ring(ir(ray.pos.x+67),ir(ray.pos.y+120),ir(w.r),c);
        if(a.settings.guide==2&&ray.hole<0){
            if(target>=0){
                V out=ray.normal*(-1),t=w.ball[target].p;
                Ray next;next.trace(w,t,out,target,w.cueId);
                dotPath(d,t,next.pos,amber,2.55f);
                V slip=n-out*(n.dot(out)*(1.f-.195f*a.lift));
                if(slip.len()>.09f){
                    Ray back;back.trace(w,ray.pos,slip.unit(),target,w.cueId);
                    dotPath(d,ray.pos,ray.pos+slip.unit()*fminf(32,back.distance),teal);
                }
            }else{
                V b=ray.bounce(n);Ray next;next.trace(w,ray.pos+b*.04f,b,w.cueId);
                dotPath(d,ray.pos,next.pos,teal,2.8f);target=next.object;
            }
        }
    }
    V base=hub+p-n*(w.r+3+a.power*10);
    d.tube(base,base-n*32,1,rgb(138,72,31));d.seg(base,base-n*31,ivory);
    d.tube(base-n*25,base-n*40,1,coal);d.seg(base-n*27,base-n*38,amber);
    d.seg(base,base-n*2,blue);
    if(w.mode==FreePyr||w.mode==Bumper)d.ring(ir(67+p.x),ir(120+p.y),6,amber);
    return target;
}
inline void hud(Screen& d,const Arcade& a,int target){
    auto& m=a.game;auto& w=m.w;int id=m.mode;
    d.box(0,0,W,15,0);d.box(0,226,W,14,0);
    for(int i=0;i<2;i++){
        int x=i?116:18;Ink c=i?pink:teal;
        if(i==m.side)capsule(d,x,7,6,11,c);
        d.number(x,4,m.score[i],i==m.side?coal:c,1,2);
    }
    d.center(4,book[id].code,ivory);
    float amount=a.power>0?a.power:a.recommended;
    d.box(1,35,5,169,grid);
    int fill=ir(169*amount);d.box(1,204-fill,5,fill,a.power>0?amber:dim(teal,23));
    for(int i=0;i<16;i++)d.box(1,43+10*i,5,1,0);
    d.box(0,203-ir(a.recommended*168),7,2,ice);
    d.disc(129,58,5,ivory);d.disc(129+a.spin*2,58-a.lift*2,1,ruby);
    d.text(127,81,a.locked?"X":"G",a.locked?red:a.sense&&a.settings.imu?teal:gray);
    if(id==Circle){
        d.center(31,"ORBIT",amber);d.center(202,"10 ШАРОВ",ivory);
    }
    char info[64]={};
    if(w.moving)snprintf(info,sizeof(info),"УДАР %d  БОРТЫ %d",m.shots[m.side],w.log.rails);
    else if(m.machine())snprintf(info,sizeof(info),"БОТ  %s",levels[a.settings.skill]);
    else if(m.hand)snprintf(info,sizeof(info),"A D E Z  С РУКИ");
    else if(a.charging)snprintf(info,sizeof(info),"СИЛА  %d%%",ir(a.power*100));
    else if(w.snooker()){
        const char* names[]={"КРАСНЫЙ","ЖЕЛТЫЙ","ЗЕЛЕНЫЙ","КОРИЧНЕВЫЙ","СИНИЙ","РОЗОВЫЙ","ЧЕРНЫЙ"};
        snprintf(info,sizeof(info),"ЦЕЛЬ  %s",m.phase==1?"ЦВЕТНОЙ":names[m.phase==2?bound(w.low(),0,6):0]);
    }else if(w.groups()){
        const char* g=m.group[m.side]==0?"ВЫБОР":m.remaining(m.group[m.side])==0?"ШАР 8":
            id==Blackball?(m.group[m.side]==1?"КРАСНЫЕ":"ЖЕЛТЫЕ"):(m.group[m.side]==1?"1-7":"9-15");
        snprintf(info,sizeof(info),"ЦЕЛЬ %s  КИЙ %02d",g,larger(target,0));
    }else if(w.ordered())snprintf(info,sizeof(info),"ЦЕЛЬ %02d  ПРИЦЕЛ %02d",w.low(),larger(target,0));
    else if(w.splitCue())snprintf(info,sizeof(info),"%s  ДО %d",m.side?"ЖЕЛТЫЙ":"БЕЛЫЙ",m.limit());
    else if(id==Bumper||id==FreePyr)snprintf(info,sizeof(info),"V БИТОК  E ПРИЦЕЛ");
    else if(id==ThreeBall)snprintf(info,sizeof(info),"УДАРЫ %d",m.score[m.side]);
    else snprintf(info,sizeof(info),"ПРИЦЕЛ %02d  H ПОМОЩЬ",larger(target,0));
    d.center(230,info,ivory);
}
inline void Arcade::render(Screen& d,const Input& in)const{
    d.clear(0);Ink felt=cloth[tableSkin(id,settings.theme)];
    if(page==Menu)cover(d,*this,felt);
    else if(page==Guide)manual(d,*this,in);
    else{
        board(d,game,felt);int target=sightLine(d,*this);balls(d,*this);hud(d,*this,target);
        if(page==Paused||page==End){
            d.box(6,72,123,98,panel);d.rect(6,72,123,98,amber);
            const char* outcome=game.winner==2?"НИЧЬЯ":game.format==Practice?"ФИНИШ":game.format==Local?(game.winner?"ИГРОК 2":"ИГРОК 1"):game.winner?"БОТ ПОБЕДИЛ":"ПОБЕДА";
            d.center(85,page==Paused?"ПАУЗА":outcome,ivory,d.length(outcome)>10&&page==End?1:2);
            if(page==End){
                char line[52];snprintf(line,sizeof(line),"%d  /  %d",game.score[0],game.score[1]);
                d.center(110,line,teal);d.center(133,"ПРОБЕЛ  РЕВАНШ",ice);
            }else{
                d.center(110,"P  ПРОДОЛЖИТЬ",teal);d.center(133,"H  ПРАВИЛА",ice);
            }
            d.center(151,"Q  МЕНЮ",gray);
        }
    }
    if(message>0){
        int y=page==Guide?203:page==Menu?225:229;
        d.box(0,y-3,135,13,panel);d.center(y,toast,game.foul?red:amber);
    }
}
} // namespace cue
