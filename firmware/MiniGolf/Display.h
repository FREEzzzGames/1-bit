#pragma once
#include "Art.h"
namespace golf {
inline void backdrop(Screen& d,const Arcade& a){
    auto& bg=a.bg;
    if(bg.scene!=a.course.index||bg.wide!=d.wide){
        paintField(d,a.course);
        memcpy(bg.saved,d.pix,sizeof(d.pix));
        bg.scene=a.course.index;bg.wide=d.wide;
    }else memcpy(d.pix,bg.saved,sizeof(d.pix));
    animated(d,a.course,a.phase);
    flag(d,a.course.cup,a.phase);
}
inline void menuArt(Screen& d,const Arcade& a){
    auto& c=a.course;
    d.box(0,0,W,25,night);d.box(0,24,W,1,dim(mint,17));
    d.text(14,6,"MINI",white,2);d.text(73,6,"GOLF",lemon,2);
    int h=112;
    d.box(0,h+6,W,H-h,night);capsule(d,67,h+6,6,61,night);
    d.box(54,h+4,27,2,grid);
    if(a.battery>=0){
        d.box(109,117,17,5,grid);d.box(126,118,2,3,grid);
        d.box(110,118,bound(a.battery,0,100)*15/100,3,a.battery<15?scarlet:mint);
    }
    d.text(6,125,"A",amber);d.text(123,125,"D",amber);
    d.center(122,names[c.world],pearl,2);
    for(int i=0;i<9;i++){
        Ink color=i==c.world?lemon:grid;d.box(25+i*10,143,6,2,color);
    }
    char line[52];
    snprintf(line,sizeof(line),"W S  ЛУНКА %02d   ПАР %d",c.hole+1,c.par);
    d.center(154,line,ice);
    d.text(6,170,"E",amber);d.center(170,modes[a.mode()],aqua);d.text(123,170,"Z",amber);
    d.center(184,a.mode()==Marathon&&!a.settings.runNext?"81 ЛУНКА С СОХРАН.":rule[a.mode()],gray);
    capsule(d,67,207,9,40,lemon);d.center(204,"ПРОБЕЛ  СТАРТ",night);
    d.center(226,"1-9 ПОЛЯ   H ПОМОЩЬ",pearl);
}
inline void guideArt(Screen& d,const Arcade& a,const Input& in){
    d.clear(night);
    d.center(8,"MINI GOLF",lemon,2);
    d.center(32,names[a.course.world],mint);d.center(45,tips[a.course.world],ice);
    const char* info[3][8]={
        {"A D  ИЛИ ПОВОРОТ","Z  ТОЧНЫЙ ПРИЦЕЛ","E  К СЛЕДУЮЩЕЙ ТОЧКЕ","W S И ЦИФРЫ  СИЛА","ПРОБЕЛ  УДАР","ДЕРЖИ ДЛЯ ЗАМАХА","F  ЛИНИЯ УДАРА","P ПАУЗА    Q МЕНЮ"},
        {"T  ГИРОСКОП ВКЛ ВЫКЛ","G  ЧУВСТВИТЕЛЬНОСТЬ","I  СМЕНА НАПРАВЛЕНИЯ","K  КАЛИБРОВКА","X  ЗАМОК ПРИЦЕЛА","C МЯЧ    V ПОДСВЕТКА","M ЗВУК   B ЯРКОСТЬ",""},
        {"ЛИМИТ 10 УДАРОВ","ВОДА И ЛАВА  +1","U В ТРЕНИРОВКЕ НАЗАД","R ДВАЖДЫ НОВЫЙ ТУР","В МЕНЮ W S ЛУНКА","A D ПОЛЕ   E Z РЕЖИМ","V В МАРАФОНЕ ЗАГРУЗКА",""}
    };
    for(int i=0;i<8;i++)d.center(65+17*i,info[a.helpPage][i],i%3==0?amber:ice);
    if(a.helpPage==1){
        d.box(21,190,93,1,gray);d.disc(67+int(bound(in.twist,-85.f,85.f)*.5f),190,3,lemon);
    }
    if(a.helpPage==2){
        char b[64];
        snprintf(b,sizeof(b),"ЛУЧШИЙ ТУР %d  МИКС %d",int(a.settings.record[a.course.world]),int(a.settings.mixBest));
        d.center(191,b,teal);
    }
    for(int i=0;i<3;i++)d.box(45+16*i,211,13,2,a.helpPage==i?lemon:grid);
    d.center(226,"A D ЛИСТАТЬ  H НАЗАД",gray);
}
inline void trajectory(Screen& d,const Arcade& a){
    auto& r=a.run;
    V pos=r.position,u=polar(a.angle),last=pos;
    int dots=0;
    if(a.settings.guide){
        Motion test;test.launch(pos,a.angle,a.power);
        int limit=a.settings.guide==2?22:7;
        for(int i=1;i<=270&&test.state==Flying&&dots<limit;i++){
            int old=test.bumps;
            test.advance(a.course,a.phase+i);
            if((test.p-last).len2()>=27||test.bumps!=old){
                int x=ir(test.p.x),y=ir(test.p.y);
                d.dot(x+1,y+1,night);d.dot(x,y,white);
                if(test.bumps!=old)d.disc(x,y,1,lemon);
                ++dots;last=test.p;
            }
        }
        int x=ir(test.p.x),y=ir(test.p.y);
        if(test.state==Rest)d.ring(x,y,3,pearl);
        if(test.state==Splash){
            d.line(x-2,y-2,x+2,y+2,scarlet);d.line(x-2,y+2,x+2,y-2,scarlet);
        }
    }
    // Top-down club head and short direction chevron.
    V h=pos-u*(7+(a.charge?7*a.power:0)),t=toward(u);
    d.tube(h-t*3,h+t*3,1,night);d.seg(h-t*3,h+t*3,amber);
    V tip=pos+u*12;
    for(int side:{-1,1}){
        V wing=tip-u*4+t*(3*side);d.tube(tip,wing,1,night);d.seg(tip,wing,lemon);
    }
}
inline void playerArt(Screen& d,const Arcade& a){
    const auto& r=a.run;V p=r.position;
    if(r.ball.state==Flying){
        for(int i=r.trailFill;i>0;i--){
            V q=r.trail[(r.trailAt+12-i)%12];
            d.disc(ir(q.x),ir(q.y),i<4?1:0,mix(scene[a.course.world].grass,ice,29-2*i));
        }
    }else if(!a.splash&&!r.sunk&&a.page==Play)trajectory(d,a);
    if(a.splash){
        float rad=(51-a.splash)*.25f;
        for(int k=0;k<8;k++){
            V q=p+polar(k*tau/8,rad);d.disc(ir(q.x),ir(q.y),a.splash>19?1:0,ice);
        }
    }else if(!r.sunk){
        Ink c=r.player?pink:skins[a.settings.skin];
        gem(d,ir(p.x),ir(p.y),3,c);
        if(r.ball.state==Flying)d.dot(ir(p.x+1.6f*sinf(r.ball.age*.23f)),ir(p.y+1),gray);
    }
}
inline void hud(Screen& d,const Arcade& a){
    const auto& r=a.run;auto& c=a.course;
    d.box(0,0,W,17,night);d.box(0,16,W,1,grid);
    char str[52];
    if(a.mode()==ClockRun)snprintf(str,sizeof(str),"%02d СЕК",(r.secondsLeft+119)/120);
    else if(a.mode()==Duel)snprintf(str,sizeof(str),"ИГРОК %d",r.player+1);
    else snprintf(str,sizeof(str),"%02d / %02d",r.index+1,a.length());
    d.text(5,5,str,r.player?pink:lemon);
    snprintf(str,sizeof(str),"ПАР %d",c.par);d.text(55,5,str,pearl);
    d.disc(104,8,3,white);d.number(120,5,r.strokes,white,1,2);
    d.box(0,222,W,18,night);
    d.text(4,228,a.locked?"X":a.settings.imu&&a.sense?"G":"A",a.locked?scarlet:aqua);
    d.box(15,228,83,7,grid);
    d.box(15,228,ir(83*a.power),7,a.charge?amber:lemon);
    for(int i=1;i<=9;i++)d.box(15+ir(8.3f*i),228,1,7,night);
    snprintf(str,sizeof(str),"%d%%",ir(a.power*100));d.center(228,str,white,1,117);
}
inline void summary(Screen& d,const Arcade& a){
    const auto& r=a.run;
    bool end=a.page==Finish,pause=a.page==Paused;
    Ink color=pause?aqua:end?lemon:r.sunk?mint:amber;
    int top=69;
    d.box(6,top,123,107,night);d.rect(6,top,123,107,color);
    char line[64];const char* title="";
    if(pause)title="ПАУЗА";
    else if(end){
        if(a.mode()==Duel)title=r.scores[0]==r.scores[1]?"НИЧЬЯ":r.scores[0]<r.scores[1]?"ИГРОК 1":"ИГРОК 2";
        else title=a.mode()==ClockRun?"ВРЕМЯ!":"ФИНИШ";
    }else if(!r.sunk)title=a.mode()==Precision?"ТОЧНОСТЬ":"ЛИМИТ";
    else title=r.strokes==1?"С ПЕРВОГО!":r.strokes<a.course.par?"НИЖЕ ПАРА":r.strokes==a.course.par?"ПАР":"В ЛУНКЕ!";
    d.center(80,title,color,2);
    if(pause){
        d.center(108,"P ПРОДОЛЖИТЬ",white);d.center(126,"H КЛАВИШИ",gray);
    }else{
        if(end){
            if(a.mode()==ClockRun)snprintf(line,sizeof(line),"ПРОЙДЕНО %d",r.index);
            else if(a.mode()==Duel)snprintf(line,sizeof(line),"СЧЕТ %d / %d",r.scores[0],r.scores[1]);
            else if(a.mode()==Precision)snprintf(line,sizeof(line),"ОЧКИ %d / 900",r.scores[0]);
            else snprintf(line,sizeof(line),"УДАРЫ %d  ПАР %d",r.scores[0],r.parSum);
        }else if(a.mode()==Precision)snprintf(line,sizeof(line),"ОЧКИ %d / 100",r.last);
        else snprintf(line,sizeof(line),"УДАРЫ %d  ПАР %d",r.strokes,a.course.par);
        d.center(107,line,ice);
        if(end){
            int best=a.mode()==Tour?a.settings.record[a.id/9]:a.mode()==Marathon?a.settings.allBest:
                a.mode()==ClockRun?a.settings.clockBest:a.mode()==Precision?a.settings.pointsBest:a.settings.mixBest;
            if(a.mode()!=Duel){snprintf(line,sizeof(line),"РЕКОРД %d",best);d.center(122,line,color);}
        }else{
            if(a.mode()==Duel)snprintf(line,sizeof(line),"ИГРОКИ %d / %d",r.scores[0],r.scores[1]);
            else snprintf(line,sizeof(line),"ВСЕГО %d",r.scores[0]);
            d.center(122,line,color);
        }
        d.center(142,end||a.mode()==Practice?"ПРОБЕЛ  ЕЩЕ РАЗ":"ПРОБЕЛ  ДАЛЬШЕ",ice);
    }
    d.center(159,"Q МЕНЮ",gray);
}
inline void Arcade::render(Screen& d,const Input& in)const{
    if(page==Guide)guideArt(d,*this,in);
    else{
        backdrop(d,*this);
        if(page==Menu)menuArt(d,*this);
        else{
            playerArt(d,*this);hud(d,*this);
            if(page!=Play)summary(d,*this);
        }
    }
    if(message){
        int y=page==Menu?184:page==Guide?191:228;
        d.box(0,y-3,W,13,night);d.center(y,toast,amber);
    }
}
} // namespace golf
