#pragma once
#include "Common.h"
namespace summit {
struct Attempt {
    int id=-1;
    uint8_t order[4]={0,1,2,3};
    int correct=0,answer=-1;
    bool ok()const{return correct==answer;}
    const Card& card()const{return cards[id];}
    const char* label(int i)const{return card().opt[order[i]];}
    void shuffle(int index,Rng& rng){
        id=index;
        for(int i=3;i>0;--i){
            int k=rng.pick(i+1);uint8_t v=order[k];order[k]=order[i];order[i]=v;
        }
        for(int i=0;i<4;i++)if(order[i]==0)correct=i;
    }
};
struct Contest {
    Attempt list[15];
    int index=0,format=0,total=15,payout=0,floorSlot=0,earned=0,correctCount=0,choice=0;
    int seconds=0,remaining=0,used=0,removed=0,advice=-1,votes[4]={};
    bool practice=false,best=false,confident=false;
    Outcome outcome=NoResult;
    const Attempt& now()const{return list[index];}
    int prize(int i)const{return tiers[format][i];}
    int potential()const{return prize(index+1);}
    int checkpoint(int i,int n)const{
        if(practice||!n||i<=0)return 0;
        return (n>=2&&i==(total+1)/3)||(i==(2*total+1)/3);
    }
    void start(const Settings& s){
        *this=Contest{};
        format=s.get(Size);total=lengths[format];
        seconds=clocks[s.get(Clock)];practice=s.get(Mode);
    }
    int wanted(const Settings& s)const{
        int tier=s.get(Skill);
        if(tier)return tier-1;
        return (index*3+1)/total;
    }
    // Balance topics, prefer unseen cards, and avoid giving away a later answer
    // by selecting both directions of the same fact in a single session.
    int pick(Settings& s,Rng& rng)const{
        int tier=wanted(s),topic=s.get(Topic)-1;
        if(topic<0){
            int counts[nTopics]={},few=100,options=0;
            for(int j=0;j<index;++j)++counts[list[j].card().topic];
            for(int j=0;j<nTopics;++j){
                if(index>0&&list[index-1].card().topic==j)continue;
                if(counts[j]<few){few=counts[j];options=0;}
                if(counts[j]==few&&rng.pick(++options)==0)topic=j;
            }
        }
        for(int attempt=0;attempt<2;attempt++){
            int top=-32000,n=0,id=-1;
            for(int k=0;k<count;k++){
                const auto& c=cards[k];
                if(c.tier!=tier||c.topic!=topic||s.used(k))continue;
                int score=0;bool allowed=true;
                for(int j=0;j<index;j++){
                    const auto& a=list[j].card();
                    if(c.subject==a.subject){allowed=false;break;}
                    if(a.family==c.family)score-=j==index-1?6:1;
                }
                if(!allowed)continue;
                if(score>top){top=score;n=0;}
                if(score==top&&rng.pick(++n)==0)id=k;
            }
            if(id>=0){s.mark(id);return id;}
            // Exhaustion affects only this topic and difficulty.
            for(int i=0;i<count;++i)if(cards[i].topic==topic&&cards[i].tier==tier)s.clear(i);
        }
        return -1;
    }
    bool deal(Settings& s,Rng& rng){
        int id=pick(s,rng);
        if(id<0)return false;
        list[index].shuffle(id,rng);
        choice=0;advice=-1;removed=0;confident=false;
        for(int& v:votes)v=0;
        remaining=seconds*60;return true;
    }
    bool active(int k)const{return !(removed&(1<<k));}
    void roll(int delta){
        do choice=wrap(choice+delta,4);while(!active(choice));
    }
    int other(Rng& rng)const{
        int v[3],n=0;
        for(int i=0;i<4;i++)if(active(i)&&i!=now().correct)v[n++]=i;
        return n?v[rng.pick(n)]:now().correct;
    }
    bool split(Rng& rng){
        if(used&1)return false;
        used|=1;
        int spare=other(rng);
        removed=15^(1<<spare)^(1<<now().correct);
        if(!active(choice))roll(1);
        return true;
    }
    int guess(Rng& rng,bool perfect,bool human)const{
        int chance=human?90:96;
        chance-=now().card().tier*(human?14:11);chance+=removed?4:0;
        if(perfect||rng.pick(100)<chance)return now().correct;
        return other(rng);
    }
    void poll(Rng& rng,bool perfect){
        used|=2;
        int fav=guess(rng,perfect,false);
        int target=(removed?65:48)+rng.pick(22)-now().card().tier*4;
        if(perfect)target=72+rng.pick(18);
        for(int i=0;i<4;i++)votes[i]=0;
        int opts[3],n=0;
        for(int i=0;i<4;i++)if(active(i)&&i!=fav)opts[n++]=i;
        votes[fav]=target;
        for(int i=target;i<100;i++)votes[opts[rng.pick(n)]]++;
    }
    void call(Rng& rng,bool perfect){
        used|=4;
        advice=guess(rng,perfect,true);confident=perfect||rng.pick(100)<77-now().card().tier*20;
    }
    void reveal(Settings& s){
        auto& a=now();
        ++s.seen[a.card().topic];
        if(a.ok()){
            ++correctCount;
            ++s.right[a.card().topic];
            if(++s.streak>s.personal)s.personal=s.streak;
            earned=potential();
            if(checkpoint(index+1,s.get(Steps)))floorSlot=earned;
        }else s.streak=0;
        if(practice){
            if(index+1==total)outcome=Exercise;
            return;
        }
        if(!a.ok())outcome=a.answer<0?Timeout:Wrong;
        else if(index+1==total)outcome=Win;
    }
    void close(Settings& s){
        if(outcome==Exercise){payout=0;return;}
        payout=(outcome==Win||outcome==Take)?earned:floorSlot;
        ++s.games;
        if(outcome==Win)++s.wins;
        if(payout>s.best[format]){best=true;s.best[format]=uint16_t(payout);}
    }
    int played()const{return index+(outcome==Take?0:1);}
};
} // namespace summit
