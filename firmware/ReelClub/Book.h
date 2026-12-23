#pragma once
#include "Machines.h"
namespace reel {
constexpr int hallId=machineCount,logLimit=32;
struct Meter {
    uint64_t bet=0,paid=0,gains=0,losses=0;
    uint32_t rounds=0,won=0,push=0,positive=0,extras=0,freeSpins=0,repeats=0,cascades=0,combos=0;
    uint32_t biggest=0,bestUnits=0,maxRun=0,maxDry=0,seconds=0;
    int32_t streak=0;
    uint32_t byStake[stakeCount]={};
    // Total payout bands: zero, partial, equal, 1..2, 2..5, 5..10, 10..50, 50+.
    uint32_t bins[8]={};
    void put(const Round& r,int rate){
        ++rounds;++byStake[rate];
        bet+=r.fee;paid+=r.total;
        if(r.total>0)++positive;
        if(r.total>r.fee){
            gains+=r.total-r.fee;++won;streak=streak>0?streak+1:1;
            if(uint32_t(streak)>maxRun)maxRun=streak;
        }else if(r.total<r.fee){
            losses+=r.fee-r.total;streak=streak<0?streak-1:-1;
            if(uint32_t(-streak)>maxDry)maxDry=-streak;
        }else{++push;streak=0;}
        extras+=int(r.feature);freeSpins+=r.freeCount;repeats+=r.repeatCount;cascades+=r.drops;combos+=r.lines;
        if(uint32_t(r.total)>biggest)biggest=r.total;
        if(uint32_t(r.units)>bestUnits)bestUnits=r.units;
        int n=r.units;
        ++bins[n==0?0:n<10?1:n==10?2:n<20?3:n<50?4:n<100?5:n<500?6:7];
    }
    int64_t net()const{return int64_t(paid)-int64_t(bet);}
    uint32_t lost()const{return rounds-won-push;}
    bool valid()const{
        uint64_t total=0,bets=0,spins=0;
        for(auto n:bins)total+=n;
        for(int i=0;i<stakeCount;i++){spins+=byStake[i];bets+=uint64_t(byStake[i])*stakes[i];}
        return total==rounds&&spins==rounds&&bets==bet&&won+push<=positive&&positive<=rounds&&
          earnedOk()&&positive+bins[0]==rounds&&push==bins[2]&&lost()==bins[0]+bins[1];
    }
    bool earnedOk()const{return paid+losses==bet+gains;}
};
struct Ledger {
    Meter rec[11];
    uint64_t start=initialBank,peak=initialBank;
    uint32_t refills=0;
    void put(const Round& r,int rate,uint64_t bank){
        rec[r.id].put(r,rate);rec[hallId].put(r,rate);
        if(peak<bank)peak=bank;
    }
    void clockTick(int id){rec[id].seconds++;rec[hallId].seconds++;}
    int64_t balance()const{return int64_t(start+uint64_t(initialBank)*refills)+rec[hallId].net();}
    bool valid()const{
        uint64_t b=0,p=0,n=0;
        for(int i=0;i<=hallId;i++){
            if(!rec[i].valid())return false;
            if(i<hallId){b+=rec[i].bet;p+=rec[i].paid;n+=rec[i].rounds;}
        }
        return rec[hallId].bet==b&&rec[hallId].paid==p&&rec[hallId].rounds==n;
    }
};
struct Entry {
    uint64_t balance=0;
    uint32_t paid=0;
    uint8_t id=0,rate=0,extra=0,feature=0;
    int net()const{return int(paid)-stakes[rate];}
};
enum Param {Pace,Soundtrack,Effects,Volume,Light,Glitter,Journal};
constexpr int parameters=7;
constexpr int limits[]={3,4,2,9,4,2,2};
constexpr const char* labels[]={"СКОРОСТЬ","МУЗЫКА","ЗВУКИ","ГРОМКОСТЬ","ЯРКОСТЬ","ИСКРЫ","ЖУРНАЛ SD"};
constexpr const char* speedNames[]={"ПЛАВНО","БЫСТРО","ТУРБО"};
constexpr const char* tunes[]={"НЕТ","ДИСКО","СИНТ","НОЧЬ"};
constexpr const char* digits[]={"0","1","2","3","4","5","6","7","8"};
constexpr const char* buckets[]={"НОЛЬ","ЧАСТЬ","РОВНО","1-2X","2-5X","5-10X","10-50X","50X+"};
struct Settings {
    uint32_t version=0x52434c01;
    uint8_t param[parameters]={0,1,1,4,2,1,0};
    uint8_t last=0,rate[machineCount]={};
    uint64_t bank=initialBank;
    Ledger life;
    Entry track[logLimit];
    int get(int i)const{return param[i];}
    int fee(int id)const{return stakes[rate[id]];}
    const char* value(int id)const{
        int v=get(id);
        switch(id){
            case Pace:return speedNames[v];
            case Soundtrack:return tunes[v];
            case Light:return digits[v+1];
            case Volume:return digits[v];
            default:return v?"ДА":"НЕТ";
        }
    }
    int historySize()const{return int(life.rec[hallId].rounds<logLimit?life.rec[hallId].rounds:logLimit);}
    const Entry& recent(int i)const{return track[(life.rec[hallId].rounds-1-i)%logLimit];}
    void put(const Round& r,Ledger& session){
        int k=rate[r.id];
        bank=bank-r.fee+r.total;
        track[life.rec[hallId].rounds%logLimit]={bank,uint32_t(r.total),uint8_t(r.id),uint8_t(k),uint8_t(r.n-1),uint8_t(r.feature)};
        life.put(r,k,bank);session.put(r,k,bank);
    }
    void refill(Ledger& session){
        if(bank>=uint64_t(stakes[0]))return;
        bank+=initialBank;++life.refills;++session.refills;
        if(bank>life.peak)life.peak=bank;
        if(bank>session.peak)session.peak=bank;
    }
    bool valid()const{
        if(version!=0x52434c01||last>=machineCount||!life.valid()||life.balance()!=int64_t(bank)||life.peak<bank)return false;
        for(int j=0;j<parameters;++j)if(param[j]>=limits[j])return false;
        for(auto v:rate)if(v>=stakeCount)return false;
        for(int i=0;i<historySize();i++)if(recent(i).id>=machineCount||recent(i).rate>=stakeCount)return false;
        return true;
    }
};
static_assert(sizeof(Settings)<3200,"keep the persistent snapshot compact");
} // namespace reel
