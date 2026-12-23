#pragma once
#include "Book.h"
#include <stdarg.h>
namespace room {
using ULong=unsigned long long;
using SLong=long long;
constexpr const char* roundHeader="Round,Table,Base,Staked,Paid,Net,Balance,Decisions\r\n";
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
        print("%lu,%s,%d,%u,%lu,%d,%llu,%d\r\n",(unsigned long)(s.life.rec[hallId].rounds-offset),
            games[e.id()].name,stakes[e.rate()],unsigned(e.spent),(unsigned long)e.paid,e.net(),ULong(e.balance),int(e.moves));
    }
    void stats(const Settings& s,const Ledger& session){
        print("\xEF\xBB\xBFPeriod,Table,Hands,PointsIn,PointsOut,Net,ReturnPct,HitPct,WinPct,Wins,Draws,Losses,PaidRounds,Gains,LossPoints,MaxPayout,BestX,Streak,LongestWin,LongestLoss,PlaySeconds,AvgBet,AvgPayout,AvgNet,Base20,Base40,Base60,Base100,Base200,Base500,Zero,Partial,Even,Above1x,From2x,From5x,From10x,From50x,StartingBank,CurrentBank,PeakBank,Refills\r\n");
        for(int p=0;p<2;p++){
            auto& ledger=p?session:s.life;
            for(int i=0;i<=hallId;i++){
                auto& m=ledger.rec[i];double n=m.rounds?m.rounds:1;
                print("%s,%s,%llu,%llu,%llu,%lld,%.3f,%.3f,%.3f,%llu,%llu,%llu,%llu,%llu,%llu,",
                    p?"SESSION":"TOTAL",machineName(i),ULong(m.rounds),ULong(m.bet),ULong(m.paid),SLong(m.net()),
                    m.bet?100.*m.paid/m.bet:0.,100.*m.positive/n,100.*m.won/n,ULong(m.won),ULong(m.push),ULong(m.lost()),
                    ULong(m.positive),ULong(m.gains),ULong(m.losses));
                print("%llu,%.1f,%lld,%llu,%llu,%llu,%.2f,%.2f,%.2f",
                    ULong(m.biggest),m.bestUnits/10.,SLong(m.streak),ULong(m.maxRun),ULong(m.maxDry),
                    ULong(m.seconds),m.bet/n,m.paid/n,m.net()/n);
                for(auto v:m.byStake)print(",%llu",ULong(v));
                for(auto v:m.bins)print(",%llu",ULong(v));
                if(i==hallId)print(",%llu,%llu,%llu,%llu\r\n",ULong(ledger.start),ULong(s.bank),ULong(ledger.peak),ULong(ledger.refills));
                else print(",,,,\r\n");
            }
        }
        print("\r\nPeriod,Table,Metric,Value\r\n");
        for(int p=0;p<2;++p)for(int i=0;i<=hallId;i++)for(int k=0;k<6;k++){
            print("%s,%s,%s,%llu\r\n",p?"SESSION":"TOTAL",machineName(i),details[i][k],
                  ULong((p?session:s.life).rec[i].stats[k]));
        }
        print("\r\n%s",roundHeader);
        for(int i=s.historySize()-1;i>=0;--i)round(s,i);
    }
};
} // namespace room
