#pragma once
#include "../firmware/BlindSonar/Sound.h"
#include <cassert>
#include <cmath>

namespace sonar {
// Host-only mono reference mixer. Takes the exact firmware clips and rates.
// Silent frames and sample offsets can be advanced without resampling the block.
struct Monitor {
    static constexpr int fs=24000,n=fs/60;
    struct Playing {SoundBank::Clip c{};double pos=0;};
    Playing channels[8];
    SoundBank bank;
    Monitor(){bank.prepare();}
    static float at(const SoundBank::Clip& c,double p){
        int k=int(p);if(k+1>=c.count)return 0;
        float frac=float(p-k);return c.data[k]*(1-frac)+c.data[k+1]*frac;
    }
    void render(Bus& s,int16_t* out){
        if(s.cut){for(auto& v:channels)v=Playing{};s.cut=false;}
        for(int i=0;i<s.nNotes;++i){
            auto clip=bank.sample(s.notes[i]);assert(clip.rate>0&&clip.channel>=0&&clip.channel<8);
            channels[clip.channel]={clip,0};
        }
        s.nNotes=0;
        if(out)memset(out,0,sizeof(int16_t)*n);
        for(auto& v:channels){
            if(v.pos>=v.c.count)continue;
            double delta=double(v.c.rate)/fs;
            if(out)for(int j=0;j<n;++j)out[j]=int16_t(bound(int(out[j]+at(v.c,v.pos+delta*j)),-32767,32767));
            v.pos+=delta*n;
        }
    }
    static double energy(const int16_t* block){
        double e=0;for(int i=0;i<n;++i)e+=double(block[i])*block[i];return sqrt(e/n);
    }
    // A matched filter on rendered audio, with no access to the game bus.
    double match(const int16_t* block,Voice kind,int hz)const{
        auto ref=bank.sample({kind,hz,0});double x=0,y=0,z=0;
        for(int j=0;j<n;++j){
            double v=at(ref,j*double(ref.rate)/fs),b=block[j];
            x+=v*b;y+=v*v;z+=b*b;
        }
        return x/sqrt((y+1)*(z+1));
    }
};
} // namespace sonar
