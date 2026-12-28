#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
namespace LS {
static constexpr uint32_t MAGIC=0x4c533237;
static constexpr int CASES=8,SCENES=10,CLUES=30;
struct Save {
 uint32_t magic,seen;
 uint16_t attempts;
 int8_t names[CASES],fates[CASES],culprit;
 uint8_t scene,invert,solved,lang;
};
static constexpr int8_t correctNames[CASES]={0,5,2,4,3,6,1,7};
static constexpr int8_t correctFates[CASES]={2,4,6,1,7,5,3,0};
static constexpr int8_t correctCulprit=7;
inline void reset(Save &s){memset(&s,0,sizeof(s));s.magic=MAGIC;for(int i=0;i<CASES;i++)s.names[i]=s.fates[i]=-1;s.culprit=-1;}
inline bool valid(const Save &s){if(s.magic!=MAGIC||s.scene>=SCENES||s.culprit<-1||s.culprit>7||s.invert>1||s.solved>1||s.lang>1||(s.seen>>CLUES))return false;for(int i=0;i<CASES;i++)if(s.names[i]<-1||s.names[i]>7||s.fates[i]<-1||s.fates[i]>7)return false;return true;}
inline int cyc(int v,int d,int n){return (v+d+n)%n;}
inline int8_t choice(int v,int d){return int8_t(cyc(v+1,d,9)-1);}
inline bool seen(const Save &s,int scene,int clue){return (s.seen>>(scene*3+clue))&1U;}
inline bool mark(Save &s,int scene,int clue){uint32_t m=1UL<<(scene*3+clue);bool fresh=!(s.seen&m);s.seen|=m;return fresh;}
inline int clueCount(const Save &s){uint32_t b=s.seen;int c=0;while(b){b&=b-1;c++;}return c;}
inline int filled(const Save &s){int count=0;for(int i=0;i<CASES;i++)if(s.names[i]>=0&&s.fates[i]>=0)count++;return count;}
inline int score(const Save &s){
 if(filled(s)!=CASES||s.culprit<0)return -1;
 unsigned mask=0;for(int i=0;i<CASES;i++){unsigned b=1U<<s.names[i];if(mask&b)return -2;mask|=b;}
 int count=0;for(int i=0;i<CASES;i++)if(s.names[i]==correctNames[i]&&s.fates[i]==correctFates[i])count++;
 return count+(s.culprit==correctCulprit);
}
}
