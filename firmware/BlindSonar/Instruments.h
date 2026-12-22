#pragma once
#include "Common.h"

namespace sonar {
constexpr Ink tint[]={signal,warning,rgb(214,228,228)};
inline void roundBox(Screen& d,int x,int y,int w,int h,Ink c){
    d.box(x+2,y,w-4,h,c);d.box(x,y+2,w,h-4,c);d.box(x+1,y+1,w-2,h-2,c);
}
inline void crosshair(Screen& d,int x,int y,Ink c){
    d.box(x-3,y,7,1,c);d.box(x,y-3,1,7,c);
}
inline void chevron(Screen& d,int x,int y,int dir,Ink c){
    for(int k=-3;k<=3;k++)d.box(x+dir*(2-abs(k)),y+k,2,1,c);
}
inline void ellipse(Screen& b,int x,int y,int rx,int ry,Ink c){
    for(int j=0;j<=ry;j++){
        int dx=ir(rx*sqrtf(float(ry*ry-j*j))/ry);
        b.box(x-dx,y-j,2*dx+1,1,c);if(j)b.box(x-dx,y+j,2*dx+1,1,c);
    }
}
// Pixel-art profile of the S-07. Depth shading, diving planes, sail,
// scopes, a bow lamp and an independent trail of bubbles.
inline void vessel(Screen& b,int x,int y,int frame,Ink a){
    Ink hull=rgb(15,42,55),black=rgb(3,10,19),steel=rgb(62,105,117);
    for(int j=1;j<=6;j++){
        int f=(j*31+frame/3)%50;
        int xx=x-35-f,yy=y-1-(f*(j%3+1))/7+rounded(2*sinf(f*.46f));
        if(j&1)b.ring(xx,yy,1,dim(cyan,14));
        else b.dot(xx,yy,fog);
    }
    for(int i=0;i<42;i++){
        int r=(i*2)/7;
        Ink c=dim(a,16-i/3);
        b.box(x+41+i,y-r,1,2*r+1,c);
        if(i%3==0)b.dot(x+41+i,y-r,dim(a,7));
    }
    ellipse(b,x+1,y+10,43,3,rgb(3,15,22));
    b.box(x-47,y-2,21,5,black);
    b.box(x-47,y-4,2,9,steel);b.dot(x-48,y,ice);
    for(int j=-10;j<=10;j++)b.box(x-41,y+j,14-abs(j),1,black);
    b.box(x-40,y-9,3,7,hull);b.box(x-39,y-10,2,1,alarm);
    b.box(x-3,y-17,16,11,black);b.box(x-4,y-15,18,8,hull);
    b.box(x-2,y-17,12,2,steel);b.box(x+10,y-15,4,8,black);
    b.box(x+4,y-22,2,5,black);b.box(x+5,y-23,5,2,black);
    b.dot(x+8,y-22,signal);b.box(x-1,y-20,1,5,steel);
    b.box(x+1,y-14,6,1,dim(a,22));b.box(x-9,y-12,30,2,black);
    ellipse(b,x+5,y,37,9,black);
    ellipse(b,x+7,y-2,34,7,hull);
    b.box(x-29,y-4,59,9,hull);
    b.box(x-24,y-6,57,3,rgb(29,66,79));
    b.box(x-14,y-8,43,1,steel);b.box(x-4,y-8,21,1,fog);
    b.box(x+8,y-7,25,1,steel);b.box(x+33,y-5,4,1,dim(a,16));
    b.box(x-31,y+3,65,3,black);
    b.box(x-31,y,68,1,dim(steel,14));
    b.box(x-26,y+1,49,1,dim(alarm,17));
    for(int j=0;j<6;j++)b.box(x-21+j*3,y-4,1,4,black);
    for(int j=0;j<5;j++)b.box(x+5+j*4,y-4,2,1,j%2?a:fog);
    b.box(x+17,y+2,18,2,black);
    for(int i=0;i<5;i++)b.box(x+20+i,y+4+i,6,1,black);
    b.disc(x+39,y,2,dim(a,22));b.disc(x+39,y,1,ice);
    b.box(x-13,y-17,1,9,black);b.dot(x-13,y-18,alarm);
}
inline void seascape(Screen& b,int frame,Ink a){
    for(int j=0;j<64;j++)b.box(0,j,W,1,mix(rgb(2,8,18),rgb(29,95,115),j*j*32/4096));
    Rng r;
    for(int i=0;i<49;i++)b.dot(r.pick(135),r.pick(56),dim(ice,8+r.pick(14)));
    b.disc(110,40,19,rgb(53,99,110));b.disc(110,40,16,rgb(255,132,62));
    b.disc(110,38,14,rgb(255,186,100));b.disc(109,36,11,rgb(255,212,137));
    b.box(92,43,27,1,rgb(255,168,91));b.box(102,48,28,2,rgb(230,136,82));
    for(int j=0;j<2;j++)for(int x=0;x<W;x++){
        int tall=ir((sin(.092f*x+2*j)*2.1f+cos(.27f*x+j)*1.3f)+r.noise()*1.5f)+3;
        if(x>83&&x<119)tall/=3;
        b.box(x,60+j*3-tall,1,6+tall,j?rgb(5,20,30):rgb(19,54,70));
    }
    b.box(80,48,3,14,voidSea);b.box(79,48,5,2,voidSea);
    b.box(80,47,3,1,warning);
    for(int j=64;j<121;j++){
        int k=j-64;
        b.box(0,j,W,1,mix(rgb(13,71,84),voidSea,mini(32,k*32/54)));
        if(j<76){
            for(int i=0;i<7;i++){
                int x=(r.pick(135)+frame/(i+2))%135;
                b.box(x,j,r.pick(15)+1,1,dim(cyan,r.pick(10)+4));
            }
            int q=16-k;
            b.box(110-q+rounded(2*sinf(frame*.065f+j)),j,q+r.pick(q),1,dim(warning,25-k));
        }
    }
    Rng plankton;
    for(int i=0;i<78;i++){
        int x=(plankton.pick(W)+W-frame/7%W)%W;
        int y=76+plankton.pick(43);
        b.dot(x,y,dim(a,4+i%12));
    }
    vessel(b,66+rounded(5*sinf(frame*.009f)),94+rounded(1.7f*sinf(frame*.041f)),frame,a);
    for(int x=0;x<W;x++){
        int h=ir(2+4*fabsf(sinf(x*.075f))+3*r.noise());
        b.box(x,121-h,1,8+h,voidSea);
    }
    b.text(6,5,"FREEZZZ",ice);
    b.text(72,5,"BLINDSONAR",a);
    b.text(6,20,"СЛЕПОЙ",voidSea,2);b.text(6,18,"СЛЕПОЙ",ice,2);
    b.text(6,38,"ШТУРМАН",voidSea,2);b.text(6,36,"ШТУРМАН",ice,2);
}
inline void digit(Screen& b,int x,int y,int value,Ink c){
    static constexpr uint8_t seg[]={63,6,91,79,102,109,125,7,127,111};
    int mask=seg[value];
    auto horizontal=[&](int dy,int bit){
        Ink v=mask&bit?c:dim(c,3);
        b.box(x+3,y+dy,12,3,v);b.box(x+2,y+dy+1,14,1,v);
    };
    auto vertical=[&](int dx,int dy,int bit){
        Ink v=mask&bit?c:dim(c,3);
        b.box(x+dx,y+dy+1,3,10,v);b.box(x+dx+1,y+dy,1,12,v);
    };
    horizontal(0,1);vertical(15,2,2);vertical(15,15,4);
    horizontal(26,8);vertical(0,15,16);vertical(0,2,32);horizontal(13,64);
}
inline void snow(Screen& b,int t,Ink a){
    b.clear(rgb(1,6,10));
    // Screen grain is a pure function of video time, not the acoustic state.
    Rng r;r.state=uint32_t(t/2)*0xa51f308du+0x13376037u;
    int roll=(t/2)%266-26;
    for(int y=0;y<H;y+=2){
        int level=1+r.pick(2)+maxi(0,4-abs(roll-y)/4);
        b.box(0,y,W,1,dim(a,level));
    }
    for(int n=0;n<2330;n++){
        int x=r.pick(W),y=r.pick(H);
        b.dot(x,y,dim(a,2+r.pick(7)));
    }
    for(int i=0;i<23;i++){
        int x=r.pick(W),y=r.pick(H);
        b.box(x,y,2+r.pick(20),1,dim(a,3+r.pick(6)));
    }
}
inline void tape(Screen& b,int heading,int y,Ink a){
    for(int i=0;i<72;i++){
        int d=wrap(i*5-heading+180,360)-180;
        if(abs(d)>32)continue;
        int x=67+2*d;
        b.box(x,y,i%3?1:2,i%3?4:8,i%3?dim(a,16):a);
        if(i%3==0&&x>8&&x<126)b.number(x,y+10,i*5,dim(a,24),1,3);
    }
    for(int j=0;j<4;j++)b.box(64+j,y-6+j,7-j*2,1,warning);
}
// This is the entire shared screen during a two-person dive. The signature
// deliberately excludes the map, events, travel distance and sonar packet.
inline void compassFeed(Screen& b,int heading,int frame,Ink a){
    snow(b,frame,a);
    constexpr int y=109;
    tape(b,heading,14,a);
    for(int i=0;i<4;i++)crosshair(b,i%2?124:10,i>=2?166:52,dim(a,16));
    b.disc(67,y,54,dim(a,2));b.ring(67,y,61,dim(a,13));b.ring(67,y,59,dim(a,5));
    b.ring(67,y,43,dim(a,8));b.ring(67,y,41,dim(a,5));
    for(int deg=0;deg<360;deg+=5){
        float rad=(deg-heading-90)*tau/360;
        float xx=cosf(rad),yy=sinf(rad);
        int outer=58,r=deg%30==0?52:deg%15==0?54:56;
        Ink c=deg==0?alarm:deg%30?dim(a,14):a;
        b.line(67+rounded(xx*r),y+rounded(yy*r),67+rounded(xx*outer),y+rounded(yy*outer),c);
        if(!(deg%90)){
            b.center(y+rounded(yy*48)-3,cardinal[deg/90],deg==0?warning:ice,1,67+rounded(xx*48));
        }
    }
    for(int j=0;j<5;j++)b.box(63+j,y-65+j,9-2*j,1,a);
    b.center(y-31,"КУРС",dim(a,26));
    digit(b,36,y-14,heading/100,a);digit(b,57,y-14,(heading/10)%10,a);digit(b,78,y-14,heading%10,a);
    b.ring(100,y-12,2,a);
    b.center(y+23,compass[((heading+45)/90)&3],milk);
    for(int j=0;j<2;j++){
        b.box(27+67*j,y-1,12,1,dim(a,10));b.box(29+69*j,y+1,5,1,dim(a,13));
    }
    // A weak CRT sweep across the glass has no relation to the pulse period.
    int scan=45+(frame/3)%129;
    for(int x=5;x<130;x+=2)if((x-67)*(x-67)+(scan-y)*(scan-y)<58*58){
        auto& p=b.pix[b.offset(x,scan)];p=mix(p,a,3);
    }
    for(int i=0;i<2;++i){
        int y0=190+i*30;
        for(int x=0;x<W;x+=3)b.box(x,y0,1,1,dim(a,7));
    }
}
} // namespace sonar
