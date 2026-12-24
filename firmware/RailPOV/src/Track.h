#pragma once
#include "Config.h"
namespace rail {
struct Segment {
    Kind kind;
    int zone;
    float start,end,target,bend;
    unsigned shard;
    bool on(float p)const{return p>=start&&p<end;}
};
// Each numbered span can be reconstructed independently for the live view,
// the display ride and a highlight. There is no growing world or obstacle list.
inline Segment segment(uint32_t seed,uint32_t index){
    uint32_t v=hash32(seed^hash32(index+21u));
    int z=zoneFor(index);unsigned j=index%8;
    static constexpr Kind route[][8]={
        {Gate,Gap,Bar,Node,Gate,Gap,Node,Relic},
        {Gate,Node,Gap,Gate,Bar,Node,Gap,Relic},
        {Node,Bar,Gap,Gate,Node,Gap,Bar,Relic},
        {Gap,Gate,Bar,Node,Gap,Bar,Node,Relic}
    };
    int plan=index<8?0:int(hash32(seed+index/8u)%4);
    Kind kind=route[plan][j];
    float pos=15.f+((v>>8)&31)*.104f;
    float width=kind==Gap?4.4f+((v>>16)&15)*.083f:kind==Bar?1.08f:.5f;
    if(kind==Node){pos=9; width=17.8f;}
    float target=index==0?0.f:(v&1?1.f:-1.f)*(.42f+((v>>3)&3)*.06f);
    if(kind!=Gate&&kind!=Relic)target=0;
    return {kind,z,pos,pos+width,target,((v&2)?1.f:-1.f)*(.62f+.1f*((v>>5)&3)),unsigned(z*4+(index/32)%4)};
}
struct Line {
    uint32_t index=0;
    float pos=0,side=0,velocity=0,rise=0,tilt=0,duck=0,heat=0;
    float flight=0,airtime=0,grind=0,rate=1;
    int combo=0,danger=0,wipe=0;
    bool handled=false,airClick=false,perfect=false,hadGap=false,boosted=false;
    State phase=RUN_LINE;
    int zone()const{return zoneFor(index);}
    int multi()const{return 1+bound(combo/4,0,7);}
    float remaining()const{return flight-airtime;}
    bool landWindow()const{return phase==AIRBORNE&&remaining()<=LAND_TICKS*DT+.00005f&&remaining()>0;}
    void clearEvent(){handled=false;boosted=false;hadGap=false;}
};
enum Feedback:uint8_t {None,Passed,Jumped,Slid,Grind,Artifact,Perfect,Crash,Hot,Missed,Unlocked,Check,Touch,Edge};
constexpr const char* labels[]={"","GATE","CLEAR","LOW PASS","GRIND","ARTIFACT","PERFECT","WIPEOUT","OVERHEAT","MISSED","NEW LINE","CHECK","LAND","OFF RAIL"};
struct Shot{
    uint32_t index=0;
    float pos=0,side=0,tilt=0,rise=0,duck=0,heat=0;
    uint16_t combo=0;
    State pose=RUN_LINE;
    Feedback mark=None;
};
inline Shot snapshot(const Line& f,Feedback id){
    return {f.index,f.pos,f.side,f.tilt,f.rise,f.duck,f.heat,uint16_t(f.combo),f.phase,id};
}
struct History {
    static constexpr int N=80;
    Shot ring[N];
    int write=0,used=0,playing=0,total=0;
    void push(const Shot& s){ring[write]=s;write=(write+1)%N;used=bound(used+1,0,N);}
    void play(){total=playing=used*2;}
    const Shot& frame()const{return ring[(write+N-used+(total-playing)/2)%N];}
    void clear(){write=used=playing=total=0;}
};
} // namespace rail
