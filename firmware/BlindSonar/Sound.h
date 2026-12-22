#pragma once
#include "Common.h"

namespace sonar {
// All sounds are mono. No information is conveyed by stereo pan, display,
// brightness, key lights, or LEDs. Immutable PCM lives for the whole session.
struct SoundBank {
    int16_t ping[1700],send[1312],beacon[3750],engine[4200],crash[4224],bell[6300],land[1950];
    struct Clip {const int16_t* data;int count,rate,channel;};
    static int16_t sample16(float value){return int16_t(bound(value,-22600.f,22600.f));}
    static float env(float t,float rate){return t<=0?0:fminf(1,930*t)*expf(-t*rate);}
    static float reflection(float t){
        if(t<=0)return 0;
        float p=t*tau*650;
        return (.79f*sinf(p)+.21f*sinf(2.07f*p)+.14f*sinf(3.12f*p))*env(t,81);
    }
    void prepare(){
        Rng r;float brown=0,prev=0;
        for(int i=0;i<6300;++i){
            float t=i/16000.f,p=t*tau;
            float w=r.noise();
            brown+=.14f*(w-brown);
            if(i<1700){
                float a=reflection(t)+.32f*reflection(t-.024f)+.12f*reflection(t-.043f);
                ping[i]=sample16(16200*a+1200*w*env(t,255));
            }
            if(i<1312)send[i]=sample16(10800*(sinf(p*320.f)+.37f*sinf(p*649.f))*env(t,71));
            if(i<3750){
                float a=sinf(p*905.f)+.29f*sinf(p*1362.f)+.17f*sinf(p*1813.f);
                beacon[i]=sample16(10800*a*env(t,15)*fminf(1,t*86)*fminf(1,(3750-i)/300.f));
            }
            if(i<4200){
                float wave=sinf(p*(152.f-95*t))+.34f*sinf(p*312.f)+.81f*brown;
                engine[i]=sample16(3600*wave*env(t,13)*fminf(1,t*44)*fminf(1,(4200-i)/280.f));
            }
            if(i<4224){
                float a=env(t,14)+.51f*env(t-.049f,28)+.32f*env(t-.115f,35);
                crash[i]=sample16(12900*(.45f*sinf(p*113)+.36f*sinf(p*168)+brown+.17f*(w-prev))*a*fminf(1,(4224-i)/350.f));
            }
            bell[i]=sample16(9400*(sinf(p*600.f)+.27f*sinf(p*1198.f)+.1f*sinf(p*1505.f))*env(t,9)*fminf(1,t*65)*fminf(1,(6300-i)/400.f));
            if(i<1950)land[i]=sample16(9100*(sinf(p*232)+.32f*sinf(p*353))*env(t,45));
            prev=w;
        }
    }
    Clip sample(Note n)const{
        auto clip=[&](const int16_t* data,int count,int base){
            return Clip{data,count,bound(n.pitch*16000/base,7400,47000),n.channel};
        };
        switch(n.kind){
            case Echo:return clip(ping,1700,650);
            case Sender:return clip(send,1312,320);
            case Buoy:return clip(beacon,3750,905);
            case Motor:return clip(engine,4200,152);
            case Impact:return clip(crash,4224,140);
            case Bell:return clip(bell,6300,600);
            default:return clip(land,1950,232);
        }
    }
};
} // namespace sonar
