#pragma once
#include "Roller.h"

namespace dice {
enum Category {Ones,Twos,Threes,Fours,Fives,Sixes,Pair,TwoPairs,Trio,Quad,SmallRun,LargeRun,House,Chance,Five,Cells};
constexpr const char* cats[Cells]={"ЕДИНИЦЫ","ДВОЙКИ","ТРОЙКИ","ЧЕТВЕРКИ","ПЯТЕРКИ","ШЕСТЕРКИ","ПАРА","ДВЕ ПАРЫ","ТРИ РАВНЫХ","КАРЕ","МАЛЫЙ СТРИТ","БОЛЬШОЙ СТРИТ","ФУЛЛ ХАУС","ШАНС","ЯЦЫ"};
constexpr const char* brief[Cells]={"1","2","3","4","5","6","ПАРА","2 ПАРЫ","ТРИО","КАРЕ","1-5","2-6","ФУЛЛ","ШАНС","ЯЦЫ"};
constexpr const char* what[Cells]={"СУММА ЕДИНИЦ","СУММА ДВОЕК","СУММА ТРОЕК","СУММА ЧЕТВЕРОК","СУММА ПЯТЕРОК","СУММА ШЕСТЕРОК","СТАРШАЯ ПАРА","ДВЕ РАЗНЫЕ ПАРЫ","СУММА ТРЕХ РАВНЫХ","СУММА 4 РАВНЫХ","1 2 3 4 5  /  15","2 3 4 5 6  /  20","ТРИ И ДРУГАЯ ПАРА","СУММА ВСЕХ ПЯТИ","ПЯТЬ РАВНЫХ  /  50"};
constexpr const char* roles[]={"ЧЕЛОВЕК","БОТ ЛЕГКИЙ","БОТ УМНЫЙ","БОТ ПРО"};
struct Hand {
    int value[Cells]={};
    void compute(const int* freq){
        int first=0,second=0,sum=0,tri=0,four=0,five=0,unique=0;
        for(int i=1;i<=6;++i){
            int n=freq[i];value[i-1]=i*n;sum+=i*n;
            if(n)++unique;
            if(n>=2){second=first;first=i;}
            if(n>=3)tri=i;
            if(n>=4)four=i;
            if(n==5)five=i;
        }
        value[Pair]=2*first;value[TwoPairs]=second?2*(first+second):0;
        value[Trio]=3*tri;value[Quad]=4*four;
        value[SmallRun]=unique==5&&!freq[6]?15:0;
        value[LargeRun]=unique==5&&!freq[1]?20:0;
        value[House]=tri&&second?sum:0;value[Chance]=sum;value[Five]=five?50:0;
    }
    void read(const uint8_t* d){
        int freq[7]={};
        for(int j=0;j<5;++j)++freq[d[j]];
        compute(freq);
    }
};
struct Table {
    uint8_t seats=2,shortGame=0;
    uint8_t role[4]={0,2,0,0};
    char names[4][7]={};
    bool valid()const{
        if(seats<1||seats>4||shortGame>1)return false;
        for(int i=0;i<4;i++)if(role[i]>3||names[i][6]!=0)return false;
        return true;
    }
    void title(char* out,size_t size,int i)const{
        if(!role[i]&&names[i][0])snprintf(out,size,"%s",names[i]);
        else snprintf(out,size,"%s %d",role[i]?"БОТ":"ИГРОК",i+1);
    }
};
struct Card {
    int8_t mark[Cells];
    void clear(){for(auto& x:mark)x=-1;}
    int upper()const{int n=0;for(int i=0;i<6;i++)n+=maxI(0,mark[i]);return n;}
    int bonus()const{return upper()>=63?50:0;}
    int total()const{int n=bonus();for(int x:mark)if(x>0)n+=x;return n;}
    int filled()const{int n=0;for(int x:mark)n+=(x>=0);return n;}
};
struct Match {
    Table table;
    Card cards[4]={};
    uint8_t started=0,turn=0,throws=0,locks=0,values[5]={1,1,1,1,1};
    int first()const{return table.shortGame?Pair:Ones;}
    int rounds()const{return Cells-first();}
    int seat()const{return turn%table.seats;}
    int round()const{return turn/table.seats;}
    bool over()const{return turn>=rounds()*table.seats;}
    bool bot()const{return !over()&&table.role[seat()];}
    int recent()const{return turn?(turn-1)%table.seats:0;}
    int top()const{int b=0;for(int i=1;i<table.seats;i++)if(cards[i].total()>cards[b].total())b=i;return b;}
    int winners()const{int score=cards[top()].total(),n=0;for(int i=0;i<table.seats;++i)n+=cards[i].total()==score;return n;}
    bool valid()const{
        if(!started)return true;
        if(!table.valid()||started>1||turn>table.seats*rounds()||throws>3||locks>31||(!throws&&locks)||(over()&&throws))return false;
        for(int v:values)if(v<1||v>6)return false;
        for(int i=0;i<table.seats;i++){
            if(cards[i].filled()!=round()+(i<seat()?1:0))return false;
            for(int j=0;j<Cells;j++)if(cards[i].mark[j]< -1||cards[i].mark[j]>50||(j<first()&&cards[i].mark[j]>=0))return false;
        }
        return true;
    }
    void begin(const Table& spec){
        *this=Match{};table=spec;started=1;
        for(auto& c:cards)c.clear();
    }
    bool roll(Rng& rng){
        if(!started||over()||throws>=3||locks==31)return false;
        for(int i=0;i<5;i++)if(!(locks&(1<<i)))values[i]=uint8_t(1+rng.pick(6));
        ++throws;return true;
    }
    bool toggle(int i){
        if(!throws||throws==3||i<0||i>4||over())return false;
        locks^=1<<i;return true;
    }
    bool can(int i)const{return !over()&&i>=first()&&i<Cells&&cards[seat()].mark[i]<0;}
    int points(int i)const{Hand h;h.read(values);return h.value[i];}
    bool record(int i){
        if(!throws||!can(i))return false;
        cards[seat()].mark[i]=int8_t(points(i));++turn;throws=locks=0;return true;
    }
};
// Computer players have exactly the same scorecard and throw limit as humans.
// The expert compares all hold masks against the weighted distribution of the
// unheld dice. No evaluation consumes a random throw or looks at future rolls.
struct Planner {
    const Match& m;
    int adjust[Cells]={};
    int currentUpper=0;
    explicit Planner(const Match& a):m(a){
        const int cost[Cells]={2,5,8,11,14,17,10,15,12,8,6,9,13,22,4};
        const auto& c=m.cards[m.seat()];currentUpper=c.upper();
        for(int i=m.first();i<Cells;++i)adjust[i]=cost[i]*10;
    }
    int utility(const Hand& h,int& choice)const{
        int best=-100000;
        for(int i=m.first();i<Cells;++i)if(m.can(i)){
            int p=h.value[i],score=10*p-adjust[i];
            if(i<6&&currentUpper<63){
                score+=4*(p-3*(i+1));
                if(currentUpper+p>=63)score+=180;
            }
            if(i==Five&&p)score+=90;
            if(i==Chance&&p<19)score-=25;
            if(!p)score-=i==Five?42:25;
            if(score>best){best=score;choice=i;}
        }
        return best;
    }
    int scoreChoice(int level)const{
        Hand h;h.read(m.values);int choice=-1;
        if(level==1){
            int best=-1;
            for(int i=m.first();i<Cells;i++)if(m.can(i)&&h.value[i]>best){best=h.value[i];choice=i;}
        }else utility(h,choice);
        return choice;
    }
    // Enumerate count vectors. Each distinct vector represents
    // n! / product(count!) equiprobable ordered outcomes.
    int expectation(int face,int left,int* freq,int weight)const{
        static constexpr int factorial[6]={1,1,2,6,24,120};
        if(!left||face==6){
            freq[face]+=left;Hand h;h.compute(freq);int dummy=0;
            int result=utility(h,dummy)*(weight/factorial[left]);
            freq[face]-=left;return result;
        }
        int sum=0;
        for(int n=0;n<=left;n++){
            freq[face]+=n;
            sum+=expectation(face+1,left-n,freq,weight/factorial[n]);
            freq[face]-=n;
        }
        return sum;
    }
    int chooseHold(int level,Rng& mind)const{
        if(!m.throws)return 0;
        if(m.throws==3)return 31;
        Hand h;h.read(m.values);
        if(h.value[Five]&&m.can(Five))return 31;
        if(level==1){
            int keep=0;
            for(int j=0;j<5;j++)if(m.values[j]>=5||mind.pick(6)==0)keep|=1<<j;
            return keep;
        }
        if(level==2){
            for(int cat:{House,SmallRun,LargeRun,Quad})if(h.value[cat]&&m.can(cat))return 31;
            int best=0,val=1,mask=0;
            for(int j=1;j<=6;j++){
                int n=h.value[j-1]/j;
                int merit=n*6+j+int(m.can(j-1))*2;
                if(n&&merit>=best){best=merit;val=j;}
            }
            for(int i=0;i<5;++i)if(m.values[i]==val||(val>=5&&m.values[i]>=5&&!h.value[Pair]))mask|=1<<i;
            return mask;
        }
        int pick=31,choice=0,best=utility(h,choice)*7776;
        constexpr int six[]={1,6,36,216,1296,7776},fact[]={1,1,2,6,24,120};
        for(int mask=0;mask<31;++mask){
            int count=bits(mask),freq[7]={};
            for(int j=0;j<5;j++)if(mask&(1<<j))++freq[m.values[j]];
            int score=expectation(1,5-count,freq,fact[5-count])*six[count];
            if(score>best){pick=mask;best=score;}
        }
        return pick;
    }
};
} // namespace dice
