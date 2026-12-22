#pragma once
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

namespace flip {
constexpr int W=135, H=240;
constexpr float tau=6.28318530718f, step=1.f/120.f;
using Ink=uint16_t;
constexpr Ink rgb(int r,int g,int b){return Ink(((r&248)<<8)|((g&252)<<3)|(b>>3));}
constexpr Ink ice=rgb(240,249,255), gray=rgb(149,173,196), dark=rgb(4,6,14),
    panel=rgb(11,17,31), grid=rgb(29,40,58), gold=rgb(255,195,51), red=rgb(255,46,74),
    cyan=rgb(51,235,255), mint=rgb(53,255,158), pink=rgb(255,61,163), lilac=rgb(167,112,255);
struct Colors {Ink a,b;};
constexpr Colors palettes[]={{red,cyan},{gold,red},{lilac,cyan},{pink,mint},{mint,gold},
                              {pink,cyan},{cyan,gold},{mint,lilac},{gold,pink},{lilac,mint}};
template<class T> inline T bound(T a,T lo,T hi){return a<lo?lo:a>hi?hi:a;}
inline int ir(float a){return int(a+0.5f);}
inline float sq(float a){return a*a;}
inline Ink dim(Ink c,int n){
    uint32_t v=(c|(uint32_t(c)<<16))&0x07E0F81F;
    v=((v*uint32_t(bound(n,0,32)))>>5)&0x07E0F81F;
    return Ink(v|(v>>16));
}
inline Ink mix(Ink a,Ink b,int n){n=bound(n,0,32);return dim(a,32-n)+dim(b,n);}
struct V {
    float x=0,y=0;
    V operator+(V v)const{return {x+v.x,y+v.y};}
    V operator-(V v)const{return {x-v.x,y-v.y};}
    V operator*(float f)const{return {x*f,y*f};}
    float dot(V v)const{return x*v.x+y*v.y;}
    float len2()const{return dot(*this);}
    float len()const{return sqrtf(len2());}
    V unit()const{float d=len();return d<0.0001f?V{0,-1}:*this*(1.f/d);}
};
inline V polar(float a,float r=1){return {cosf(a)*r,sinf(a)*r};}

// The same single RGB565 back buffer is rendered by the board and the test harness.
// Some drivers report a landscape native panel at rotation 0. Keep the keys on the left.
struct Screen {
    Ink pix[W*H];
    bool wide=false;
    Ink a=red,b=cyan;
    int offset(int x,int y)const{return wide ? (W-1-x)*H+y : y*W+x;}
    void dot(int x,int y,Ink c){if(unsigned(x)<W && unsigned(y)<H)pix[offset(x,y)]=c;}
    void box(int x,int y,int w,int h,Ink c){
        int l=bound(x,0,W),r=bound(x+w,0,W),t=bound(y,0,H),d=bound(y+h,0,H);
        if(l>=r||t>=d)return;
        if(wide){
            for(int i=l;i<r;++i){Ink* p=pix+offset(i,t);for(int j=t;j<d;++j)*p++=c;}
        }else{
            for(int j=t;j<d;++j){Ink* p=pix+offset(l,j);for(int i=l;i<r;++i)*p++=c;}
        }
    }
    void clear(Ink c=dark){for(auto &p:pix)p=c;}
    void rect(int x,int y,int w,int h,Ink c){
        box(x,y,w,1,c);box(x,y+h-1,w,1,c);box(x,y,1,h,c);box(x+w-1,y,1,h,c);
    }
    void line(int x,int y,int x1,int y1,Ink c){
        int dx=x1>x?x1-x:x-x1,sx=x<x1?1:-1,dy=y1>y?y-y1:y1-y,sy=y<y1?1:-1,err=dx+dy;
        while(true){
            dot(x,y,c); if(x==x1 && y==y1)break;
            int e=err*2;
            if(e>=dy){err+=dy;x+=sx;}if(e<=dx){err+=dx;y+=sy;}
        }
    }
    void seg(V u,V v,Ink c){line(ir(u.x),ir(u.y),ir(v.x),ir(v.y),c);}
    void disc(int x,int y,int r,Ink c){
        int w=r;
        for(int i=0;i<=r;++i){
            while(w*w+i*i>r*r)--w;
            box(x-w,y+i,2*w+1,1,c);if(i)box(x-w,y-i,2*w+1,1,c);
        }
    }
    void ring(int x,int y,int r,Ink c){
        int i=r,j=0,e=1-r;
        while(i>=j){
            dot(x+i,y+j,c);dot(x-i,y+j,c);dot(x+i,y-j,c);dot(x-i,y-j,c);
            dot(x+j,y+i,c);dot(x-j,y+i,c);dot(x+j,y-i,c);dot(x-j,y-i,c);
            ++j;if(e<0)e+=2*j+1;else{--i;e+=2*(j-i)+1;}
        }
    }
    void tube(V u,V v,int r,Ink c){
        V d=v-u;
        int n=int(fmaxf(fabsf(d.x),fabsf(d.y)))+1;
        V t=d*(1.f/n);
        for(int i=0;i<=n;++i){disc(ir(u.x),ir(u.y),r,c);u=u+t;}
    }
    void neon(int x,int y,int r,Ink c){
        ring(x,y,r+3,dim(c,4));ring(x,y,r+2,dim(c,9));ring(x,y,r+1,dim(c,17));
        ring(x,y,r,c);ring(x,y,r-1,dim(c,13));
    }
    void jewel(int x,int y,int r,Ink c){
        disc(x,y,r+1,dim(c,8));disc(x,y,r,c);disc(x-1,y-1,r-1,mix(c,ice,12));
        box(x-r/2,y-r/2,2,2,ice);
    }
    void diamond(int x,int y,int r,Ink c){
        for(int k=-r;k<=r;k++){int dx=r-(k<0?-k:k);box(x-dx,y+k,dx*2+1,1,c);}
    }
    void stars(int t=0){
        for(int i=0;i<67;i++){
            int x=(i*57+i*i*19+3*i*i*i+7)%131+2,y=(i*83+11*i*i+19)%207+16;
            int z=((t/4+i*7)%32);dot(x,y,dim(ice,3+(z>16?32-z:z)/2));
        }
    }
    void graph(int y,int bottom,Ink c){
        for(int i=-5;i<=5;i++)line(67+10*i,y,67+50*i,bottom,c);
        for(int i=0;i<bottom-y;i+=2+i/3)box(0,y+i,W,1,c);
    }
    void meter(int x,int y,int w,int h,float f,Ink c){
        box(x,y,w,h,grid);box(x,y,ir(w*bound(f,0.f,1.f)),h,c);
    }

    // Five pixel columns, bit 0 at the top. Latin, digits and Cyrillic capitals.
    const uint8_t* glyph(unsigned u)const{
        static constexpr uint8_t latin[][5]={
            {62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
            {24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
            {54,73,73,73,54},{6,73,73,41,30},
            {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
            {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
            {0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
            {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
            {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
            {63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},
            {3,4,120,4,3},{97,81,73,69,67}};
        static constexpr uint8_t rus[][5]={
            {126,9,9,9,126},{127,73,73,73,49},{127,73,73,73,54},{127,1,1,1,1},
            {96,62,33,63,96},{127,73,73,73,65},{119,8,127,8,119},{34,65,73,73,54},
            {127,16,8,4,127},{126,33,18,9,126},{127,8,20,34,65},{64,62,1,1,127},
            {127,2,12,2,127},{127,8,8,8,127},{62,65,65,65,62},{127,1,1,1,127},
            {127,9,9,9,6},{62,65,65,65,34},{1,1,127,1,1},{7,72,72,72,63},
            {28,34,127,34,28},{99,20,8,20,99},{63,32,32,63,96},{7,8,8,8,127},
            {127,64,127,64,127},{63,32,63,32,127},{1,127,72,72,48},{127,72,48,0,127},
            {127,72,72,72,48},{34,65,73,73,62},{127,8,62,65,62},{70,41,25,9,127}};
        static constexpr uint8_t extra[][5]={
            {0,0,0,0,0},{8,8,8,8,8},{8,8,62,8,8},{64,48,8,6,1},{0,65,34,20,8},
            {8,20,34,65,0},{0,0,95,0,0},{0,96,96,0,0},{0,54,54,0,0},
            {99,19,8,100,99},{2,1,89,9,6},{0,0,127,0,0},{0,20,8,20,0},{0,64,32,0,0}};
        if(u>='0'&&u<='9')return latin[u-48];
        if(u>='A'&&u<='Z')return latin[u-'A'+10];
        if(u>='a'&&u<='z')return latin[u-'a'+10];
        if(u>=1040&&u<=1071)return rus[u-1040];
        if(u==1025)return rus[5];
        const char* chars=" -+/><!.:%?|*,";
        const char* p=(u<128)?strchr(chars,int(u)):nullptr;
        return extra[p?p-chars:0];
    }
    int length(const char *s)const{
        int n=0;while(*s){if((*s&0xC0)!=0x80)++n;++s;}return n;
    }
    void text(int x,int y,const char* s,Ink c,int z=1){
        while(*s){
            unsigned u=(uint8_t)*s++;
            if(u>=0xC0 && *s)u=((u&31)<<6)|((*s++)&63);
            auto g=glyph(u);
            for(int i=0;i<5;i++)for(int j=0;j<7;j++)if(g[i]&(1<<j)){
                if(z==1)dot(x+i,y+j,c);else box(x+i*z,y+j*z,z,z,c);
            }
            x+=6*z;
        }
    }
    void center(int y,const char*s,Ink c,int z=1,int x=67){
        text(x-(length(s)*6-1)*z/2,y,s,c,z);
    }
    void number(int x,int y,int val,Ink c,int z=1,int digits=1){
        char t[16];snprintf(t,sizeof(t),"%0*d",digits,val);center(y,t,c,z,x);
    }
};
} // namespace flip
