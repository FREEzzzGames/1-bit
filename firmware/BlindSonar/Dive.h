#pragma once
#include "Waters.h"
#include "Acoustics.h"

namespace sonar {
enum Act {Resting,Turning,Sailing,Rebound,Receiving};
enum Status {Underway,Surface,Lost};
struct Dive {
    Waters map;
    Passive passive;
    Pattern packet;
    int position=0,heading=0,anchor=0,hull=3;
    int age=0,duration=0,turnBy=0,coast=0;
    int ticks=0,moves=0,scans=0,fixes=0;
    uint32_t queued=0;
    bool cruising=false,autoFan=false;
    Status result=Underway;
    Act act=Resting;
    bool begin(int level,int remix=0){
        *this=Dive{};
        if(!map.build(level,remix))return false;
        position=map.start;heading=map.bearing;
        return true;
    }
    int stars()const{
        if(result!=Surface)return 0;
        if(hull==3&&moves==map.par)return 3;
        return (hull==3||moves<=map.par+2)?2:1;
    }
    float progress()const{return duration>0?smooth(bound(float(age)/duration,0.f,1.f)):0;}
    int courseDegrees()const{
        float fraction=act==Turning?turnBy*progress():0;
        return wrap(rounded(90*(heading+fraction)),360);
    }
    float distance()const{
        return float(map.distance(position,heading))-(act==Sailing?progress():0);
    }
    bool corridor()const{
        return map.allowed(position,heading)&&!map.allowed(position,(heading+1)&3)&&
               !map.allowed(position,(heading+3)&3);
    }
    void stop(){cruising=false;queued=0;coast=0;}
    void pivot(int d,Bus& bus){
        stop();turnBy=d;duration=d==2?44:25;age=0;act=Turning;
        bus.emit(Motor,181,3);
    }
    void ahead(Bus& bus){
        age=0;
        if(!map.allowed(position,heading)){
            stop();--hull;
            if(hull==0){
                packet.start(Wreck,89);act=Receiving;
            }else{
                bus.emit(Impact,145,3);duration=56;act=Rebound;
            }
        }else{
            act=Sailing;duration=60;
            bus.emit(Motor,145,3);
        }
    }
    void receive(bool sector,Bus& bus){
        stop();act=Receiving;bus.clear();
        if(sector){
            ++scans;packet.scan(map.distance(position,(heading+3)&3),
                                map.distance(position,heading),map.distance(position,(heading+1)&3));
        }else{
            ++fixes;packet.locate(map.beacon(position,anchor));
        }
    }
    void command(uint32_t key,Bus& bus){
        if(key&Fire)receive(true,bus);
        else if(key&AcceptKey)receive(false,bus);
        else if(key&Reverse)pivot(2,bus);
        else if(key&Left)pivot(-1,bus);
        else if(key&Right)pivot(1,bus);
        else if(key&Up){cruising=true;ahead(bus);}
    }
    void step(Input in,Bus& bus){
        if(result!=Underway)return;
        ++ticks;
        if(in.hit(Down)||!in.on(Up))cruising=false;
        if(in.hit(Down)){queued=0;coast=0;}
        uint32_t fresh=in.tap&(Up|Left|Right|Reverse|press);
        // The helmsman can interrupt a voluntary scan without moving.
        if(act==Receiving&&(packet.kind==Fan||packet.kind==Locator)&&(fresh||in.hit(Down))){
            packet=Pattern{};act=Resting;passive.reset();bus.clear();
        }
        if(act==Sailing||act==Turning){
            if(fresh&&!in.hit(Down)){
                queued=fresh;cruising=false;
            }
        }
        if(act==Resting){
            uint32_t cmd=fresh?fresh:queued;queued=0;
            if(in.hit(Down))stop();
            else if(cmd)command(cmd,bus);
            else if(cruising&&coast>0&&--coast==0)ahead(bus);
        }
        switch(act){
            case Turning:
                if(++age>=duration){
                    heading=(heading+turnBy+4)&3;
                    act=Resting;passive.reset();bus.emit(ReturnTone,254,1);
                }
                break;
            case Sailing:
                ++age;
                if(age>=duration){
                    position=neighbor(position,heading);++moves;
                    if(position==map.target[anchor]){
                        ++anchor;stop();act=Receiving;
                        bus.clear();
                        packet.start(anchor==map.targets?Docked:Contact,anchor==map.targets?89:57);
                    }else{
                        act=Resting;bus.emit(ReturnTone,207,1);passive.reset();
                        if(cruising&&corridor())coast=18;
                        else {
                            cruising=false;
                            if(autoFan&&!queued&&!corridor()&&!in.hit(Down))receive(true,bus);
                        }
                    }
                }else passive.listen(bus,distance());
                break;
            case Receiving:
                packet.play(bus);
                if(!packet.active()){
                    if(hull==0)result=Lost;
                    else if(anchor==map.targets)result=Surface;
                    act=Resting;passive.reset();stop();
                }
                break;
            case Rebound:
                ++age;
                // Remaining hull plates sound as low, separated knocks.
                if(age==20||(age==35&&hull==2))bus.emit(ReturnTone,234,1);
                if(age>=duration){act=Resting;passive.reset();}
                break;
            case Resting:passive.listen(bus,distance());break;
        }
    }
};
} // namespace sonar
