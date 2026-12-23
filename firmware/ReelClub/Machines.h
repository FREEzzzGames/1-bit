#pragma once
#include "Common.h"
namespace reel {
enum Stage:uint8_t {Base,SpinFree,SpinWheel,Expand,Fall,Collect,Respin};
constexpr int paths[5][5]={{1,1,1,1,1},{0,0,0,0,0},{2,2,2,2,2},{0,1,2,1,0},{2,1,0,1,2}};
constexpr int maxSteps=32;
struct Field {
    uint8_t icon[25]={};
    uint8_t value[25]={};
    uint32_t mask=0,glow=0,pay=0;
    int hits=0,extra=0,prizeCode=0;
    uint8_t lines=0;
    Stage kind=Base;
    uint32_t where(int code,const Machine& m)const{
        uint32_t found=0;
        for(int x=0;x<m.w;x++)for(int y=0;y<m.h;y++){
            int p=cell(x,y);if(icon[p]==code)found|=cellBit(p);
        }
        return found;
    }
    void win(uint32_t positions,int units,int qty=1){
        if(!units)return;
        pay+=uint32_t(units);mask|=positions;hits+=qty;
    }
    void fill(Rng& rng,int id){
        const auto& m=games[id];
        for(int x=0;x<m.w;x++)for(int y=0;y<m.h;y++){
            int p=cell(x,y);int k=rng.pick(1000);
            switch(id){
              case 0:icon[p]=k<210?0:k<390?1:k<550?2:k<690?3:k<810?4:k<910?5:6;break;
              case 1:icon[p]=k<47?6:rng.pick(6);break;
              case 2:icon[p]=k<87?6:rng.pick(6);break;
              case 3:icon[p]=k<53?7:rng.pick(7);break;
              case 4:icon[p]=rng.pick(6);break;
              case 6:
                icon[p]=k<42?7:k<170?6:rng.pick(6);
                if(icon[p]==6)value[p]=rng.pick(10)<7?1:2;
                break;
              case 8:icon[p]=k<91?6:rng.pick(6);break;
              case 9:icon[p]=k<94?6:rng.pick(6);break;
              default:icon[p]=rng.pick(m.n);break;
            }
        }
    }
    void linePay(int id,int n,int wild=-1,int boost=1){
        const auto& m=games[id];
        for(int j=0;j<n;j++){
            uint32_t bits=0;int len=0,key=-1,countWild=0;
            for(int x=0;x<m.w;++x){
                int p=cell(x,paths[j][x]),v=icon[p];
                if(v==wild)++countWild;
                else if(v>=6)break;
                else if(key<0)key=v;
                else if(v!=key)break;
                bits|=cellBit(p);++len;
            }
            if(len<3||(key<0&&wild<0))continue;
            int units=(key<0)?m.prize[6]:m.prize[key]*(len==3?1:len==4?3:12)*(countWild?boost:1);
            win(bits,units);lines|=uint8_t(1u<<j);
        }
    }
    void classic(){
        int a=icon[cell(0,1)],b=icon[cell(1,1)],c=icon[cell(2,1)];
        uint32_t first=cellBit(cell(0,1)),second=cellBit(cell(1,1));
        if(a==b&&b==c)win(first|second|cellBit(cell(2,1)),games[0].prize[a]);
        else if(a==b)win(first|second,40);
        else if(!a)win(first,10);
        if(pay)lines=1;
    }
    int scattered(int id,int factor){
        int biggest=0;
        for(int i=0;i<7;i++){
            uint32_t match=where(i,games[id]);int n=popCount(match);
            if(n>=5)win(match,games[id].prize[i]*factor*(n==5?1:n==6?2:n==7?4:n==8?8:16));
            biggest=high(biggest,n);
        }
        return biggest;
    }
    void cluster(uint32_t hot){
        uint32_t pending=(1u<<25)-1;
        while(pending){
            int p=digit(pending);
            uint32_t component=0,queue=cellBit(p);
            while(queue){
                int a=digit(queue);queue^=cellBit(a);
                if(!(pending&cellBit(a))||icon[p]!=icon[a])continue;
                component|=cellBit(a);pending^=cellBit(a);
                if(a%5!=0)queue|=cellBit(a-1);
                if(a%5!=4)queue|=cellBit(a+1);
                if(a>=5)queue|=cellBit(a-5);
                if(a<20)queue|=cellBit(a+5);
            }
            int size=popCount(component);
            if(size>=4)win(component,games[7].prize[icon[p]]*(size-3)*((component&hot)?2:1));
        }
        glow=hot;
    }
    void collapse(const Field& old,Rng& rng,const Machine& m){
        for(int x=0;x<m.w;x++){
            int to=m.h-1;
            for(int y=m.h-1;y>=0;--y){
                int p=cell(x,y);
                if(!(old.mask&cellBit(p)))icon[cell(x,to--)]=old.icon[p];
            }
            while(to>=0)icon[cell(x,to--)]=rng.pick(m.n);
        }
    }
    void ways(){
        for(int key=0;key<6;key++){
            int ways=1,len=0;uint32_t bits=0;
            for(int x=0;x<4;x++){
                int copies=0;
                for(int y=0;y<3;y++){
                    int p=cell(x,y);
                    if(icon[p]==key){bits|=cellBit(p);++copies;}
                }
                if(!copies)break;
                ways*=copies;++len;
            }
            if(len>=3)win(bits,ways*games[8].prize[key]*(len==4?3:1),ways);
        }
    }
    void stack(Rng& rng){
        int x=rng.pick(4),k=rng.pick(6);
        for(int y=0;y<3;y++)icon[cell(x,y)]=k;
        extra=x+1;
    }
};
struct Round {
    Field frames[maxSteps];
    int id=0,n=0,fee=0,total=0,units=0,freeCount=0,repeatCount=0,drops=0,lines=0;
    bool feature=false;
    Field& append(Stage kind){
        Field& f=frames[n++];f=Field{};f.kind=kind;return f;
    }
    void thunder(Field& f,bool bonus,Rng& rng){
        uint32_t bolts=f.where(7,games[id]);
        f.extra=1+popCount(bolts);
        int most=f.scattered(id,f.extra);
        if(f.pay&&bolts){f.glow=bolts;feature=true;}
        if(!bonus&&most>=7){
            feature=true;
            for(int i=0;i<2;++i){
                Field& next=append(SpinFree);next.fill(rng,id);thunder(next,true,rng);
            }
        }
    }
    void locked(Field& f,Rng& rng){
        const auto& m=games[id];
        f.linePay(id,5);uint32_t held=f.where(6,m);
        int count=popCount(held);
        if(count<3)return;
        feature=true;f.glow=held;
        int left=3;
        // A new seal is permanent. At most 9 additions and 3 turns per addition.
        while(left&&count<12){
            Field& a=append(Respin);
            --left;
            for(int x=0;x<4;x++)for(int y=0;y<3;y++){
                int p=cell(x,y);
                if(!(held&cellBit(p))&&rng.pick(100)<5){
                    held|=cellBit(p);++count;left=3;a.mask|=cellBit(p);
                }
                a.icon[p]=(held&cellBit(p))?6:rng.pick(6);
            }
            a.glow=held;a.extra=left;
        }
        Field& end=frames[n-1];
        end.win(held,count==12?1000:count*8);end.prizeCode=count;
    }
    void build(int game,int cost,Rng& rng){
        id=game;fee=cost;n=total=units=freeCount=repeatCount=drops=lines=0;feature=false;
        const Machine& m=games[id];
        Field& first=append(Base);first.fill(rng,id);
        switch(id){
          case 0:first.classic();feature=first.lines&&first.hits&&popCount(first.mask)==3;break;
          case 1:first.linePay(id,3,6,2);feature=(first.mask&first.where(6,m))!=0;break;
          case 2:{
            first.linePay(id,5);
            uint32_t rings=first.where(6,m);
            if(popCount(rings)>=3){
                feature=true;first.glow=rings;
                auto& w=append(SpinWheel);
                w.extra=rng.pick(8);w.win(0,wheels[w.extra]);
            }
            break;
          }
          case 3:thunder(first,false,rng);break;
          case 4:{
            if(rng.pick(100)<17){
                feature=true;int col=1+rng.pick(3),pos=cell(col,rng.pick(3));
                first.icon[pos]=6;first.glow=cellBit(pos);
                auto& duel=append(Expand);memcpy(duel.icon,first.icon,sizeof(duel.icon));
                for(int j=0;j<3;j++){int p=cell(col,j);duel.icon[p]=6;duel.glow|=cellBit(p);}
                duel.extra=rng.pick(10)<7?2:3;duel.prizeCode=col;
                duel.linePay(id,5,6,duel.extra);
            }else first.linePay(id,5);
            break;
          }
          case 5:case 7:{
            uint32_t hot=0;
            for(int i=0;i<8;i++){
                Field& a=frames[n-1];
                if(id==5){a.extra=low(i+1,5);a.scattered(id,a.extra);}
                else a.cluster(hot);
                if(!a.mask||i==7)break;
                hot|=a.mask;feature=true;
                Field& b=append(Fall);b.collapse(a,rng,m);
            }
            break;
          }
          case 6:{
            first.linePay(id,5);
            uint32_t pearls=first.where(6,m),anchors=first.where(7,m);
            if(anchors&&pearls){
                feature=true;first.glow=anchors|pearls;
                auto& f=append(Collect);
                memcpy(f.icon,first.icon,sizeof(f.icon));memcpy(f.value,first.value,sizeof(f.value));
                for(int i=0;i<25;i++)if(pearls&cellBit(i))f.extra+=first.value[i];
                f.win(pearls|anchors,f.extra*5);
            }
            break;
          }
          case 8:{
            if(rng.pick(100)<21)first.stack(rng);
            first.ways();
            uint32_t sky=first.where(6,m);
            if(popCount(sky)>=3){
                feature=true;first.glow=sky;
                for(int i=0;i<3;i++){Field& f=append(SpinFree);f.fill(rng,id);f.stack(rng);f.ways();}
            }
            break;
          }
          case 9:locked(first,rng);break;
        }
        for(int i=0;i<n;++i){
            auto& f=frames[i];units+=int(f.pay);lines+=f.hits;
            if(f.kind==SpinFree)++freeCount;
            if(f.kind==Respin)++repeatCount;
            if(f.kind==Fall)++drops;
        }
        total=units*(fee/10);
    }
};
} // namespace reel
