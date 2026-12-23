#pragma once
#include "Common.h"
namespace summit {
enum Voice {Harp,Low,String,Drum,Chime,Fault,Pip};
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
    int16_t harp[4500],lowNote[5400],stringNote[6600],drum[1650],bell[6300],fault[3950],pip[950];
    struct Clip {const int16_t* data;int count,rate,channel;};
    static int16_t wave(float val,int left){
        return int16_t(bound(val,-20000.f,20000.f)*fminf(1,left/200.f));
    }
    void prepare(){
        Rng rng;
        for(int i=0;i<6600;i++){
            float t=i/16000.f,x=t*tau,attack=fminf(1.f,t*280),u=rng.noise();
            if(i<4500)harp[i]=wave(4000*attack*(sinf(x*440)+.32f*sinf(x*882)+.13f*sinf(x*1322))*expf(-t*14),4500-i);
            if(i<5400)lowNote[i]=wave(4400*fminf(1.f,t*113)*(sinf(x*147)+.54f*sinf(x*294)+.17f*sinf(x*442))*expf(-t*8),5400-i);
            if(i<6600)stringNote[i]=wave(1450*fminf(1.f,t*17)*(sinf(x*294)+.77f*sinf(x*295.9f)+.38f*sinf(x*588))*expf(-t*4),6600-i);
            if(i<1650)drum[i]=wave(4700*attack*(sinf(x*(198-790*t))+.23f*u)*expf(-t*35),1650-i);
            if(i<6300)bell[i]=wave(7950*attack*(sinf(x*600)+.39f*sinf(x*1204)+.16f*sinf(x*1507))*expf(-t*11),6300-i);
            if(i<3950)fault[i]=wave(6000*attack*(sinf(x*(278-170*t))+.52f*sinf(x*(295-150*t))+.26f*sinf(x*412))*expf(-t*7),3950-i);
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
            case String:return play(stringNote,6600,294);
            case Drum:return play(drum,1650,160);
            case Chime:return play(bell,6300,600);
            case Fault:return play(fault,3950,278);
            default:return play(pip,950,730);
        }
    }
};
enum Cue {Off,Intro,Commit,Good,Bad,Gold,Less,Crowd,PhoneRing,Collected};
struct Score {
    int pulse=0,beat=0,song=-1,phase=-1,fxTick=0;
    Cue cue=Off;
    void silence(Bus& b){b.clear();cue=Off;song=-1;}
    void start(Cue c,Bus& b){cue=c;fxTick=0;if(c==Commit||c==Gold||c==Bad)b.clear();}
    void ding(Bus& b,int pitch,int ch=5){b.emit(Chime,pitch,ch);}
    void effect(Bus& b){
        int u=fxTick++;
        switch(cue){
            case Intro:if(u==0||u==7||u==14||u==22){constexpr int n[]={392,523,659,784};ding(b,n[u/7],5+u/7%3);}break;
            case Commit:if(u%13==0&&u<=39)b.emit(Drum,128+u,5);if(u==0)ding(b,330,6);break;
            case Good:if(u==0)ding(b,523);if(u==7)ding(b,659,6);if(u==15)ding(b,932,7);if(u==22)ding(b,1047);break;
            case Bad:if(u==0||u==13||u==28)b.emit(Fault,u==0?349:u==13?294:196,u%2+5);break;
            case Gold:{
                constexpr int notes[]={392,494,587,784,740,880,988,1175,0,784,988,1175,1568};
                if(u%8==0&&u<104&&notes[u/8])ding(b,notes[u/8],5+u/8%3);
                if(u==28||u==92)b.emit(Low,196,2);
                break;
            }
            case Less:if(!u||u==6||u==12)b.emit(Pip,1200-u*55,6);break;
            case Crowd:if(u<36&&u%4==0)b.emit(Pip,470+u*21,5+u%3);break;
            case PhoneRing:if(u==0||u==10||u==27||u==37){ding(b,440,5);ding(b,552,6);}break;
            case Collected:if(u==0||u==8||u==16)ding(b,520+u*28,5+u/8);break;
            default:break;
        }
        if(u>108)cue=Off;
    }
    void update(Bus& bus,const Settings& s,Page page,int tension){
        if(!s.get(Vol)||page==Paused){if(song!=-1||cue!=Off)silence(bus);return;}
        if(s.get(Fx)&&cue!=Off)effect(bus);
        else if(!s.get(Fx))cue=Off;
        int track=s.get(Music);
        if(!track||page==Pending||page==Phone||page==Poll||(page==Results&&fxTick<85&&cue==Gold)){song=-1;return;}
        if(song!=track||phase!=tension){song=track;pulse=0;beat=0;phase=tension;}
        if(pulse>0){--pulse;return;}
        // Three original 32-step melodic phrases plus a bass and harmony line.
        constexpr int melody[3][32]={
          {0,-1,4,7,9,7,4,-1, 2,5,-1,9,7,-1,5,4, 0,2,4,7,11,9,7,4, 5,-1,2,-1,4,2,-1,-1},
          {0,7,-1,3,7,-1,10,7, 0,-1,3,5,7,10,-1,7, 3,7,12,-1,10,7,5,-1, 2,7,-1,5,3,-1,2,7},
          {4,-1,-1,7,9,-1,12,-1, 11,7,-1,4,-1,2,0,-1, 5,-1,9,12,-1,9,7,-1, 4,2,-1,-1,7,4,2,-1}};
        constexpr int bass[3][4]={{0,-3,-5,-7},{0,-4,-2,-5},{-5,0,-3,-7}};
        constexpr int pitches[]={147,156,165,175,185,196,208,220,233,247,262,277,294,311,330,349,370,392,415,440,466,494,523,554,587};
        int measure=beat/8,part=beat%8,songIndex=song-1;
        int root=bass[songIndex][measure],n=melody[songIndex][beat];
        if(tension>=1){
            if(part%2==0)n=(part==4?7:part==2?3:0);
            else if(tension==1)n=-1;
            else n=part==7?10:7;
            root=measure==2?-4:measure==3?-5:0;
        }
        if(n>=0)bus.emit(Harp,pitches[12+n],beat&1);
        if(part==0||part==4)bus.emit(Low,pitches[12+root]/2,2);
        if(part==0||part==5)bus.emit(String,pitches[12+root+(part==0?0:7)],3);
        if(tension>=2||((track==2||tension)&&part%2==0))bus.emit(Drum,part%4?193:142,4);
        beat=(beat+1)%32;pulse=(tension==2?10:tension==1?14:track==2?12:track==3?19:16)-1;
    }
};
} // namespace summit
