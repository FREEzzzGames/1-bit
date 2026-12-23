#pragma once
#include "World.h"
namespace arcade {
struct Jump {
    struct Rack{float x=0,y=0,vel=0;int kind=0;bool gem=false,broken=false;};
    Rack ledge[11];
    float x=67,y=187,dx=0,dy=-4.5f,sum=0;
    int altitude=0,created=0,bounce=0;
    void generate(Rack& a,float roof,float anchor,World& w){
        ++created;
        int kind=0;
        if(created%7==3)kind=1;
        else if(created%5==4)kind=2;
        else if(created%6==2)kind=3;
        float xx=anchor+(anchor<42?1:anchor>91?-1:w.rng.pick(2)?1:-1)*(21+w.rng.pick(22));
        a={bound(xx,13.f,121.f),roof-26-w.rng.pick(7)-w.skill,kind==2?(xx<67?.40f:-.40f):0.f,
           kind,created%3==1,false};
    }
    void start(World& w){
        static constexpr Jump fresh{};*this=fresh;
        ledge[0]={67,194,0,0,false,false};
        for(int i=1;i<11;++i)generate(ledge[i],ledge[i-1].y,ledge[i-1].x,w);
    }
    void revive(World& w){
        int n=0;
        for(int i=1;i<11;i++)if(ledge[i].y>ledge[n].y)n=i;
        auto& a=ledge[n];a.y=high(175,low(200,ir(a.y)));a.broken=false;a.kind=1;a.vel=0;
        x=a.x;y=a.y-2;dy=-5.4f;dx=0;w.shield=45;
    }
    static float across(float d){return d>67?d-135:d<-67?d+135:d;}
    void step(World& w,Input in){
        if(bounce)--bounce;
        dx=approach(dx,in.dx()*2.13f,.41f);x+=dx;
        if(x<0)x+=135;
        if(x>=135)x-=135;
        float old=y;
        dy+=.155f+.008f*w.skill;y+=dy;
        for(auto& a:ledge){
            a.x+=a.vel;
            if(a.x<=13||a.x>=121)a.vel=-a.vel;
            if(a.broken)continue;
            if(a.gem&&fabsf(across(x-a.x))<9&&fabsf(y-a.y+5)<11){
                a.gem=false;w.add(65,ir(x),ir(y));w.sound(Chime,1090);w.explode(ir(x),ir(y),gold);
            }
            if(dy>0&&old<=a.y&&y>=a.y&&fabsf(across(x-a.x))<=15){
                y=a.y;bounce=7;dy=a.kind==1?-6.65f:-4.7f;
                w.sound(Pip,a.kind==1?1120:648);
                if(a.kind==3){a.broken=true;w.explode(ir(a.x),ir(a.y),coral);}
            }
        }
        if(y<97){
            float delta=97-y;y=97;sum+=delta;
            int value=int(sum/2);if(value>altitude){w.add(value-altitude);altitude=value;}
            if(altitude>=560){w.pass(180);return;}
            for(auto& a:ledge)a.y+=delta;
            for(auto& a:ledge)if(a.y>230){
                int k=0;
                for(int j=1;j<11;j++)if(ledge[j].y<ledge[k].y)k=j;
                generate(a,ledge[k].y,ledge[k].x,w);
            }
        }
        if(y>=224)w.crash(ir(x),214);
    }
    Input pilot(const World&)const{
        float aim=x,best=1500;
        for(auto& a:ledge)if(!a.broken){
            float top=y-(dy<0?dy*dy/.33f:0.f);
            if(a.y<top+2||a.y>218)continue;
            float cost=a.y+fabsf(across(a.x-x))*.67f-(a.kind==1?14:0);
            if(cost<best){best=cost;aim=a.x+a.vel*10;}
        }
        return pilotInput(direction(towards(across(aim-x)-dx*2,2)));
    }
    static void explorer(Screen& b,int x,int y,int facing,bool jump){
        for(int i:{-1,1}){
            b.box(x+i*3-1,y-4,3,4,navy);b.box(x+i*3-1,y-2,3,2,ice);
            b.box(x+i*5-1,y-(jump?11:7),3,5,coral);b.box(x+i*5-1,y-(jump?12:4),3,2,lemon);
        }
        tile(b,x-4,y-10,9,7,tangerine);b.box(x-3,y-6,7,2,red);
        tile(b,x-6,y-19,13,11,ice,3);tile(b,x-5+facing,y-17,11,7,navy);
        b.box(x-3+facing,y-16,6,2,sea);b.box(x-3+facing,y-16,3,1,aqua);
        b.box(x-1,y-20,3,2,red);
    }
    void draw(Screen& b,const World& w)const{
        for(int i=0;i<32;i++)b.box(0,i*8,135,8,mix(rgb(34,37,105),rgb(255,152,106),i));
        b.disc(95,65,21,rgb(255,193,111));b.disc(95,65,17,lemon);
        for(int k=0;k<8;k++){
            int a=mod(k*53+w.t/7,185)-25,h=18+mod(k*72+int(sum*.26f),202);
            Ink c=rgb(255,195,182);
            b.disc(a,h,6,c);b.disc(a+8,h+2,4,c);b.box(a-12,h+2,26,4,c);
        }
        for(int j=0;j<2;j++)for(int k=0;k<14;k++){
            int xx=k*12-5;int h=173+((k*3+9*j)%7)*6+j*20;
            b.box(xx,h,14,230-h,j?navy:rgb(88,65,119));
            b.box(xx+4,h-6,3,9,j?navy:rgb(88,65,119));
            for(int z=h+6;z<223;z+=7)b.box(xx+3,z,3,3,k%3?gold:violet);
        }
        for(auto& a:ledge)if(!a.broken&&a.y>=13){
            int xx=ir(a.x),yy=ir(a.y);Ink c=a.kind==3?coral:a.kind==2?aqua:leaf;
            tile(b,xx-12,yy,25,7,navy);bar(b,xx-11,yy,23,6,c);
            if(a.gem)jewel(b,xx,yy-10,lemon,5);
            if(a.kind==3)b.line(xx-2,yy,xx+2,yy+5,navy);
            if(a.kind==1){for(int i=0;i<3;i++)b.box(xx-3,yy-2*i,7,1,black);b.box(xx-5,yy-6,11,2,red);}
        }
        int xx=ir(x),yy=ir(y);
        for(int xx0:{xx-135,xx,xx+135})if(xx0>=-7&&xx0<=142)explorer(b,xx0,yy,towards(dx,.3f),dy<0&&bounce<4);
        b.meter(6,219,123,3,altitude/560.f,lemon);
    }
};
} // namespace arcade
