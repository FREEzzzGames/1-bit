#pragma once
#include "Book.h"
#include <stdarg.h>
namespace reel {
using ULong=unsigned long long;
using SLong=long long;
constexpr const char* roundHeader="Round,Machine,PointsIn,PointsOut,Net,Balance,ExtraSteps,Feature\r\n";
inline const char* machineName(int k){return k==hallId?"ВСЕ":games[k].name;}
struct Csv {
    bool (*writeFn)(void*,const char*,size_t);
    void* file;
    bool ok=true;
    void print(const char* fmt,...){
        if(!ok)return;
        char buf[512];va_list ap;va_start(ap,fmt);int n=vsnprintf(buf,sizeof(buf),fmt,ap);va_end(ap);
        ok=n>=0&&n<int(sizeof(buf))&&writeFn(file,buf,size_t(n));
    }
    void round(const Settings& s,int offset){
        auto& e=s.recent(offset);
        print("%lu,%s,%d,%lu,%d,%llu,%d,%d\r\n",(unsigned long)(s.life.rec[hallId].rounds-offset),
            games[e.id].name,stakes[e.rate],(unsigned long)e.paid,e.net(),ULong(e.balance),int(e.extra),int(e.feature));
    }
    void stats(const Settings& s,const Ledger& session){
        print("\xEF\xBB\xBFPeriod,Machine,Rounds,PointsIn,PointsOut,Net,ReturnPct,HitPct,WinPct,Wins,Draws,Losses,PaidRounds,Gains,LossPoints,Features,FreeSpins,Respins,Cascades,Combinations,MaxPayout,BestX,Streak,LongestWin,LongestLoss,PlaySeconds,AvgBet,AvgPayout,AvgNet,Stake10,Stake20,Stake50,Stake100,Stake200,Stake500,Zero,Partial,Even,Above1x,From2x,From5x,From10x,From50x,StartingBank,CurrentBank,PeakBank,Refills\r\n");
        for(int p=0;p<2;p++){
            auto& ledger=p?session:s.life;
            for(int i=0;i<=hallId;i++){
                auto& m=ledger.rec[i];double n=m.rounds?m.rounds:1;
                print("%s,%s,%llu,%llu,%llu,%lld,%.3f,%.3f,%.3f,%llu,%llu,%llu,%llu,%llu,%llu,",
                    p?"SESSION":"TOTAL",machineName(i),ULong(m.rounds),ULong(m.bet),ULong(m.paid),SLong(m.net()),
                    m.bet?100.*m.paid/m.bet:0.,100.*m.positive/n,100.*m.won/n,ULong(m.won),ULong(m.push),ULong(m.lost()),
                    ULong(m.positive),ULong(m.gains),ULong(m.losses));
                print("%llu,%llu,%llu,%llu,%llu,%llu,%.1f,%lld,%llu,%llu,%llu,%.2f,%.2f,%.2f",
                    ULong(m.extras),ULong(m.freeSpins),ULong(m.repeats),ULong(m.cascades),ULong(m.combos),
                    ULong(m.biggest),m.bestUnits/10.,SLong(m.streak),ULong(m.maxRun),ULong(m.maxDry),
                    ULong(m.seconds),m.bet/n,m.paid/n,m.net()/n);
                for(auto v:m.byStake)print(",%llu",ULong(v));
                for(auto v:m.bins)print(",%llu",ULong(v));
                if(i==hallId)print(",%llu,%llu,%llu,%llu\r\n",ULong(ledger.start),ULong(s.bank),ULong(ledger.peak),ULong(ledger.refills));
                else print(",,,,\r\n");
            }
        }
        print("\r\n%s",roundHeader);
        for(int i=s.historySize()-1;i>=0;--i)round(s,i);
    }
};
} // namespace reel
