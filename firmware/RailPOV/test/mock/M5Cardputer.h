#pragma once
#include <cassert>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
#include <cstdio>
unsigned long long nowTick=0;
uint32_t micros(){return (uint32_t)nowTick;}
uint32_t millis(){return nowTick/1000;}
void yield(){nowTick+=500;}
uint32_t esp_random(){return 556;}
enum STATUS {OK};
#define sq(x) ((x)*(x))
struct Preferences{
    std::vector<uint8_t> slots[2];
    std::vector<uint8_t>& v(const char* key){return slots[*key=='b'];}
    int writes=0;
    bool begin(const char*,bool){return true;}
    size_t getBytesLength(const char* k){return v(k).size();}
    size_t getBytes(const char* k,void* p,size_t n){assert(v(k).size()==n);memcpy(p,v(k).data(),n);return n;}
    size_t putBytes(const char* k,void* p,size_t n){++writes;v(k).assign((uint8_t*)p,(uint8_t*)p+n);return n;}
};
struct Mock {
    struct config_t {bool internal_imu,internal_spk,internal_mic;};
    config_t config(){return config_t{};}
    void begin(config_t,bool){}
    void update(){}
    struct IMock{
        struct Tri{float x=0,y=0,z=0;};
        struct Reading{Tri accel{0,0,1},gyro{};} data;
        bool online=true;
        bool isEnabled(){return online;}
        void update(){}
        Reading getImuData()const{return data;}
    } Imu;
    struct Btn {bool trigger=false;bool isPressed(){return trigger;}}BtnA;
    struct KB {
        struct Keys {std::vector<char> word;bool space=false,del=false,enter=false;};
        Keys data;
        Keys& keysState(){return data;}
    }Keyboard;
    struct DisplayType{
        int rot=-1,frames=0,light=0;
        bool sw=false;
        int w=240;
        void setRotation(int r){rot=r;}
        void setBrightness(int n){assert(n>0&&n<=255);light=n;}
        void setSwapBytes(bool b){sw=b;}
        int width(){return w;}
        int height(){return w==240?135:240;}
        void pushImage(int,int,int a,int b,uint16_t* p){
            assert(rot==0&&sw&&a==width()&&b==height()&&a*b==32400&&p);
            ++frames;nowTick+=13600;
        }
        void fillScreen(int){assert(false);}
        void setCursor(int,int){}
        void print(const char*){}
    }Display;
    struct SpeakerT{
        bool running=false; int notes=0;
        bool begin(){running=true;return true;}
        void stop(){} bool isRunning(){return running;}
        void end(){running=false;}
        void setVolume(int n){assert(n>=0&&n<=255);}
        void tone(int pitch,int dur,int,bool){assert(running&&pitch>0&&dur>0);++notes;}
        bool playRaw(const int16_t* p,size_t n,uint32_t rate,bool stereo,int repeat,int channel,bool steal){assert(running&&p&&n>0&&rate>=7000&&!stereo&&repeat==1&&channel>=0&&channel<8&&steal); ++notes;return true;}
    }Speaker;
    struct MicT{
        bool running=false;
        bool begin(){running=true;return true;}
        void end(){running=false;}
        bool isRecording(){return false;}
        bool record(int16_t* a,int n,int hz){assert(running&&hz==16000&&n==256);
            for (int i=0;i<n;++i)a[i]=(i%2)?9000:-9000;
            return true;
        }
    }Mic;
    struct P{int getBatteryLevel(){return 70;}}Power;
} M5;
Mock& M5Cardputer=M5;
#define bit(x) (1UL << (x))
