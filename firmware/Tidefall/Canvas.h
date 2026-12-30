#pragma once
#include "Roster.h"
#include "Font.h"
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

namespace tide {
constexpr uint16_t rgb565(Color c) {
    return uint16_t(((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31));
}
constexpr int landW=912,landH=416;
template<int W,int H> struct Surface {
    uint16_t pix[H][W];
    void dot(int x,int y,Color c) {
        if (unsigned(x)<W && unsigned(y)<H) pix[y][x]=rgb565(c);
    }
    void span(int x,int y,int w,Color c) {
        if (unsigned(y)>=H) return;
        int end=smaller(x+w,W);
        for (int i=larger(x,0);i<end;++i) pix[y][i]=rgb565(c);
    }
    void box(int x,int y,int w,int h,Color c) {
        int bottom=smaller(y+h,H);
        for (int j=larger(y,0);j<bottom;++j) span(x,j,w,c);
    }
    void frame(int x,int y,int w,int h,Color c) {
        span(x,y,w,c); span(x,y+h-1,w,c);
        box(x,y,1,h,c); box(x+w-1,y,1,h,c);
    }
    void line(int x,int y,int u,int v,Color c,int dash=0) {
        int dx=abs(u-x),sx=x<u?1:-1,dy=-abs(v-y),sy=y<v?1:-1,err=dx+dy;
        int n=0;
        for (;;) {
            if (!dash || (n++/dash)%2==0) dot(x,y,c);
            if (x==u && y==v) break;
            int k=2*err;
            if (k>=dy) { err+=dy; x+=sx; }
            if (k<=dx) { err+=dx; y+=sy; }
        }
    }
    void disc(int x,int y,int r,Color c) {
        int a=r;
        for (int b=0;b<=r;++b) {
            while (a*a+b*b>r*r) --a;
            span(x-a,y+b,2*a+1,c);
            if (b) span(x-a,y-b,2*a+1,c);
        }
    }
    void ring(int x,int y,int r,Color c,bool dashed=false) {
        int a=r,b=0,d=1-r;
        while (a>=b) {
            if (!dashed || b%5<3) {
                dot(x+a,y+b,c); dot(x+b,y+a,c); dot(x-a,y+b,c); dot(x-b,y+a,c);
                dot(x+a,y-b,c); dot(x+b,y-a,c); dot(x-a,y-b,c); dot(x-b,y-a,c);
            }
            ++b;
            if (d>=0) { --a; d-=2*a; }
            d+=2*b+1;
        }
    }
    void gem(int x,int y,int w,int h,Color c) {
        for (int j=-h;j<=h;++j) {
            int a=(h-abs(j))*w/h;
            span(x-a,y+j,2*a+1,c);
        }
    }
    void grad(int y,int height,Color a,Color b) {
        for (int j=0;j<height;++j) span(0,y+j,W,blend(a,b,256*j/height));
    }
    void text(int x,int y,const char *s,Color color,int scale=1,int tracking=1) {
        for (;*s && x<W;x+=5*scale+tracking) {
            auto &glyph=font[letter(s)];
            for (int j=0;j<7;++j) for (int i=0;i<5;++i) if (glyph[j]&(16>>i)) {
                if (scale==1) dot(x+i,y+j,color);
                else box(x+i*scale,y+j*scale,scale,scale,color);
            }
        }
    }
    void center(int x,int y,const char *s,Color color,int scale=1,int space=1) {
        text(x-(length(s)*(scale*5+space)-space)/2,y,s,color,scale,space);
    }
    void right(int end,int y,const char *s,Color c) { text(end-length(s)*6+1,y,s,c); }
    void label(int x,int y,Color c,const char *fmt,...) {
        char buf[96];
        va_list args;
        va_start(args,fmt);
        vsnprintf(buf,sizeof buf,fmt,args);
        va_end(args);
        if (x<0) center(-x,y,buf,c);
        else text(x,y,buf,c);
    }
    void meter(int x,int y,int w,int height,int v,int maxV,Color c) {
        box(x,y,w,height,edge);
        box(x,y,bound(v,0,maxV)*w/larger(1,maxV),height,c);
    }
};
using Screen=Surface<240,135>;
}

