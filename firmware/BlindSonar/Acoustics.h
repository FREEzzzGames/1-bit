#pragma once
#include "Common.h"

namespace sonar {
// Forward echo: measured in free legs before hitting rock. During motion
// both sample rate and inter-click time follow continuous remaining range.
constexpr int pitches[]={1710,980,693,553,464,411,370,340,315};
constexpr int periods[]={7,18,29,39,47,54,60,66,72};
inline int interpolate(const int* points,float d){
    d=bound(d,0.f,8.f);
    int i=mini(7,int(d));
    return ir(points[i]+(points[i+1]-points[i])*(d-i));
}
inline int pitch(float range){return interpolate(pitches,range);}
inline int gap(float range){return interpolate(periods,range);}
struct Passive {
    int elapsed=100;
    void reset(){elapsed=100;}
    void listen(Bus& b,float range){
        if(++elapsed>=gap(range)){b.emit(Echo,pitch(range),0);elapsed=0;}
    }
};
enum Motif {Quiet,Fan,Locator,Contact,Docked,Wreck,Check};
struct Pattern {
    static constexpr int slot=46;
    Motif kind=Quiet;
    int tick=0,length=0,beam[3]={},dir=0;
    bool active()const{return kind!=Quiet;}
    void start(Motif k,int len){kind=k;length=len;tick=0;}
    void scan(int l,int f,int r){
        start(Fan,3*slot+12);beam[0]=l;beam[1]=f;beam[2]=r;
    }
    void locate(int direction){dir=direction;start(Locator,30+direction*20+31);}
    void play(Bus& out){
        if(!active())return;
        int t=tick++;
        switch(kind){
            case Fan:{
                int index=t/slot,u=t%slot;
                if(index>=3)break;
                if(!u)out.emit(Sender,240+90*index,1);
                int range=beam[index];
                // Four high ticks: blocked. Two: one safe move.
                // One low tick: at least two safe moves.
                bool hit=u==10;
                if(!range)hit=hit||u==17||u==24||u==31;
                else if(range==1)hit=hit||u==28;
                if(hit)out.emit(Echo,pitch(range),0);
                break;
            }
            case Locator:
                if(t==0)out.emit(ReturnTone,185,1);
                if(t>=12&&(t-12)%20==0&&(t-12)/20<=dir)out.emit(Buoy,905,2);
                break;
            case Contact:
            case Docked:
                if(t==0)out.emit(Bell,436,3);
                if(t==10)out.emit(Bell,550,4);
                if(t==20)out.emit(Bell,656,5);
                if(t==31&&kind==Docked)out.emit(Bell,872,6);
                if(t==45&&kind==Docked)out.emit(Bell,1100,3);
                break;
            case Wreck:
                if(!t)out.emit(Impact,131,3);
                if(t==18)out.emit(Bell,430,4);
                if(t==35)out.emit(Bell,331,5);
                if(t==52)out.emit(Bell,290,6);
                break;
            case Check:
                if(t==0)out.emit(Bell,492,3);
                if(t==17)out.emit(Bell,621,4);
                if(t==34)out.emit(Bell,739,5);
                break;
            default:break;
        }
        if(tick>=length)kind=Quiet;
    }
};
} // namespace sonar
