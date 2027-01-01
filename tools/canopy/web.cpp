#include "App.h"
static canopy::App game;
static canopy::Data staging;
static bool restored;
extern "C" {
void* memset(void *d,int ch,size_t n){auto p=(volatile uint8_t*)d;for(size_t i=0;i<n;++i)p[i]=ch;return d;}
void* memcpy(void *d,const void*s,size_t n){auto p=(volatile uint8_t*)d;auto q=(const uint8_t*)s;for(size_t i=0;i<n;++i)p[i]=q[i];return d;}
void* memmove(void*d,const void*s,size_t n){if(d<s)return memcpy(d,s,n);auto p=(volatile uint8_t*)d;auto q=(const uint8_t*)s;while(n){--n;p[n]=q[n];}return d;}
int bytes(){return sizeof staging;}
canopy::Data* address(){return &staging;}
int restore(){restored=canopy::choose(game.d,staging,restored);return restored;}
void start(uint32_t seed){game.begin(seed,restored);}
void key(int k){game.key(k);}
int tick(int hold){game.tick(hold!=0);int s=game.g.voice;game.g.voice=0;return s;}
uint16_t* render(){game.draw();return game.pix;}
int screen(){return game.page;}
int wide(){return game.d.wide;}
int light(){return game.d.light;}
int volume(){return game.d.sound;}
int balance(){return int(game.d.balance&0x7fffffffu);}
int stock(){return game.d.stock;}
int crew(){return game.d.level[canopy::CREW];}
int getRow(){return game.row;}
int getSlot(int force){
 if(!game.dirty||(!force&&game.delaySave))return -1;
 staging=game.snapshot();return staging.good()?int(staging.seq&1):-2;
}
void confirm(int ok){game.saved(ok?4:0);}
}
