#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
namespace LS {
static constexpr uint32_t MAGIC=0x41425932;
static constexpr int CASES=9,SCENES=16,CLUES=48,MAX_SCORE=14;
struct Save {
 uint64_t seen;
 uint32_t magic;
 uint16_t attempts;
 int8_t names[CASES],fates[CASES],culprit,order[4];
 uint8_t scene,palette,solved,lang;
};
static constexpr int8_t correctNames[CASES]={3,0,1,2,5,7,6,4,8};
static constexpr int8_t correctFates[CASES]={2,4,1,8,0,7,5,6,3};
static constexpr int8_t correctCulprit=8;
static constexpr int8_t correctOrder[4]={2,1,3,0};
inline void reset(Save &s){memset(&s,0,sizeof(s));s.magic=MAGIC;for(int i=0;i<CASES;i++)s.names[i]=s.fates[i]=-1;for(int i=0;i<4;i++)s.order[i]=-1;s.culprit=-1;}
inline bool seen(const Save &s,int sc,int c){return sc>=0&&sc<SCENES&&c>=0&&c<3&&((s.seen>>(sc*3+c))&1ULL);}
inline int clueCount(const Save &s){uint64_t b=s.seen;int c=0;while(b){b&=b-1;c++;}return c;}
inline bool base(const Save &s){return clueCount(s)>=12&&seen(s,7,0);}
inline bool extra(const Save &s){return base(s)&&(seen(s,10,0)||seen(s,15,0));}
inline int accessibleScenes(const Save&s){return base(s)?16:8;}
inline int accessibleCases(const Save&s){return base(s)?9:6;}
inline int accessibleCrew(const Save&s){return extra(s)?9:8;}
inline bool valid(const Save &s){
 if(s.magic!=MAGIC||s.scene>=accessibleScenes(s)||s.culprit<-1||s.culprit>=CASES||s.palette>2||s.solved>1||s.lang>1||(s.seen>>CLUES))return false;
 for(int i=0;i<CASES;i++)if(s.names[i]<-1||s.names[i]>=CASES||s.fates[i]<-1||s.fates[i]>=CASES)return false;
 for(int i=0;i<4;i++)if(s.order[i]<-1||s.order[i]>3)return false;
 return true;
}
inline int cyc(int v,int d,int n){return (v+d+n)%n;}
inline int8_t choice(int v,int d,int n){return int8_t(cyc(v+1,d,n+1)-1);}
inline bool mark(Save &s,int sc,int c){if(sc<0||sc>=accessibleScenes(s)||c<0||c>=3)return false;uint64_t m=1ULL<<(sc*3+c);bool fresh=!(s.seen&m);s.seen|=m;return fresh;}
inline int filled(const Save&s){int count=0;for(int i=0;i<CASES;i++)if(s.names[i]>=0&&s.fates[i]>=0)count++;return count;}
inline int timeFilled(const Save&s){int count=0;for(auto i:s.order)if(i>=0)count++;return count;}
inline int score(const Save&s){
 if(!base(s)||!extra(s)||filled(s)!=CASES||s.culprit<0||timeFilled(s)!=4)return -1;
 unsigned mask=0;for(int i=0;i<CASES;i++){unsigned b=1U<<s.names[i];if(mask&b)return -2;mask|=b;}
 mask=0;for(auto a:s.order){unsigned b=1U<<a;if(mask&b)return -3;mask|=b;}
 int count=0;for(int i=0;i<CASES;i++)if(s.names[i]==correctNames[i]&&s.fates[i]==correctFates[i])count++;
 for(int i=0;i<4;i++)if(s.order[i]==correctOrder[i])count++;
 return count+(s.culprit==correctCulprit);
}
}
