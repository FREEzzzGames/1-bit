#pragma once
#include "Catalog.h"

namespace cue {
constexpr Ink ivory=rgb(255,244,215),ruby=rgb(255,55,61),yolk=rgb(255,207,30),
    coal=rgb(20,25,40),chalk=rgb(235,249,255),wood=rgb(123,63,40),steel=rgb(148,185,199);
constexpr Ink cloth[6]={rgb(9,124,102),rgb(16,109,166),rgb(143,37,57),rgb(98,66,167),rgb(55,67,86),rgb(8,142,144)};
constexpr Ink ballColors[]={chalk,yolk,rgb(29,109,253),ruby,rgb(159,84,255),rgb(251,106,13),
    rgb(23,192,103),rgb(159,30,63),coal};
constexpr Ink snookInk[]={chalk,yolk,rgb(62,202,73),rgb(153,81,39),rgb(43,124,255),pink,coal,ruby};
inline int tableSkin(int mode,int theme){
    if(theme)return theme;
    if(mode==Circle)return 4;
    if(mode==Bumper||mode==Pins)return 2;
    if(mode>=Straight)return 5;
    if(mode==Blackball||mode==Banks)return 2;
    if(mode<=ThreeBall)return 1;
    return 0;
}
inline Ink colorOf(int id,int i){
    if(id==Bumper)return i<5?ruby:chalk;
    if(id==Circle)return i?chalk:rgb(255,84,27);
    if(id>=FreePyr&&id<=Classic)return i?ivory:yolk;
    if(id==Snooker||id==SixRed)return snookInk[smaller(7,i)];
    if(id>=English)return i==0?chalk:i==1?yolk:ruby;
    if(id==Blackball)return i==8?coal:i==0?chalk:i<8?ruby:yolk;
    return ballColors[i>8?i-8:i];
}
inline bool striped(int id,int i){return id<=ThreeBall&&id!=Blackball&&i>=9;}
inline void shade(Screen& d,int x,int y,int r,Ink c,bool band,int number,float turn=0){
    // Spherical highlight, striped equator and a projected spot on the felt.
    for(int j=-r/3;j<=r/3;j++)for(int k=-r;k<=r;k++)
        if(k*k+7*j*j<=r*r)blend(d,x+2+k,y+r+j,0,18);
    float sine=sinf(turn),cosine=cosf(turn);
    for(int row=-r;row<=r;row++)for(int col=-r;col<=r;col++){
        int dist=r*r-row*row-col*col;
        if(dist<0)continue;
        float z=sqrtf(float(dist));
        Ink base=band&&fabsf(sine*col+cosine*row)>r*.53f?ivory:c;
        float dot=(.78f*z-.29f*col-.55f*row)/r;
        int intensity=ir(11+21*fmaxf(0,dot));
        Ink value=dim(base,intensity);
        if(dot>.83f)value=mix(value,ice,ir((dot-.83f)*82));
        if(dist<2*r)value=mix(value,steel,4);
        d.dot(x+col,y+row,value);
    }
    if(number>0){
        d.disc(x+1,y+1,r/2,ivory);
        d.number(x+1,y-2,number,coal);
    }
    d.box(x-r/2,y-r/2-2,r/4+1,2,ice);
    d.box(x-r/2-1,y-r/2,2,2,ice);
}
inline void weave(Screen& d,int x0,int y0,int width,int h,Ink felt){
    for(int y=0;y<h;y++){
        int dy=(2*y-h)*20/h;
        for(int x=0;x<width;x++){
            int dx=(2*x-width)*20/width;
            int fib=(x*17+y*7+(x^y)*3+((x*y)>>3))&7;
            int f=30-(dx*dx+dy*dy)/100-(fib<2?2:0)-(y*2/h);
            d.dot(x+x0,y+y0,dim(felt,f));
        }
    }
}
inline void miniBall(Screen& d,int id,int i,V pos,int r,float rotation){
    int x=ir(pos.x+67),y=ir(pos.y+120);
    Ink color=colorOf(id,i);
    bool stripe=striped(id,i);
    float co=stripe?cosf(rotation):1,si=stripe?sinf(rotation):0;
    for(int j=-r;j<=r;j++)for(int k=-r;k<=r;k++){
        if(j*j+k*k>r*r+1)continue;
        Ink c=stripe&&fabsf(j*co+k*si)>r*.48f?ivory:color;
        int shadow=(j*j+k*k>=r*r-2?5:0)+larger(0,j*3+k);
        Ink ball=dim(c,32-shadow);
        if(color==coal&&j*j+k*k>=r*r-1)ball=steel;
        if(j==-1&&k==-1)ball=ice;
        d.dot(x+k,y+j,ball);
    }
    if(id==Bumper&&i%5==0)d.disc(x,y,1,i?ruby:ivory);
    else if(id<=ThreeBall&&id!=Blackball&&i>0&&i!=8&&r>=3)d.dot(x,y,ice);
}
inline void dotPath(Screen& d,V from,V to,Ink color,float dash=3.0f){
    V delta=to-from;float len=delta.len();
    if(len<.1f)return;
    V unit=delta*(1.f/len);
    for(float t=1;t<=len;t+=dash){
        V p=from+unit*t+hub;d.dot(ir(p.x),ir(p.y),color);
    }
}
inline void trim(Screen& d,int x,int y,int w,int h,Ink tone){
    const Ink timber=rgb(118,62,38);
    d.box(x,y,w,h,rgb(29,14,18));d.rect(x+1,y+1,w-2,h-2,dim(amber,17));
    for(int i=2;i<=7;i++)d.rect(x+i,y+i,w-2*i,h-2*i,dim(timber,19+((i*5)%14)));
    d.rect(x+6,y+6,w-12,h-12,rgb(39,20,19));
    d.rect(x+7,y+7,w-14,h-14,dim(tone,17));d.rect(x+8,y+8,w-16,h-16,mix(tone,ice,6));
    d.rect(x+9,y+9,w-18,h-18,dim(tone,17));
}
inline void pocket(Screen& d,V p,int r,Ink accent){
    int x=ir(67+p.x),y=ir(120+p.y);
    d.disc(x,y,r+2,rgb(31,20,19));d.disc(x,y,r+1,accent);
    d.disc(x,y,r,0);d.box(x-2,y+r-1,5,1,dim(accent,12));
}
inline void board(Screen& d,const Match& match,Ink felt){
    auto& w=match.w;int mode=match.mode;
    if(mode==Circle){
        d.disc(67,120,63,wood);d.ring(67,120,63,amber);d.ring(67,120,60,dim(amber,16));
        d.disc(67,120,58,dim(felt,17));d.disc(67,120,56,felt);
        for(int j=0;j<24;j++){
            auto q=polar(j*tau/24,60)+hub;d.dot(ir(q.x),ir(q.y),ivory);
        }
    }else{
        trim(d,8,15,119,211,felt);weave(d,18,25,99,191,felt);
        for(int x:{12,122}){
            for(int j=-3;j<=3;j++)if(j||w.carom())d.disc(x,120+j*24,1,ivory);
            for(int y:{19,221})for(int a:{43,67,91})d.disc(a,y,1,ivory);
        }
        if(w.snooker()||mode==English){
            Ink line=mix(felt,ivory,14);d.box(18,172,99,1,line);
            for(int j=0;j<=54;j++){
                V a=polar(j*tau/108,17);d.dot(ir(67+a.x),ir(172+a.y),line);
            }
            for(int j=1;j<=6;j++){
                auto q=w.spot(j)+hub;
                if(w.snooker())d.dot(ir(q.x),ir(q.y),ivory);
            }
        }else if(!w.carom()&&mode!=Bumper){
            d.box(18,167,99,1,mix(felt,ivory,4));
            for(int y:{74,167})d.disc(67,y,1,mix(felt,ivory,15));
        }
        if(w.carom())for(int y:{71,120,168})for(int x:{55,67,79})d.dot(x,y,gray);
        if(match.hand==Kitchen)d.box(18,167,99,1,amber);
    }
    for(int i=0;i<w.pockets;i++){
        Ink c=dim(amber,18);
        if(i==match.called)c=amber;
        if(mode==OnePocket&&i<2)c=i?pink:teal;
        if(mode==Seven)c=i%2?pink:teal;
        if(mode==Bumper)c=i?ivory:ruby;
        pocket(d,w.hole[i],ir(w.mouth),c);
    }
    for(int i=0;i<w.posts;i++){
        auto p=w.post[i].p+hub;int x=ir(p.x),y=ir(p.y);
        d.disc(x,y,5,coal);d.disc(x,y,4,steel);
        d.disc(x,y,3,grid);d.disc(x,y,1,ice);
    }
    if(mode==Pins)for(int i=0;i<5;i++){
        if(w.moving&&(w.log.pins&(1<<i)))continue;
        auto p=World::pin(i)+hub;int x=ir(p.x),y=ir(p.y);
        d.disc(x+1,y+1,2,coal);d.disc(x,y,2,i?ivory:ruby);d.dot(x-1,y,ice);
    }
}
} // namespace cue
