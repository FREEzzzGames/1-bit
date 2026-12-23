#pragma once
#include "Teams.h"
namespace trio {
enum Voice {Harp,Low,Pad,Drum,Chime,Fault,Pip,Slide,Crowd};
struct Note {Voice kind;int pitch,channel;};
struct Bus {
    bool cut=false;
    int nNotes=0;
    Note notes[8];
    void clear(){cut=true;nNotes=0;}
    void emit(Voice kind,int freq,int ch){
        for(int i=0;i<nNotes;++i)if(notes[i].channel==ch){notes[i]={kind,freq,ch};return;}
        if(nNotes<8)notes[nNotes++]={kind,freq,ch};
    }
};
struct SoundBank {
    int16_t harp[4500],lowNote[5400],stringNote[6600],drum[1650],bell[6300],fault[3950],pip[950],paper[1420],stands[8500];
    struct Clip {const int16_t* data;int count,rate,channel;};
    static int16_t wave(float val,int left){
        return int16_t(bound(val,-20000.f,20000.f)*fminf(1,left/200.f));
    }
    void prepare(){
        Rng rng;float amb=0;
        for(int i=0;i<8500;i++){float u=i/8500.f;amb=.75f*amb+.25f*rng.noise();
            stands[i]=wave((amb*13600+sinf(1950*u)*1210+sinf(2170*u)*870)*sinf(u*3.14159f),8500-i);
        }
        for(int i=0;i<6600;i++){
            float t=i/16000.f,x=t*tau,attack=fminf(1.f,t*280),u=rng.noise();
            if(i<4500)harp[i]=wave(4000*attack*(sinf(x*440)+.32f*sinf(x*882)+.13f*sinf(x*1322))*expf(-t*14),4500-i);
            if(i<5400)lowNote[i]=wave(4400*fminf(1.f,t*113)*(sinf(x*147)+.54f*sinf(x*294)+.17f*sinf(x*442))*expf(-t*8),5400-i);
            if(i<6600)stringNote[i]=wave(1450*fminf(1.f,t*17)*(sinf(x*294)+.77f*sinf(x*295.9f)+.38f*sinf(x*588))*expf(-t*4),6600-i);
            if(i<1650)drum[i]=wave(4700*attack*(sinf(x*(198-790*t))+.23f*u)*expf(-t*35),1650-i);
            if(i<6300)bell[i]=wave(7950*attack*(sinf(x*600)+.39f*sinf(x*1204)+.16f*sinf(x*1507))*expf(-t*11),6300-i);
            if(i<3950)fault[i]=wave(6000*attack*(sinf(x*(278-170*t))+.52f*sinf(x*(295-150*t))+.26f*sinf(x*412))*expf(-t*7),3950-i);
            if(i<1420)paper[i]=wave((u*4500+1200*sinf(x*(3000-23000*t)))*sinf(t*35)*expf(-t*15),1420-i);
            if(i<950)pip[i]=wave(7100*attack*(sinf(x*730)+.22f*sinf(x*1460))*expf(-t*67),950-i);
        }
    }
    Clip sample(Note n)const{
        auto play=[&](const int16_t* data,int size,int base){
            return Clip{data,size,bound(n.pitch*16000/base,7400,47000),n.channel};
        };
        switch(n.kind){
            case Harp:return play(harp,4500,440);
            case Low:return play(lowNote,5400,147);
            case Pad:return play(stringNote,6600,294);
            case Drum:return play(drum,1650,160);
            case Chime:return play(bell,6300,600);
            case Crowd:return play(stands,8500,600);
            case Slide:return play(paper,1420,800);
            case Fault:return play(fault,3950,278);
            default:return play(pip,950,730);
        }
    }
};
struct Tune {
    int beat=0,ticks=0,style=-1;
    void silence(Bus& b){b.clear();style=-1;}
    void update(Bus& b,const Settings& s,int game,bool active){
        int track=s.get(Soundtrack);
        if(!s.get(Volume)||!track){style=-1;return;}
        if(track!=style){style=track;ticks=beat=0;}
        if(ticks>0){--ticks;return;}
        static constexpr int tune[3][32]={
          {0,7,12,7,3,7,10,-1, 5,0,7,12,10,7,5,-1, 3,7,12,7,5,9,12,-1, 10,7,3,2,0,-1,7,-1},
          {0,-1,7,0,3,-1,10,7, 5,12,-1,9,7,-1,5,0, 0,-1,7,12,10,5,3,-1, 9,5,9,7,3,-1,0,-1},
          {7,-1,10,9,-1,5,3,-1, 2,-1,5,7,8,-1,7,-1, 0,-1,3,7,-1,10,9,7, 5,-1,9,12,10,-1,7,-1}
        };
        static constexpr int roots[3][4]={{0,-5,-2,-7},{0,-5,-2,-4},{0,-2,-5,-7}};
        static constexpr int hz[]={147,156,165,175,185,196,208,220,233,247,262,277,294,311,330,349,370,392,415,440,466,494,523,554,587};
        int m=beat/8,v=beat%8,k=track-1;
        int value=tune[k][(beat+game/3*8)%32];
        int root=roots[k][(m+game/3)%4];
        if(value>=0)b.emit(Harp,hz[12+value]*(12+game%3)/14,beat&1);
        if(v==0||v==4||v==7)b.emit(Low,hz[12+root]/2,2);
        if(v==0||v==3)b.emit(Pad,hz[12+root+(v==0?0:7)],3);
        if(track!=3&&v%2==0)b.emit(Drum,v%4?212:135,4);
        beat=(beat+1)%32;ticks=(track==1?10:track==2?8:15)+(active?0:3);
    }
};
} // namespace trio
