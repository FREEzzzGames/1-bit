#pragma once
#include "Tables.h"
#include "Fidgets.h"

namespace flip {
enum Page { Menu, Play, Paused, End, Guide };
struct Settings {
    int32_t best[10]={};
    uint8_t theme=0,volume=2,light=2,imu=1,axis=0,led=1,last=0;
    void validate(){
        for(auto& n:best)n=bound(int(n),0,9999999);
        theme%=6;volume%=5;light%=4;imu%=2;axis%=8;led%=2;last%=10;
    }
};
struct Arcade {
    Settings settings;
    Page page=Menu,prior=Menu;
    int id=0,battery=-1,message=0,blink=0,oldBest=0;
    bool sense=true,needsSave=false,recenter=false;
    const char* toast="";
    uint32_t now=0;
    Session s;
    Tables pin;
    Pops pop;
    Spin rotor;
    Maze maze;
    Glass sand;
    Echo echo;
    void colors(){
        static constexpr Colors extra[]={{red,ice},{cyan,lilac},{mint,cyan},{gold,pink},{ice,gray}};
        Colors c=settings.theme?extra[settings.theme-1]:palettes[id];
        s.a=c.a;s.b=c.b;
    }
    void boot(uint32_t seed){
        settings.validate();id=settings.last;s.rng.state=seed?seed:12493;colors();
    }
    void status(const char* label){
        toast=label;message=108;
    }
    void record(){
        if(s.score>settings.best[id]){
            settings.best[id]=s.score;needsSave=true;
        }
    }
    void start(int n){
        if(page!=Menu)record();
        id=n;oldBest=settings.best[id];
        uint32_t seed=s.rng.next();
        s=Session{};s.rng.state=seed;
        colors();message=0;page=Play;
        if(settings.last!=id){settings.last=id;needsSave=true;}
        if(id<=4)pin.reset(id);
        if(id==5){pop=Pops{};pop.star=s.rng.pick(35);}
        if(id==6)rotor=Spin{};
        if(id==7){maze=Maze{};maze.build(s.rng);}
        if(id==8){sand.level=0;sand.fill(s.rng);}
        if(id==9){echo=Echo{};echo.sequence[0]=s.rng.pick(4);}
        s.event(680,53,s.a);
    }
    void home(){
        record();s.mic=false;s.score=0;message=0;page=Menu;blink=0;s.event(380,50,s.a);
    }
    void options(const Input& in){
        if(in.hit(Color)){
            settings.theme=(settings.theme+1)%6;colors();status(settings.theme?"ЦВЕТ ИЗМЕНЁН":"ЦВЕТ ИГРЫ");
        }
        if(in.hit(Sound)){
            settings.volume=(settings.volume+1)%5;status(settings.volume?"ГРОМКОСТЬ":"ЗВУК ВЫКЛ");
        }
        if(in.hit(Light)){settings.light=(settings.light+1)%4;status("ЯРКОСТЬ");}
        if(in.hit(Led)){settings.led^=1;status(settings.led?"LED ВКЛ":"LED ВЫКЛ");}
        if(in.hit(Tilt)){settings.imu^=1;status(settings.imu&&sense?"НАКЛОН ВКЛ":"НАКЛОН ВЫКЛ");}
        if(in.hit(Axis)){settings.axis=(settings.axis+1)%8;status("ОСИ ИЗМЕНЕНЫ");}
        if(in.hit(Cal)){recenter=true;status(sense?"ЦЕНТР ЗАДАН":"НЕТ ДАТЧИКА");}
        if(in.hit(Color|Sound|Light|Led|Tilt|Axis|Cal)){
            if(!in.hit(Cal))needsSave=true;
            s.event(526,35,s.a);
        }
    }
    void tick(Input in){
        ++now;++blink;if(message>0)--message;
        options(in);
        if(!settings.imu||!sense){in.x=in.y=in.twist=0;in.shake=false;}
        if(page==Guide){
            if(in.hit(Help|Exit|AcceptKey|Fire|Pause)){page=prior;message=0;}
            if(s.flash)--s.flash;
            return;
        }
        if(in.hit(Help)){
            prior=page;page=Guide;s.mic=false;message=0;return;
        }
        if(page==Menu){
            if(s.flash)--s.flash;
            if(in.hit(Left|Right|Up|Down)){
                id=(id+(in.hit(Left|Up)?9:1))%10;
                colors();s.event(350+id*57,36,s.a);blink=0;message=0;
            }
            if(in.hit(Fire|AcceptKey))start(id);
            else for(int i=0;i<10;++i)if(in.hit(Key1<<i)){start(i);break;}
            return;
        }
        if(in.hit(Exit)){home();return;}
        if(in.hit(Reset)){start(id);return;}
        if(page==End){
            if(s.flash>0)--s.flash;
            if(blink>48&&in.hit(Fire|AcceptKey))start(id);
            return;
        }
        if(in.hit(Pause)||(page==Paused&&in.hit(Fire|AcceptKey))){
            page=page==Paused?Play:Paused;s.mic=false;
            if(page==Paused)record();
            s.event(405,48,s.b);return;
        }
        if(page==Paused){if(s.flash>0)--s.flash;return;}
        if(in.hit(Voice)&&id==6){
            s.mic=!s.mic;status(s.mic?"ДУЙ НА МИКРОФОН":"МИКРОФОН ВЫКЛ");
        }
        s.tick();
        if(id<5)pin.tick(s,in);
        else if(id==5)pop.tick(s,in);
        else if(id==6)rotor.tick(s,in);
        else if(id==7)maze.tick(s,in);
        else if(id==8)sand.tick(s,in);
        else echo.tick(s,in);
        if(s.finished){page=End;record();blink=0;s.mic=false;}
    }
    void badge(Screen& d)const{
        for(int i=0;i<3;i++)d.box(6,5+i*4,11-i*3,2,i==0?ice:d.a);
        d.text(22,7,"FLIP",ice);d.text(49,7,"DECK",d.a);
        if(settings.volume){
            for(int i=0;i<settings.volume;++i)d.box(83+i*3,12-i*2,2,2+i*2,gray);
        }else d.text(86,7,"X",gray);
        d.rect(104,6,22,9,gray);d.box(126,8,2,5,gray);
        if(battery>=0)d.box(106,8,battery*18/100,5,battery<16?red:d.b);
        else d.box(109,10,11,1,gray);
    }
    void cover(Screen& d)const{
        float t=now*step;
        // A live arcade marquee, with a different mechanical silhouette per game.
        d.stars(now);int cx=67,cy=80;
        for(int y=-32;y<=24;++y){
            if((y>4&&y%5==1)||(y>15&&y%5==2))continue;
            int w=ir(sqrtf(float(32*32-y*y)));
            Ink c=mix(d.b,d.a,(y+32)*32/56);
            d.box(cx-w,cy+y,2*w+1,1,dim(c,12));
        }
        d.graph(104,130,dim(d.a,12));
        if(id<5){
            if(id==0){
                for(int i=0;i<3;i++){
                    int x=67+(i-1)*25,y=i==1?57:75;
                    d.disc(x,y,10,panel);d.neon(x,y,9,i==1?d.b:d.a);
                    d.diamond(x,y,5,ice);d.diamond(x,y,3,d.a);
                }
            }else if(id==1){
                for(int i=0;i<15;i++){
                    if((i==11||i==7||i==13))continue;
                    int x=29+16*(i%5),y=51+11*(i/5);Ink c=(i/5==1)?d.b:d.a;
                    d.box(x,y,13,9,dim(c,16));d.box(x,y,13,6,c);d.box(x,y,13,1,ice);
                }
            }else if(id==2){
                d.disc(cx,cy-9,15,dark);d.neon(cx,cy-9,15,d.b);d.disc(cx,cy-9,10,d.a);
                for(int i=0;i<3;i++){
                    V p=polar(t*1.7f+i*tau/3,29);d.jewel(ir(cx+p.x),ir(cy-9+p.y*.76f),5,ice);
                }
            }else if(id==3){
                for(int k=0;k<2;k++){
                    int x=k?90:44,y=k?63:78;Ink c=k?d.b:d.a;
                    d.disc(x,y,16,panel);d.neon(x,y,16,c);
                    for(int i=0;i<28;++i){
                        V v=polar(t*3+i*.47f,.49f*i);d.disc(ir(x+v.x),ir(y+v.y),1,c);
                    }
                }
            }else{
                for(int i=0;i<5;i++){
                    int x=ir(31+(i%3)*29+(i/3)*14+sinf(t*2)*7),y=55+i/3*20;
                    Ink c=i<3?d.a:d.b;d.box(x-8,y-4,17,9,c);d.box(x-4,y-6,9,13,c);
                    d.box(x-5,y-1,11,3,dark);d.dot(x,y,ice);
                    d.box(x-10,y-7,1,14,c);d.box(x+10,y-7,1,14,c);
                }
            }
            for(int i=0;i<2;++i){
                float j=i?-1.f:1.f;
                V q={67-j*39,107},e={67-j*13,106+9*sinf(4*t+i*3.14f)};
                d.tube(q,e,5,dark);d.tube(q,e,4,i?d.b:d.a);d.seg(q,e,ice);
                d.disc(ir(q.x),107,2,panel);
            }
            for(int i=9;i>=0;--i){
                float k=t-i*.019f;
                d.disc(ir(67+25*sinf(k*4)),ir(102-33*fabsf(cosf(k*4))),i?3:5,i?dim(d.b,32-i*3):ice);
            }
        }else if(id==5){
            for(int i=0;i<12;i++){
                int x=34+i%4*22,y=60+i/4*22;Ink c=mix(d.a,d.b,2*i);
                d.disc(x,y,10,dark);d.ring(x,y,9,c);
                if(int(t*5)%12!=i){d.disc(x,y-1,7,c);d.box(x-3,y-6,4,2,ice);}
            }
        }else if(id==6){
            for(int i=0;i<3;i++){
                V v=V{67,83}+polar(t*3+i*tau/3,26);Ink c=i?d.a:d.b;
                d.tube({67,83},v,9,c);d.disc(ir(v.x),ir(v.y),13,c);d.disc(ir(v.x),ir(v.y),9,panel);
                d.ring(ir(v.x),ir(v.y),7,ice);
            }
            d.disc(67,83,12,dark);d.neon(67,83,10,d.b);d.jewel(67,83,5,ice);
        }else if(id==7){
            d.box(33,50,69,67,panel);d.rect(33,50,69,67,d.a);
            for(int i=0;i<4;i++)d.box(i%2?48:33,63+i*13,54,2,d.b);
            d.jewel(ir(65+24*sinf(t*3)),83,4,ice);d.diamond(39,110,4,gold);
        }else if(id==8){
            for(int i=0;i<2;i++){
                int y=i?117:48;
                d.box(35,y,65,3,d.b);d.line(37,y,66,83,d.b);d.line(97,y,68,83,d.b);
            }
            for(int j=0;j<20;j++){
                d.box(67-j,80-j,j*2+1,1,d.a);d.box(66-j,97+j,j*2+3,1,gold);
            }
            for(int i=0;i<5;++i)d.box(66,81+(i*4+int(t*40))%19,2,2,ice);
        }else{
            for(int j=0;j<4;j++){
                int x=49+36*(j%2),y=65+36*(j/2);Ink c=Echo::color(j);
                d.disc(x,y,15,int(t*2)%4==j?c:panel);d.neon(x,y,15,c);d.number(x,y-7,j+1,ice,2);
            }
        }
        d.box(0,0,W,21,dark);d.box(0,131,W,109,dark);
        badge(d);
        for(int i=0;i<10;i++)d.box(8+i*12,21,10,2,i==id?d.a:grid);
        d.text(8,30,id<5?"PINBALL":"FIDGET",d.b);
        char v[40];snprintf(v,sizeof(v),"%02d / 10",id+1);d.text(86,30,v,gray);
        d.center(79,"<",d.a,2,9);d.center(79,">",d.a,2,125);
        d.center(138,names[id],ice,2);d.center(160,goals[id],d.b);
        snprintf(v,sizeof(v),"РЕКОРД  %07d",int(settings.best[id]));d.center(176,v,gray);
        d.box(12,191,111,20,d.a);d.center(197,"ПРОБЕЛ  СТАРТ",dark);
        d.center(218,"A D  ВЫБОР",ice);d.center(230,"H  НАСТРОЙКИ",gray);
    }
    void guide(Screen& d,const Input& in)const{
        badge(d);d.box(5,20,125,1,d.a);d.center(29,"УПРАВЛЕНИЕ",ice,2);
        d.center(53,"A D  ВЛЕВО И ВПРАВО",d.b);d.center(65,"E Z  ВВЕРХ И ВНИЗ",d.b);
        d.center(80,"P ПАУЗА    R ЗАНОВО",ice);d.center(92,"Q МЕНЮ     C ЦВЕТ",ice);
        d.center(104,"M ЗВУК     B ЯРКОСТЬ",ice);d.center(116,"L LED      V МИКР. 7",ice);
        d.box(5,130,125,1,grid);d.text(8,141,"T НАКЛОН",gray);d.text(8,155,"K ЦЕНТР",gray);
        d.text(8,169,"I ОСИ",gray);d.number(52,169,settings.axis+1,d.a);
        d.ring(102,160,20,dim(d.b,18));d.box(83,160,39,1,grid);d.box(102,141,1,39,grid);
        if(sense&&settings.imu)d.jewel(ir(102+17*in.x),ir(160+17*in.y),3,d.b);
        else d.center(157,"ВЫКЛ",red,1,102);
        d.center(187,names[id],d.a);d.center(200,tips[id],ice);
        footer(d,"H ИЛИ ПРОБЕЛ - НАЗАД",d.b);
    }
    void render(Screen& d,const Input& in)const{
        d.a=s.a;d.b=s.b;d.clear();
        if(page==Menu)cover(d);
        else if(page==Guide)guide(d,in);
        else{
            if(id<5)pin.draw(d,s);
            else if(id==5)pop.draw(d,s);
            else if(id==6)rotor.draw(d,s);
            else if(id==7)maze.draw(d,s);
            else if(id==8)sand.draw(d,s);
            else echo.draw(d,s);
            d.box(0,0,W,20,dark);d.box(5,19,125,1,dim(d.a,20));
            d.number(13,6,id+1,d.a,1,2);d.number(68,3,s.score,ice,2,7);
            d.text(119,6,s.mic?"V":"P",s.mic?red:gray);
            if(page==Paused||page==End){
                d.box(3,53,129,135,dark);d.rect(4,54,127,133,d.a);
                d.center(66,page==Paused?"ПАУЗА":"ИТОГ",ice,2);
                d.center(92,page==End&&s.score>oldBest?"НОВЫЙ РЕКОРД":"СЧЁТ",d.b);
                d.number(67,107,s.score,ice,2,7);
                d.center(131,page==Paused?tips[id]:"ПРОБЕЛ - ЕЩЁ",d.a);
                d.center(148,page==Paused?"P ПРОДОЛЖИТЬ":"R ЗАНОВО",ice);
                d.center(163,"Q МЕНЮ   H ПОМОЩЬ",gray);
                if(page==Paused)footer(d,"R НАЧАТЬ ЗАНОВО",d.b);
            }
        }
        if(message>0){
            char v[50];
            if(!strcmp(toast,"ГРОМКОСТЬ"))snprintf(v,sizeof(v),"%s %u",toast,settings.volume);
            else if(!strcmp(toast,"ЯРКОСТЬ"))snprintf(v,sizeof(v),"%s %u",toast,settings.light+1);
            else snprintf(v,sizeof(v),"%s",toast);
            banner(d,page==Guide?201:29,v,d.b);
        }
    }
};
} // namespace flip
