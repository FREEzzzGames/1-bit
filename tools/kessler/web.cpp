#include "App.h"
static ks::App app;
extern "C" {
void* memset(void *d,int ch,size_t n){auto p=(volatile uint8_t*)d;for(size_t i=0;i<n;i++)p[i]=ch;return d;}
void* memcpy(void *d,const void*s,size_t n){auto p=(volatile uint8_t*)d;auto q=(const uint8_t*)s;for(size_t i=0;i<n;i++)p[i]=q[i];return d;}
void* memmove(void*d,const void*s,size_t n){if(d<s)return memcpy(d,s,n);auto p=(volatile uint8_t*)d;auto q=(const uint8_t*)s;while(n){--n;p[n]=q[n];}return d;}
void start(uint32_t s){app.seed=s;app.begin();}
void key(int k){app.key(k);}
int tick(){app.tick();int sound=app.g.snd;app.g.snd=0;return sound;}
uint16_t* draw(){app.draw();return app.pix;}
int page(){return app.page;}
int volume(){return app.data.volume;}
int brightness(){return app.data.bright;}
int size(){return sizeof(ks::Save);}
ks::Save* save(){if(!app.dirty||app.saveIn)return nullptr;app.dirty=false;app.data.seq++;app.data.hash=app.data.sum();return &app.data;}
static ks::Save buffer;
ks::Save* address(){return &buffer;}
int load(){if(!buffer.good())return 0;app.data=buffer;app.begin();return 1;}
}
