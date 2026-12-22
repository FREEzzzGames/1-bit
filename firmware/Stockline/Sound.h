#pragma once
#include "Common.h"

namespace stock {
// Persistent mono PCM, prepared once. Playback reads immutable samples on the
// speaker task. Pitch is changed by the sample rate, without a file or SD card.
struct SoundBank {
    int16_t bell[4200],tick[630],glass[1872],spring[3600];
    struct Clip {const int16_t* data;int count,rate,channel;};
    // Queue two blocks at most. Rotate three buffers so DMA never reads
    // the block being filled. The crankshaft phase survives gear shifts.
    static constexpr int block=640;
    int16_t blocks[3][block],wave[256];
    int current=0;
    float phase=0,frequency=44,amp=0;
    Rng audioRng;
    const int16_t* engine(float rpm,float gas,float skid){
        current=(current+1)%3;
        float inc=(rpm/60.f-frequency)/block;
        for(int i=0;i<block;++i){
            frequency+=inc;
            phase+=frequency*(256.f/16000.f);
            if(phase>=256)phase-=256;
            amp+=(.40f+gas*.55f-amp)*.009f;
            blocks[current][i]=int16_t(wave[int(phase)]*amp+audioRng.noise()*(100+skid*3800));
        }
        return blocks[current];
    }
    void prepare(){
        for(int i=0;i<256;i++){
            float a=tau*i/256;
            wave[i]=int16_t(2900*sinf(a)+3150*sinf(2*a)+3700*sinf(4*a+.24f*sinf(a))
                          +1700*sinf(6*a)+950*sinf(8*a)+630*sinf(12*a));
        }
        Rng gen;
        for(int i=0;i<4200;i++){
            float t=i/16000.f,p=t*tau*440;
            float wave=sinf(p)+.37f*expf(-19*t)*sinf(2.003f*p)+.14f*sinf(3.008f*p);
            bell[i]=int16_t(15500*wave*expf(-18*t)*fminf(1,i*.08f)*(1.f-i/4200.f));
            if(i<630)tick[i]=int16_t(16100*(sinf(p*2.35f)+.52f*gen.noise())*expf(-153*t));
            if(i<1872)glass[i]=int16_t(12300*(gen.noise()+.47f*sinf(p*4.1f)+.47f*sinf(p*6.2f))*expf(-41*t));
            if(i<3600)spring[i]=int16_t(16800*sinf(p*.8f+7*sinf(78*t))*expf(-17*t)*(1.f-i/3600.f));
        }
    }
    Clip sample(Note n)const{
        int rate=bound(n.pitch*16000/440,7000,46000);
        if(n.kind==Click)return {tick,630,rate,n.channel};
        if(n.kind==Shard)return {glass,1872,rate,n.channel};
        if(n.kind==Boing)return {spring,3600,rate,n.channel};
        return {bell,4200,rate,n.channel};
    }
};
} // namespace stock
