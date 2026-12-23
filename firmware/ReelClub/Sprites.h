#pragma once
#include "Common.h"
namespace reel {
// Hand-drawn sprites on a twenty-pixel grid. Only one cabinet is cached.
constexpr Ink wine=rgb(162,2,58),hot=rgb(255,22,62),peach=rgb(255,127,99),
    sky=rgb(53,215,253),navy=rgb(17,44,159),violet=rgb(167,70,251),
    lemon=rgb(255,237,50),orange=rgb(255,116,8),leaf=rgb(136,241,24),
    moss=rgb(11,158,43),pine=rgb(6,89,61),cocoa=rgb(115,43,29),
    cream=rgb(255,237,175),plum=rgb(83,18,141),shadow=rgb(9,4,30);
struct Pt{int x,y;};
struct Tile {
    Ink pix[400]={};
    void dot(int x,int y,Ink c){if(unsigned(x)<20&&unsigned(y)<20)pix[y*20+x]=c;}
    void box(int x,int y,int w,int h,Ink c){
        for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)dot(i,j,c);
    }
    void oval(int x,int y,int a,int b,Ink col){
        for(int j=-b;j<=b;j++)for(int i=-a;i<=a;i++)
            if(i*i*b*b+j*j*a*a<=a*a*b*b)dot(x+i,y+j,col);
    }
    void ball(int x,int y,int r,Ink c){
        oval(x,y,r,r,dim(c,17));oval(x,y-1,r-1,r-1,c);
        if(r>=3){box(x-r/2,y-r/2-1,2,2,ice);dot(x+1,y+r-2,mix(c,ice,9));}
    }
    void line(int x,int y,int u,int v,Ink c,int width=1){
        int steps=high(abs(x-u),abs(y-v));
        if(!steps){box(x,y,width,width,c);return;}
        for(int i=0;i<=steps;i++)box(x+(u-x)*i/steps,y+(v-y)*i/steps,width,width,c);
    }
    void tri(Pt a,Pt b,Pt c,Ink col){
        auto side=[](Pt p,Pt q,int x,int y){return (q.x-p.x)*(y-p.y)-(q.y-p.y)*(x-p.x);};
        for(int y=low(a.y,low(b.y,c.y));y<=high(a.y,high(b.y,c.y));y++)
          for(int x=low(a.x,low(b.x,c.x));x<=high(a.x,high(b.x,c.x));x++){
            int i=side(a,b,x,y),j=side(b,c,x,y),k=side(c,a,x,y);
            if((i<=0&&j<=0&&k<=0)||(i>=0&&j>=0&&k>=0))dot(x,y,col);
          }
    }
    void star(int x,int y,int r,Ink col){
        for(int i=0;i<10;i++){
            float a=i*tau/10-tau/4,b=a+tau/10;
            int u=i%2?r/2:r,v=i%2?r:r/2;
            tri({x,y},{ir(x+u*cosf(a)),ir(y+u*sinf(a))},{ir(x+v*cosf(b)),ir(y+v*sinf(b))},dim(col,i%2?32:22));
        }
        box(x-1,y-2,2,2,ice);
    }
    void rind(int x,int y,int r,Ink outer,Ink inner){
        oval(x,y,r,r,outer);oval(x,y,r-2,r-2,inner);
    }
    void sprig(int x,int y){
        line(x,y+3,x+3,y-1,pine,2);oval(x+4,y,3,1,leaf);oval(x-2,y+1,3,1,moss);dot(x+3,y,ice);
    }
    void shine(int x,int y){box(x-1,y,3,1,ice);box(x,y-1,1,3,ice);}
    void disc(int x,int y,int r,Ink col){oval(x,y,r,r,col);}
    void cone(int x,int y,int w,int h,Ink col){
        tri({x,y},{x-w,y+h},{x+w,y+h},col);
        tri({x,y},{x,y+h},{x+w,y+h},dim(col,19));
    }
    void fruit(Ink col){
        oval(10,11,7,7,dim(col,16));oval(9,10,6,6,col);sprig(9,2);shine(6,8);
    }
    void sector(int index,int total,Ink col){
        float a=tau*index/total,b=tau*(index+1)/total;
        tri({10,10},{ir(10+8*cosf(a)),ir(10+8*sinf(a))},{ir(10+8*cosf(b)),ir(10+8*sinf(b))},col);
    }
    void paint(Mark id){
        memset(pix,0,sizeof(pix));
        switch(id){
        case Cherry:
            line(5,12,11,3,moss,2);line(13,13,11,3,leaf,2);sprig(11,2);
            ball(6,12,5,hot);ball(14,14,4,hot);box(4,13,4,1,pink);break;
        case Lemon:
            oval(10,11,8,6,orange);box(1,10,18,3,gold);oval(9,10,7,5,lemon);
            sprig(8,3);box(5,8,4,1,ice);dot(5,9,ice);dot(13,13,orange);break;
        case Plum:
            fruit(violet);line(12,6,13,13,plum);break;
        case Melon:
            disc(10,10,9,moss);disc(10,10,7,leaf);disc(10,10,6,cream);disc(10,10,5,hot);
            box(0,0,20,9,0);box(2,7,16,2,hot);box(2,9,16,2,hot);
            for(int i=0;i<4;i++){box(4+i*3,9+i%2*2,1,2,shadow);}
            break;
        case Bell:
            ball(10,4,3,gold);ball(10,16,3,orange);oval(10,11,6,8,orange);oval(9,11,5,7,gold);
            box(2,14,17,3,orange);box(2,14,17,2,lemon);box(2,17,17,2,0);box(9,17,3,2,orange);
            box(6,8,2,5,lemon);box(7,7,2,2,ice);box(4,14,6,1,ice);break;
        case Bar:
            box(1,4,18,12,cream);box(2,5,16,10,wine);box(2,6,16,8,shadow);
            for(int j=0;j<3;j++){
                int x=3+j*5;
                box(x,7,1,6,lemon);box(x,7,3,1,lemon);box(x,10,3,1,lemon);
                box(x+3,8,1,2,lemon);
                if(!j){box(x,12,3,1,lemon);box(x+3,11,1,1,lemon);}
                if(j==1)box(x+3,10,1,3,lemon);
                if(j==2)line(x+1,10,x+3,12,lemon);
            }break;
        case Seven:
            box(3,2,15,6,cream);box(3,3,14,5,wine);box(4,3,13,3,hot);
            line(13,5,5,14,cream,5);line(13,5,5,14,wine,4);line(13,5,5,14,hot,3);
            box(3,6,4,3,hot);box(5,3,8,1,peach);shine(5,3);break;
        case Hex:
            for(int i=0;i<6;i++)sector(i,6,i%2?hot:wine);
            disc(10,10,4,pink);shine(7,6);break;
        case Facet:
            tri({1,7},{18,7},{10,18},blue);tri({1,7},{7,7},{10,18},sky);tri({7,7},{13,7},{10,18},ice);
            tri({1,7},{5,2},{10,7},ice);tri({5,2},{14,2},{10,7},sky);tri({10,7},{14,2},{18,7},blue);
            box(1,7,18,1,cream);shine(6,4);break;
        case Heart:
            disc(6,7,5,wine);disc(14,7,5,wine);tri({1,8},{18,8},{10,18},wine);
            disc(6,6,4,hot);disc(13,6,4,hot);tri({2,7},{17,7},{10,16},hot);
            box(4,4,3,2,ice);break;
        case Star:star(10,10,9,lemon);break;
        case Horse:
            rind(10,10,8,gold,0);box(1,1,18,10,0);
            for(int x:{2,15}){box(x,3,4,10,gold);box(x-1,2,6,3,cream);box(x+1,6,2,2,cocoa);box(x+1,10,2,2,cocoa);}
            box(9,16,3,1,cocoa);break;
        case Clover:
            line(10,9,14,18,moss,2);
            for(int x:{6,13})for(int y:{6,13})ball(x,y,4,moss);
            box(8,8,4,4,leaf);shine(8,7);break;
        case Wheel:
            disc(10,10,9,lemon);for(int i=0;i<8;i++)sector(i,8,i%2?hot:navy);
            disc(10,10,3,cream);box(9,9,3,3,orange);tri({7,0},{13,0},{10,5},gold);break;
        case Cloud:
            for(int i:{0,1}){Ink c=i?ice:frost;disc(6,11-i,5,c);disc(11,8-i,6,c);disc(15,12-i,4,c);box(5,12-i,11,5,c);}
            break;
        case Rain:
            tri({10,1},{4,11},{16,11},sky);disc(10,12,6,blue);disc(9,11,5,sky);
            line(6,12,8,8,ice,2);break;
        case Tornado:
            for(int y=0;y<6;y++){int x=2+y+((y+1)%3);box(x,2+y*3,16-2*y,2,y%2?blue:frost);dot(x,2+y*3,ice);}break;
        case Sun:
            for(int x=0;x<8;x++)line(10,10,ir(10+9*cosf(tau*x/8)),ir(10+9*sinf(tau*x/8)),gold,1);
            ball(10,10,7,orange);disc(9,9,5,lemon);shine(7,7);break;
        case Moon:disc(10,10,8,gold);disc(9,9,7,lemon);disc(13,6,7,0);shine(14,6);break;
        case Flame:
            tri({11,1},{3,14},{17,12},hot);tri({17,5},{10,13},{17,12},hot);
            oval(10,13,7,6,hot);cone(9,5,4,10,orange);disc(10,14,4,gold);tri({11,10},{7,16},{12,17},lemon);break;
        case Bolt:
            tri({10,1},{15,1},{3,11},gold);tri({3,11},{10,1},{11,11},gold);
            tri({9,8},{17,8},{5,19},lemon);line(12,2,6,9,ice);box(8,9,6,1,ice);break;
        case Boot:
            box(8,2,8,14,cocoa);box(9,4,5,9,orange);box(7,2,10,2,gold);
            oval(8,14,7,3,orange);box(1,16,15,2,cocoa);box(11,17,5,2,gold);shine(13,9);break;
        case Cactus:
            box(8,3,5,15,moss);box(9,3,1,14,leaf);box(3,10,9,3,moss);box(2,6,4,6,leaf);
            box(13,8,5,3,moss);box(15,4,3,6,moss);disc(10,3,2,pink);box(5,17,11,2,gold);break;
        case Hat:
            oval(10,12,9,4,cocoa);box(5,6,11,6,orange);disc(8,6,3,orange);disc(13,6,3,gold);
            box(5,9,11,3,hot);line(1,10,5,14,gold,2);line(14,14,18,10,gold,2);box(5,14,10,2,gold);shine(12,10);break;
        case Skull:
            oval(10,9,8,7,cream);box(6,12,9,6,ice);box(5,5,10,2,ice);
            for(int x:{6,14})disc(x,9,2,shadow);
            box(9,12,3,1,shadow);for(int x:{8,11})box(x,15,1,3,shadow);break;
        case Spur:
            for(int i=0;i<8;i++)line(10,10,ir(10+8*cosf(i*tau/8)),ir(10+8*sinf(i*tau/8)),frost,2);
            rind(10,10,6,blue,shadow);disc(10,10,2,ice);break;
        case Badge:
            tri({10,1},{2,14},{18,14},gold);tri({2,5},{18,5},{10,19},lemon);rind(10,10,5,cream,orange);shine(9,8);break;
        case Duel:
            for(int j:{0,1}){line(3+j*12,2,14-j*11,15,ice,2);line(12-j*6,13,16-j*14,17,orange,2);}
            star(10,9,5,hot);break;
        case Bean:
            oval(10,11,9,6,wine);oval(10,10,9,6,pink);box(5,6,6,2,ice);line(7,14,12,8,hot,2);break;
        case Gummy:
            ball(6,5,4,lemon);ball(14,5,4,lemon);
            oval(10,10,6,7,gold);for(int x:{6,14})disc(x,15,3,orange);
            box(7,8,1,2,shadow);box(13,8,1,2,shadow);box(9,11,3,1,cocoa);break;
        case Donut:
            disc(10,11,8,orange);disc(10,9,8,pink);disc(10,9,3,wine);disc(10,10,2,0);
            for(int j=0;j<12;j++)box(ir(9.5f+6*cosf(j*tau/12)),ir(9+6*sinf(j*tau/12)),2,1,j%2?lemon:ice);
            break;
        case Candy:
            tri({1,4},{1,15},{10,9},sky);tri({19,4},{19,15},{10,9},sky);ball(10,10,6,violet);
            line(7,12,10,5,ice,2);line(11,14,13,9,sky,2);break;
        case Pop:
            line(9,8,6,18,cream,2);ball(11,8,7,hot);box(7,5,9,2,lemon);box(7,9,9,2,lemon);break;
        case Swirl:
            disc(10,10,8,ice);for(int i=0;i<58;i++){float u=i*.22f;box(ir(9+i*.12f*cosf(u)),ir(9+i*.12f*sinf(u)),2,2,hot);}break;
        case Cupcake:
            box(5,10,11,8,orange);box(4,10,13,3,gold);for(int x:{6,9,12})box(x,12,2,6,gold);
            for(int x:{6,10,14})disc(x,8,4,ice);
            disc(10,5,4,pink);ball(10,3,2,hot);break;
        case Fish:
            tri({1,3},{1,16},{8,10},gold);tri({9,2},{6,9},{14,8},orange);oval(11,10,8,6,orange);
            box(8,5,2,11,cream);box(12,6,2,9,cream);box(15,8,2,2,shadow);break;
        case Jelly:
            for(int x=4;x<18;x+=4)for(int y=10;y<18;y++)box(x+(y/2+x)%2,y,2,1,pink);
            disc(10,9,7,violet);box(3,10,15,3,plum);box(3,13,15,2,0);
            for(int x:{4,8,12,16})box(x,12,2,6,pink);
            shine(7,6);break;
        case Coral:
            for(int i=0;i<3;i++){int x=3+i*6;line(10,18,x,9,hot,3);box(x,3+i%2*4,2,9,pink);line(x,7+i%2*4,x+3,4+i%2*4,peach,2);}break;
        case Shell:
            for(int j=0;j<7;j++){
                float a=(j-3)*.33f;
                line(9,16,ir(9+9*sinf(a)),ir(14-12*cosf(a)),j%2?gold:cream,2);
            }
            box(6,16,8,2,orange);shine(9,6);break;
        case Crab:
            for(int x:{3,16}){for(int j=0;j<3;j++)line(9,10,x-1,12+j*2,orange,1);disc(x,6,3,hot);box(x,2,1,4,0);}
            oval(10,11,7,4,hot);box(6,7,2,3,ice);box(12,7,2,3,ice);box(8,12,4,1,shadow);break;
        case Turtle:
            for(int x:{4,15})for(int y:{5,15})disc(x,y,2,leaf);
            ball(10,3,3,leaf);oval(10,11,6,7,moss);rind(10,11,5,leaf,pine);shine(9,10);break;
        case Pearl:ball(10,10,9,sky);disc(9,9,7,ice);box(3,8,3,4,frost);break;
        case Anchor:
            rind(10,4,4,gold,shadow);box(9,7,3,11,lemon);box(5,8,11,2,orange);
            line(3,12,10,17,gold,2);line(10,17,16,12,gold,2);
            box(2,11,4,2,cream);box(15,11,4,2,cream);break;
        case Orb:ball(10,10,8,sky);disc(10,10,4,navy);shine(6,6);break;
        case Cross:
            box(7,2,6,16,moss);box(2,7,16,6,moss);box(7,2,5,14,leaf);box(2,7,14,4,leaf);box(7,2,4,2,ice);break;
        case Arrow:
            cone(10,1,8,10,hot);box(7,11,7,6,wine);box(7,11,4,5,hot);line(5,9,9,4,ice);break;
        case Box:
            box(3,3,14,14,orange);box(3,3,12,12,lemon);box(6,6,7,7,cocoa);shine(5,4);break;
        case Chip:
            for(int x=5;x<17;x+=4){box(x,1,2,18,frost);box(1,x,18,2,frost);}
            box(3,3,14,14,plum);box(5,5,10,10,violet);box(7,7,6,6,pink);break;
        case Pixel:
            box(5,4,10,11,hot);box(3,6,14,7,pink);box(6,8,8,3,shadow);box(7,8,2,2,ice);
            for(int x:{4,13}){box(x,14,3,3,pink);box(x,17,4,1,ice);}break;
        case Fir:
            box(9,14,3,5,cocoa);cone(10,5,9,11,moss);cone(10,2,7,10,leaf);cone(10,1,5,7,ice);break;
        case Snow:
            for(int j=0;j<6;j++){
                float a=tau*j/6;
                line(10,10,ir(10+8*cosf(a)),ir(10+8*sinf(a)),sky,2);
                for(float off:{-.48f,.48f})line(ir(10+4*cosf(a)),ir(10+4*sinf(a)),ir(10+7*cosf(a+off)),ir(10+7*sinf(a+off)),ice);
            }
            break;
        case Cliff:
            cone(6,5,6,12,blue);cone(6,5,2,4,ice);cone(12,1,7,16,frost);cone(12,1,4,8,ice);break;
        case Tent:
            line(8,2,17,16,cocoa,2);line(12,2,2,16,cocoa,2);
            cone(10,4,8,13,orange);cone(9,11,3,6,shadow);line(3,14,16,14,gold);break;
        case Fox:
            tri({2,1},{8,8},{4,15},orange);tri({18,1},{12,8},{16,15},orange);
            tri({1,7},{19,7},{10,18},cream);tri({3,6},{17,6},{10,14},orange);box(5,9,2,2,shadow);box(13,9,2,2,shadow);box(9,15,3,2,shadow);break;
        case Paw:
            for(int x:{3,8,13,17})oval(x,x<5||x>15?9:5,2,3,cream);
            oval(10,14,6,4,gold);shine(8,13);break;
        case Aurora:
            for(int x=2;x<18;x++){int y=ir(5+3*sinf(x*.44f));box(x,y,1,9,blue);box(x,y,1,6,sky);box(x,y,1,3,mint);}shine(5,4);break;
        case Leaf:
            tri({2,16},{9,3},{18,1},leaf);tri({2,16},{15,13},{18,1},moss);
            line(2,17,16,3,cream);line(6,13,6,9,cream);break;
        case Jar:
            oval(10,12,6,7,orange);box(7,3,7,6,gold);box(5,2,11,2,cream);box(4,10,13,4,sky);box(7,11,7,2,blue);break;
        case Snake:
            oval(10,15,8,4,moss);oval(10,15,5,1,shadow);line(13,14,6,9,leaf,2);line(6,10,10,5,leaf,2);
            oval(12,5,5,3,moss);dot(14,4,ice);line(15,6,19,9,hot);break;
        case Pyramid:
            cone(10,2,9,15,gold);cone(10,2,4,7,lemon);box(9,13,3,5,cocoa);line(5,11,15,11,cocoa);break;
        case Eye:
            oval(10,10,9,6,gold);oval(10,10,8,4,ice);disc(10,10,5,sky);disc(10,10,3,navy);
            box(9,16,2,3,gold);line(14,14,16,18,gold);shine(8,7);break;
        case Beetle:
            for(int i=0;i<3;i++){line(8,10,2,3+6*i,gold,2);line(12,10,17,3+6*i,gold,2);}
            disc(10,5,4,blue);oval(10,11,6,7,sky);box(4,8,13,2,navy);box(10,9,1,9,navy);shine(8,11);break;
        case Seal:
            rind(10,10,9,lemon,cocoa);rind(10,10,6,gold,orange);star(10,10,6,lemon);shine(5,4);break;
        }
    }
    void draw(Screen& b,int cx,int cy,int size,int top=0,int bottom=H,int light=32)const{
        int sx=cx-size/2,sy=cy-size/2;
        for(int y=high(0,top-sy);y<low(size,bottom-sy);y++){
            int q=y*20/size*20;
            for(int x=0;x<size;x++){
                Ink c=pix[q+x*20/size];
                if(c)b.dot(sx+x,sy+y,light==32?c:dim(c,light));
            }
        }
    }
};
struct Atlas {
    Tile art[8];int game=-1;
    void choose(int id){
        if(game==id)return;
        game=id;for(int i=0;i<games[id].n;i++)art[i].paint(games[id].icons[i]);
    }
};
static Atlas atlas;
} // namespace reel
