#pragma once
#include "Base.h"
#include "Speech.h"
namespace rift {
enum Voice {Bass,Drum,Metal,Pad,Clap,Punch,Crash,Swish,Shock,Bell,Say};
struct Note {Voice kind;int pitch,channel;};
struct Bus{
    bool cut=false;
    int nNotes=0;
    Note notes[8];
    void clear(){cut=true;nNotes=0;}
    void emit(Voice kind,int freq,int ch){
        for(int i=0;i<nNotes;++i)if(notes[i].channel==ch){notes[i]={kind,freq,ch};return;}
        if(nNotes<8)notes[nNotes++]={kind,freq,ch};
    }
};
struct SoundBank{
    int16_t bass[3600],kick[2100],metal[2900],pad[5900],clap[1750],thud[2350],heavy[4100],swish[1580],zap[3400],chime[3800];
    mutable int16_t lines[2][10900];
    mutable int slot=0;
    struct Clip {const int16_t* data;int count,rate,channel;};
    static int16_t wave(float val,int left){
        return int16_t(bound(val,-20000.f,20000.f)*fminf(1,left/150.f));
    }
    void prepare(){
        Rng rng;float n=0;
        for(int i=0;i<5900;i++){
            float t=i/16000.f,x=t*tau,u=rng.noise(),a=fminf(1.f,t*700);
            n=.84f*n+.16f*u;
            if(i<3600)bass[i]=wave(a*3400*(sinf(110*x)+.47f*sinf(220*x)+.31f*sinf(330*x))*expf(-9*t),3600-i);
            if(i<2100)kick[i]=wave(a*6200*(sinf(x*(145-510*t))+u*.16f)*expf(-23*t),2100-i);
            if(i<2900)metal[i]=wave(a*2100*bound(2.4f*(sinf(x*220)+sinf(x*329.5f)+.52f*sinf(x*439)),-1.f,1.f)*expf(-10*t),2900-i);
            pad[i]=wave(1200*fminf(1,t*21)*(sinf(x*220)+.79f*sinf(x*221.5f)+.6f*sinf(x*329.8f))*expf(-t*4),5900-i);
            if(i<1750)clap[i]=wave(4300*(.4f*sinf(x*200)+u*.85f)*expf(-34*t),1750-i);
            if(i<2350)thud[i]=wave(a*(9700*sinf(x*(210-740*t))*expf(-36*t)+u*13500*expf(-91*t)+n*11300*expf(-19*t)),2350-i);
            if(i<4100)heavy[i]=wave(a*(12000*sinf(x*(130-240*t))*expf(-18*t)+u*15300*expf(-58*t)+n*14600*expf(-11*t)),4100-i);
            if(i<1580)swish[i]=wave((n*10500+u*1500+sinf(x*(980-4570*t))*1200)*sinf(t*31),1580-i);
            if(i<3400)zap[i]=wave(a*(5300*sinf(x*(860-1820*t)+2*sinf(85*x))+u*3400)*expf(-6*t),3400-i);
            if(i<3800)chime[i]=wave(a*(6500*sinf(550*x)+3900*sinf(1215*x)+u*1800)*expf(-17*t),3800-i);
        }
    }
    static int code(char a){
        if(a>='A'&&a<='Z')return a-'A';
        if(a>='a'&&a<='z')return a-'a'+26;
        if(a>='0'&&a<='9')return a-'0'+52;
        return a=='+'?62:63;
    }
    Clip voice(int id)const{
        auto& p=speech[bound(id,0,11)];int count=0,last=0,delta=64;
        static constexpr int adjustment[]={210,220,236,255,300,370,480,610};
        slot^=1;int16_t* out=lines[slot];int bits=0;uint32_t acc=0;
        for(auto ptr=p.code;count<p.samples&&*ptr&&*ptr!='=';ptr++){
            acc=(acc<<6)|uint32_t(code(*ptr));bits+=6;
            if(bits<8)continue;
            bits-=8;int v=(acc>>bits)&255;
            for(int j=0;j<2&&count<p.samples;j++,v>>=4){
                int k=v&7;last=bound(last+((v&8)?-1:1)*((2*k+1)*delta/2),-24000,24000);
                out[count++]=last;delta=bound(delta*adjustment[k]>>8,12,4600);
            }
        }
        return {out,count,8500,7};
    }
    Clip sample(Note n)const{
        auto clip=[&](const int16_t* p,int size,int base){
            return Clip{p,size,bound(n.pitch*16000/base,7400,42000),n.channel};};
        switch(n.kind){
          case Bass:return clip(bass,3600,110);
          case Drum:return clip(kick,2100,140);
          case Metal:return clip(metal,2900,220);
          case Pad:return clip(pad,5900,220);
          case Clap:return clip(clap,1750,200);
          case Punch:return clip(thud,2350,190);
          case Crash:return clip(heavy,4100,135);
          case Swish:return clip(swish,1580,900);
          case Shock:return clip(zap,3400,640);
          case Say:return voice(n.pitch);
          default:return clip(chime,3800,550);
        }
    }
};
struct Score {
    int beat=0,timer=0;
    void update(Bus& b,const Settings& s,int arena,bool fight){
        int k=s.get(Music)-1;if(k<0||!s.get(Volume))return;
        if(timer>0){--timer;return;}
        const int notes[]={82,87,92,98,104,110,117,123,131,139,147,156,165,175,185,196,208,220,233,247,262,277,294,311,330,349,370,392,415,440,466,494};
        const int chord[3][4]={{0,3,7,5},{0,1,5,3},{0,5,3,8}};
        const int tune[3][16]={{0,0,7,-1,0,12,10,7,0,0,5,0,8,-1,7,3},{0,-1,0,0,1,3,-1,7,0,0,0,10,7,5,1,0},{0,7,12,7,10,-1,3,-1,0,12,8,7,3,7,0,-1}};
        int n=beat%16,r=chord[k][beat/8]+arena%3;
        if(n%2==0||n==7||n==13)b.emit(Bass,notes[r+(n==7?7:0)],0);
        if(n%4==0||n==10||n==15)b.emit(Drum,120+10*k,1);
        if(n%4==2)b.emit(Clap,n==6?215:160,1);
        if(n%8==0)b.emit(Pad,notes[r+12],2);
        if(tune[k][n]>=0)b.emit(Metal,notes[r+tune[k][n]+(n%2?7:5)],3);
        beat=(beat+1)%32;timer=(k==2?15:k==1?10:12)+(fight?0:3);
    }
};
} // namespace rift
