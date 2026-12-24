#pragma once
#include "Screen.h"
#include <stddef.h>
#include <initializer_list>
#include <stdlib.h>
namespace rail {
enum class Button { Space, Enter, G0 };
constexpr Button ACTION_BUTTON = Button::Space; // only this action is ever read
constexpr int IDLE_SECONDS=25, HOLD_MS=210, DEBOUNCE_MS=12;
constexpr int LAND_TICKS=12, WIPE_TICKS=27, RESET_TICKS=180;
constexpr int HZ=60;
constexpr uint32_t FRAME_US=25000; // cap presentation at 40 Hz, physics is independent
constexpr float DT=1.f/HZ;
constexpr float DEAD_DEG=1.45f;      // Юстировка мёртвой зоны в градусах
constexpr float FULL_ROLL=16.f;      // Уменьшить для большей чувствительности
constexpr float FULL_PITCH=14.f;     // Наклон, дающий полный присед
constexpr float EMA_TIME=.045f;      // Больше = плавнее и медленнее
constexpr float MAGNET=3.0f;         // Скорость возврата на ось при нейтральном крене
constexpr float CROUCH=.33f;
constexpr float SPAN=32.f;
constexpr unsigned LAST_SEG=24;
enum State:uint8_t {RUN_LINE,AIRBORNE,GRIND_BOOST,WIPEOUT,IDLE_PATROL};
enum Kind:uint8_t {Gate,Gap,Bar,Node,Relic};
enum Palette:uint8_t {Acid,Mono,Neon};
struct Zone{
    const char* name;
    float speed,flight,grip,heat;
    int pitch;
    Ink main,detail;
};
constexpr Zone zones[]={
    {"CONCRETE ROOF",12.3f,.89f,1.f,1.f,100,rgb(184,255,0),rgb(245,247,224)},
    {"NEON RAILS",14.7f,.82f,1.15f,1.13f,118,rgb(44,250,231),rgb(255,87,163)},
    {"GLITCH WIRE",15.6f,.87f,.88f,1.27f,89,rgb(255,99,53),rgb(250,237,133)},
    {"ZERO-G PIPE",14.1f,1.14f,.81f,.86f,131,rgb(166,151,255),rgb(79,233,255)}
};
inline int countBits(uint16_t m){return __builtin_popcount(unsigned(m));}
inline float clamp1(float v){return bound(v,-1.f,1.f);}
inline uint32_t hash32(uint32_t x){
    x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);
}
inline int zoneFor(uint32_t index){return int((index/8u)%4u);}
inline uint8_t unlockedFor(uint32_t index){return index>=24?15:uint8_t((2u<<(index/8))-1);}
struct Vec{
    float x=0,y=0,z=0;
    Vec operator+(Vec v)const{return {x+v.x,y+v.y,z+v.z};}
    Vec operator-(Vec v)const{return {x-v.x,y-v.y,z-v.z};}
    Vec operator*(float f)const{return {x*f,y*f,z*f};}
    float dot(Vec v)const{return x*v.x+y*v.y+z*v.z;}
    Vec cross(Vec v)const{return {y*v.z-z*v.y,z*v.x-x*v.z,x*v.y-y*v.x};}
    float norm()const{return sqrtf(dot(*this));}
    Vec unit()const{float n=norm();return n>1.e-6f?*this*(1.f/n):Vec{};}
    bool valid()const{return isfinite(x)&&isfinite(y)&&isfinite(z);}
};
struct Zero{
    Vec up{0,0,1},bias{};
    bool good()const{return up.valid()&&bias.valid()&&fabsf(up.norm()-1)<.05f&&bias.norm()<25;}
};
struct Data {
    uint64_t score=0,allTime=0;
    uint32_t seed=0x5d331c07u,index=0,checkpoints=0,perfects=0,falls=0;
    float metre=0;
    uint16_t relics=0,best=0,prestige=0;
    uint8_t open=1,axis=0,flips=0,palette=Acid,invert=0,volume=3,mute=0,calibrated=0;
    Zero zero[2];
    bool good()const{
        return seed&&isfinite(metre)&&metre>=0&&metre<SPAN&&axis<2&&flips<4&&palette<=Neon&&
            invert<2&&volume>=1&&volume<=7&&mute<2&&calibrated<=3&&zero[0].good()&&zero[1].good()&&
            open==unlockedFor(index);
    }
};
struct Packet {
    uint32_t magic=0x524c5002u,serial=0;
    Data data{};
    uint32_t checksum=0;
    uint32_t sum()const{
        auto p=reinterpret_cast<const unsigned char*>(this);uint32_t h=2166136261u;
        for(size_t i=0;i<offsetof(Packet,checksum);i++){h^=p[i];h*=16777619u;}return h;
    }
    bool good()const{return magic==0x524c5002u&&data.good()&&checksum==sum();}
};
static_assert(sizeof(Packet)<=160,"Small double-buffered NVS record");
} // namespace rail
