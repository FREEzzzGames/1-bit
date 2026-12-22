#pragma once
#include "Common.h"

namespace dice {
struct SoundBank {
    int16_t tap[1200],bounce[850],bell[4700],scatter[3000];
    struct Clip {const int16_t* data;int count,rate,channel;};
    void prepare(){
        Rng r;
        for(int i=0;i<4700;++i){
            float t=i/16000.f,p=t*tau*440.f;
            float a=r.noise();
            if(i<1200)tap[i]=int16_t((11600*sinf(p*1.41f)+9800*sinf(p*2.7f)+8200*a)*expf(-91*t));
            if(i<850)bounce[i]=int16_t((12400*sinf(p*3.1f)+7100*sinf(p*4.9f)+6800*a)*expf(-143*t));
            bell[i]=int16_t((15200*sinf(p)+5000*sinf(2.005f*p)+3000*sinf(3.008f*p))*expf(-14*t)*fminf(1,.1f*i)*(1-i/4700.f));
            if(i<3000){
                float q=(i%643)/16000.f;
                scatter[i]=int16_t((11000*a+7000*sinf(p*1.3f)+4000*sinf(p*5.2f))*expf(-65*q)*(1-i/3000.f));
            }
        }
    }
    Clip sample(Note n)const{
        int rate=bound(n.pitch*16000/440,7000,46000);
        if(n.kind==Knock)return {tap,1200,rate,n.channel};
        if(n.kind==Tock)return {bounce,850,rate,n.channel};
        if(n.kind==Chips)return {scatter,3000,rate,n.channel};
        return {bell,4700,rate,n.channel};
    }
};
} // namespace dice
