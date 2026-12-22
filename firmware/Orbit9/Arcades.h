#pragma once
#include "Common.h"

namespace orbit {
struct Pool {
    struct Marble {V p,v;bool live=true;};
    Marble marbles[11];
    V hole[6];
    int shots=0,quiet=0,clickWait=0;
    float aim=-quarter,power=0;
    bool moving=false,charging=false;
    void reset(){
        shots=quiet=clickWait=0;moving=charging=false;aim=-quarter;power=0;
        marbles[0]={{0,36},{},true};
        for(int i=0;i<6;i++)hole[i]=polar(i*tau/6,55);
        int k=1;
        for(int row=0;row<4;row++)for(int j=0;j<=row;j++)
            marbles[k++]={{(j-row*.5f)*9.35f,-5.f-row*8.15f},{},true};
    }
    void placeCue(){
        // Recover a scratch without placing two balls on top of each other.
        for(int i=0;i<40;i++){
            V p={float((i%5-2)*14),float(38-(i/5)*11)};
            if(!i)p={0,36};
            if(p.len2()>48*48)continue;
            bool free=true;
            for(int j=1;j<=10;j++)if(marbles[j].live&&(marbles[j].p-p).len2()<100)free=false;
            if(free){marbles[0]={p,{},true};return;}
        }
        marbles[0]={{0,0},{},true};
    }
    void aimNear(){
        float best=1.e6f;
        for(int j=1;j<=10;j++)if(marbles[j].live){
            V v=marbles[j].p-marbles[0].p;
            if(v.len2()<best){best=v.len2();aim=atan2f(v.y,v.x);}
        }
    }
    void tick(Session& s,const Input& in){
        if(!moving){
            if(in.hit(Up))aimNear();
            aim=angleWrap(aim+in.dx()*(in.on(Down)?.43f:2.55f)*step);
            if(in.on(press)){
                charging=true;power=fminf(1,power+step*1.35f);
            }else if(charging){
                marbles[0].v=polar(aim,130+295*power);
                charging=false;moving=true;quiet=0;power=0;
                shots=bound(shots+1,0,9999);s.sound(Click,360);
            }
            return;
        }
        if(clickWait)--clickWait;
        // Two substeps at 120 Hz, maximum launch travel below two pixels.
        for(int sub=0;sub<2;++sub){
            for(auto& m:marbles)if(m.live)m.p=m.p+m.v*(step*.5f);
            for(int i=0;i<11;++i){
                auto& a=marbles[i];if(!a.live)continue;
                for(int j=i+1;j<11;++j){
                    auto& b=marbles[j];if(!b.live)continue;
                    V delta=b.p-a.p;
                    if(delta.len2()>=81)continue;
                    V n=delta.unit(),shift=n*((9.002f-delta.len())*.5f);
                    a.p=a.p-shift;b.p=b.p+shift;
                    float approach=(a.v-b.v).dot(n);
                    if(approach<=0)continue;
                    a.v=a.v-n*(.978f*approach);b.v=b.v+n*(.978f*approach);
                    if(!clickWait&&approach>21){
                        s.sound(Click,470+int(approach*.77f));clickWait=4;
                    }
                }
                if(a.p.len2()>48*48){
                    for(V h:hole)if((a.p-h).len2()<39.f){
                        a.live=false;a.v={};s.burst(h,i?s.a:red,7,43);
                        if(i){++s.score;s.sound(Pluck,520+s.score*33,6);}
                        else s.sound(Click,220,6);
                        break;
                    }
                    if(a.live&&a.p.len2()>57*57){
                        V n=a.p.unit();a.p=n*57;
                        float speed=a.v.dot(n);
                        if(speed>0)a.v=a.v-n*(1.9f*speed);
                        if(speed>35&&!clickWait){s.sound(Click,289);clickWait=5;}
                    }
                }
                if(!a.live)continue;
                float v=a.v.len();
                if(v<2)a.v={};
                else a.v=a.v*(.9976f-.109f/v);
            }
        }
        bool still=true;
        for(auto& m:marbles)if(m.live&&m.v.len2()>1)still=false;
        quiet=still?quiet+1:0;
        if(quiet>=8){
            moving=false;
            if(!marbles[0].live)placeCue();
            if(s.score==10)s.finished=true;
            else aimNear();
        }
    }
    float sight()const{
        V n=polar(aim),p=marbles[0].p;
        float b=n.dot(p),len=-b+sqrtf(fmaxf(0,b*b+57*57-p.len2()));
        for(int i=1;i<=10;i++)if(marbles[i].live){
            V v=marbles[i].p-p;float proj=n.dot(v),disc=81-v.len2()+proj*proj;
            if(proj>0&&disc>0)len=fminf(len,proj-sqrtf(disc));
        }
        return fmaxf(0,len);
    }
    void draw(Screen& d,const Session& s)const{
        for(auto h:hole){
            ball(d,h,6,dim(s.a,13));ball(d,h,5,0);
        }
        if(!moving){
            V p=marbles[0].p,n=polar(aim);float range=sight();
            stroke(d,p,p+n*range,dim(s.a,charging?25:16));
            V target=hub+p+n*range;
            d.ring(ir(target.x),ir(target.y),4,dim(s.a,15));
            if(charging)arc(d,64,-quarter,tau*power,red);
        }
        for(int i=10;i>=0;--i)if(marbles[i].live){
            auto& m=marbles[i];Ink ink=i?s.b:red;
            if(m.v.len2()>45*45)stroke(d,m.p,m.p-m.v*.033f,dim(ink,12));
            ball(d,m.p,4,ink);ball(d,m.p+V{-1,-2},1,mix(ink,ice,14));
        }
    }
};

struct Dino {
    struct Rock {float a;int height;bool passed;};
    Rock rocks[3];
    float y=0,vy=0,angle=0;
    int buffer=0;
    static constexpr V planet{0,10};
    static constexpr float rad=40;
    void reset(){
        y=vy=angle=0;buffer=0;
        for(int i=0;i<3;i++)rocks[i]={1.92f+tau*i/3,5+i,false};
    }
    float rate(const Session& s)const{return fminf(3.47f,1.63f+s.score*.071f);}
    bool approaching(const Session& s)const{
        for(auto r:rocks)if(!r.passed&&r.a>0&&r.a<rate(s)*.253f)return true;
        return false;
    }
    void tick(Session& s,const Input& in){
        if(in.hit(press|Up)||in.shake)buffer=13;
        if(buffer&&y<=0){
            vy=148;buffer=0;s.sound(Boing,738);
        }
        if(buffer)--buffer;
        vy-=566*step;
        if(in.on(Down))vy-=610*step;
        y+=vy*step;
        if(y<=0)y=vy=0;
        float delta=step*rate(s);angle=angleWrap(angle-delta);
        for(auto& r:rocks){
            r.a-=delta;
            if(r.a< -1.5f){
                r.a+=tau;
                r.height=4+s.rng.pick(5);r.passed=false;
            }
            if(fabsf(r.a)<.136f&&y<r.height-1){
                s.finished=true;s.sound(Shard,251);s.burst({0,-33},s.a,11);
                return;
            }
            if(!r.passed&&r.a<-.136f){
                r.passed=true;s.score=bound(s.score+1,0,999999);s.sound(Pluck,760+s.score%5*60);
            }
        }
    }
    void draw(Screen& d,const Session& s)const{
        for(int i=0;i<39;i++){
            int u=(i*67+i*i*7)%119-59,v=(i*47+i*i*5)%109-54;
            if(u*u+v*v<61*61)d.dot(67+u,116+v,dim(s.a,4+i%9));
        }
        d.disc(67,126,40,dim(s.a,2));d.ring(67,126,40,dim(s.a,21));
        for(int i=0;i<32;i++){
            V pos=planet+polar(angle+i*tau/32,37-i%2);
            ball(d,pos,i%8==0?1:0,dim(s.a,9+i%3));
        }
        for(auto r:rocks){
            V n=polar(r.a-quarter),t={-n.y,n.x},p=planet+n*rad;
            for(int j=0;j<r.height;++j){
                float half=(1.f-float(j)/r.height)*3.95f;
                d.seg(hub+p+n*j-t*half,hub+p+n*j+t*half,j>r.height-3?s.b:dim(s.a,21));
            }
        }
        static const char* sprite[]={
          "...........#####.", "..........#######","..........##.####",
          "..........#######", ".........#####...", "........######...",
          "#......#####.....", "##...#########...", ".###########.#...",
          "..#########......", "...#######.......", "....#####........"};
        int foot=86-ir(y);
        for(int j=0;j<12;++j)for(int i=0;i<17;i++)if(sprite[j][i]=='#')
            d.dot(58+i,foot-15+j,s.b);
        for(int leg=0;leg<2;leg++){
            int x=63+leg*4,h=(y>0||(s.ticks/12+leg)%2)?2:4;
            d.box(x,foot-4,2,h,s.b);d.box(x,foot-5+h,3,1,s.b);
        }
        d.number(67,108,s.score,s.b,2,2);
        d.center(129,"ПРЫЖКИ",dim(s.a,18));
    }
};
} // namespace orbit
