#pragma once
#include "Cards.h"
namespace room {
enum Stage:uint8_t {Idle,Insurance,BlackMove,Street,Exchange,Ante,Divide,TieWar,GapMove,Ended};
enum Action:uint8_t {NoAct,Hit,Stand,DoubleBet,Split,Surrender,Skip,Insure,Call,Raise,Fold,Replace,ContinueBet,Confirm,Rematch,Stay};
enum Verdict:uint8_t {Normal,BlackNatural,DealerNatural,DealerFails,PlayerFails,Half,Folded,RivalFold,Unqualified,EqualPair,SameThree,Neighbour,Forfeit};
constexpr const char* verdicts[]={"ИТОГ","БЛЭКДЖЕК","21 У ДИЛЕРА","ПЕРЕБОР ДИЛЕРА","ПЕРЕБОР","СДАЧА","ПАС","ПАС БОТА","НЕТ ИГРЫ У ДИЛЕРА","ПАРА","ТРОЙКА","СОСЕДНИЕ","ВЫХОД"};
struct Choices {
    Action a[5]={};
    int n=0;
    void add(Action v){a[n++]=v;}
    bool has(Action what)const{for(int i=0;i<n;++i)if(what==a[i])return true;return false;}
};
inline bool bankDraw(int points,int third){
    if(third<0)return points<6;
    if(points<3)return true;
    if(points==3)return third!=8;
    if(points==4)return third>=2&&third<=7;
    if(points==5)return third>=4&&third<=7;
    return points==6&&(third==6||third==7);
}
inline int gapOdds(int n){return n==1?5:n==2?4:n==3?2:1;}
inline int minCost(int id,int base){return base*(id==Stud?3:id==Trio?2:1);}
// Monte Carlo opponent. The API deliberately exposes neither the player's hand
// nor the order of the shoe. Sampling and dealing have separate RNG streams.
inline int estimate(const Cards& mine,const Cards& shared,int trials,Rng& rng){
    bool seen[52]={};
    for(int i=0;i<2;++i)seen[mine.c[i]]=true;
    Card board[5]={};
    for(int i=0;i<shared.n;++i){board[i]=shared.c[i];seen[board[i]]=true;}
    Card pool[52];int n=0;
    for(int i=0;i<52;i++)if(!seen[i])pool[n++]=i;
    int score=0;
    for(int t=0;t<trials;t++){
        for(int j=0;j<7-shared.n;j++){
            int p=j+rng.pick(n-j);
            Card tmp=pool[j];pool[j]=pool[p];pool[p]=tmp;
        }
        for(int i=shared.n;i<5;i++)board[i]=pool[2+i-shared.n];
        Grade a=sevenScore(mine.c,board),b=sevenScore(pool,board);
        score+=a>b?2:a==b?1:0;
    }
    return score*50/trials;
}
struct Round {
    Shoe shoe;
    Cards me,rival,other,board;
    Rng opponent;
    int base=0,fee=0,total=0,budget=0;
    int stake1=0,stake2=0,cover=0,pay1=0,pay2=0;
    int theirs=0,inStreet=0;
    uint8_t id=0,side=0,pick=0,enemyPick=0,index=0,stageNo=0,skill=1;
    uint8_t moves=0,raises=0,flags=0,botNote=0;
    bool split=false,smallBlind=false,acted=false;
    Stage state=Idle;
    Verdict reason=Normal;
    enum Flag {Natural=1,Extra=2,Showdown=4,Quit=8,Insured=16,Fork=32,Doubled=64,Special=128};
    bool live()const{return state!=Idle&&state!=Ended;}
    int net()const{return total-fee;}
    int units()const{return fee?(total*10+fee/2)/fee:0;}
    void finish(int amount,Verdict v=Normal){state=Ended;total=amount;reason=v;}
    void giveUp(){if(live()){flags|=Quit;finish(0,Forfeit);}}
    void deal(Cards& h,int n=1){while(n-->0)h.add(shoe.take());}
    void pairs(int n){for(int i=0;i<n;++i){deal(me);deal(rival);}}
    bool canSpend(int v)const{return v>=0&&fee+v<=budget;}
    int streetUnit()const{return stageNo<2?base:2*base;}
    int owed()const{return high(0,theirs-fee);}
    bool canRaise()const{return inStreet<2&&canSpend(owed()+streetUnit());}
    int spread()const{return abs(rankOf(me.c[0])-rankOf(me.c[1]))-1;}
    const Cards& active()const{return index?other:me;}
    Choices options()const{
        Choices a;
        switch(state){
          case Insurance:a.add(Skip);a.add(Insure);break;
          case BlackMove:{
            auto& h=active();a.add(Hit);a.add(Stand);
            if(h.n==2){
                if(canSpend(base)){
                    a.add(DoubleBet);
                    if(!split&&points21(h.c[0])==points21(h.c[1]))a.add(Split);
                }
                if(!split)a.add(Surrender);
            }
            break;
          }
          case Street:a.add(Call);if(canRaise())a.add(Raise);if(owed())a.add(Fold);break;
          case Exchange:a.add(Replace);break;
          case Ante:a.add(ContinueBet);a.add(Fold);break;
          case Divide:a.add(Confirm);break;
          case TieWar:if(canSpend(base))a.add(Rematch);a.add(Surrender);break;
          case GapMove:a.add(Stay);if(canSpend(base))a.add(DoubleBet);break;
          default:break;
        }
        return a;
    }
    void check21(){
        if(rival.black()==21){
            finish((me.black()==21?base:0)+3*cover,DealerNatural);
        }else if(me.black()==21)finish(base*5/2,BlackNatural);
        else state=BlackMove;
    }
    void settle21(){
        if(me.black()<=21||(split&&other.black()<=21)){
            flags|=Showdown;
            while(rival.black()<17)deal(rival);
        }
        int d=rival.black();
        auto result=[&](int a,int bet){return a>21?0:d>21||a>d?bet*2:a==d?bet:0;};
        pay1=result(me.black(),stake1);
        if(split)pay2=result(other.black(),stake2);
        finish(pay1+pay2,split?Normal:me.black()>21?PlayerFails:d>21?DealerFails:Normal);
    }
    void next21(){
        if(split&&!index){
            index=1;
            if(other.n==1)deal(other);
            if(other.black()<21&&rankOf(other.c[0])!=14)return;
        }
        settle21();
    }
    void turn21(Action a){
        Cards& h=index?other:me;
        if(a==Surrender){flags|=Quit;finish(base/2,Half);return;}
        if(a==Split){
            split=true;flags|=Fork;fee+=base;stake2=base;raises++;
            other.add(me.c[1]);me.n=1;deal(me);
            if(rankOf(me.c[0])==14||me.black()>=21)next21();
            return;
        }
        if(a==DoubleBet){
            (index?stake2:stake1)+=base;fee+=base;++raises;flags|=Doubled;
        }
        if(a==DoubleBet||a==Hit)deal(h);
        if(a!=Hit||h.black()>=21)next21();
    }
    void punto(){
        pairs(2);
        int p=me.banco(),b=rival.banco();
        if(p<8&&b<8){
            int third=-1;
            if(p<6){deal(me);third=points21(me.c[2])%10;}
            if(bankDraw(b,third))deal(rival);
        }else flags|=Natural;
        p=me.banco();b=rival.banco();
        if(b==p){flags|=Special;finish(side==2?base*9:base);}
        else finish(side==(p>b?0:1)?(p>b?base*2:base*39/20):0);
    }
    void dragon(){
        pairs(1);
        int a=aceLow(me.c[0]),b=aceLow(rival.c[0]);
        if(a==b){flags|=Special;finish(side==2?base*12:base/2);}
        else finish(side==(a>b?0:1)?2*base:0);
    }
    void redDog(){
        deal(me,2);
        if(spread()==0){finish(base,Neighbour);return;}
        if(spread()<0){
            deal(board);flags|=Special;
            if(rankOf(me.c[0])==rankOf(board.c[0]))finish(base*12,SameThree);
            else finish(base,EqualPair);
        }else state=GapMove;
    }
    void settleAnte(){
        int play=id==Stud?base*2:base;
        fee+=play;raises++;flags|=Showdown;
        Grade p=id==Stud?fiveScore(me.c):threeScore(me.c);
        Grade d=id==Stud?fiveScore(rival.c):threeScore(rival.c);
        bool qualifies=d>=(id==Stud?packed(0,14,13):packed(0,12));
        int bonus=id==Stud?0:category(p)==5?5:category(p)==4?4:category(p)==3?1:0;
        if(bonus||(id==Stud&&category(p)>=2))flags|=Special;
        int paid=bonus*base;
        if(!qualifies){finish(paid+base*2+play,Unqualified);return;}
        if(p>d)paid+=2*base+play*(1+(id==Stud?studOdds(p):1));
        else if(p==d)paid+=fee;
        finish(paid);
    }
    void settlePai(const Partition& p){
        enemyPick=house(rival);Partition d;d.build(rival,enemyPick);
        int wins=int(p.big>d.big)+int(p.small>d.small);
        if(wins==2)flags|=Special;
        flags|=Showdown;finish(wins==2?base*39/20:wins==1?base:0);
    }
    void holdemEnd(){
        Grade p=sevenScore(me.c,board.c),d=sevenScore(rival.c,board.c);
        flags|=Showdown;finish(p>d?fee+theirs:p==d?fee:0);
    }
    void holdem(bool botTurn,bool streetDone){
        // Heads-up fixed limit. One bet and one raise per street.
        // Small blind acts first before the flop, last after it.
        while(true){
            if(streetDone){
                if(stageNo==3){holdemEnd();return;}
                ++stageNo;shoe.take();deal(board,stageNo==1?3:1);
                botNote=0;inStreet=0;acted=false;streetDone=false;
                botTurn=smallBlind;
            }
            if(fee==theirs&&!canRaise()){streetDone=true;continue;}
            if(!botTurn)return;
            int chance=estimate(rival,board,skill==0?10:skill==1?30:64,opponent);
            int call=fee-theirs;
            int price=call?call*100/(fee+theirs+call):0;
            int roll=opponent.pick(100);
            if(skill==0)chance=(chance+opponent.pick(101))/2;
            if(call&&chance<price+(skill==0?1:skill==1?8:4)&&roll>12){
                botNote=4;finish(fee+theirs,RivalFold);return;
            }
            if(canRaise()&&(chance>=(skill==0?65:skill==1?59:54)||roll<(skill==0?14:skill==1?5:8))){
                theirs=fee+streetUnit();++inStreet;acted=true;botNote=3;
                return;
            }
            botNote=call?2:1;theirs=fee;
            if(!acted){acted=true;return;}
            streetDone=true;
        }
    }
    void openTexas(bool sb){
        smallBlind=sb;state=Street;inStreet=1;
        fee=smallBlind?base/2:base;theirs=smallBlind?base:base/2;
        pairs(2);holdem(!smallBlind,false);
    }
    void texasPlay(Action a){
        if(a==Raise){fee=theirs+streetUnit();++inStreet;acted=true;raises++;holdem(true,false);}
        else{fee=theirs;bool complete=acted;acted=true;holdem(true,complete);}
    }
    void start(int game,int cost,uint64_t money,int betSide,int difficulty,bool sb,Rng& rng){
        *this=Round{};id=game;base=fee=cost;side=betSide;skill=difficulty;
        budget=money>1000000?1000000:int(money);
        shoe.prepare(id,rng);opponent.state=rng.next();
        switch(id){
            case BlackJack:
                stake1=base;pairs(2);
                if(me.black()==21)flags|=Natural;
                if(rankOf(rival.c[0])==14&&canSpend(base/2))state=Insurance;
                else check21();
                break;
            case Banco:punto();break;
            case Texas:openTexas(sb);break;
            case Draw:deal(me,5);state=Exchange;break;
            case Trio:case Stud:pairs(id==Trio?3:5);state=Ante;break;
            case Pai:pairs(7);state=Divide;break;
            case War:
                pairs(1);
                if(rankOf(me.c[0])==rankOf(rival.c[0])){state=TieWar;flags|=Special;}
                else finish(rankOf(me.c[0])>rankOf(rival.c[0])?base*2:0);
                break;
            case Dog:redDog();break;
            case Dragon:dragon();break;
        }
    }
    bool act(Action a){
        if(!options().has(a))return false;
        if(a==Fold){++moves;flags|=Quit;finish(0,Folded);return true;}
        if(state==Divide){
            Partition p;p.build(me,pick);if(!p.legal())return false;
            settlePai(p);++moves;return true;
        }
        ++moves;
        switch(state){
          case Insurance:if(a==Insure){cover=base/2;fee+=cover;flags|=Insured;}check21();break;
          case BlackMove:turn21(a);break;
          case Street:texasPlay(a);break;
          case Exchange:{
            for(int i=0;i<5;i++)if(!(pick&(1<<i)))me.c[i]=shoe.take();
            int pay=drawPay(fiveScore(me.c));if(pay>=4)flags|=Special;
            finish(pay*base);break;
          }
          case Ante:settleAnte();break;
          case TieWar:
            if(a==Surrender){flags|=Quit;finish(base/2,Half);}
            else{
                fee+=base;++raises;
                for(int i=0;i<3;i++)shoe.take();
                pairs(1);finish(rankOf(me.c[1])>=rankOf(rival.c[1])?3*base:0);
            }
            break;
          case GapMove:{
            if(a==DoubleBet){fee+=base;raises++;flags|=Doubled;}
            deal(board);
            int v=rankOf(board.c[0]),x=rankOf(me.c[0]),y=rankOf(me.c[1]);
            finish(v>low(x,y)&&v<high(x,y)?fee*(1+gapOdds(spread())):0);break;
          }
          default:return false;
        }
        return true;
    }
    bool safe()const{
        if(id>=machineCount||state>Ended||side>2||skill>2||index>1||stageNo>3||shoe.taken>63||pick>127||enemyPick>127)return false;
        for(auto h:{&me,&rival,&other,&board}){
            if(h->n>21)return false;
            for(int j=0;j<h->n;j++)if(h->c[j]>(id==Pai?52:51))return false;
        }
        if(board.n>5||fee<0||fee>budget||budget>1000000)return false;
        if(!live())return true;
        if(base<20||base>500||fee<base/2)return false;
        for(auto c:shoe.order)if(c>(id==Pai?52:51))return false;
        switch(state){
          case Insurance:case BlackMove:return id==BlackJack&&rival.n==2&&me.n>=2&&active().n>=2;
          case Street:return id==Texas&&me.n==2&&rival.n==2&&theirs>=fee&&theirs<=budget;
          case Exchange:return id==Draw&&me.n==5;
          case Ante:return (id==Trio||id==Stud)&&me.n==(id==Trio?3:5)&&rival.n==me.n;
          case Divide:return id==Pai&&me.n==7&&rival.n==7;
          case TieWar:return id==War&&me.n==1&&rival.n==1;
          case GapMove:return id==Dog&&me.n==2;
          default:return false;
        }
    }
};
} // namespace room
