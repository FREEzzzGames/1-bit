#include "App.h"
#include "Sound.h"
using namespace air;
extern "C" {
void* memset(void* dst,int c,size_t n){auto d=(B*)dst;for(size_t i=0;i<n;++i)d[i]=B(c);return dst;}
void* memcpy(void* dst,const void* src,size_t n){auto d=(B*)dst;auto s=(const B*)src;for(size_t i=0;i<n;++i)d[i]=s[i];return dst;}
void* memmove(void* dst,const void* src,size_t n){
 if(dst<src)return memcpy(dst,src,n);
 auto d=(B*)dst;auto s=(const B*)src;while(n){--n;d[n]=s[n];}return dst;
}
static Game game;
static Audio audio;
static int16_t pcm[800];
static Log profile;
U key(int x){return Input::mask(x);}
void step(U down,U tap){game.tick({down,tap});}
int screen(){return game.page;}
int volume(){return game.log.volume;}
int task(){return game.log.mission;}
int mode(){return game.f.acro;}
int camera(){return game.log.cam;}
int planesel(){return game.log.plane;}
int result(){return game.f.win;}
int frames(){return game.f.frames;}
C* draw(){game.draw();return game.pix;}
int16_t* sound(){audio.generate(game,game.sound,pcm,800);game.sound=0;return pcm;}
Log* slot(){return &profile;}
int bytes(){return int(sizeof(Log));}
int restore(){if(!profile.good())return 0;game.log=profile;return 1;}
int persist(int force){
 if(!game.dirty||(!force&&game.saveIn))return 0;
 ++game.log.seq;game.log.checksum=game.log.sum();profile=game.log;game.dirty=false;return 1;
}
}
