#pragma once
#include "Match.h"
namespace trio {
inline bool better(const Row& a,const Row& b){
    if(a.pts()!=b.pts())return a.pts()>b.pts();
    if(a.gd()!=b.gd())return a.gd()>b.gd();
    if(a.gf!=b.gf)return a.gf>b.gf;
    return a.w>b.w;
}
inline void ranking(const Season& s,int* list){
    for(int i=0;i<8;i++){
        int j=i;
        while(j&&better(s.table[s.order[i]],s.table[list[j-1]])){list[j]=list[j-1];--j;}
        list[j]=s.order[i];
    }
}
inline void leaders(const Season& s,int* list){
    for(int i=0;i<40;i++){
        int j=i;
        while(j&&(s.goals[i]>s.goals[list[j-1]]||
              (s.goals[i]==s.goals[list[j-1]]&&s.assists[i]>s.assists[list[j-1]]))){
            list[j]=list[j-1];--j;
        }
        list[j]=i;
    }
}
inline int fixtureCount(Mode mode,int round){return mode==Cup?4>>round:4;}
inline void schedule(Season& s,Mode mode,int team,const Settings& cfg,Rng& rng){
    static constexpr Season empty{};s=empty;
    s.club=team;s.level=cfg.get(Level);s.dur=cfg.get(Duration);s.live=1;
    for(int i=0;i<8;i++)s.order[i]=i;
    for(int i=7;i>0;i--){int j=rng.pick(i+1);uint8_t v=s.order[j];s.order[j]=s.order[i];s.order[i]=v;}
    for(int r=0;r<(mode==Cup?1:14);r++)for(int k=0;k<4;k++){
        int x=k?(r+k)%7:7,y=mod(r-k,7);
        bool flip=bool((r%7+k)%2)!=(r>=7);
        auto& m=s.games[r][k];m.a=s.order[flip?x:y];m.b=s.order[flip?y:x];
    }
}
inline int mine(const Season& s,Mode mode){
    if(s.done(mode))return -1;
    for(int k=0;k<fixtureCount(mode,s.round);k++){
        const auto& g=s.games[s.round][k];if(g.a==s.club||g.b==s.club)return k;
    }
    return -1;
}
inline int opponent(const Season& s,Mode mode){
    int k=mine(s,mode);if(k<0)return -1;
    auto& r=s.games[s.round][k];return r.a==s.club?r.b:r.a;
}
// Off-screen fixtures use the same arena, ball, goals, line-ups and AI as the main match.
// Skip only dead time. League clubs play each other home and away.
struct Rivals {
    Match sims[3];
    int n=0,local=-1,slots[3]={};
    void start(Season& s,Mode mode,const Settings& cfg,Rng& rng){
        n=0;local=mine(s,mode);
        for(int k=0;k<fixtureCount(mode,s.round);k++)if(k!=local){
            auto& g=s.games[s.round][k];slots[n]=k;
            sims[n++].begin(g.a,g.b,cfg,1,seconds[s.dur],mode==Cup,rng.next(),true);
        }
    }
    bool advance(const Settings& cfg,int steps){
        bool finished=true;
        for(int i=0;i<n;i++){
            auto& m=sims[i];
            for(int j=0;j<steps&&m.phase!=End;j++){
                if(m.phase==Goal){if(m.time==0)m.endPeriod();else m.kickOff(1-m.scoredFor);}
                if(m.phase==Half)m.restart(cfg);
                if(m.phase==Ready)m.enter(Live);
                if(m.phase==SpotReady)m.timer=33;
                else if(m.phase==SpotCall)m.timer=66;
                m.tick({});
            }
            if(m.phase!=End)finished=false;
        }
        return finished;
    }
    void add(Season& s,Result& g,const Match& m){
        int flip=m.club[0]!=g.a;
        g.x=low(m.stats[flip].score,255);g.y=low(m.stats[1-flip].score,255);
        g.win=m.winner()<0?0:m.club[m.winner()];
        s.table[g.a].add(g.x,g.y);s.table[g.b].add(g.y,g.x);
        for(int j=0;j<40;j++){s.goals[j]+=m.goals[j];s.assists[j]+=m.assists[j];}
    }
    void commit(Season& s,Mode mode,const Match& m){
        auto& line=s.games[s.round];
        if(local>=0)add(s,line[local],m);
        for(int i=0;i<n;i++)add(s,line[slots[i]],sims[i]);
        ++s.round;
        if(s.done(mode)){
            if(mode==Cup)s.champion=line[0].win;
            else{int list[8];ranking(s,list);s.champion=list[0];}
        }else if(mode==Cup){
            for(int i=0;i<fixtureCount(Cup,s.round);i++){
                auto& r=s.games[s.round][i];r.a=line[2*i].win;r.b=line[2*i+1].win;
            }
        }
    }
};
} // namespace trio
