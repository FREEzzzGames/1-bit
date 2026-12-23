#pragma once
#include "World.h"
namespace arcade {
struct Ball {
    float x=67,y=185,vx=0,vy=0;
    bool alive=false;
    V trail[6];
    void reset(float cx=67,float cy=185,float sx=0,float sy=0,bool active=false){
        x=cx;y=cy;vx=sx;vy=sy;alive=active;
        for(auto& p:trail){p.x=0;p.y=0;}
    }
    void trace(){
        for(int i=5;i>0;--i)trail[i]=trail[i-1];
        trail[0]={x,y};
    }
    void show(Screen& b,Ink c)const{
        for(int j=5;j>=0;--j)if(trail[j].y>0)b.disc(ir(trail[j].x),ir(trail[j].y),j<3?2:1,dim(c,26-j*4));
        b.disc(ir(x),ir(y),3,c);b.disc(ir(x),ir(y),2,ice);
    }
    void sides(World& w){
        if((x<5&&vx<0)||(x>129&&vx>0)){
            x=bound(x,5.f,129.f);vx=-vx;w.sound(Pip,460,5);
        }
    }
};
struct Breakout {
    struct Drop {float x=0,y=0;int kind=0;};
    Ball balls[3];Drop gifts[5];
    uint8_t tiles[10][8]={};
    float x=67,v=0;
    int left=0,wide=0,pierce=0,hits=0,chain=0;
    bool serve=true;
    int half()const{return wide?23:14;}
    void revive(World&){
        for(auto& ball:balls)ball.reset();
        for(auto& e:gifts)e.kind=0;
        x=67;v=0;wide=pierce=chain=0;serve=true;
    }
    void start(World& w){
        static constexpr Breakout fresh{};*this=fresh;
        int n=low(10,6+(w.level-1)%5);
        for(int j=0;j<n;j++)for(int i=0;i<8;i++){
            int side=low(i,7-i);
            if((w.level%3==1&&j%3==0&&side==0)||(w.level%3==2&&side==j%4)||(w.level%3==0&&j%3==1&&side>0))continue;
            tiles[j][i]=1+(w.level>1&&j<3&&(i+j)%3==0);
            ++left;
        }
    }
    void power(int k,World& w){
        if(k==1)wide=580;
        if(k==2){
            Ball src;
            for(auto& q:balls)if(q.alive){src=q;break;}
            if(src.alive){
                int d=1;
                for(auto& q:balls)if(!q.alive){q=src;q.vx=1.48f*d;q.vy=-1.87f;d=-d;}
            }
        }
        if(k==3)pierce=375;
        w.add(45);w.sound(Chime,980);
    }
    void collide(World& w,Ball& q,float ox,float oy){
        int i=bound((ir(q.x)-4)/16,0,7),j=bound((ir(q.y)-35)/10,0,9);
        for(int y=high(0,j-1);y<=low(9,j+1);++y)for(int x0=high(0,i-1);x0<=low(7,i+1);++x0){
            auto& t=tiles[y][x0];if(!t)continue;
            int x1=4+x0*16,y1=35+10*y;
            if(q.x<x1-2||q.x>x1+16||q.y<y1-2||q.y>y1+10)continue;
            if(!pierce){
                if((ox<x1-2||ox>x1+16)&&oy>=y1-2&&oy<=y1+10)q.vx=-q.vx;
                else q.vy=-q.vy;
                q.x=ox;q.y=oy;
            }
            if(pierce||--t==0){
                t=0;--left;++hits;++chain;
                w.add(45+5*low(chain,10));w.explode(x1+7,y1+4,colors[(y+w.level)%9],7);
                if(hits%6==2)for(auto& g:gifts)if(!g.kind){g={float(x1+7),float(y1+4),1+((hits-2)/6)%3};break;}
                if(!left)w.pass(300);
            }
            w.sound(Pip,630+low(6,chain)*102);
            return;
        }
    }
    void step(World& w,Input in){
        if(wide)--wide;
        if(pierce)--pierce;
        v=approach(v,in.dx()*2.68f,.84f);x=bound(x+v,float(half()+2),float(132-half()));
        if(serve){
            if(in.hit(Fire)){
                balls[0].reset(x,195,bound(1.0f+v*.45f,-1.6f,1.6f),-1.95f,true);
                w.sound(Pip,710);serve=false;
            }
            return;
        }
        for(auto& g:gifts)if(g.kind){
            g.y+=1.03f;
            if(fabsf(g.x-x)<=half()+3&&g.y>=198&&g.y<209){power(g.kind,w);g.kind=0;}
            if(g.y>221)g.kind=0;
        }
        int live=0;
        for(auto& q:balls)if(q.alive){
            q.trace();
            float factor=w.scale()*(1+.035f*w.tier());
            for(int i=0;i<3;i++){
                float ox=q.x,oy=q.y;
                q.x+=q.vx*factor/3;q.y+=q.vy*factor/3;
                q.sides(w);
                if(q.y<=23&&q.vy<0){q.vy=-q.vy;q.y=23;}
                if(q.y<140)collide(w,q,ox,oy);
                if(w.event!=Running)return;
                if(q.vy>0&&q.y>=197&&oy<197&&fabsf(q.x-x)<half()+3){
                    q.y=196.9f;
                    q.vx=bound((q.x-x)*1.76f/half()+.21f*v,-2.14f,2.14f);
                    if(fabsf(q.vx)<.13f)q.vx=.23f;
                    q.vy=-sqrtf(5.85f-q.vx*q.vx);
                    chain=0;w.sound(Pip,505);w.explode(ir(q.x),199,aqua,4);
                }
            }
            if(q.y>221)q.alive=false;
            live+=q.alive;
        }
        if(!live)w.crash(ir(x),201);
    }
    Input pilot(const World& w)const{
        float target=67,dist=1000;
        for(auto& g:gifts)if(g.kind)target=g.x;
        for(auto& q:balls)if(q.alive&&q.vy>0){
            float d=197-q.y;
            if(d<dist){dist=d;target=q.x+q.vx*low(7,int(d/q.vy))+7*sinf(w.t*.014f);}
        }
        return pilotInput(direction(towards(target-x,3)),serve?uint32_t(Fire):0u);
    }
    void draw(Screen& b,const World& w)const{
        b.clear(navy);
        for(int i=0;i<14;i++)b.box(3+10*i,18,1,205,rgb(20,25,48));
        for(int j=0;j<20;j++)b.box(2,20+j*10,131,1,rgb(20,25,48));
        for(int i:{0,132})b.box(i,18,3,200,dim(aqua,10));
        for(int j=0;j<10;j++)for(int i=0;i<8;i++)if(tiles[j][i]){
            int l=4+16*i,y=35+10*j;Ink c=colors[(j+w.level)%9];bar(b,l,y,15,9,c);
            if(tiles[j][i]==2){b.box(l+2,y,2,8,ice);b.box(l+11,y,2,8,ice);}
            if((w.t/4-j*2-i)%76==0)b.box(l+5,y+2,3,5,ice);
        }
        for(auto& g:gifts)if(g.kind){
            Ink c=g.kind==1?aqua:g.kind==2?pink:gold;
            tile(b,ir(g.x)-6,ir(g.y)-5,13,11,c);
            b.center(ir(g.y)-3,g.kind==1?"+":g.kind==2?"3":"!",black,1,ir(g.x));
        }
        for(auto& q:balls)if(q.alive)q.show(b,pierce?gold:aqua);
        if(serve){bead(b,ir(x),195,aqua);b.center(160,"SPACE  ПУСК",lemon);}
        bar(b,ir(x)-half(),200,2*half()+1,8,ice);
        for(int i:{-1,1})tile(b,ir(x)+i*(half()-2)-2,200,5,7,coral);
        if(pierce||wide)b.meter(18,215,99,3,pierce?pierce/375.f:wide/580.f,pierce?gold:aqua);
    }
};
struct Duel {
    Ball ball;
    float x=67,bot=67,v=0,bv=0;
    int goals=0,charge=120,boost=0,rally=0;
    bool serve=true;
    void revive(World&){
        x=bot=67;v=bv=0;serve=true;ball.reset();rally=boost=0;charge=120;
    }
    void start(World& w){static constexpr Duel fresh{};*this=fresh;revive(w);}
    void step(World& w,Input in){
        v=approach(v,2.6f*in.dx(),.76f);x=bound(x+v,17.f,117.f);
        if(serve){
            if(in.hit(Fire)){serve=false;ball.reset(x,190,.93f+.1f*v,-2.1f,true);w.sound(Pip,720);}
            return;
        }
        if(boost)--boost;
        if(charge<120)++charge;
        if(in.hit(Fire)&&charge==120){boost=25;charge=0;w.sound(Chime,620);}
        auto& q=ball;
        float aim=q.vy<0?q.x+q.vx*(1+w.skill*2)+7*sinf(w.t*.05f):67;
        float maxv=.82f+.24f*w.skill+.075f*w.tier();
        bv=approach(bv,towards(aim-bot,2)*maxv,.31f);bot=bound(bot+bv,15.f,119.f);
        q.trace();
        for(int sub=0;sub<3;++sub){
            float oy=q.y;q.x+=q.vx/3;q.y+=q.vy/3;q.sides(w);
            bool mine=oy<194&&q.y>=194&&fabsf(q.x-x)<=18;
            bool theirs=oy>46&&q.y<=46&&fabsf(q.x-bot)<=16;
            if(mine||theirs){
                float contact=q.x-(mine?x:bot);
                bool smash=mine&&boost;
                float speed=smash?4.8f:2.52f+.081f*low(12,rally)+w.skill*.13f;
                q.vx=bound(contact*.129f+(mine?v:bv)*.37f,-speed*.83f,speed*.83f);
                if(smash&&fabsf(q.vx)<1.9f)q.vx=(q.x<67?1.f:-1.f)*1.95f;
                if(fabsf(q.vx)<.27f)q.vx=w.rng.pick(2)?.39f:-.39f;
                q.vy=(mine?-1:1)*sqrtf(speed*speed-q.vx*q.vx);
                ++rally;w.sound(Pip,smash?1200:mine?780:540);
                if(mine){w.add(smash?55:20);boost=0;}
                w.explode(ir(q.x),ir(q.y),mine?aqua:pink,smash?15:5);
            }
        }
        if(q.y>220)w.crash(ir(x),201);
        if(q.y<20){
            ++goals;w.add(170,67,65);w.sound(Chime,925);w.explode(ir(q.x),26,lemon);
            if(goals>=5)w.pass(300);else revive(w);
        }
    }
    Input pilot(const World&)const{
        return pilotInput(direction(towards(ball.x+ball.vx*2-x,3)),serve||(ball.y>152&&ball.vy>0&&charge>=120)?uint32_t(Fire):0u);
    }
    void draw(Screen& b,const World& w)const{
        b.clear(rgb(14,9,33));Ink court=rgb(52,41,90);
        for(int i=0;i<12;i++){
            b.line(67+(i-6)*11,120,67+(i-6)*17,18,court);
            b.line(67+(i-6)*11,120,67+(i-6)*17,221,court);
        }
        for(int s:{-1,1})for(int j=1;j<6;j++){
            b.box(0,120+s*(j*12+j*j),135,1,court);
        }
        b.ring(67,120,28,court);b.ring(67,120,26,court);
        for(int i=0;i<135;i+=8)b.box(i,120,4,1,violet);
        for(int i:{1,132}){b.box(i,23,2,97,pink);b.box(i,120,2,97,aqua);}
        for(int i=0;i<5;i++)b.disc(43+12*i,27,3,goals>i?gold:dull);
        bar(b,ir(bot)-13,36,27,8,pink);bar(b,ir(x)-15,197,31,8,boost?gold:aqua);
        b.meter(21,212,93,3,charge/120.f,charge==120?gold:dull);
        if(serve){
            b.center(142,"SPACE  ПОДАЧА",ice);bead(b,ir(x),191,aqua);
        }else ball.show(b,fabsf(ball.vy)>3.65f?gold:aqua);
        if(rally>1)b.number(68,85,rally,dim(ice,15),2);
        (void)w;
    }
};
} // namespace arcade
