#pragma once
#include "World.h"
namespace arcade {
inline void car(Screen& b,int x,int y,Ink c,bool hero,bool brakes=false){
    for(int s:{-1,1})for(int t:{-1,1})tile(b,x+6*s-1,y+7*t-3,3,7,black,1);
    tile(b,x-6,y-11,13,24,black,3);
    tile(b,x-6,y-12,13,24,c,3);
    for(int i:{-1,1})b.box(x+i*5-1,y-7,2,15,dim(c,18));
    b.box(x-4,y-10,9,2,mix(c,ice,9));
    if(hero){b.box(x-2,y-12,2,21,ice);b.box(x+1,y-12,1,21,ice);}
    tile(b,x-5,y-6,11,6,navy);
    b.box(x-3,y-5,7,2,sea);b.box(x-2,y-5,2,2,aqua);
    tile(b,x-4,y+4,9,4,navy,1);b.box(x-3,y+4,7,1,sea);
    for(int i:{-1,1}){
        b.box(x+i*4-1,y-11,3,2,lemon);
        b.box(x+i*4-1,y+9,3,2,brakes?lemon:red);
        if(brakes)b.box(x+i*4-1,y+12,3,2,red);
    }
    if(hero)b.box(x-7,y+8,15,1,navy);
}
struct Traffic{
    struct Vehicle {int lane=0;float y=0,slip=0;int color=0;bool live=false,coin=false;};
    Vehicle cars[14];
    float x=67,speed=1.5f,dist=0,gap=0;
    int lane=1,hold=0,held=0,passed=0,marks=0;
    bool braking=false;
    int laneX(int i)const{return 33+34*i;}
    void wave(World& w,float y){
        int i=w.rng.pick(3),second=(i+1+w.rng.pick(2))%3;
        bool pair=w.rng.pick(10)<low(7,3+w.skill+w.tier()/2);
        int safe=3-i-second;
        for(int j=0;j<3;j++){
            if(j==1&&!pair)continue;
            if(j==2&&w.rng.pick(3))continue;
            for(auto& q:cars)if(!q.live){
                q={j==0?i:j==1?second:safe,y,.22f+w.rng.pick(3)*.06f,(w.rng.pick(6)+1)%8,true,j==2};break;
            }
        }
        gap=79+w.rng.pick(17);
    }
    void revive(World& w){
        x=67;lane=1;speed=1.5f;w.shield=120;
        for(auto& q:cars)if(q.y>108)q.live=false;
    }
    void start(World& w){
        static constexpr Traffic fresh{};*this=fresh;wave(w,89);wave(w,-2);
    }
    void step(World& w,Input in){
        int h=in.dx();
        if(h!=held||in.hit(Left|Right)){hold=0;held=h;}
        if(h&&(!hold||hold==16)){lane=bound(lane+h,0,2);if(hold==16)hold=1;}
        if(hold<20)++hold;
        x=approach(x,float(laneX(lane)),3.16f);
        braking=in.on(Down);
        float base=(1.61f+.075f*w.tier())*w.scale();
        speed=approach(speed,braking?.87f:in.on(Up)?base+.84f:base,.041f);
        dist+=speed;if(dist>36000)dist-=36000;
        gap-=speed-.26f;
        if(gap<=0)wave(w,3);
        for(auto& q:cars)if(q.live){
            float old=q.y;q.y+=speed-q.slip;int cx=laneX(q.lane);
            float dx=fabsf(x-cx);
            if(q.coin){
                if(dx<12&&fabsf(q.y-186)<13){
                    ++marks;q.live=false;w.add(95,cx,173);w.sound(Chime,890);w.explode(cx,184,gold);continue;
                }
            }else{
                if(!w.shield&&dx<13&&fabsf(q.y-186)<22){w.crash(ir(x),185);return;}
                if(old<=208&&q.y>208){
                    ++passed;int p=(dx<24?100:55)+(speed>base+.4f?30:0);
                    w.add(p,cx,193);w.sound(Pip,570+int(speed*90));
                    if(passed>=12){w.pass(180);return;}
                }
            }
            if(q.y>237)q.live=false;
        }
    }
    Input pilot(const World& w)const{
        int wanted=lane,best=-999;
        for(int l=0;l<3;l++){
            int grade=-abs(l-lane)*4;
            for(auto& q:cars)if(q.live&&q.y>54&&q.y<207&&q.lane==l)
                grade+=q.coin?18:q.y<99?-16:-150;
            if(grade>best){best=grade;wanted=l;}
        }
        return pilotInput(direction(towards(wanted-lane,0),w.t%250<175?-1:0));
    }
    void draw(Screen& b,const World& w)const{
        b.clear(rgb(16,19,43));
        b.box(16,16,103,209,rgb(37,36,55));
        for(int i=0;i<3;i++)for(int s:{-1,1})b.box(laneX(i)+s*6,18,3,205,rgb(31,32,49));
        int d=int(dist);
        for(int i=-2;i<16;i++){
            int y=i*16+d%32;
            for(int j:{49,83})b.box(j,y,2,8,gray);
            for(int j:{11,119}){
                b.box(j,y,5,16,i%2?ice:coral);b.box(j+1,y,3,16,i%2?fog:red);
            }
        }
        for(int i=-1;i<6;i++)for(int j:{4,130}){
            int y=50*i+d%50;b.box(j-2,y-4,5,10,steel);b.disc(j,y,4,sea);b.disc(j,y,2,aqua);
        }
        for(auto& q:cars)if(q.live){
            int cx=laneX(q.lane),cy=ir(q.y);
            if(q.coin){jewel(b,cx,cy,lemon,6);glow(b,cx+3,cy-4,2,gold);}
            else car(b,cx,cy,colors[q.color],false);
        }
        if(!w.flash()){
            int cx=ir(x);
            if(speed>2)for(int j:{-3,3})b.box(cx+j-1,197,3,4+w.t%6,tangerine);
            car(b,cx,186,aqua,true,braking);
        }
        tile(b,16,20,47,12,black);char v[26];snprintf(v,sizeof(v),"%d КМ/Ч",int(speed*72));b.text(18,23,v,lemon);
        b.meter(18,217,98,3,passed/12.f,aqua);
    }
};
struct Ford {
    static constexpr int lanes=11;
    struct Lane{float pos=0,move=0;int width=0,period=0;};
    Lane line[lanes];
    float x=67;
    int queued=-1,row=10,rest=0,highRow=10,homes=0,wobble=0;
    int center(int a)const{return 22+45*a;}
    int height(int j)const{return 29+18*j;}
    int offset(int j,float at)const{
        const auto& z=line[j];int p=z.period;
        return mod(int(at-z.pos+100.5f*p),p)-p/2;
    }
    void revive(World&){x=67;row=10;queued=-1;rest=9;highRow=10;wobble=0;}
    void start(World& w){
        static constexpr Ford fresh{};*this=fresh;
        for(int i=1;i<10;i++)if(i!=5){
            auto& z=line[i];
            z.pos=w.rng.pick(100);z.period=(i<5?77:62)+w.rng.pick(12);
            z.move=(i%2?1:-1)*(.27f+.052f*w.rng.pick(5))*w.pace();
            z.width=i<5?50+w.rng.pick(8):22+w.rng.pick(8);
        }
    }
    void step(World& w,Input in){
        for(int i=1;i<10;i++)if(i!=5){
            auto& z=line[i];z.pos+=z.move;
            if(z.pos<0)z.pos+=z.period;
            if(z.pos>=z.period)z.pos-=z.period;
        }
        if(wobble)--wobble;
        if(row>0&&row<5)x+=line[row].move;
        if(in.hit(Left|Right|Up|Down))queued=arrow(in,true);
        if(rest>0)--rest;
        if(!rest){
            int h=queued<0?in.dx():axisX[queued],v=queued<0?(h?0:in.dy()):axisY[queued];
            queued=-1;
            if(h||v){
                int j=bound(row+v,0,10);
                float nx=bound(x+h*15.f,7.f,127.f);
                if(j==0){
                    for(int k=0;k<3;++k)if(fabsf(nx-center(k))<=12&&!(homes&(1<<k))){
                        homes|=1<<k;w.sound(Chime,1160);w.add(230,center(k),45);
                        w.explode(center(k),30,leaf,17);revive(w);
                        if(homes==7)w.pass(300);
                        return;
                    }
                    rest=5;
                }else{
                    x=nx;row=j;rest=11;wobble=7;w.sound(Pip,470+30*(10-row));
                    if(row<highRow){highRow=row;w.add(12);}
                }
            }
        }
        if(x<3||x>131){w.crash(ir(x),height(row));return;}
        if(row>0&&row!=5&&row<10){
            auto& z=line[row];int d=abs(offset(row,x));
            if((row<5&&d>z.width/2)||(row>5&&d<z.width/2+4))w.crash(ir(x),height(row));
        }
    }
    Input pilot(const World&)const{
        if(rest>1)return {};
        int k=0;while(k<3&&(homes&(1<<k)))++k;
        float aim=center(k);int best=-3000,decision=0;
        for(int i=0;i<4;i++){
            int j=i==0?row-1:row;
            float xx=x+(i==2?-15:i==3?15:0);
            if(xx<5||xx>129)continue;
            int grade=-int(fabsf(aim-xx))+(i==0?70:0);
            if(!j&&fabsf(xx-aim)>12)continue;
            if(j&&j!=5&&j!=10){
                const auto& z=line[j];
                int d=abs(offset(j,xx)),later=abs(offset(j,xx-z.move*13));
                if(j<5){if(d>z.width/2-2)continue;grade-=d/2;}
                else if(low(d,later)<=z.width/2+4)continue;
            }
            if(grade>best){best=grade;decision=i;}
        }
        return pilotInput(decision==0?Up:decision==1?0u:decision==2?uint32_t(Left):uint32_t(Right));
    }
    static void courier(Screen& b,int x0,int y0){
        b.box(x0-4,y0+4,3,2,tangerine);b.box(x0+2,y0+4,3,2,tangerine);
        tile(b,x0-5,y0-4,11,9,ice);b.box(x0-3,y0-6,7,3,ice);
        b.box(x0-2,y0-7,4,2,coral);b.box(x0-2,y0-1,5,2,tangerine);
        b.box(x0-4,y0-3,2,2,black);b.box(x0+3,y0-3,2,2,black);b.box(x0-3,y0+2,7,2,red);
    }
    void draw(Screen& b,const World& w)const{
        b.clear(rgb(20,88,58));
        for(int i=0;i<3;i++){
            int a=center(i);
            tile(b,a-13,20,27,17,dim(leaf,18));tile(b,a-11,21,23,14,navy);
            if(homes&(1<<i))courier(b,a,28);else jewel(b,a,27,lemon,4);
        }
        for(int j=1;j<=9;j++){
            int y=height(j);
            if(j==5)continue;
            auto& z=line[j];
            if(j<5){
                b.box(0,y-9,W,18,j%2?rgb(17,92,134):rgb(11,75,119));
                for(int s=0;s<8;s++)b.box(mod(s*39+w.t/4,135),y+(s*7)%17-8,5,1,dim(aqua,16));
            }else{
                b.box(0,y-9,W,18,rgb(44,47,65));
                for(int s=0;s<135;s+=14)b.box(s,y-9,7,1,gray);
            }
            for(int q=-1;q<=3;q++){
                int a=ir(z.pos)+q*z.period-z.width/2;
                if(j<5){
                    tile(b,a,y-6,z.width,13,rgb(93,41,28));
                    tile(b,a+1,y-5,z.width-2,9,rgb(180,88,40));b.box(a+4,y-4,z.width-8,2,rgb(247,157,63));
                    for(int xx:{a+4,a+z.width-6})b.box(xx,y-5,2,10,lemon);
                    b.box(a+17,y+1,9,1,dim(tangerine,18));
                }else{
                    tile(b,a+3,y-7,z.width-6,14,black);
                    tile(b,a,y-6,z.width,12,colors[(j+1)%9]);tile(b,a+5,y-5,z.width-10,10,navy);
                    b.box(a+z.width/2-3,y-5,6,10,colors[(j+1)%9]);
                    for(int s:{-3,3})b.box(z.move<0?a:a+z.width-2,y+s-1,2,3,lemon);
                }
            }
        }
        for(int j:{5,10})for(int k=0;k<13;k++){b.box(3+11*k,height(j)+5,3,2,dim(leaf,24));b.dot(6+11*k,height(j)+4,leaf);}
        courier(b,ir(x),height(row)-(wobble>3?3:0));
    }
};
} // namespace arcade
