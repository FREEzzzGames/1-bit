#pragma once
#include "World.h"
namespace arcade {
inline void fighter(Screen& b,int x,int y,int t){
    b.box(x-4,y+6,3,3+t%3,tangerine);b.box(x+2,y+6,3,3+t%3,tangerine);
    b.box(x-3,y+6,1,2,lemon);b.box(x+3,y+6,1,2,lemon);
    for(int s:{-1,1}){
        b.line(x+s*2,y-2,x+s*8,y+5,aqua);b.line(x+s*2,y,x+s*8,y+6,blue);
        b.line(x+s*3,y+2,x+s*8,y+7,blue);
        b.box(x+s*7-1,y+1,2,5,ice);b.box(x+s*7-1,y,2,2,red);
        b.box(x+s*3-1,y,3,7,blue);b.box(x+s*3-1,y+3,3,2,ice);
    }
    b.box(x-2,y-3,5,10,ice);b.box(x-1,y-6,3,6,ice);b.dot(x,y-7,red);
    b.box(x-1,y-2,3,5,navy);b.box(x-1,y-1,2,3,aqua);b.box(x-1,y+5,3,1,steel);
}
inline void drone(Screen& b,int x,int y,int kind,int t,Ink c){
    int flap=t/15%2;
    for(int s:{-1,1}){
        for(int i=1;i<=5;i++){
            int y0=kind==1?abs(3-i):i-2;
            b.box(x+s*i,y-y0-2,1,5,dim(c,19));
            b.box(x+s*i,y-y0-2,1,2,c);
        }
        b.box(x+s*6,y-2+flap*2,1,6,c);b.dot(x+s*6,y+4+flap*2,lemon);
    }
    b.box(x-3,y-3,7,7,c);b.box(x-2,y-4,5,1,ice);
    b.box(x-3,y,7,2,black);b.box(x-1,y,3,1,lemon);
    if(!kind)b.box(x-1,y+4,3,1,coral);
}
struct Fleet {
    struct Raider{float x=0,y=0,dx=0;int hp=0,dive=0,flash=0;};
    struct Shot{float x=0,y=0,vx=0,vy=0;bool live=false;};
    Raider enemy[21];Shot player[18],bad[18];
    float x=67,y=192,cx=0,cy=0;
    int rows=0,remain=0,delay=0,firing=0,power=0,defeated=0;
    bool boss=false,drop=false;
    void revive(World& w){
        x=67;y=192;delay=0;w.shield=110;power=0;
        for(auto& q:bad)q.live=false;
        for(auto& q:player)q.live=false;
    }
    void start(World& w){
        static constexpr Fleet fresh{};*this=fresh;boss=w.level%3==0;rows=boss?2:(w.level%2?3:4);
        remain=5*rows+int(boss);firing=65;
        for(int j=0;j<5*rows;++j)enemy[j].hp=1+(j<5&&w.level>1);
        if(boss)enemy[20].hp=14+w.tier()*2;
        position(w);
    }
    void position(const World& w){
        float p=w.age*.025f*w.scale();
        for(int k=0;k<rows*5;++k){
            auto& e=enemy[k];if(!e.hp||e.dive)continue;
            e.x=23+22*(k%5)+10*sinf(p+k/5*.5f);
            e.y=(boss?80:47)+18*(k/5)+4*cosf(p+k%5*.6f)+low(w.age/180,16);
        }
        if(boss){enemy[20].x=67+36*sinf(p*.8f);enemy[20].y=46+6*cosf(p);}
    }
    void shoot(Shot* list,float xx,float yy,float dx,float dy){
        for(int i=0;i<18;i++)if(!list[i].live){list[i]={xx,yy,dx,dy,true};return;}
    }
    void step(World& w,Input in){
        float speed=w.pace();
        x=bound(x+in.dx()*1.88f,9.f,125.f);y=bound(y+in.dy()*1.7f,114.f,208.f);
        if(delay)--delay;
        if(power)--power;
        if(!delay&&in.on(Fire)){
            shoot(player,x,y-7,0,-3.5f);delay=10;
            if(power)for(int s:{-1,1})shoot(player,x+s*4,y-4,s*.61f,-3.25f);
            w.sound(Pip,1220,5);
        }
        position(w);
        if(--firing<=0){
            int k=w.rng.pick(21);while(!enemy[k].hp)k=(k+1)%21;
            const auto& e=enemy[k];
            shoot(bad,e.x,e.y+5,bound((x-e.x)*.009f,-.7f,.7f),1.2f*speed);
            if(boss&&enemy[20].hp)for(int s:{-1,1})shoot(bad,enemy[20].x+s*7,enemy[20].y,s*.42f,speed*1.35f);
            firing=high(15,int((39+w.rng.pick(12))/speed));
        }
        if(w.age%high(80,185-w.tier()*9)==0){
            int j=w.rng.pick(rows*5);
            for(int i=0;i<rows*5;i++,j=(j+1)%(rows*5)){
                auto& e=enemy[j];if(e.hp&&!e.dive){e.dive=1;e.dx=(x-e.x)/95;break;}
            }
        }
        for(auto& e:enemy)if(e.hp){
            if(e.flash)--e.flash;
            if(e.dive){
                e.x=bound(e.x+e.dx+.65f*cosf(e.dive*.093f),8.f,126.f);e.y+=1.17f*speed;
                ++e.dive;if(e.y>224)e.dive=0;
            }
        }
        for(auto& q:player)if(q.live){
            q.x+=q.vx;q.y+=q.vy;
            if(q.y<18||q.x<0||q.x>134){q.live=false;continue;}
            for(int j=0;j<21;j++){
                auto& e=enemy[j];
                if(!e.hp||fabsf(e.x-q.x)>(j==20?18:7)||fabsf(e.y-q.y)>(j==20?10:6))continue;
                q.live=false;e.flash=4;
                if(--e.hp==0){
                    --remain;++defeated;
                    w.explode(ir(e.x),ir(e.y),j==20?gold:pink,14);w.sound(Drum,175,7);
                    w.add(j==20?650:e.dive?150:100,ir(e.x),ir(e.y));
                    if(defeated%5==3&&!drop){cx=e.x;cy=e.y;drop=true;}
                    if(!remain){w.pass(250);return;}
                }else{w.sound(Pip,595);w.explode(ir(q.x),ir(q.y),ice,3);}
                break;
            }
        }
        if(drop){
            cy+=1.0f;
            if(cy>220)drop=false;
            else if(dist2(cx-x,cy-y)<140){drop=false;power=495;w.add(60);w.sound(Chime,915);}
        }
        for(auto& q:bad)if(q.live){
            q.x+=q.vx;q.y+=q.vy;
            if(q.y>221||q.x<0||q.x>134)q.live=false;
            else if(!w.shield&&dist2(x-q.x,y-q.y)<33){w.crash(ir(x),ir(y));return;}
        }
        if(!w.shield)for(auto& e:enemy)if(e.hp&&dist2(x-e.x,y-e.y)<96){w.crash(ir(x),ir(y));return;}
    }
    Input pilot(const World& w)const{
        float aim=67,best=500;
        for(auto& e:enemy)if(e.hp&&e.y<y){
            float d=fabsf(e.x-x)+.15f*(y-e.y);
            if(d<best){best=d;aim=e.x;}
        }
        if(drop&&cy>135&&cy<y+3&&fabsf(x-cx)<50)aim=cx;
        for(auto& q:bad)if(q.live&&q.y>y-36&&q.y<y+2&&fabsf(q.x-x)<9)aim=x+(x<60?15:-15);
        return pilotInput(Fire|direction(towards(aim-x,2),towards(174+14*sinf(w.t*.018f)-y)));
    }
    void draw(Screen& b,const World& w)const{
        b.clear(black);
        for(int j=0;j<14;j++)b.disc(113,81,61-j*4,mix(black,rgb(27,21,65),j*2));
        stars(b,w.t,3);
        b.disc(113,81,29,rgb(34,30,74));b.disc(119,85,27,rgb(16,18,44));
        for(int j=0;j<3;j++)b.line(71,99+j,133,72+j,dim(violet,8));
        for(int j=0;j<20;j++)if(enemy[j].hp){
            auto& e=enemy[j];drone(b,ir(e.x),ir(e.y),j/5%2,w.t+j,e.flash?ice:colors[(2+j/5+w.level)%8]);
        }
        auto& m=enemy[20];
        if(m.hp){
            int a=ir(m.x),d=ir(m.y);Ink c=m.flash?ice:coral;
            for(int j:{-1,1}){tile(b,a+j*12-6,d-7,12,16,c);b.box(a+j*14-2,d+4,4,8,gold);}
            tile(b,a-10,d-10,21,19,steel);b.disc(a,d,7,c);b.disc(a,d,4,lemon);
            b.meter(8,21,119,3,float(m.hp)/(14+w.tier()*2),red);
        }
        if(drop){tile(b,ir(cx)-5,ir(cy)-5,11,11,blue);b.center(ir(cy)-3,"+",ice,1,ir(cx));}
        for(auto& q:player)if(q.live){b.box(ir(q.x)-1,ir(q.y),3,7,aqua);b.box(ir(q.x),ir(q.y),1,5,ice);}
        for(auto& q:bad)if(q.live){b.box(ir(q.x)-1,ir(q.y)-3,3,6,red);b.box(ir(q.x),ir(q.y)-1,1,4,lemon);}
        if(!w.flash())fighter(b,ir(x),ir(y),w.t);
        if(power)b.meter(9,216,117,2,power/495.f,aqua);
    }
};
} // namespace arcade
