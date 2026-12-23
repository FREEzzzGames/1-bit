#pragma once
#include "Common.h"
namespace summit {
constexpr Ink sky=rgb(6,10,26),depth=rgb(12,19,43),steel=rgb(26,39,68),bright=rgb(247,249,255),
    faint=rgb(151,173,204),quiet=rgb(57,78,115),amber=rgb(255,191,67),success=rgb(64,244,181),
    fail=rgb(255,91,99),lavender=rgb(157,157,255);
constexpr Ink accents[]={rgb(255,201,87),rgb(83,221,255),rgb(255,98,99),rgb(178,242,80)};
inline void glint(Screen& b,int x,int y,int r,Ink c){
    b.box(x-r,y,r*2+1,1,c);b.box(x,y-r,1,2*r+1,c);b.dot(x,y,bright);
}
inline void gem(Screen& b,int x,int y,int r,Ink c){
    for(int i=-r;i<=r;i++){
        int w=r-(i<0?-i:i);
        b.box(x-w,y+i,2*w+1,1,i<0?mix(c,bright,11):c);
        b.box(x+1,y+i,w,1,i<0?c:dim(c,21));
    }
}
inline void strip(Screen& b,int x,int y,int w,int h,Ink c,int bevel=3){
    b.box(x,y+bevel,w,h-2*bevel,c);
    for(int i=0;i<bevel;i++){
        int a=bevel-i;
        b.box(x+a,y+i,w-2*a,1,c);b.box(x+a,y+h-i-1,w-2*a,1,c);
    }
}
inline void stars(Screen& b,int t,int y,int h,int n,Ink c){
    Rng rng;
    for(int i=0;i<n;++i){
        int x=rng.pick(W),k=y+rng.pick(h);
        int f=(t/3+rng.pick(60))%60;
        b.dot(x,k,dim(c,5+abs(f-30)*3/4));
        if(f>=58&&i%5==1)glint(b,x,k,1,c);
    }
}
inline void topScene(Screen& b,int t,Ink a){
    for(int y=0;y<123;++y){
        Ink tone=y<39?mix(rgb(9,12,35),rgb(36,38,92),y*32/39):
            y<78?mix(rgb(36,38,92),rgb(135,72,127),(y-39)*32/39):
            mix(rgb(135,72,127),a,low(32,(y-78)));
        b.box(0,y,W,1,tone);
    }
    stars(b,t,0,85,103,bright);
    // A cut-paper sunset, a ridge with two snow faces and a flag at the col.
    int sx=68,sy=81;
    for(int y=-31;y<=15;y++){
        int w=ir(sqrtf(float(31*31-y*y)));
        Ink c=mix(rgb(255,247,193),a,(y+31)*26/46);
        if(y<4||y%4!=3)b.box(sx-w,sy+y,2*w+1,1,c);
        b.dot(sx-w-2,sy+y,dim(c,28));b.dot(sx+w+2,sy+y,dim(c,28));
    }
    Rng rng;rng.state=825147;
    for(int i=0;i<17;i++){
        int x=wrap(rng.pick(185)+t/(8+rng.pick(16)),185)-30;
        int y=54+rng.pick(29);
        if(abs(x-sx)<25)continue;
        b.box(x,y,10+rng.pick(24),1,rgb(209,126,150));
        b.box(x+10,y-2,5+rng.pick(11),1,rgb(211,148,169));
    }
    constexpr int ys[]={79,86,75,84,89,80,74,78,85,74,76,88,78,78,68,81,75,76};
    for(int x=0;x<W;x++){
        int k=x/8,r=x%8;
        int y=(ys[k]*(8-r)+ys[k+1]*r)/8+rng.pick(3);
        b.box(x,y,1,123-y,rgb(63,55,106));b.box(x,y,1,2,rgb(140,113,160));
    }
    for(int x=0;x<W;x++){
        int d=x-66,w=abs(d);
        int slope=d<0?w*8/10:w*9/10;
        int y=63+slope+(w<4?0:rng.pick(4)-2)-(w>29&&w<48?high(0,9-abs(w-40)):0);
        y=low(121,y);
        int snow=high(0,14-w/2+rng.pick(7)-abs(w%8-4));
        if(d>0)snow=snow/2;
        b.box(x,y,1,123-y,d<0?rgb(47,64,114):rgb(24,31,71));
        b.box(x,y,1,snow,d<0?rgb(255,222,191):rgb(133,144,191));
        if(w<27)b.box(x,y,1,2,d<0?bright:rgb(209,180,202));
        for(int z=0;z<4;z++){
            int h=rng.pick(15),q=y+snow+z*9+rng.pick(7);
            if(q<118)b.box(x,q,1,low(118-q,h),d<0?rgb(66,78,127):rgb(33,46,87));
        }
    }
    for(int x=0;x<W;x++){
        int y=low(116,86+(67-abs(67-x))/2+rng.pick(4));
        b.box(x,y,1,123-y,depth);
        if(x<40||x>99){
            int h=2+rng.pick(8);
            for(int j=0;j<h;j++)b.box(x-j/4,y-h+j,1+2*(j/4),1,depth);
        }
    }
    b.box(66,46,1,18,sky);b.box(65,46,1,17,bright);
    for(int i=0;i<=12;i++){
        int y=46+int(sinf(t*.14f-i*.39f)*1.5f);
        b.box(67+i,y,1,8-i/2,i<8?rgb(255,57,79):rgb(192,28,64));
    }
    for(int y=94;y<123;y++)b.box(0,y,135,1,mix(depth,sky,(y-94)*32/28));
    b.center(7,"FREEzzz",a);b.box(15,10,24,1,dim(a,20));b.box(95,10,24,1,dim(a,20));
    b.center(23,"ВЕРШИНА",sky,2);b.center(21,"ВЕРШИНА",bright,2);
    glint(b,16,30,2,a);glint(b,118,25,2,a);
    gem(b,50,42,1,a);gem(b,57,42,1,a);gem(b,77,42,1,a);gem(b,84,42,1,a);
    b.center(100,"1 000 000",sky,2);b.center(98,"1 000 000",a,2);
    gem(b,7,105,3,a);gem(b,127,105,3,a);
}
inline void award(Screen& b,int t,Ink a){
    int x=67,y=50;
    for(int j=0;j<20;j++){
        float f=t*.0018f+j*tau/20;
        V v={float(x),float(y)};
        b.seg(v+polar(f,21),v+polar(f,j%2?25:31),dim(a,13));
    }
    b.ring(x,y,20,dim(a,22));b.ring(x,y,18,a);b.disc(x,y,17,depth);
    for(int i=0;i<3;i++){
        b.ring(x-9,y-4,5-i,dim(a,25));b.ring(x+9,y-4,5-i,dim(a,25));
    }
    for(int i=0;i<13;i++){
        int w=9-i*i/23;
        b.box(x-w,y-10+i,1+w*2,1,a);b.box(x+3,y-10+i,high(w-2,0),1,dim(a,23));
        if(w>5)b.dot(x-w+2,y-10+i,bright);
    }
    b.box(x-1,y+2,3,7,a);b.box(x-6,y+9,13,2,a);b.box(x-9,y-11,19,1,bright);
    gem(b,x,y-5,3,depth);glint(b,x+7,y-11,2,bright);
}
struct Lines {
    char text[5][46]={};
    int n=0;
    bool wrapText(const char* s,int width,int limit){
        int col=0,bytes=0;n=1;
        while(*s){
            while(*s==' ')++s;
            if(!*s)break;
            const char* e=s;int w=0;
            while(*e&&*e!=' '){if((*e&192)!=128)++w;++e;}
            if(w>width)return false;
            if(col&&col+1+w>width){col=bytes=0;if(++n>limit)return false;}
            char* dest=text[n-1];
            if(col){dest[bytes++]=' ';++col;}
            if(bytes+(e-s)>=46)return false;
            memcpy(dest+bytes,s,e-s);bytes+=int(e-s);dest[bytes]=0;
            col+=w;s=e;
        }
        return true;
    }
    void show(Screen& b,int x,int mid,Ink c,int dy=10)const{
        for(int i=0;i<n;i++)b.center(mid-3-(n-1)*dy/2+dy*i,text[i],c,1,x);
    }
};
} // namespace summit
