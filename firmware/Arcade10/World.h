#pragma once
#include "Music.h"
namespace arcade {
enum Signal{Running,Crash,Advance,Out};
struct Spark{
    float x=0,y=0,vx=0,vy=0;int left=0;Ink c=0;
};
struct World {
    int id=0,skill=1,t=0,age=0,score=0,level=1,lives=3,shield=0;
    int eventTime=0,pop=0,px=0,py=0,amount=0,cursor=0;
    Signal event=Running;
    Rng rng,cosmetic;
    Bus* bus=nullptr;
    bool particles=true,demo=false;
    Spark sparks[40];
    float scale()const{return .81f+skill*.19f;}
    float pace()const{return scale()*(1+.07f*low(10,level-1));}
    int tier()const{return low(10,level-1);}
    Ink accent()const{return games[id].color;}
    bool flash()const{return shield&&shield/5%2;}
    void sound(Voice v,int hz,int ch=6){if(bus)bus->emit(v,hz,ch);}
    void explode(int x,int y,Ink c,int n=9){
        if(!particles)return;
        for(int i=0;i<n;++i){
            auto& p=sparks[cursor++];if(cursor==40)cursor=0;
            p={float(x),float(y),cosmetic.noise()*1.7f,cosmetic.noise()*1.7f-.35f,12+cosmetic.pick(14),i%4?c:ice};
        }
    }
    void add(int n,int x=-1,int y=-1){
        score=low(9999999,score+n);
        if(x>=0&&particles){px=bound(x,15,118);py=bound(y,42,199);pop=31;amount=n;}
    }
    void effects(){
        if(pop)--pop;
        for(auto& p:sparks)if(p.left){--p.left;p.x+=p.vx;p.y+=p.vy;p.vy+=.061f;}
    }
    void drawFX(Screen& b)const{
        if(!particles)return;
        for(auto& p:sparks)if(p.left){
            int k=p.left>14?2:1;b.box(ir(p.x),ir(p.y),k,k,dim(p.c,low(32,p.left*3)));
        }
        if(pop){
            char v[20];snprintf(v,sizeof(v),"+%d",amount);
            b.center(py-12+pop/3,v,black,1,px+1);b.center(py-13+pop/3,v,lemon,1,px);
        }
    }
    void crash(int x,int y){
        if(event!=Running)return;
        explode(x,y,coral,26);sound(Fault,200,7);
        event=--lives>0?Crash:Out;eventTime=0;
    }
    void pass(int bonus=100){
        if(event!=Running)return;
        add(bonus);event=Advance;eventTime=0;sound(Chime,820,7);
    }
};
inline Input pilotInput(uint32_t held,uint32_t tap=0){return {held,tap};}
constexpr int axisX[]={1,0,-1,0},axisY[]={0,1,0,-1};
inline int arrow(Input in,bool tap){
    uint32_t m=tap?in.tap:(in.held|in.tap);
    return m&Right?0:m&Down?1:m&Left?2:m&Up?3:-1;
}
inline uint32_t dirKey(int d){return d<0?0u:direction(axisX[d],axisY[d]);}
} // namespace arcade
