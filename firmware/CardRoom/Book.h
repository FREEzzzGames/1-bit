#pragma once
#include "Game.h"
namespace room {
constexpr int hallId=machineCount,logLimit=32;
constexpr const char* details[11][6]={
 {"БЛЭКДЖЕКИ","СПЛИТЫ","УДВОЕНИЯ","СТРАХОВКИ","ПЕРЕБОРЫ","СДАЧИ"},
 {"НА ИГРОКА","НА БАНК","НА НИЧЬЮ","НАТУРАЛЫ","ТРЕТЬЯ КАРТА","РАВНЫЙ СЧЁТ"},
 {"ФЛОПЫ","ТЁРНЫ","РИВЕРЫ","ВСКРЫТИЯ","ПАС БОТА","ВАШ ПАС"},
 {"ОБМЕНЯНО","БЕЗ ОБМЕНА","ПАРА J И ВЫШЕ","ОТ СТРИТА","КАРЕ И ВЫШЕ","РОЯЛ-ФЛЕШ"},
 {"ПАС","ИГРА","НЕТ ИГРЫ","ПАРЫ","ФЛЕШИ","БОНУСЫ"},
 {"ПАС","ИГРА","НЕТ ИГРЫ","ПАРЫ","ДВЕ ПАРЫ +","СТРИТ И ВЫШЕ"},
 {"ПЕРЕВЕС 5","ПЕРЕВЕС 2","ОБЕ РУКИ","ПО ОДНОЙ","С ДЖОКЕРОМ","ПЯТЬ ТУЗОВ"},
 {"СРАЗУ В ПЛЮС","СРАЗУ МИНУС","РАВНЫЕ","РЕВАНШИ","ПОБЕД В НИХ","СДАЧИ"},
 {"ПАРЫ","ТРОЙКИ","СОСЕДНИЕ","УДВОЕНИЯ","ЗАЗОР 1","ЗАЗОР ОТ 7"},
 {"НА ДРАКОНА","НА ТИГРА","НА НИЧЬЮ","ПОБЕД ДРАКОНА","ПОБЕД ТИГРА","РАВНЫЕ"},
 {"РЕШЕНИЙ","ДОБАВОК","ПАС И СДАЧА","НА ВСКРЫТИИ","КАРТ РОЗДАНО","ВЫХОДОВ"}
};
struct Meter {
    uint64_t bet=0,paid=0,gains=0,losses=0;
    uint32_t rounds=0,won=0,push=0,positive=0;
    uint32_t biggest=0,bestUnits=0,maxRun=0,maxDry=0,seconds=0;
    int32_t streak=0;
    uint32_t byStake[stakeCount]={},bins[8]={},stats[6]={};
    void put(const Round& r,int rate,bool all){
        ++rounds;++byStake[rate];bet+=r.fee;paid+=r.total;
        if(r.total>0)++positive;
        if(r.total>r.fee){
            gains+=r.total-r.fee;++won;streak=streak>0?streak+1:1;
            if(uint32_t(streak)>maxRun)maxRun=streak;
        }else if(r.total<r.fee){
            losses+=r.fee-r.total;streak=streak<0?streak-1:-1;
            if(uint32_t(-streak)>maxDry)maxDry=-streak;
        }else{++push;streak=0;}
        if(uint32_t(r.total)>biggest)biggest=r.total;
        if(uint32_t(r.units())>bestUnits)bestUnits=r.units();
        int f=r.fee,n=r.total;
        ++bins[n==0?0:n<f?1:n==f?2:n<2*f?3:n<5*f?4:n<10*f?5:n<50*f?6:7];
        tally(r,all);
    }
    void tally(const Round& r,bool all){
        auto flag=[&](int f){return (r.flags&f)!=0;};auto a=stats;
        bool fold=flag(Round::Quit);
        if(all){
            a[0]+=r.moves;a[1]+=r.raises;a[2]+=fold;a[3]+=flag(Round::Showdown);
            a[4]+=r.me.n+r.rival.n+r.other.n+r.board.n+(r.id==Draw?r.shoe.taken-5:0);
            a[5]+=r.reason==Forfeit;return;
        }
        switch(r.id){
          case BlackJack:
            a[0]+=flag(Round::Natural);a[1]+=r.split;a[2]+=(r.stake1>r.base)+(r.stake2>r.base);
            a[3]+=bool(r.cover);a[4]+=(r.me.black()>21)+(r.other.black()>21);a[5]+=r.reason==Half;break;
          case Banco:
            ++a[r.side];a[3]+=flag(Round::Natural);a[4]+=r.me.n+r.rival.n>4;a[5]+=r.me.banco()==r.rival.banco();break;
          case Texas:
            a[0]+=r.stageNo>0;a[1]+=r.stageNo>1;a[2]+=r.stageNo>2;a[3]+=flag(Round::Showdown);
            a[4]+=r.reason==RivalFold;a[5]+=fold;break;
          case Draw:{
            if(fold)return;
            Grade g=fiveScore(r.me.c);int c=category(g);
            a[0]+=r.shoe.taken-5;a[1]+=r.shoe.taken==5;a[2]+=c==1&&topRank(g)>=11;
            a[3]+=c>=4;a[4]+=c>=7;a[5]+=c==9;break;
          }
          case Trio:case Stud:{
            int c=category(r.id==Trio?threeScore(r.me.c):fiveScore(r.me.c));
            a[0]+=fold;a[1]+=!fold;a[2]+=r.reason==Unqualified;a[3]+=c==1;
            a[4]+=r.id==Trio?c==2:c>=2;a[5]+=r.id==Trio?(!fold&&c>=3):c>=4;break;
          }
          case Pai:{
            if(fold)return;
            Partition p,d;p.build(r.me,r.pick);d.build(r.rival,r.enemyPick);
            a[0]+=p.big>d.big;a[1]+=p.small>d.small;a[2]+=r.net()>0;a[3]+=r.net()==0;
            for(int i=0;i<7;i++)a[4]+=r.me.c[i]==joker;
            a[5]+=category(p.big)==10;break;
          }
          case War:
            a[0]+=!flag(Round::Special)&&r.net()>0;a[1]+=!flag(Round::Special)&&r.net()<0;
            a[2]+=flag(Round::Special);a[3]+=r.me.n==2;a[4]+=r.me.n==2&&r.net()>0;a[5]+=r.reason==Half;break;
          case Dog:
            a[0]+=r.spread()<0;a[1]+=r.reason==SameThree;a[2]+=r.spread()==0;
            a[3]+=r.fee>r.base;a[4]+=r.spread()==1;a[5]+=r.spread()>=7;break;
          case Dragon:{
            ++a[r.side];int x=aceLow(r.me.c[0]),y=aceLow(r.rival.c[0]);++a[x>y?3:x<y?4:5];break;
          }
        }
    }
    int64_t net()const{return int64_t(paid)-int64_t(bet);}
    uint32_t lost()const{return rounds-won-push;}
    bool valid()const{
        uint64_t total=0,hands=0;
        for(auto n:bins)total+=n;
        for(auto c:byStake)hands+=c;
        return total==rounds&&hands==rounds&&won+push<=positive&&positive<=rounds&&
          paid+losses==bet+gains&&positive+bins[0]==rounds&&push==bins[2]&&lost()==bins[0]+bins[1];
    }
};
struct Ledger {
    Meter rec[11];
    uint64_t start=initialBank,peak=initialBank;
    uint32_t refills=0;
    void put(const Round& r,int rate,uint64_t bank){
        rec[r.id].put(r,rate,false);rec[hallId].put(r,rate,true);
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
    uint16_t spent=0;
    uint8_t tag=0,moves=0;
    int id()const{return tag%10;}
    int rate()const{return tag/10;}
    int net()const{return int(paid)-spent;}
};
enum Param {Pace,Skill,Soundtrack,Effects,Volume,Light,Felt,Journal};
constexpr int parameters=8;
constexpr int limits[]={3,3,4,2,9,4,4,2};
constexpr const char* labels[]={"РАЗДАЧА","БОТ ХОЛДЕМА","МУЗЫКА","ЗВУКИ","ГРОМКОСТЬ","ЯРКОСТЬ","СУКНО","ЖУРНАЛ SD"};
constexpr const char* speedNames[]={"ПЛАВНО","БЫСТРО","СРАЗУ"};
constexpr const char* tunes[]={"НЕТ","ДЖАЗ","ПУЛЬС","НОЧЬ"};
constexpr const char* bots[]={"НОВИЧОК","ИГРОК","МАСТЕР"};
constexpr const char* cloths[]={"СВОЁ","ЗЕЛЁНОЕ","СИНЕЕ","ТЁМНОЕ"};
constexpr const char* digits[]={"0","1","2","3","4","5","6","7","8"};
constexpr const char* buckets[]={"НОЛЬ","ЧАСТЬ","РОВНО","1-2X","2-5X","5-10X","10-50X","50X+"};
struct Settings {
    uint32_t version=0x43524401;
    uint8_t param[parameters]={0,1,1,1,4,2,0,0};
    uint8_t last=0,rate[machineCount]={},sides[2]={};
    uint64_t bank=initialBank;
    Ledger life;
    Entry track[logLimit];
    Round hand;
    int get(int i)const{return param[i];}
    int fee(int id)const{return stakes[rate[id]];}
    const char* value(int id)const{
        int v=get(id);
        switch(id){
            case Pace:return speedNames[v];
            case Skill:return bots[v];
            case Soundtrack:return tunes[v];
            case Felt:return cloths[v];
            case Light:return digits[v+1];
            case Volume:return digits[v];
            default:return v?"ДА":"НЕТ";
        }
    }
    int historySize()const{return int(life.rec[hallId].rounds<logLimit?life.rec[hallId].rounds:logLimit);}
    const Entry& recent(int i)const{return track[(life.rec[hallId].rounds-1-i)%logLimit];}
    void put(Ledger& session){
        const Round& r=hand;int k=rate[r.id];
        bank=bank-r.fee+r.total;
        track[life.rec[hallId].rounds%logLimit]={bank,uint32_t(r.total),uint16_t(r.fee),uint8_t(r.id+10*k),r.moves};
        life.put(r,k,bank);session.put(r,k,bank);
    }
    void refill(Ledger& session){
        if(bank>=uint64_t(stakes[0]))return;
        bank+=initialBank;++life.refills;++session.refills;
        if(bank>life.peak)life.peak=bank;
        if(bank>session.peak)session.peak=bank;
    }
    bool valid()const{
        if(version!=0x43524401||last>=machineCount||!life.valid()||life.balance()!=int64_t(bank)||life.peak<bank)return false;
        for(int j=0;j<parameters;++j)if(param[j]>=limits[j])return false;
        for(auto v:rate)if(v>=stakeCount)return false;
        for(int i=0;i<historySize();i++)if(recent(i).rate()>=stakeCount)return false;
        if(sides[0]>2||sides[1]>2||!hand.safe())return false;
        if(hand.live()&&(last!=hand.id||hand.base!=fee(last)||uint64_t(hand.fee)>bank))return false;
        return true;
    }
};
static_assert(sizeof(Settings)<3200,"keep the persistent snapshot compact");
} // namespace room
