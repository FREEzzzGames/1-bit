#pragma once
#include "Config.h"
namespace rail {
struct Tilt{float roll=0,pitch=0;};
struct Sample{Vec accel,gyro;};
struct IMU {
    Vec gravity{0,0,1},basisR{1,0,0},basisP{0,1,0},aSum{},gSum{};
    Zero zero;
    Tilt out;
    int stable=0,ticks=0,invalid=0;
    bool calibrating=false,failed=false,ready=false;
    void apply(Zero z){
        zero=z;gravity=z.up;
        Vec x{1,0,0};
        if(fabsf(gravity.x)>.92f)x={0,1,0};
        basisR=(x-gravity*gravity.dot(x)).unit();
        basisP=gravity.cross(basisR).unit();
        out={};ready=true;failed=calibrating=false;invalid=0;
    }
    void begin(){stable=ticks=0;failed=false;calibrating=true;aSum=gSum=Vec{};}
    static float dead(float deg,float full){
        float v=(fabsf(deg)-DEAD_DEG)/(full-DEAD_DEG);
        return v>0?copysignf(fminf(v,1.f),deg):0;
    }
    // Body-frame gravity prediction with gyro in deg/s, corrected by acceleration in g.
    // Avoid Euler angle wrapping when the handheld is held at a steep angle.
    bool update(Sample s,float dt,int axis,int flips){
        dt=bound(dt,.001f,.05f);
        float n=s.accel.norm();
        bool sane=s.accel.valid()&&s.gyro.valid()&&n>.3f&&n<2.8f&&s.gyro.norm()<1800;
        if(!sane){if(++invalid>32)failed=true;}else invalid=0;
        if(calibrating){
            ++ticks;
            if(!sane||fabsf(n-1)>.105f||s.gyro.norm()>7||
                (stable>4&&(s.accel-aSum*(1.f/stable)).norm()>.048f)){
                stable=0;aSum=gSum=Vec{};
            }else{
                aSum=aSum+s.accel;gSum=gSum+s.gyro;
                if(++stable>=48){
                    apply({aSum.unit(),gSum*(1.f/stable)});return true;
                }
            }
            if(ticks>410){calibrating=false;failed=true;}
            return false;
        }
        if(!ready||!sane||failed)return false;
        Vec omega=(s.gyro-zero.bias)*(.017453293f*dt);
        gravity=(gravity+gravity.cross(omega)).unit();
        float k=dt/(.16f+dt)*bound(1-fabsf(n-1.f)*4,0.f,1.f);
        gravity=(gravity*(1-k)+s.accel*(k/n)).unit();
        float x=-asinf(clamp1(gravity.dot(basisR)))*57.29578f;
        float y=-asinf(clamp1(gravity.dot(basisP)))*57.29578f;
        // Desk mode: rotate physical axes by 90 degrees, with shorter throw.
        float r=axis?y:x,p=axis?-x:y;
        float smooth=dt/(EMA_TIME+dt);
        out.roll+=(dead(flips&1?-r:r,axis?11:FULL_ROLL)-out.roll)*smooth;
        out.pitch+=(dead(flips&2?-p:p,axis?10:FULL_PITCH)-out.pitch)*smooth;
        return false;
    }
};
struct Action {
    bool press=false,click=false,hold=false,release=false,down=false;
};
struct OneButton{
    uint32_t changed=0,began=0;
    bool raw=false,stable=false,blocked=false;
    Action event;
    void sample(bool value,uint32_t now){
        if(value!=raw){raw=value;changed=now;}
        if(stable!=raw&&uint32_t(now-changed)>=DEBOUNCE_MS){
            stable=raw;
            if(stable){began=changed;if(!blocked)event.press=true;}
            else {
                if(!blocked){event.release=true;event.click=uint32_t(changed-began)<HOLD_MS;}
                blocked=false;
            }
        }
        event.down=stable&&!blocked;
        event.hold=event.down&&uint32_t(now-began)>=HOLD_MS;
    }
    Action take(){Action a=event;event.press=event.click=event.release=false;return a;}
    void swallow(){blocked=raw||stable;event={};}
};
enum Service:uint16_t {Cal=1,Axis=2,Sound=4,Vol=8,Colors=16,Invert=32,Save=64,Patrol=128,Reset=256,FlipR=512,FlipP=1024};
inline uint16_t service(char c){
    if(c>='A'&&c<='Z')c+='a'-'A';
    switch(c){
      case 'c':return Cal;case 'a':return Axis;case 'm':return Sound;case 'v':return Vol;
      case 'p':return Colors;case 'i':return Invert;case 's':return Save;case 'd':return Patrol;
      case 'r':return Reset;case 'x':return FlipR;case 'y':return FlipP;
    }
    return 0;
}
} // namespace rail
