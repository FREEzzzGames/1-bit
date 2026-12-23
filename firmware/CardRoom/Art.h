#pragma once
#include "Export.h"
namespace room {
constexpr Ink night=rgb(5,9,17),steel=rgb(32,42,61),dull=rgb(80,98,124),fog=rgb(171,187,209),
    paper=rgb(255,249,228),scarlet=rgb(207,18,53),ink=rgb(13,25,48),lemon=rgb(254,225,129),
    peach=rgb(255,116,110),brass=rgb(182,116,49),pool=rgb(19,80,74);
inline void label(Screen& b,int x,int y,const char* s,Ink c){b.text(x-b.length(s)*6+1,y,s,c);}
inline void tile(Screen& b,int x,int y,int w,int h,Ink c,int bevel=3){
    b.box(x,y+bevel,w,h-2*bevel,c);
    for(int i=0;i<bevel;i++){
        int a=bevel-i;b.box(x+a,y+i,w-2*a,1,c);b.box(x+a,y+h-i-1,w-2*a,1,c);
    }
}
inline void header(Screen& b,const char* text,Ink a,int num=0,int limit=0){
    b.box(0,0,W,17,panel);b.box(0,0,3,17,a);b.text(6,5,text,ice);
    if(limit){char v[24];snprintf(v,sizeof(v),"%d/%d",num,limit);label(b,130,5,v,a);}
}
inline void footer(Screen& b,const char* text,Ink color=fog){
    b.box(0,223,W,17,panel);b.center(228,text,color);
}
inline void sparkle(Screen& b,int x,int y,int r,Ink c){
    b.box(x-r,y,r*2+1,1,c);b.box(x,y-r,1,2*r+1,c);b.dot(x,y,ice);
}
inline void chip(Screen& b,int x,int y,int r,Ink c){
    b.disc(x,y+3,r,dim(c,9));b.disc(x,y+1,r,dim(c,17));b.disc(x,y,r,c);
    for(int j=0;j<8;j++){
        float f=tau*j/8+.15f;
        int a=ir(x+cosf(f)*(r-1)),d=ir(y+sinf(f)*(r-1));b.box(a-1,d-1,3,3,paper);
    }
    b.disc(x,y,r-3,dim(c,20));b.ring(x,y,r-3,dim(paper,26));
    b.disc(x,y,2,lemon);
}
// Four custom pip silhouettes, from spades through clubs.
constexpr unsigned shapes[4][13]={
 {64,224,496,1016,2044,4094,8191,8191,8191,3831,1763,224,1016},
 {0,0,3612,7742,8191,8191,8191,4094,2044,1016,496,224,64},
 {64,224,496,1016,2044,4094,8191,4094,2044,1016,496,224,64},
 {224,496,1016,1016,496,3807,8191,8191,8191,7919,3612,224,1016}
};
struct CardArt {
    static constexpr int stride=44,rows=62;
    Ink pix[stride*rows];
    int w,h;
    void put(int x,int y,Ink c){if(unsigned(x)<unsigned(w)&&unsigned(y)<unsigned(h))pix[y*stride+x]=c;}
    void box(int x,int y,int dx,int dy,Ink c){
        for(int j=0;j<dy;j++)for(int i=0;i<dx;i++)put(x+i,y+j,c);
    }
    void pip(int x,int y,int d,int suit,Ink c){
        if(d<=7){
            static constexpr uint8_t mini[][7]={{8,28,62,127,119,8,28},{54,127,127,127,62,28,8},{8,28,62,127,62,28,8},{28,28,107,127,107,8,28}};
            for(int j=0;j<d;j++)for(int i=0;i<d;i++){
                if(mini[suit][(2*j+1)*7/(2*d)]&(1<<((2*i+1)*7/(2*d))))put(x+i-d/2,y+j-d/2,c);
            }
            return;
        }
        for(int j=0;j<d;j++)for(int i=0;i<d;i++){
            int u=(2*i+1)*13/(2*d),v=(2*j+1)*13/(2*d);
            if(shapes[suit][v]&(1<<u))put(x+i-d/2,y+j-d/2,c);
        }
    }
    void court(int x,int y,int value,Ink c){
        int z=w>=35?2:1;
        constexpr const char* portrait[]={
            "g...g...g","gg.ggg.gg","ggggggggg",".rrrrrrr.",".kbkkkbk.",".kpppppk.",".kpkpkpk.",".kpppppk.",".kbpppbk.","..kkkkk..",".brgggrb.","bbrrgrrbb","bbrbgbrbb"};
        for(int j=0;j<13;j++)for(int i=0;i<9;i++){
            char s=portrait[j][i];
            if(value==12&&j==9)s=i>2&&i<6?'p':'.';
            if(value==12&&j==8)s=i==4?'r':'p';
            if(value==11&&j<2)s='.';
            if(value==11&&j==2)s='r';
            if(value==11&&j==9)s=i>2&&i<6?'g':'.';
            if(s=='.')continue;
            Ink col=s=='g'?gold:s=='k'?ink:s=='p'?rgb(255,201,133):s=='r'?scarlet:rgb(24,93,158);
            box(x+(i-4)*z,y+(j-6)*z,z,z,col);
        }
        if(value==12){box(x,y-5*z,z,z,c);box(x-4*z,y+2*z,z,z,gold);box(x+4*z,y+2*z,z,z,gold);}
    }
    void build(const Screen& b,Card v,int width,int height,Ink tint){
        w=width;h=height;
        int radius=w<19?1:2;
        for(int y=0;y<h;y++)for(int x=0;x<w;x++){
            int a=low(x,w-x-1),d=low(y,h-y-1);
            Ink c=paper;
            if(a+d<radius)c=0;
            else if(a==0||d==0)c=(x==0||y==0)?ice:rgb(208,204,182);
            else if(v==backCard&&a>=2&&d>=2){
                c=dim(tint,8);
                if(a==2||d==2)c=tint;
                else if(!((x+y)%6)||!(wrap(x-y,6)))c=dim(tint,17);
                if(abs(x-w/2)+abs(y-h/2)<w/3)c=dim(tint,7);
            }
            pix[y*stride+x]=c;
        }
        if(v==backCard){pip(w/2,h/2,low(13,w/2),0,lemon);return;}
        int s=suitOf(v),r=rankOf(v);Ink c=(s==1||s==2)?scarlet:ink;
        const char* face=v==joker?"*":w<15&&r==10?"T":ranks[r];
        int z=w>=36?2:1,margin=w>=35?3:2;
        int wide=int(strlen(face));
        for(int k=0;k<wide;k++){
            auto glyph=b.glyph(face[k]);
            for(int i=0;i<5;i++)for(int j=0;j<7;j++)if(glyph[i]&(1<<j)){
                int x=margin+(k*6+i)*z,y=margin+j*z;
                box(x,y,z,z,c);
                if(w>=21)box(w-x-z,h-y-z,z,z,c);
            }
        }
        if(v==joker){
            int x=w/2,y=h/2;
            for(int i=-1;i<=1;i++){box(x+i*4-2,y-2-2*(i==0),5,7,i?scarlet:ink);box(x+i*5-1,y-4-2*(i==0),3,3,gold);}
            box(x-6,y+4,13,2,brass);return;
        }
        if(w>=35&&r>=11){
            pip(6,22,9,s,c);pip(w-7,h-23,9,s,c);
        }else if(w>=21&&w<35&&r>=11){
            pip(w-6,5,7,s,c);pip(5,h-6,7,s,c);
        }
        int cx=w/2,cy=h/2;
        if(r>=11&&r<=13&&w>=21&&h>=32)court(cx-(w>=35),cy-1,r,c);
        else if(r>=11&&r<=13)pip(cx,cy+2,low(11,w-3),s,c);
        else if(w<21)pip(cx,cy+3,low(11,w-3),s,c);
        else if(r==14||w<35||h<42)pip(cx,cy,w>=35?17:low(15,h-20),s,c);
        else{
            int stepX=6,stepY=11;
            int size=r>=9?5:7;
            if(r<4){pip(cx,cy-stepY,size,s,c);pip(cx,cy+stepY,size,s,c);if(r==3)pip(cx,cy,size,s,c);}
            else{
                for(int dx:{-stepX,stepX}){
                    pip(cx+dx,cy-stepY,size,s,c);pip(cx+dx,cy+stepY,size,s,c);
                    if(r>=6&&r<=8)pip(cx+dx,cy,size,s,c);
                    if(r>=9){pip(cx+dx,cy-stepY/3,size,s,c);pip(cx+dx,cy+stepY/3,size,s,c);}
                }
                if(r==5||r==9)pip(cx,cy,size,s,c);
                if(r==7||r==8||r==10)pip(cx,cy-stepY/2,size,s,c);
                if(r==8||r==10)pip(cx,cy+stepY/2,size,s,c);
            }
        }
    }
    void draw(Screen& b,Card v,int x,int y,int width,int height,Ink tint,float angle=0,int faceWidth=0){
        build(b,v,width,height,tint);
        if(!faceWidth)faceWidth=w;
        if(!angle){
            int l=x+(w-faceWidth)/2;
            tile(b,l+1,y+2,faceWidth,h,rgb(4,16,24),1);
            for(int j=0;j<h;j++)for(int i=0;i<faceWidth;i++){
                Ink c=pix[j*stride+(i*w/faceWidth)];if(c)b.dot(l+i,y+j,c);
            }
            return;
        }
        int co=int(cosf(angle)*4096),si=int(sinf(angle)*4096);
        for(int j=-h/2-9;j<h/2+10;j++)for(int i=-w/2-14;i<w/2+15;i++){
            int a=((i*co+j*si+2048)>>12)+w/2,d=((j*co-i*si+2048)>>12)+h/2;
            if(unsigned(a)>=unsigned(w)||unsigned(d)>=unsigned(h))continue;
            Ink color=pix[d*stride+a];if(!color)continue;
            int px=x+i+w/2,py=y+j+h/2;
            b.dot(px+2,py+3,night);b.dot(px,py,color);
        }
    }
};
static CardArt art;
} // namespace room
