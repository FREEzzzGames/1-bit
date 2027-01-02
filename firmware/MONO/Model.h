#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>
#include <initializer_list>
#include <sys/stat.h>
#include <dirent.h>

namespace mono {
constexpr int Hz=44100, Block=384, Voices=6, Tracks=16, Slots=128, Patterns=8, Steps=64, Scenes=16;
constexpr char Keys[]="wertyuioasdfghjk";
constexpr const char* bankName[]={"TR-808","ACOUSTIC","PERC","BASS","SYNTH","KEYS","STRINGS","FX / LOOP"};
constexpr const char* kitName[]={"KICK","SNAR","CLAP","CH","OH","RIM","TOML","TOMM","TOMH","CONL","CONM","CONH","COW","MARA","CLAV","CYM"};
constexpr const char* fxName[]={"FILTER","DELAY","CRUSH","DRIVE","LIMIT"};
constexpr const char* editName[]={"START","END","PITCH","REVERSE","GATE","LOOP","ATTACK","DECAY","SUSTAIN","RELEASE","CHOP","ZOOM","GAIN"};
constexpr const char* setting[]={"BPM","SWING","QUANTIZE","VELOCITY","NOTE REPEAT","VOLUME","BACKLIGHT","PALETTE","METRONOME","VOICES"};
constexpr const char* paletteName[]={"PRISM","EMBER","GLACIER","ACID"};
enum Page : uint8_t {Pads,Sample,Seq,Mix,Fx,Song,Browse,Record,Project,Setup};
enum Mods {Shift=1,Fn=2,Alt=4,Ctrl=8,Opt=16,Mute=32,Solo=64,Repeat=128};
enum { KBack=8, KTab=9, KReturn=13 };
inline int bound(int x,int a,int b){return x<a?a:x>b?b:x;}
inline int wrap(int x,int count){return (x%count+count)%count;}
template<size_t N> inline void copy(char (&dst)[N],const char*src){
 size_t len=strnlen(src,N-1);memmove(dst,src,len);dst[len]=0;
}
inline uint32_t hashBytes(const void* ptr,size_t n){
 const uint8_t* b=(const uint8_t*)ptr;uint32_t h=2166136261u;
 for(size_t i=0;i<n;++i)h=(h^b[i])*16777619u;
 return h;
}
inline int peak16(int x){return bound(abs(x)>>7,0,255);}
inline bool safeName(const char* s){
 return *s && *s!='/' && !strstr(s,"..") && !strchr(s,'\\') && !strchr(s,':');
}
struct Pad {
 char file[96]{},label[9]{};
 uint32_t frames=0,lo=0,hi=0,loopA=0,loopB=0;
 int32_t peaks=-1;
 uint16_t gain=192,attack=0,decay=120,release=80;
 int8_t pitch=0;
 uint8_t sustain=100,reverse=0,gate=0,loop=0,choke=0,internal=0;
 bool filled()const{return hi>lo && hi<=frames;}
};
struct Note {uint8_t pad=0,vel=0,shift=0,gate=1;};
struct Pattern {
 Note notes[Steps][Tracks]{};
 uint8_t motion[Steps][5]{}; // 0 holds the previous value, 1..101 = parameter + 1
 uint8_t bars=1;
};
struct Track {uint8_t level=85,mute=0,solo=0;};
struct Scene {uint8_t pattern=0,reps=1;};
struct Session {
 Pad pads[Slots];
 Pattern pat[Patterns];
 Track mixer[Tracks];
 Scene song[Scenes];
 uint8_t songLen=0,fx[5]={100,0,0,0,96},bpm=120,swing=50,quant=1,velocity=112,rate=1;
 uint8_t volume=170,light=175,theme=0,metro=0,poly=6;
 bool valid()const{
  if(songLen>Scenes||bpm<40||bpm>240||swing<50||swing>75||quant>3||!velocity||velocity>127||rate>2||theme>3||!poly||poly>Voices||light<20||metro>1)return false;
  for(auto f:fx)if(f>100)return false;
  for(auto &s:song)if(s.pattern>=Patterns||s.reps<1||s.reps>16)return false;
  for(auto &t:mixer)if(t.level>120||t.mute>1||t.solo>1)return false;
  for(auto &p:pads){
   if(p.file[95]||p.label[8]||p.hi>p.frames||p.lo>p.hi||p.frames>0x3fffffffu||p.internal>16||p.pitch<-24||p.pitch>24||p.gain>512||p.sustain>100||p.attack>5000||p.release>5000||p.decay>5000)return false;
   if(p.file[0]&&!safeName(p.file))return false;
   if(p.frames&&!p.internal&&!p.file[0])return false;
  }
  for(auto &p:pat){
   if(p.bars<1||p.bars>4)return false;
   for(auto &row:p.notes)for(auto &n:row)if(n.pad>=Slots||n.vel>127||n.gate>64)return false;
   for(auto &row:p.motion)for(auto v:row)if(v>101)return false;
  }
  return true;
 }
};
struct Input { int key=0,mods=0,tilt=0;uint32_t now=0; };
struct Entry{char name[96]{};bool dir=false;};
struct View {
 Page page=Pads;
 uint8_t bank=0,pad=0,pat=0,bar=0,bars=1,step=0,track=0,cursor=0,field=0,bpm=120,theme=0;
 uint8_t vol=0,light=0,scene=0,songLen=0,rep=0,scenePos=0,activePat=0,playBar=0,master=0;
 uint8_t meter[16]{},hit[16]{},env[16]{},on[16]{},level[16]{},flags[16]{},fx[5]{},motion[5]{};
 uint16_t grid[16]{},autoSteps=0,patternBeats[8]{};
 char names[16][9]{},value[20]{},notice[42]{},path[96]{},option[10][13]{},filename[64]{};
 Entry list[6]{};
 uint8_t nlist=0,row=0,gain=0,threshold=0,nscope=0;
 int8_t wave[240]{},scope[120]{};
 uint32_t pos=0,begin=0,end=0,frames=0,recorded=0,viewA=0,viewB=0;
 int32_t index=0,slot=1,loaded=0,files=0;
 Scene song[Scenes]{};
 uint8_t lengths[Patterns]{};
 bool running=false,armed=false,sd=false,repeat=false,levels=false,solo=false,metro=false;
 bool looping=false,reverse=false,gate=false,mic=false,waiting=false,bouncing=false,songMode=false,renderSong=false;
 bool ready=false,exists=false,confirm=false,imu=false,cut=false,clip=false,underrun=false;
};
}

