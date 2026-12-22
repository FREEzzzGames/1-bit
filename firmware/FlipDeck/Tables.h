#pragma once
#include "Common.h"

namespace flip {
struct Ball {
    V p{},v{};
    bool alive=false,rail=false;
    int gate=0,stale=0,lock=0;
    V trail[9]{};
    void start(V origin,V speed,bool lane=false){
        p=origin;v=speed;alive=true;rail=lane;gate=stale=lock=0;
        for(auto& q:trail)q=p;
    }
};
struct Tables {
    int id=0,lives=3,level=1,streak=0,combo=0,lit=0,open=0,boost=0,shield=3;
    int charge=0,save=0,wait=0,nudge=0,anim[5]{};
    bool serve=true,drawn=false;
    bool cells[18]{};
    float arm[2]={.42f,.42f},omega[2]={};
    float clock=0,descent=0;
    Ball balls[2];
    static constexpr float radius=3.45f;
    static constexpr V hub{67,88};
    V hinge(int k)const{return {k?103.f:31.f,188};}
    V end(int k)const{return hinge(k)+V{(k?-28.f:28.f)*cosf(arm[k]),28.f*sinf(arm[k])};}
    V peg(int i)const{
        if(id==0){const V v[]={{67,58},{36,96},{93,96}};return v[i];}
        if(id==2)return hub+polar(clock*(.83f+.1f*(level%5))+i*tau/3,33);
        if(id==3)return {64+26*sinf(clock*2.3f),83+22*cosf(clock*1.6f)};
        return i==0?V{31,133}:V{96,133};
    }
    V portal(int i)const{return i?V{94,57}:V{28,117};}
    V tile(int i)const{
        if(id==1)return {17.f+(i%6)*17,51.f+(i/6)*14};
        return {24.f+(i%4)*24+8*sinf(clock*2.7f),43.f+(i/4)*20+descent};
    }
    int total()const{return id==1?18:12;}
    int remaining()const{int n=0;for(int i=0;i<total();++i)n+=cells[i];return n;}
    void wave(){
        descent=0;
        for(int i=0;i<total();++i)cells[i]=true;
    }
    void reset(int mode){
        *this=Tables{};id=mode;wave();
    }
    void launch(Session& s){
        balls[0].start({122,193},{0,-(318.f+charge*1.5f)},true);
        serve=drawn=false;charge=0;save=365;wait=0;
        s.event(440,60,s.b);s.burst({122,196},s.a,12);
    }
    void award(Session& s,V p,int points,Ink c,int hz){
        streak=combo?bound(streak+1,1,6):1;combo=210;
        s.gain(points*streak,p,c,hz+streak*31);
    }
    void lose(Session& s){
        if(save>0){
            save=0;balls[0].start({122,193},{0,-366},true);s.event(625,95,s.b);return;
        }
        --lives;streak=combo=0;wait=64;s.event(119,170,red);
        if(lives<=0)s.finished=true;
        else {serve=true;shield=3;if(id==4)descent=0;}
    }
    static bool contact(Ball& b,V center,float r,float bounce,V speed={0,0},float kick=0){
        V d=b.p-center;float rr=r+radius;
        if(d.len2()>=rr*rr)return false;
        V n=d.unit();b.p=center+n*(rr+.03f);
        float vn=(b.v-speed).dot(n);
        if(vn>=0)return false;
        b.v=b.v+n*(-(1+bounce)*vn+kick);
        return vn < -5;
    }
    static bool wall(Ball& b,V p,V q,float r,float e,float w=0,float kick=0){
        V u=q-p;
        float t=bound((b.p-p).dot(u)/u.len2(),0.f,1.f);
        V along=u*t;
        return contact(b,p+along,r,e,{-along.y*w,along.x*w},kick);
    }
    void bump(Session& s,Ball& b,int i,float r){
        V p=peg(i);
        if(!contact(b,p,r,.96f,{},99)||anim[i]>5)return;
        anim[i]=12; Ink c=(i%2)?s.b:s.a;
        award(s,b.p,25,c,460+i*110);
        if(id==0||id==2){
            lit|=1<<i;
            if(lit==7){
                if(id==0){
                    lit=0;++level;
                    for(auto& extra:balls)if(!extra.alive){extra.start({67,33},{87,80});break;}
                    s.gain(500,hub,s.b,1390,25);boost=136;
                }else if(!open){open=720;s.event(1370,95,s.b);}
            }
        }else if(id==3&&boost){
            s.gain(360*level,b.p,s.b,1370,21);boost=0;level=bound(level+1,1,25);
        }
    }
    void targets(Session& s,Ball& b){
        for(int i=0;i<total();++i){
            if(!cells[i])continue;
            V p=tile(i);
            float hw=id==1?7.f:8.f,hh=id==1?4.f:5.f;
            V nearPoint={bound(b.p.x,p.x-hw,p.x+hw),bound(b.p.y,p.y-hh,p.y+hh)};
            if(!contact(b,nearPoint,0,1.02f,{},8))continue;
            cells[i]=false;award(s,p,15+level*3,i%2?s.a:s.b,420+(i%6)*61);
            if(id==1){
                bool clear=true;
                for(int j=0;j<6;++j)if(cells[(i/6)*6+j])clear=false;
                if(clear)s.gain(120,p,s.b,1080,14);
            }
            if(!remaining()){
                s.gain(480+50*level,p,gold,1480,26);++level;wave();boost=100;
                shield=bound(shield+1,1,3);
                b.p={67,104};b.v={s.rng.noise()*120,98};
            }
            break;
        }
    }
    void table(Session& s,Ball& b,float dt){
        switch(id){
            case 0:
                for(int i=0;i<3;i++)bump(s,b,i,11);
                break;
            case 1:
                if(b.p.y<90)targets(s,b);
                for(int i=0;i<2;++i)bump(s,b,i,7);
                break;
            case 2:{
                V d=hub-b.p;
                float r=d.len();
                if(r<64&&r>2)b.v=b.v+d*(dt*(open?225:120)/r);
                for(int i=0;i<3;i++)bump(s,b,i,7);
                if(contact(b,hub,12,.87f,{},open?164:52) && open){
                    s.gain(750+level*125,hub,gold,1500,32);lit=open=0;++level;boost=90;
                }
                break;
            }
            case 3:{
                for(int i=0;i<2;i++)if(!b.gate&&(portal(i)-b.p).len2()<13*13){
                    s.burst(b.p,s.a,14);b.p=portal(1-i);b.gate=48;boost=560;
                    b.v=(peg(0)-b.p).unit()*224.f+V{s.rng.noise()*60,-40};
                    for(auto& q:b.trail)q=b.p;
                    award(s,b.p,65,s.b,960);
                }
                bump(s,b,0,10);
                break;
            }
            case 4:
                targets(s,b);
                break;
        }
    }
    void motion(Session& s,Ball& b,const Input& in,float dt){
        b.v.x+=in.x*138*dt;
        b.v.y+=(258.f+in.y*65.f+bound(level-1,0,7)*7.f)*dt;
        b.p=b.p+b.v*dt;
        if(b.rail){
            b.p.x=122;
            if(b.p.y<47){
                b.rail=false;
                b.v={-bound(fabsf(b.v.y)*.87f,214.f,352.f),-50.f+32*s.rng.noise()};
            }else return;
        }
        if(b.p.x<9){b.p.x=9;b.v.x=fabsf(b.v.x)*.91f;}
        if(b.p.x>125){b.p.x=125;b.v.x=-fabsf(b.v.x)*.91f;}
        if(b.p.y<27){b.p.y=27;b.v.y=fabsf(b.v.y)*.91f;}
        wall(b,{5,48},{30,23},1,.9f);
        wall(b,{104,23},{129,48},1,.9f);
        // The ramp accepts launches only. Returning balls are guided inside the rail.
        if(b.p.y>72 && b.p.y<175 && b.p.x>110){
            b.p.x=110;b.v.x=-fabsf(b.v.x)*.91f-13;
        }
        if(b.p.y>170&&b.p.x>109)b.p.x=109;
        for(int i=0;i<2;++i){
            float sign=i?-1.f:1.f;
            V anchor=hinge(i);
            if(b.p.y>145){
                wall(b,i?V{115,159}:V{5,159},anchor,2,.63f);
                if(wall(b,anchor,end(i),3,.62f,sign*omega[i])){
                    if(omega[i]<-1 && b.p.y<anchor.y+14){
                        b.v.y=fminf(b.v.y,-235-100*fabsf(b.p.x-anchor.x)/28);
                        b.v.x+=sign*34;s.burst(b.p,s.a,5);s.event(235,25,s.a);
                    }
                }
            }
            V tip=i?V{94,160}:V{35,160};
            if(wall(b,i?V{106,145}:V{19,145},tip,2,.86f,0,51)&&!b.lock){
                b.lock=16;award(s,b.p,5,s.b,340);
            }
        }
        table(s,b,dt);
        float v2=b.v.len2();if(v2>420*420)b.v=b.v*(420/sqrtf(v2));
        if(b.p.y>223)b.alive=false;
    }
    void tick(Session& s,const Input& in){
        if(combo>0)--combo;
        if(boost>0)--boost;
        if(open>0&&!--open)lit=0;
        if(nudge>0)--nudge;
        for(auto& v:anim)if(v>0)--v;
        if(wait>0){--wait;return;}
        if(serve){
            if(in.on(Fire|AcceptKey)){
                drawn=true;charge=bound(charge+1,1,72);
            }else if(drawn)launch(s);
        }else{
            clock+=step;if(save>0)--save;
            if((in.hit(Up)||in.shake)&&nudge==0){
                nudge=125;
                for(auto& b:balls)if(b.alive&&!b.rail){
                    b.v.y-=118;b.v.x+=in.x*60+s.rng.noise()*36;
                }
                s.event(160,38,s.b);
            }
            if(id==4){
                descent+=step*(3.7f+bound(level,1,12)*.6f);
                for(int i=0;i<12;i++)if(cells[i] && tile(i).y>140){
                    cells[i]=false;s.burst(tile(i),red,12);s.event(127,75,red);
                    if(--shield==0){
                        balls[0].alive=balls[1].alive=false;save=0;wave();lose(s);return;
                    }
                }
                if(!remaining()){++level;wave();}
            }
        }
        for(auto& b:balls)if(b.alive){
            for(int j=8;j>0;--j)b.trail[j]=b.trail[j-1];
            b.trail[0]=b.p;
            if(b.gate>0)--b.gate;
            if(b.lock>0)--b.lock;
            if(b.v.len2()<225){if(++b.stale>115){b.v={s.rng.noise()*118,-185};b.stale=0;}}
            else b.stale=0;
        }
        for(int sub=0;sub<2;++sub){
            constexpr float dt=step*.5f;
            for(int k=0;k<2;k++){
                bool active=in.on(k?Right:Left)||(!serve&&in.on(Fire|AcceptKey));
                float da=bound((active?-.59f:.42f)-arm[k],-17*dt,10*dt);
                omega[k]=da/dt;arm[k]+=da;
            }
            for(auto& b:balls)if(b.alive)motion(s,b,in,dt);
        }
        if(!serve&&!balls[0].alive&&!balls[1].alive)lose(s);
    }
    void lamp(Screen& d,int i,int r,Ink c,bool on)const{
        V p=peg(i);int x=ir(p.x),y=ir(p.y);
        d.disc(x,y,r+3,dim(c,5));d.neon(x,y,r,c);d.disc(x,y,r-2,anim[i]?ice:on?c:panel);
        d.ring(x,y,r-3,on?dark:dim(c,14));d.diamond(x,y,r-5,on?ice:c);
        if(anim[i])d.ring(x,y,r+13-anim[i],dim(c,anim[i]*2));
    }
    void drawBoard(Screen& d)const{
        d.stars();d.graph(150,221,dim(d.a,6));
        for(int i=0;i<2;++i){
            int x=i?129:5,j=i?-1:1;
            d.line(x,48,x+25*j,23,d.a);d.line(x+j,48,x+25*j,24,dim(d.a,12));
            d.line(x,48,x,i?198:159,d.a);
            d.line(x+j,48,x+j,i?198:159,dim(d.a,11));
            for(int y=59;y<145;y+=7)d.box(x+(i?-3:1),y,3,2,dim(d.a,16));
        }
        d.box(30,23,75,1,d.a);d.box(30,24,75,1,dim(d.a,11));
        d.box(115,72,1,125,d.b);d.box(114,72,1,125,dim(d.b,12));
        for(int i=0;i<10;i++){
            int y=181-i*10;Ink c=i*7<charge?d.a:dim(d.b,11);
            d.line(119,y,122,y-3,c);d.line(122,y-3,125,y,c);
        }
        for(int i=0;i<4;i++)d.box(117,199+i*4,11,2,i%2?d.a:gray);
        if(id==0){
            for(int i=0;i<3;i++)d.seg(peg(i),peg((i+1)%3),dim(d.b,10));
            for(int i=0;i<3;i++)lamp(d,i,11,i==0?d.b:d.a,lit&(1<<i));
            for(int i=0;i<3;++i)d.diamond(52+15*i,33,3,(lit&(1<<i))?ice:dim(d.b,15));
            d.line(71,75,61,86,gold);d.box(61,86,12,2,gold);d.line(72,88,61,101,gold);
            d.center(117,"VOLT",dim(d.b,24),2);
            d.center(136,"MULTI BALL",gray);
        }else if(id==1||id==4){
            if(id==1){
                for(int i=0;i<2;++i)lamp(d,i,7,d.b,false);
                d.center(99,"WAVE",dim(d.a,20));d.number(67,110,level,ice,2,2);
            }else{
                for(int i=0;i<3;i++)d.box(45+i*16,31,12,3,i<shield?d.b:grid);
                for(int x=11;x<111;x+=6)d.box(x,141,3,1,red);
            }
            for(int i=0;i<total();++i)if(cells[i]){
                V p=tile(i);int x=ir(p.x),y=ir(p.y);Ink c=(i/(id==1?6:4))==1?d.b:d.a;
                if(id==1){
                    d.box(x-7,y-4,15,9,dim(c,16));d.box(x-7,y-4,15,6,c);
                    d.box(x-6,y-4,12,1,ice);d.box(x-4,y,8,2,dim(c,24));
                }else{
                    d.box(x-7,y-3,15,6,c);d.box(x-4,y-5,9,9,c);d.box(x-4,y-1,9,2,dark);
                    d.dot(x,y,ice);
                    for(int t=-1;t<=1;t+=2){
                        d.box(x+t*8,y-5,1,11,c);d.box(x+t*5,y+4,2,2,d.b);
                    }
                }
            }
        }else if(id==2){
            for(int r=19;r<43;r+=7)d.ring(67,88,r,dim(d.a,10));
            for(int i=0;i<3;i++)lamp(d,i,7,d.a,lit&(1<<i));
            d.neon(67,88,12,open?gold:d.b);d.disc(67,88,9,open?gold:dim(d.b,9));
            if(open)d.diamond(67,88,6,ice);else d.ring(67,88,5,d.b);
            d.center(136,open?"ЯДРО ОТКРЫТО":"ORBIT",open?gold:d.b);
            if(open)d.meter(41,32,52,3,open/720.f,gold);
        }else{
            for(int i=0;i<2;++i){
                V p=portal(i);Ink c=i?d.b:d.a;
                d.neon(ir(p.x),ir(p.y),12,c);
                for(int j=0;j<20;j++){
                    V v=p+polar(j*.62f+clock*(i?5:-5),j*.49f);
                    d.disc(ir(v.x),ir(v.y),1,dim(c,12+j));
                }
            }
            lamp(d,0,10,boost?gold:ice,boost>0);
            d.center(134,boost?"БЕЙ В РОМБ":"RIFT",boost?gold:d.b);
            if(boost)d.meter(42,32,50,3,boost/560.f,d.a);
        }
        for(int k=0;k<2;k++){
            V u=k?V{106,145}:V{19,145},v=k?V{94,160}:V{35,160};
            d.tube(u,v,3,dim(d.b,11));d.tube(u,v,1,d.b);d.seg(u,v,ice);
            V q=k?V{115,159}:V{5,159},h=hinge(k);
            d.tube(q,h,2,dim(d.a,14));d.seg(q,h,d.a);
            V e=end(k);d.tube(h,e,4,dim(d.a,9));d.tube(h,e,3,arm[k]<0?d.b:d.a);
            d.seg(h+V{0,-1},e+V{0,-1},ice);d.disc(ir(h.x),188,2,dark);d.dot(ir(h.x),188,ice);
        }
    }
    void draw(Screen& d,const Session& s)const{
        drawBoard(d);
        if(combo&&streak>=2){
            d.text(13,116,"X",gold);d.number(21,116,streak,gold);
        }
        if(serve)d.jewel(122,193,3,ice);
        for(auto& ball:balls)if(ball.alive){
            for(int i=8;i>=0;--i)d.disc(ir(ball.trail[i].x),ir(ball.trail[i].y),i>4?1:2,dim(d.b,25-2*i));
            d.neon(ir(ball.p.x),ir(ball.p.y),4,d.b);d.jewel(ir(ball.p.x),ir(ball.p.y),3,ice);
        }
        if(wait)banner(d,157,"ЕЩЁ ШАР",red);
        else if(serve)banner(d,160,drawn?"ОТПУСТИ":"ПРОБЕЛ - ПУСК",d.a);
        else if(boost>35&&id!=3)banner(d,158,id==0?"ДВА ШАРА!":id==2?"ЯДРО +":"ВОЛНА +",d.b);
        if(save)d.meter(53,217,28,2,save/365.f,d.b);
        for(int i=0;i<lives;++i)d.disc(12+i*9,215,3,d.b);
        d.center(207,names[id],dim(ice,22));
        footer(d,serve?"A D - ЛАПКИ   E ТОЛЧОК":"A D   ПРОБЕЛ - ОБЕ",d.a);
        s.sparks(d);
    }
};
} // namespace flip
