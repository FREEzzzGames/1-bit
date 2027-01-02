#pragma once
#include "Flight.h"
namespace air {
// A deterministic virtual keyboard pilot. Only observes normal simulation state.
struct Pilot {
 U prev=0;
 Input keys(U mask){Input in{mask,mask&~prev};prev=mask;return in;}
 Input decide(const Sim& s){
  const Flight& f=s.f;
  const Mission& job=s.job();Type k=job.kind;
  U m=0;
  auto press=[&](int ch){m|=Input::mask(ch);};
  if(f.ground){
   if(f.touch>=0)press(32);else{press('i');press('w');}
  }else if(k==GATES||k==SURVEY||k==LOWPASS||k==DELIVER||k==LAND){
   V target=s.target(),dif=delta(target,f.p);float dist=flat(dif).len();
   if(k==LAND){if(!f.glide)press('g');return keys(m);}
   if(k==DELIVER){
    if(f.glide)return keys(0);
    if(dist<2600.f&&f.speed<s.plane().vs()*2.2f){press('g');return keys(m);}
    if(dist<3650.f&&f.speed>s.plane().vs()*1.64f)press(' ');
    if(dist<3650.f){if(f.throttle>.42f)press('k');}else press('i');
    dif.z=target.z+132-f.p.z;
   }
   if(k==LOWPASS){dif.z=24-f.agl;dist=195;}
   float yaw=angle(bearing(dif)-f.yaw);
   if(yaw>.004f)press('e');
   if(yaw<-.004f)press('q');
   float pitch=limit(dif.z/big(10.f,dist),-.215f,.212f);
   float goal=k==DELIVER?limit(.0024f*dif.z,-.12f,.135f):pitch;
   if(goal>.003f&&f.pitch<goal)press('w');
   if(goal<-.003f&&f.pitch>goal)press('s');
   if(k==SURVEY&&dif.len()<290)press('o');
  }else if(k==ROLLS||k==LOOPS||k==SHOW){
   if(!f.acro)press('f');
   if(k==ROLLS)press('d');
   if(k==LOOPS)press('w');
   if(k==SHOW){
    if(!(f.mask&(1<<BARREL)))press('d');
    else if(!(f.mask&(1<<LOOP)))press('w');
    else if(ab(f.bank)<3.08f)press('d');
   }
  }else if(k==DEPART){press('w');press('i');}
  return keys(m);
 }
};
}
