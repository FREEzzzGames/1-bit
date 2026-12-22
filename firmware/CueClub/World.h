#pragma once
#include "Common.h"

namespace cue {
enum Discipline {
    Eight, Nine, Ten, Seven, Blackball, Continuous, Rotation, Banks, OnePocket, ThreeBall,
    FreePyr, Moscow, Neva, Classic, Snooker, SixRed, English,
    Straight, OneRail, ThreeRail, Korean, Pins, Bumper, Circle
};
static_assert(Circle+1==styles,"catalog");
constexpr int capacity=22;
constexpr float edgeX=46,edgeY=92,ringR=53;
struct Ball {
    V p,v;
    bool live=false;
    float roll=0;
};
struct Report {
    int first=-1,second=-1,rails=0,beforeSecond=0,potted=0,pins=0,cannon=0;
    uint32_t touched=0,railMask=0;
    bool after=false,ownPin=false;
    uint8_t pocket[capacity]={},order[capacity]={};
    bool sunk(int i)const{return i>=0&&i<capacity&&pocket[i]!=0;}
    void contact(int n){
        if(touched&(1u<<n))return;
        touched|=1u<<n;
        if(first<0)first=n;
        else if(second<0){second=n;beforeSecond=rails;}
    }
};
struct Stopper {V p;float r;};
struct World {
    Ball ball[capacity];
    Stopper post[12];
    V hole[6];
    int mode=Eight,n=16,cueId=0,pockets=6,posts=0;
    float r=3.35f,mouth=5.2f,english=0,follow=0;
    Report log;
    int waitClick=0,settled=0,elapsed=0;
    bool moving=false;
    bool pyramid()const{return mode>=FreePyr&&mode<=Classic;}
    bool snooker()const{return mode==Snooker||mode==SixRed;}
    bool carom()const{return mode>=Straight&&mode<=Pins;}
    bool groups()const{return mode==Eight||mode==Blackball;}
    bool ordered()const{return mode==Nine||mode==Ten||mode==Seven||mode==Rotation;}
    bool splitCue()const{return carom()||mode==English;}
    bool active(int i)const{return i>=0&&i<n&&ball[i].live;}
    Ball& striker(){return ball[cueId];}
    const Ball& striker()const{return ball[cueId];}
    int live(int lo=0,int hi=capacity-1)const{
        int q=0;for(int i=lo;i<n&&i<=hi;i++)q+=ball[i].live;
        return q;
    }
    int low(int start=1)const{
        for(int i=start;i<n;i++)if(ball[i].live)return i;
        return -1;
    }
    static V pin(int i){
        constexpr V sites[5]={{0,0},{-9,0},{9,0},{0,-9},{0,9}};
        return sites[i];
    }
    void put(int id,V p){ball[id]={p,{},true,0};}
    bool bounded(V p)const{
        if(mode==Circle)return p.len2()<=ringR*ringR;
        return fabsf(p.x)<=edgeX&&fabsf(p.y)<=edgeY;
    }
    bool clear(V p,int self=-1)const{
        if(!bounded(p))return false;
        for(int i=0;i<n;++i)if(i!=self&&ball[i].live&&(ball[i].p-p).len2()<4.02f*r*r)return false;
        for(int i=0;i<pockets;++i)if((hole[i]-p).len()<mouth+.4f)return false;
        for(int i=0;i<posts;++i)if((post[i].p-p).len()<post[i].r+r+.25f)return false;
        if(mode==Pins)for(int i=0;i<5;i++)if((pin(i)-p).len()<r+1.6f)return false;
        return true;
    }
    V spot(int i)const{
        if(snooker()){
            constexpr V colors[7]={{-9,59},{17,52},{-17,52},{0,52},{0,0},{0,-34},{0,-79}};
            return i<=6?colors[i]:V{0,-41};
        }
        if(mode==Bumper)return {0,i<5?68.f:-68.f};
        if(splitCue())return i==2?V{0,-49}:i==1?V{12,48}:V{-12,48};
        if(mode==Circle)return i?V{0,-9}:V{0,31};
        return i?V{0,-46}:V{0,51};
    }
    // Search outwards from a spot. No overlapping replacements or lost balls.
    void replace(int i,V p){
        ball[i].live=false;
        if(clear(p,i)){put(i,p);return;}
        if(snooker()&&i>0&&i<7)for(int j=6;j>=1;--j)if(clear(spot(j),i)){put(i,spot(j));return;}
        for(int k=1;k<=28;k++)for(int sign:{1,-1}){
            V t=p+V{0,sign*k*(r*2+.1f)};
            if(clear(t,i)){put(i,t);return;}
        }
        for(int y=88;y>=-88;y-=4)for(int x=-44;x<=44;x+=4){
            V t={float(x),float(y)};
            if(clear(t,i)){put(i,t);return;}
        }
    }
    void replace(int i){replace(i,spot(i));}
    void rack(int id){
        mode=id;n=16;pockets=6;posts=cueId=0;moving=false;log=Report{};
        for(auto& b:ball)b=Ball{};
        r=pyramid()?3.7f:snooker()?2.9f:splitCue()?3.65f:mode==Circle?4.f:3.35f;
        mouth=pyramid()?3.82f:snooker()?4.33f:mode==Circle?6.6f:5.42f;
        for(int i=0;i<6;i++)hole[i]={i%2?edgeX+.55f:-edgeX-.55f,(i/2-1)*(edgeY+.55f)};
        if(splitCue()){
            n=mode==Korean?4:3;pockets=carom()?0:6;
            for(int i=0;i<3;i++)put(i,spot(i));
            if(mode==Korean){put(1,{8,-58});put(2,{-13,-19});put(3,{14,19});}
            if(mode==Pins){put(1,{13,-51});put(2,{-17,-32});}
            return;
        }
        if(mode==Bumper){
            n=10;pockets=2;mouth=6.5f;hole[0]={0,-81};hole[1]={0,81};
            for(int side:{-1,1}){
                for(int sign:{-1,1}){
                    post[posts++]={{13.f*sign,81.f*side},3.8f};
                    post[posts++]={{18.f*sign,6.f*side},4.2f};
                    post[posts++]={{6.f*sign,18.f*side},4.2f};
                }
                int base=side==1?0:5;put(base,{0,65.f*side});
                for(int j=0;j<4;j++)put(base+1+j,{(j<2?-1.f:1.f)*(24+(j%2)*12),80.f*side});
            }
            return;
        }
        if(mode==Circle)for(int i=0;i<6;i++)hole[i]=polar(i*tau/6,51);
        if(mode==Nine||mode==Banks)n=10;
        if(mode==Ten||mode==Circle)n=11;
        if(mode==ThreeBall)n=4;
        put(0,spot(0));
        float span=2*r+.055f;
        if(mode==Seven){
            n=8;put(7,{0,-46});
            for(int i=1;i<=6;i++)put(i,ball[7].p+polar(quarter+(i-1)*tau/6,span));
            return;
        }
        if(snooker()){
            n=mode==Snooker?22:13;
            for(int i=1;i<=6;i++)put(i,spot(i));
        }
        constexpr int arrangement[15]={1,10,3,12,8,7,6,14,2,11,5,13,4,15,9};
        int k=0,qty=snooker()?n-7:n-1;
        V apex=snooker()?V{0,-41}:spot(1);
        for(int row=0;k<qty;row++){
            int width=(n==10&&row>2)?5-row:row+1;
            for(int j=0;j<width&&k<qty;j++,k++){
                int number=snooker()?k+7:n==16?arrangement[k]:k+1;
                if((mode==Nine||mode==Ten)&&(number==5||number==n-1))number=number==5?n-1:5;
                put(number,apex+V{(j-(width-1)*.5f)*span,-.866026f*row*span});
            }
        }
    }
    void shoot(float aim,float power,int side=0,int lift=0){
        log=Report{};elapsed=waitClick=settled=0;moving=true;
        float mag=64+bound(power,0.f,1.f)*480;
        striker().v=polar(aim,mag);english=side*.5f;follow=lift*.5f;
    }
    void knock(int i,V n,Session* s){
        Ball& b=ball[i];float approaching=-n.dot(b.v);
        if(approaching<.1f)return;
        b.v=(b.v+n*(1.858f*approaching))*.986f;
        if(i==cueId){
            b.v=b.v+toward(n)*(english*approaching*.195f);
            english*=.57f;follow*=.6f;++log.rails;
        }
        if(log.first>=0)log.after=true;
        log.railMask|=1u<<i;
        if(s&&waitClick==0&&approaching>26){s->sound(Click,245+int(approaching*.36f),1,s->a);waitClick=4;}
    }
    void bounds(int i,Session* s){
        Ball& b=ball[i];
        if(pockets&&((mode==Circle||mode==Bumper)||fabsf(b.p.x)>edgeX-mouth)){
            for(int h=0;h<pockets;++h)if((b.p-hole[h]).len2()<mouth*mouth){
                b.live=false;b.v={};log.order[log.potted++]=i;log.pocket[i]=h+1;
                if(s){s->sound(Click,222,2);s->sound(Pluck,371+54*log.potted,3,i==cueId?red:amber);}
                return;
            }
        }
        if(mode==Circle){
            if(b.p.len2()>ringR*ringR){V normal=b.p.unit();b.p=normal*ringR;knock(i,normal*(-1),s);}
            return;
        }
        if(fabsf(b.p.x)>edgeX){float dir=copysignf(1,b.p.x);b.p.x=dir*edgeX;knock(i,{-dir,0},s);}
        if(fabsf(b.p.y)>edgeY){float dir=copysignf(1,b.p.y);b.p.y=dir*edgeY;knock(i,{0,-dir},s);}
        for(int j=0;j<posts;j++){
            V delta=b.p-post[j].p;float rad=r+post[j].r;
            if(delta.len2()<rad*rad){V normal=delta.unit();b.p=post[j].p+normal*rad;knock(i,normal,s);}
        }
        if(mode==Pins)for(int j=0;j<5;j++)if(!(log.pins&(1<<j))&&(b.p-pin(j)).len2()<(r+1.4f)*(r+1.4f)){
            log.pins|=1<<j;if(i==cueId)log.ownPin=true;
            b.v=b.v*.95f;if(s)s->sound(Click,867,4);
        }
    }
    void collision(int i,int j,Session* s){
        Ball &a=ball[i],&b=ball[j];V delta=b.p-a.p;
        if(delta.len2()>=r*r*4)return;
        V normal=delta.unit();
        V shift=normal*((2*r+.001f-delta.len())*.5f);
        a.p=a.p-shift;b.p=b.p+shift;
        float approach=(a.v-b.v).dot(normal);
        if(approach<=0)return;
        a.v=a.v-normal*(.986f*approach);b.v=b.v+normal*(.986f*approach);
        if(i==cueId||j==cueId){
            int other=i==cueId?j:i;
            if(log.first<0){
                V nrm=normal*(i==cueId?1.f:-1.f);
                striker().v=striker().v+nrm*(follow*.39f*approach);
                V throwV=toward(nrm)*(english*approach*.034f);
                striker().v=striker().v-throwV;ball[other].v=ball[other].v+throwV;
                follow=0;english*=.8f;
            }
            log.contact(other);
            if(mode==Pins&&other==2&&!log.cannon)log.cannon=4;
        }else if(mode==Pins&&!log.cannon)log.cannon=3;
        if(s&&!waitClick&&approach>14){
            s->sound(Click,455+int(fminf(501,approach*1.35f)),0,ice);waitClick=3;
        }
    }
    bool tick(Session* s=nullptr){
        if(!moving)return false;
        if(waitClick)--waitClick;
        ++elapsed;
        // Three fixed substeps keep maximum travel below half a ball radius.
        for(int sub=0;sub<3;++sub){
            for(int i=0;i<n;++i)if(ball[i].live){
                auto& b=ball[i];
                b.p=b.p+b.v*(step/3);bounds(i,s);
            }
            for(int i=0;i<n;++i)if(ball[i].live)
                for(int j=i+1;j<n;++j)if(ball[j].live)collision(i,j,s);
        }
        bool quiet=true;
        for(int i=0;i<n;++i)if(ball[i].live){
            auto& b=ball[i];float mag=b.v.len();
            if(mag<1.8f)b.v={};
            else{
                quiet=false;b.roll=angleWrap(b.roll+mag*step/r);
                b.v=b.v*(.9942f-.33f/mag);
            }
        }
        follow*=.976f;english*=.993f;settled=quiet?settled+1:0;
        if(settled>=5||elapsed>=900){
            for(auto& b:ball)b.v={};
            moving=false;return true;
        }
        return false;
    }
};
} // namespace cue
