#pragma once
#include "Common.h"
namespace room {
using Card=uint8_t;
using Grade=uint32_t;
constexpr Card joker=52,backCard=53;
constexpr const char* ranks[]={"","","2","3","4","5","6","7","8","9","10","J","Q","K","A"};
inline int rankOf(Card c){return c==joker?14:c%13+2;}
inline int suitOf(Card c){return c/13;}
inline int aceLow(Card c){return rankOf(c)==14?1:rankOf(c);}
inline int points21(Card c){return low(10,aceLow(c));}
struct Cards {
    Card c[22]={};
    uint8_t n=0;
    void add(Card a){if(n<22)c[n++]=a;}
    int black(bool* soft=nullptr)const{
        int v=0;bool ace=false;
        for(int i=0;i<n;++i){v+=points21(c[i]);ace|=rankOf(c[i])==14;}
        bool lift=v<=11&&ace;
        if(soft)*soft=lift;
        return v+(lift?10:0);
    }
    int banco()const{int r=0;for(int i=0;i<n;++i)r+=points21(c[i]);return r%10;}
};
struct Shoe {
    Card order[64]={};
    uint8_t taken=0;
    void prepare(int id,Rng& rng){
        int n=id==Pai?53:games[id].decks*52;
        Card stack[416];
        for(int k=0;k<n;++k)stack[k]=k==52&&id==Pai?joker:k%52;
        taken=0;
        // A partial Fisher-Yates shuffle. The longest possible 21-point hands
        // each have <= 21 cards, so all three hands fit in this prefix.
        for(int i=0;i<low(n,64);++i){
            int k=i+rng.pick(n-i);
            order[i]=stack[k];stack[k]=stack[i];
        }
    }
    Card take(){return order[taken++];}
};
inline Grade packed(int level,int a=0,int b=0,int c=0,int d=0,int e=0){
    return (level<<20)|(a<<16)|(b<<12)|(c<<8)|(d<<4)|e;
}
inline int category(Grade g){return g>>20;}
inline int topRank(Grade g){return (g>>16)&15;}
constexpr const char* fiveNames[]={"СТАРШАЯ","ПАРА","ДВЕ ПАРЫ","ТРОЙКА","СТРИТ","ФЛЕШ","ФУЛЛ-ХАУС","КАРЕ","СТРИТ-ФЛЕШ","РОЯЛ-ФЛЕШ","ПЯТЬ ТУЗОВ"};
constexpr const char* threeNames[]={"СТАРШАЯ","ПАРА","ФЛЕШ","СТРИТ","ТРОЙКА","СТРИТ-ФЛЕШ"};
inline Grade twoScore(Card a,Card b){
    int x=rankOf(a),y=rankOf(b);
    return x==y?packed(1,x):packed(0,high(x,y),low(x,y));
}
inline Grade threeScore(const Card* c){
    int a=rankOf(c[0]),b=rankOf(c[1]),d=rankOf(c[2]);
    if(a<b){int t=a;a=b;b=t;}
    if(b<d){int t=b;b=d;d=t;}
    if(a<b){int t=a;a=b;b=t;}
    if(a==d)return packed(4,a);
    if(a==b)return packed(1,a,d);
    if(b==d)return packed(1,b,a);
    bool flush=suitOf(c[0])==suitOf(c[1])&&suitOf(c[1])==suitOf(c[2]);
    bool wheel=a==14&&b==3&&d==2;
    if(a==d+2||wheel)return packed(flush?5:3,wheel?3:a);
    return packed(flush?2:0,a,b,d);
}
// Distinct category field followed by descending 4-bit tiebreakers.
inline Grade fiveScore(const Card* c){
    int counts[15]={},groups[6]={},singles[5]={},n=0;
    bool flush=true;
    for(int i=0;i<5;i++){
        ++counts[rankOf(c[i])];flush&=suitOf(c[i])==suitOf(c[0]);
    }
    for(int v=14;v>=2;--v){
        int k=counts[v];
        if(k==1)singles[n++]=v;
        else if(k==2&&groups[2])groups[0]=v;
        else if(k)groups[k]=v;
    }
    if(groups[5])return packed(10,14);
    if(groups[4])return packed(7,groups[4],singles[0]);
    if(groups[3]){
        if(groups[2])return packed(6,groups[3],groups[2]);
        return packed(3,groups[3],singles[0],singles[1]);
    }
    if(groups[2]){
        if(groups[0])return packed(2,groups[2],groups[0],singles[0]);
        return packed(1,groups[2],singles[0],singles[1],singles[2]);
    }
    int a=singles[0],b=singles[1],d=singles[4];
    int straight=a==d+4?a:(a==14&&b==5?5:0);
    if(straight)return packed(flush?(straight==14?9:8):4,straight);
    return packed(flush?5:0,a,b,singles[2],singles[3],d);
}
inline Grade sevenScore(const Card* hand,const Card* board,int shared=5,uint8_t* bestMask=nullptr){
    if(shared<3)return twoScore(hand[0],hand[1]);
    Card all[7]={hand[0],hand[1]};
    for(int i=0;i<shared;i++)all[i+2]=board[i];
    Grade best=0;
    for(int a=0;a<shared-2;a++)for(int b=a+1;b<shared-1;b++)for(int c=b+1;c<shared;c++)
        for(int d=c+1;d<shared+1;d++)for(int e=d+1;e<shared+2;e++){
            Card chosen[5]={all[a],all[b],all[c],all[d],all[e]};
            Grade g=fiveScore(chosen);
            if(g>best){
                best=g;
                if(bestMask)*bestMask=(1<<a)|(1<<b)|(1<<c)|(1<<d)|(1<<e);
            }
        }
    return best;
}
inline int drawPay(Grade g){
    constexpr int pay[]={0,1,2,3,4,6,9,25,50,800};
    int a=category(g);
    return a==1&&topRank(g)<11?0:pay[a];
}
inline int studOdds(Grade g){
    constexpr int pay[]={1,1,2,3,4,5,7,20,50,100};
    return pay[category(g)];
}
inline Grade paiScore(Card* c){
    int pos=-1;
    for(int i=0;i<5;i++)if(c[i]==joker)pos=i;
    if(pos<0)return fiveScore(c);
    // The joker is an ace, or can fill a straight, flush or straight flush.
    Grade best=fiveScore(c);
    for(int k=0;k<52;k++){
        bool in=false;
        for(int i=0;i<5;i++)if(i!=pos&&c[i]==k)in=true;
        if(in)continue;
        c[pos]=k;Grade g=fiveScore(c);
        int a=category(g);
        if(g>best&&(a==4||a==5||a==8||a==9))best=g;
    }
    c[pos]=joker;
    return best;
}
struct Partition {
    Grade big=0,small=0;
    Card five[5]={},two[2]={};
    bool legal()const{return big>small;}
    void build(const Cards& c,int mask){
        if(countBits(mask)!=2||mask>127||c.n!=7){big=small=0;return;}
        int f=0,s=0;
        for(int i=0;i<7;i++){
            if(mask&(1<<i))two[s++]=c.c[i];else five[f++]=c.c[i];
        }
        big=paiScore(five);small=twoScore(two[0],two[1]);
    }
    // A deterministic house arrangement, using only the seven visible cards.
    int quality()const{
        constexpr int power[]={0,22,44,55,64,69,76,82,86,87,90};
        int major=power[category(big)]+topRank(big);
        int minor=category(small)?40+topRank(small):topRank(small)*2+int((small>>12)&15)/3;
        return major+minor;
    }
};
inline uint8_t house(const Cards& c){
    Partition pick{};int value=-1;uint8_t mask=0;
    for(int i=0;i<6;i++)for(int j=i+1;j<7;j++){
        Partition p;p.build(c,(1<<i)|(1<<j));
        if(!p.legal())continue;
        int merit=p.quality();
        if(merit>value||(merit==value&&p.small>pick.small)){
            value=merit;mask=(1<<i)|(1<<j);pick=p;
        }
    }
    return mask;
}
} // namespace room
