#pragma once
#include "Arcades.h"
#include "Glass.h"
#include "Labyrinth.h"
#include "Kinetic.h"
#include "Cradle.h"

namespace orbit {
enum Page { Menu, Play, Paused, End, Guide };
constexpr const char* names[count]={
    "БИЛЬЯРД","ДИНО","МОЛНИЯ","СТЕКЛО","ЛАБИРИНТ","СТРУНЫ","ПРУЖИНА","СПИННЕР","МАЯТНИК"};
constexpr const char* hint[count]={
    "A D ЦЕЛЬ  ПРОБЕЛ БЕЙ","E ИЛИ ПРОБЕЛ  ПРЫЖОК","E Z ТЯНИ  V ВИД",
    "A D E Z  ПРОБЕЛ БЕЙ","НАКЛОН ИЛИ A D E Z","1-5 НОТЫ  A D ВЗМАХ",
    "ЗАЖМИ И ОТПУСТИ","A D ВРАЩАЙ  Z СТОП","A D ТЯНИ  E ШАРЫ"};
constexpr const char* help[count][3]={
    {"A D НАПРАВЛЕНИЕ","E ПРИЦЕЛ  Z ТОЧНО","ДЕРЖИ ПРОБЕЛ И ПУСТИ"},
    {"ПРЫГАЙ ЧЕРЕЗ КАМНИ","E ПРОБЕЛ ИЛИ ВСТРЯСКА","Z БЫСТРО ВНИЗ"},
    {"E Z ИЛИ НАКЛОН","ПРОБЕЛ ДО УПОРА","V СМЕНИТЬ ВИД"},
    {"A D E Z ИЛИ НАКЛОН","ПРОБЕЛ ИЛИ ВСТРЯСКА","ДЕРЖИ ДЛЯ СЕРИИ"},
    {"ДОВЕДИ ШАР В ЦЕНТР","A D E Z ИЛИ НАКЛОН","ПРОБЕЛ МЕДЛЕННО"},
    {"1-5 ИЛИ НАКЛОН","A D И ПРОБЕЛ ПЕРЕБОР","E Z НАБОР НОТ"},
    {"ПРОБЕЛ СЖАТЬ","ОТПУСТИ ДЛЯ ОТСКОКА","A D НАКЛОН  E ТОЛЧОК"},
    {"A D ИЛИ ПОВОРОТ","ПРОБЕЛ РАЗГОН","Z ТОРМОЗ"},
    {"A D ТЯНИ И ОТПУСТИ","E ОДИН ИЛИ ДВА ШАРА","Z СТОП  ПРОБЕЛ ПУСК"}};
struct Settings {
    int32_t bestDino=0,fewest=0,fastest=0;
    uint8_t theme=0,volume=2,light=2,imu=1,axis=0,led=1,last=0,zipBlue=0,clean=0;
    void validate(){
        bestDino=bound(int(bestDino),0,999999);fewest=bound(int(fewest),0,9999);
        fastest=bound(int(fastest),0,120*5999);
        theme%=6;volume%=5;light%=4;imu%=2;axis%=8;led%=2;last%=count;zipBlue%=2;clean%=2;
    }
};
struct Arcade {
    Settings settings;
    Page page=Menu,prior=Menu;
    int id=0,battery=-1,message=0,wait=0;
    bool sense=true,needsSave=false,recenter=false,release=false;
    const char* toast="";
    Session s;
    Pool pool;
    Dino dino;
    Zipper zip;
    Glass glass;
    Labyrinth maze;
    Harp harp;
    SpringToy spring;
    Rotor rotor;
    Cradle cradle;
    bool bright()const{return id>=5||(id==2&&settings.zipBlue);}
    void colors(){
        static constexpr Ink theme[]={0,red,blue,mint,gold,pink};
        s.a=settings.theme?theme[settings.theme]:(bright()?blue:frost);
        s.b=settings.theme?mix(s.a,ice,23):(bright()?ice:rgb(237,226,255));
    }
    void reset(){
        s.clear();colors();message=wait=0;
        switch(id){
            case 0:pool.reset();break;
            case 1:dino.reset();break;
            case 2:zip=Zipper{};break;
            case 3:glass.reset(s);break;
            case 4:maze.reset(s);break;
            case 5:harp=Harp{};break;
            case 6:spring=SpringToy{};break;
            case 7:rotor=Rotor{};break;
            case 8:cradle=Cradle{};break;
        }
    }
    void boot(uint32_t seed){
        settings.validate();id=settings.last;s.rng.state=seed?seed:12493;
        page=Menu;reset();
    }
    void status(const char* label){toast=label;message=115;}
    void record(){
        if(id==1&&s.score>settings.bestDino){settings.bestDino=s.score;needsSave=true;}
        if(id==0&&s.finished&&(!settings.fewest||pool.shots<settings.fewest)){
            settings.fewest=pool.shots;needsSave=true;
        }
        if(id==4&&maze.win&&(!settings.fastest||maze.elapsed<settings.fastest)){
            settings.fastest=maze.elapsed;needsSave=true;
        }
    }
    void start(int n,bool block=false){
        if(page!=Menu)record();
        page=Play;id=n;reset();release=block;
        if(settings.last!=id){settings.last=id;needsSave=true;}
        s.sound(Pluck,515);
    }
    void home(){
        record();page=Menu;reset();s.sound(Click,355);
    }
    void options(const Input& in){
        if(in.hit(Color)){
            settings.theme=(settings.theme+1)%6;colors();status(settings.theme?"ЦВЕТ ИЗМЕНЕН":"ЦВЕТ ИГРЫ");
        }
        if(in.hit(Sound)){
            settings.volume=(settings.volume+1)%5;status(settings.volume?"ГРОМКОСТЬ":"ЗВУК ВЫКЛ");
        }
        if(in.hit(Light)){settings.light=(settings.light+1)%4;status("ЯРКОСТЬ");}
        if(in.hit(Led)){settings.led^=1;status(settings.led?"LED ВКЛ":"LED ВЫКЛ");}
        if(in.hit(Tilt)){settings.imu^=1;status(settings.imu&&sense?"НАКЛОН ВКЛ":"НАКЛОН ВЫКЛ");}
        if(in.hit(Axis)){settings.axis=(settings.axis+1)%8;status("ОСИ");}
        if(in.hit(Cal)){recenter=true;status(sense?"ЦЕНТР ЗАДАН":"НЕТ ДАТЧИКА");}
        if(in.hit(Clean)){settings.clean^=1;status(settings.clean?"ТОЛЬКО ИГРА":"ПОДСКАЗКИ ВКЛ");}
        if(in.hit(Color|Sound|Light|Led|Tilt|Axis|Cal|Clean)){
            if(!in.hit(Cal))needsSave=true;
            s.sound(Click,457);
        }
        if(id==2&&in.hit(Variant)){
            settings.zipBlue^=1;colors();needsSave=true;
            status(bright()?"НЕОН":"КЛАССИКА");
        }
    }
    void simulate(const Input& in){
        s.tick();
        switch(id){
            case 0:pool.tick(s,in);break;
            case 1:dino.tick(s,in);break;
            case 2:zip.tick(s,in);break;
            case 3:glass.tick(s,in);break;
            case 4:maze.tick(s,in);break;
            case 5:harp.tick(s,in);break;
            case 6:spring.tick(s,in);break;
            case 7:rotor.tick(s,in);break;
            case 8:cradle.tick(s,in);break;
        }
    }
    void demo(){
        // Drive the real simulation in the carousel. Never update scores or
        // emit audio for hands-free playback.
        int t=s.ticks%540;
        if(s.finished||(id==0&&s.ticks>=458)){reset();t=0;}
        Input in;
        switch(id){
            case 0:if(t>=36&&t<133)in.held=Fire;break;
            case 1:if(dino.approaching(s)&&dino.y<=0)in.tap=Up;break;
            case 2:in.y=sinf(t*tau/180);break;
            case 3:if(t%42==3)in.tap=Fire;break;
            case 4:in.x=sinf(t*tau/270);in.y=cosf(t*tau/270);break;
            case 5:if(t%90==3)in.tap=Fire;break;
            case 6:if(t%180<49)in.held=Fire;break;
            case 7:if(t%270==0)in.tap=Right;break;
            case 8:if(t<32)in.held=Left;break;
        }
        s.muted=true;simulate(in);s.muted=false;
    }
    void tick(Input in){
        if(message>0)--message;
        options(in);
        if(!settings.imu||!sense){in.x=in.y=in.twist=0;in.shake=false;}
        if(page==Guide){
            if(in.hit(Help|Exit|press|Pause)){page=prior;message=0;release=in.on(press);}
            if(s.flash)--s.flash;
            return;
        }
        if(in.hit(Help)){
            prior=page;page=Guide;message=0;return;
        }
        if(page==Menu){
            if(in.hit(Left|Right|Up|Down)){
                id=(id+(in.hit(Left|Up)?count-1:1))%count;
                reset();s.sound(Click,344+id*57);
            }
            if(in.hit(press)){start(id,true);return;}
            for(int i=0;i<10;++i)if(in.hit(Key1<<i)){
                if(i==9||i==2){
                    settings.zipBlue=(i==9);needsSave=true;
                }
                start(i==9?2:i);return;
            }
            demo();return;
        }
        if(in.hit(Exit)){home();return;}
        if(in.hit(Reset)){start(id,in.on(press));return;}
        if(page==End){
            if(s.flash>0)--s.flash;
            if(wait>0)--wait;
            else if(in.hit(press))start(id,true);
            return;
        }
        if(in.hit(Pause)||(page==Paused&&in.hit(press))){
            page=page==Paused?Play:Paused;
            if(page==Paused)record();else release=in.on(press);
            s.sound(Click,405);return;
        }
        if(page==Paused){if(s.flash>0)--s.flash;return;}
        if(release){if(!in.on(press))release=false;in.held&=~press;in.tap&=~press;}
        simulate(in);
        if(id==4&&maze.win==1)record();
        if(s.finished){page=End;record();wait=42;}
    }
    void dial(Screen& d)const{
        if(id!=1&&id!=6){
            int f=bright()?28:id==4?20:id==0?13:10;
            if(bright())d.ring(67,116,63,dim(s.a,6));
            arc(d,radius,-quarter,tau,dim(s.a,f));
        }
        switch(id){
            case 0:pool.draw(d,s);break;
            case 1:dino.draw(d,s);break;
            case 2:zip.draw(d,s,bright());break;
            case 3:glass.draw(d,s);break;
            case 4:maze.draw(d,s);break;
            case 5:harp.draw(d,s);break;
            case 6:spring.draw(d,s);break;
            case 7:rotor.draw(d,s);break;
            case 8:cradle.draw(d,s);break;
        }
        s.sparks(d);
    }
    void header(Screen& d)const{
        Ink tint=s.a;
        d.ring(11,10,5,tint);d.disc(11,10,1,tint);d.disc(15,7,2,ice);
        d.text(22,7,"ORBIT9",s.b);
        d.number(71,7,id+1,s.a,1,2);
        if(settings.volume){
            for(int i=0;i<settings.volume;++i)d.box(88+i*3,12-i*2,2,2+i*2,gray);
        }else d.text(90,7,"X",gray);
        d.rect(106,6,20,9,gray);d.box(126,8,2,5,gray);
        if(battery>=0)d.box(108,8,bound(battery,0,100)*16/100,5,battery<16?red:s.a);
        else d.box(109,10,11,1,gray);
        d.center(28,names[id],ice,2);
    }
    void carousel(Screen& d)const{
        d.text(6,189,"A",s.a);d.text(124,189,"D",s.a);
        d.text(15,189,"<",gray);d.text(115,189,">",gray);
        for(int i=0;i<count;++i){
            if(i==id)capsule(d,27+10*i,192,2,2,s.a);
            else d.disc(27+10*i,192,1,gray);
        }
        capsule(d,67,211,8,38,s.a);d.center(208,"ПРОБЕЛ  СТАРТ",dark);
        d.center(228,id==2?"3 КЛАССИКА  0 НЕОН":"1-9 ИГРЫ   H ПОМОЩЬ",gray);
    }
    void readout(Screen& d)const{
        char buf[64]={};
        switch(id){
            case 0:
                if(pool.charging){
                    d.meter(15,189,105,4,pool.power,red);
                }else snprintf(buf,sizeof(buf),"ШАРЫ %d/10 УДАРЫ %d",s.score,pool.shots);
                break;
            case 1:snprintf(buf,sizeof(buf),"РЕКОРД  %d",int(settings.bestDino));break;
            case 2:snprintf(buf,sizeof(buf),"%s  %d%%",bright()?"НЕОН":"КЛАССИКА",ir(100*zip.open));break;
            case 3:snprintf(buf,sizeof(buf),"РАЗБИТО  %d",s.score);break;
            case 4:snprintf(buf,sizeof(buf),"%s %02d   %02d:%02d",maze.win?"ГОТОВО":"КРУГ",maze.round+1,maze.elapsed/7200,(maze.elapsed/120)%60);break;
            case 5:{
                static const char* scale[]={"СВЕТ","СУМЕРКИ","КОСМОС"};
                snprintf(buf,sizeof(buf),"%s  %d/3",scale[harp.scale],harp.scale+1);break;
            }
            case 6:snprintf(buf,sizeof(buf),"ОТСКОКИ  %d",s.score);break;
            case 7:snprintf(buf,sizeof(buf),"%03d  ОБ/МИН",ir(fabsf(rotor.omega)*60/tau));break;
            case 8:snprintf(buf,sizeof(buf),"%s   УДАРЫ %d",cradle.group==1?"1 ШАР":"2 ШАРА",s.score);break;
        }
        if(buf[0])d.center(188,buf,s.a);
        d.center(207,hint[id],ice);
        d.center(227,"Q МЕНЮ    H ПОМОЩЬ",gray);
    }
    void guide(Screen& d,const Input& in)const{
        d.center(8,names[id],s.b,2);
        for(int i=0;i<3;i++)d.center(33+i*14,help[id][i],s.a);
        d.box(12,77,111,1,grid);
        d.center(87,"P ПАУЗА    R ЗАНОВО",ice);
        d.center(102,"M ЗВУК     B СВЕТ  ",ice);
        d.center(117,"C ЦВЕТ     L LED   ",ice);
        d.center(132,"F СКРЫТЬ ПОДСКАЗКИ",ice);
        d.box(12,149,111,1,grid);
        d.text(9,161,"T НАКЛОН",gray);d.text(9,175,"K ЦЕНТР",gray);d.text(9,189,"I ОСИ",gray);
        d.number(57,189,settings.axis+1,s.a);
        d.ring(102,179,19,dim(s.a,18));
        if(sense&&settings.imu){
            V n=inside(V{in.x,in.y},1)*15;
            d.disc(102+ir(n.x+16)-16,179+ir(n.y+16)-16,3,s.b);
        }else d.center(176,"OFF",gray,1,102);
        d.center(224,"H ВЕРНУТЬСЯ",s.a);
    }
    void overlay(Screen& d)const{
        d.disc(67,116,60,dark);d.ring(67,116,61,dim(s.a,17));
        if(page==Paused){
            d.center(82,"ПАУЗА",s.b,2);d.center(111,"P ПРОДОЛЖИТЬ",s.a);
            d.center(130,"R ЗАНОВО",ice);d.center(145,"Q МЕНЮ",gray);
        }else{
            d.center(81,id==1?"ФИНИШ":"ЧИСТО!",s.b,2);
            d.center(107,id==1?"ПРЫЖКИ":"УДАРЫ",s.a);
            d.number(67,123,id==1?s.score:pool.shots,ice,2);
            d.center(148,"ПРОБЕЛ ЕЩЕ",gray);
        }
    }
    void render(Screen& d,const Input& in)const{
        d.clear(0);
        if(page==Guide)guide(d,in);
        else{
            dial(d);
            if(page!=Play||!settings.clean)header(d);
            if(page==Menu)carousel(d);
            else if(page==End||page==Paused){
                overlay(d);
                if(page==End){
                    char v[50];
                    snprintf(v,sizeof(v),"РЕКОРД  %d",int(id==1?settings.bestDino:settings.fewest));
                    d.center(191,v,s.a);
                }
                d.center(225,"Q МЕНЮ    H ПОМОЩЬ",gray);
            }else if(!settings.clean)readout(d);
        }
        if(message>0){
            int y=page==Guide?209:31;
            d.box(0,y-5,W,17,dark);
            char v[56];int n=0;
            if(!strcmp(toast,"ГРОМКОСТЬ"))n=settings.volume;
            if(!strcmp(toast,"ЯРКОСТЬ"))n=settings.light+1;
            if(!strcmp(toast,"ОСИ"))n=settings.axis+1;
            if(n)snprintf(v,sizeof(v),"%s %d",toast,n);
            d.center(y,n?v:toast,s.a);
        }
    }
};
} // namespace orbit
