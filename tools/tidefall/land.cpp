// Bake the static landscape into flash. Runtime rendering copies only the viewport.
#include "Canvas.h"
#include <initializer_list>
using namespace tide;
Surface<landW,landH> back;
constexpr int cx=landW/2,cy=landH/2;
uint32_t seed=536722;
int rnd(int n) { seed^=seed<<13; seed^=seed>>17; seed^=seed<<5; return int(seed%n); }

int river(int y) { return 31+int(4*sin(y*.08)+3*sin(y*.15)); }
void tree(int x,int y,int height) {
    back.gem(x,y+2,9,4,0x0b2028);
    back.box(x-1,y-6,3,7,0x171d24);
    for (int i=0;i<height;++i) {
        int w=i*6/height+1+(i%6-3)/2;
        back.span(x-w,y-height+i,w*2+1,0x071921);
        back.span(x-w+1,y-height+i,w,0x135044);
        back.span(x+1,y-height+i,w-1,0x0d3432);
        if (i%6==0) back.span(x-w+1,y-height+i,w,0x24604d);
    }
    back.dot(x,y-height,0x509766);
}
void tuft(int x,int y) {
    back.span(x-3,y,7,0x0d2925);
    for (int j=-2;j<3;++j) {
        int h=rnd(5)+1;
        back.line(x+j,y,x+2*j,y-h,j&1 ? 0x39734a : 0x286443);
        back.dot(x+2*j,y-h,0x649051);
    }
}
int main() {
    for (int y=0;y<landH;++y) for (int x=0;x<landW;++x) {
        int dx=abs(x-cx),dy=abs(y-cy);
        int outer=int(lanePoint(2,float(dx)).y);
        int d=smaller(dy,abs(dy-outer));
        int grain=int(12*sin(x*.10)+6*cos(y*.24)+8*sin((y+x)*.06))+rnd(19);
        Color c=blend(0x102e29,0x285843,bound(102+grain*3,0,255));
        if (d<19+rnd(4)) {
            c=blend(0x283c42,0x586365,bound(106+grain+29-d*3,0,255));
            int row=y/8;
            int col=(x+row*7)%17;
            if (y%8==0 || col==0) c=blend(c,0x102130,65);
            if (y%8==1 && col>0) c=blend(c,0xaab092,26);
            if (d>=16 && d<=17) c=0x6e7466;
            if (d>17) c=0x253d39;
        }
        int bank=river(y);
        if (dx<bank+4) {
            c=0x436460;
            if (dx<=bank) c=blend(0x083253,0x126b77,bound(30+dx*4+grain*2,0,240));
            if (dx==bank) c=0x41bdb4;
            if (dx==bank+1) c=0x153132;
            if (dx==bank+3) c=0x769471;
        }
        if (dy>161 || dx>425) c=blend(c,ink,smaller(244,80+larger(dy-161,dx-425)*6));
        back.dot(x,y,c);
    }
    for (int y=0;y<landH;++y) for (int k=0;k<6;++k) {
        int x=rnd(landW),dx=abs(x-cx),dy=abs(y-cy);
        int dyLane=smaller(dy,abs(dy-int(lanePoint(2,dx).y)));
        if (dx<river(y)+5) continue;
        if (dyLane>24 && dx>47) {
            if (rnd(4)==0 && dyLane>35 && dx%100>15) tree(x,y,11+rnd(12));
            else tuft(x,y);
            if (rnd(3)==0) back.box(x,y-3,2,2,rnd(2)?0xcd9053:0x9ca5e3);
        } else if (dyLane<16) {
            back.span(x,y,1+rnd(4),rnd(2)?0x384749:0x596262);
        }
    }
    for (int s:{-1,1}) {
        int px=cx+s*392;
        Color accent=s<0?cyan:coral;
        back.disc(px,cy,34,0x121e32);
        back.disc(px,cy,31,0x2a364d);
        back.ring(px,cy,30,blend(accent,ink,120));
        back.ring(px,cy,27,0x526074,true);
        back.gem(px,cy,20,20,0x14283c);
        int py=cy+66*s;
        back.disc(cx,py,27,0x08283e);
        back.disc(cx,py,24,s<0?0x28234a:0x0f494c);
        back.ring(cx,py,25,s<0?0x957bcc:0x469e7b,true);
        back.ring(cx,py,19,s<0?0x493a75:0x25665c);
        for (int j=0;j<10;j++) {
            float a=j*.628319f;
            back.gem(cx+int(cosf(a)*26),py+int(sinf(a)*26),2,3,s<0?0x7763aa:0x469a7e);
        }
    }
    for (int lane=0;lane<3;++lane) {
        int y=cy+(lane-1)*132;
        for (int x=cx-41;x<=cx+41;++x) {
            int h=abs(x-cx)/16;
            Color c=x%6?0x775541:0x3e3030;
            back.box(x,y-14+h,1,29-2*h,c);
            if (x%6==1) back.box(x,y-14+h,1,29-2*h,0x9d7552);
            for (int s:{-1,1}) {
                back.box(x,y+s*(14-h),1,3,0x30273a);
                back.dot(x,y+s*(14-h),0xb2865c);
            }
            if (x%6==3) {
                back.dot(x,y-10,0x402c30);
                back.dot(x,y+10,0x402c30);
            }
        }
        for (int sign:{-1,1}) {
            for (int x:{-37,-16,16,37}) {
                back.gem(cx+x,y+sign*14,3,5,0x26263b);
                back.gem(cx+x,y+sign*14-2,2,3,0xff9946);
                back.dot(cx+x,y+sign*14-3,0xfff3b4);
            }
            for (int x=61;x<290;x+=49) {
                int px=cx+sign*x;
                for (int j=-1;j<=1;++j)
                    back.line(px+4*sign,y-4+j,px,y+j,0x728078);
                back.line(px,y,px+4*sign,y+4,0x728078);
            }
        }
    }
    puts("#pragma once\n#include <stdint.h>\nstatic const uint16_t terrain[][912]={");
    for (auto &row:back.pix) {
        printf("{");
        for (auto c:row) printf("%u,",unsigned(c));
        puts("},");
    }
    puts("};");
}
