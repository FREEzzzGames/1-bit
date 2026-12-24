#pragma once
#include "Config.h"
#include "Clips.h"
namespace rail {
enum Cue:uint8_t {Click,Ping,Glide,ErrorFX};
struct Clip{const int16_t* ptr=nullptr;int count=0,hz=0,ch=0;};
struct Audio{
    Clip slots[3]{};
    bool cut=false;
    template<size_t N> void issue(const int16_t (&a)[N],int hz,int ch){slots[ch]={a,int(N),hz,ch};}
    // Play captured samples at different speeds, without a synthesizer or heap buffers.
    void emit(Cue cue,int zone,float bend=1){
        int hz=bound(int(160*zones[zone].pitch*bend),8500,36000);
        switch(cue){
          case Click:issue(pcm::clack,hz,0);break;
          case Ping:issue(pcm::pip,hz,1);break;
          case Glide:issue(pcm::motor,hz,2);break;
          case ErrorFX:issue(pcm::buzz,hz,1);slots[2]={};break;
        }
    }
    void drain(){for(auto& c:slots)c={};cut=false;}
    void stop(){drain();cut=true;}
};
} // namespace rail
