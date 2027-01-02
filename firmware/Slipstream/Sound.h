#pragma once
#include "Flight.h"
namespace air {
// Only engine, slipstream and short functional effects. No samples required.
struct Audio {
 U seed=4721;float phase=0,mod=0,blast=0,hum=0;
 int effect=0,remain=0,age=0;
 static constexpr int hz=16000;
 void generate(const Sim& s,int event,int16_t* out,int n){
  const auto& f=s.f;
  if(event){effect=event;age=0;remain=event==CLICK?450:event==CRASH?5600:event==WIN?4000:2000;}
  bool active=s.page==AIR;
  const int engine[]={57,128,81,66,79,265};
  float rpm=(.43f+f.throttle*.57f)*engine[s.log.plane];
  float speed=unit(f.speed/s.plane().vmax()),wind=active?(speed*speed*1900+int(f.brake)*1250):0;
  bool jet=s.log.plane==5;
  float amp=active?(.24f+.76f*f.throttle)*(jet?2350:3300):0;
  for(int i=0;i<n;++i){
   float noise=(int(roll(seed)>>16)-32768)/32768.f;
   blast+=(noise-blast)*.19f;hum+=(amp-hum)*.012f;
   phase+=rpm*(1.f/hz);if(phase>=1)phase-=1;
   mod+=(rpm*1.022f+3.1f)*(1.f/hz);if(mod>=1)mod-=1;
   float triangle=ab(phase-.5f)*4-1;
   float twin=s.log.plane==2?(ab(mod-.5f)*4-1)*.52f:0;
   float v=hum*(jet?(.34f*triangle+blast*1.96f):triangle+.32f*(phase<.26f?1.f:-.3f)+twin+blast*.58f);
   v+=wind*(blast*1.3f+noise*.34f);
   if(active&&f.stall&&(f.frames/6)%2)v+=phase<.5f?2600:-2600;
   if(remain>0){
    float fade=unit(remain*.0015f);
    if(effect==CRASH||effect==TOUCH||effect==SHUTTER)v+=fade*(blast*12400+noise*1600);
    else v+=fade*3550*sn((effect==WIN?.352f:effect==CLICK?.156f:.275f)*age);
    age++;--remain;
   }
   out[i]=int16_t(limit(v,-30000.f,30000.f));
  }
 }
};
}
