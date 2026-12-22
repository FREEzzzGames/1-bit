#pragma once
#include "Art.h"

namespace stock {
// Small convex road strips. A single scanline spans their intersections.
// The half-open y rule makes neighbouring strips share exactly one edge.
inline void quad(Screen& b,V a,V d,V e,V f,Ink c){
    int xs[]={rounded(a.x),rounded(d.x),rounded(e.x),rounded(f.x)};
    int ys[]={rounded(a.y),rounded(d.y),rounded(e.y),rounded(f.y)};
    int start=H,end=0,n=0;
    struct Edge{int lo,hi,x,step;};
    Edge edges[4];
    for(int j=0;j<4;++j){
        int l=j,h=(j+1)&3;
        if(ys[l]==ys[h])continue;
        if(ys[l]>ys[h]){int k=l;l=h;h=k;}
        if(ys[h]<=0||ys[l]>=H)continue;
        int slope=((xs[h]-xs[l])*4096)/(ys[h]-ys[l]);
        int y=larger(0,ys[l]);
        edges[n++]={y,smaller(ys[h],H),xs[l]*4096+(y-ys[l])*slope+2048,slope};
        start=smaller(y,start);end=larger(end,smaller(ys[h],H));
    }
    for(int y=start;y<end;++y){
        int lo=W,hi=-1;
        for(int j=0;j<n;++j){
            auto& g=edges[j];
            if(y<g.lo||y>=g.hi)continue;
            int k=g.x>>12;g.x+=g.step;
            lo=smaller(lo,k);hi=larger(hi,k);
        }
        if(lo<=hi)b.box(lo,y,hi-lo+1,1,c);
    }
}
struct Camera {
    V at,forward,right,screen;
    float zoom;
    V pos(V p)const{V v=p-at;return screen+V{v.dot(right),-v.dot(forward)}*zoom;}
    V orient(V v)const{return {v.dot(right),-v.dot(forward)};}
    Camera(const Race& r){
        const auto& c=r.cars[0];auto front=r.track.get(c.s);
        float speed=bound(c.v/83,0.f,1.f);
        zoom=4.15f-1.42f*speed;
        forward=(front.f*.73f+r.track.get(c.s+15).f*.27f).unit();
        right=toward(forward);
        at=front.c+toward(front.f)*(c.d*.53f);
        screen={67.f,146+13*speed};
        if(r.thud>7)screen.x+=(r.thud&1?1:-1)*1.5f;
    }
};
inline void decor(Screen& b,int x,int y,int type,int seed){
    if(x< -16||y<0||x>W+16||y>H+10)return;
    switch(type){
        case Coast:case Port:
            if(seed%8==0&&type==Coast){
                b.box(x-4,y-8,8,18,ice);b.box(x-3,y-10,6,9,ice);
                b.box(x-3,y-4,6,5,azure);b.box(x-2,y+2,4,4,red);
            }else{
                b.box(x-5,y,8,1,dim(cyan,23));b.box(x+3,y-1,4,1,cloud);b.box(x-1,y+3,4,1,azure);
            }
            break;
        case Desert:case Sunset:
            b.disc(x+3,y+3,6,rgb(110,55,47));b.disc(x,y,6,rgb(167,70,42));
            b.disc(x-1,y-2,4,rgb(245,144,72));b.box(x-3,y-4,4,1,sun);
            if(type==Desert&&seed%3==0){
                b.box(x+6,y-9,3,14,rgb(38,110,52));b.box(x+3,y-5,8,3,rgb(42,123,73));
            }
            break;
        case City:case Night:
            b.box(x-8,y-10,22,25,coal);b.box(x-10,y-12,20,24,steel);
            b.rect(x-9,y-11,18,22,grid);b.box(x-8,y-11,13,2,(seed&1)?pink:cyan);
            b.box(x-6,y-4,8,9,grid);b.ring(x-2,y,3,coal);b.box(x+7,y-7,1,12,gray);break;
        default:{
            int r=5+seed%5;
            Ink f=type==Snow?rgb(59,99,112):type==Forest?rgb(14,79,56):rgb(28,110,52);
            b.disc(x+4,y+4,r,dim(f,15));b.disc(x,y,r,dim(f,22));
            b.disc(x-1,y-2,r-2,f);b.disc(x-3,y-3,r/2,type==Snow?ice:mix(f,acid,7));
            b.disc(x+2,y,r/3,mix(f,acid,5));break;
        }
    }
}
inline void road(Screen& b,const Race& r,const Camera& cam){
    auto &tr=r.track;auto& venue=tr.venue();
    auto& p=r.cars[0];
    b.clear(venue.lawn);
    int ix=int(tr.local(p.s)*tr.inv),before=int(48*tr.inv)+2,after=int(88*tr.inv)+2;
    float h=tr.half;
    // Ground objects are locked to physical distance, not screen coordinates.
    for(int i=ix-before;i<=ix+after;++i){
        auto &q=tr.at(i);
        int n=(i&255);
        for(int dir:{-1,1}){
            int seed=(n*89+dir*27+138)%151;
            float offset=h+7+(seed%7);
            V a=cam.pos(q.c+toward(q.f)*(offset*dir));
            decor(b,rounded(a.x),rounded(a.y),tr.id,seed);
            if(seed%4!=3){
                a=cam.pos(q.c+toward(q.f)*((offset+7)*dir)+q.f*3.4f);
                decor(b,rounded(a.x),rounded(a.y),tr.id,seed+7);
            }
        }
    }
    for(int i=ix-before;i<=ix+after;++i){
        auto &q=tr.at(i);auto &z=tr.at(i+1);
        V a=cam.pos(q.c),e=cam.pos(z.c);
        V u=cam.orient(toward(q.f))*cam.zoom,v=cam.orient(toward(z.f))*cam.zoom;
        int n=(i&255);
        auto band=[&](float l,float right,Ink color){
            quad(b,a+u*l,e+v*l,e+v*right,a+u*right,color);
        };
        auto stripe=[&](float d,Ink c){b.seg(a+u*d,e+v*d,c);};
        bool grand=n<10||n>244||tr.id==Night||tr.id==City;
        for(int dir:{-1,1}){
            band((h-1)*dir,(h+4.1f)*dir,venue.verge);
            if(grand&&dir>0){
                band(h+3,h+12,steel);
                for(float offset:{4.5f,7.f,9.5f}){
                    stripe(offset,dim(cloud,12));
                    constexpr Ink fans[]={sun,red,gray,ice,blue,hot,mint,gray};
                    V d=a+u*offset,l=e+v*offset;
                    int count=ir(tr.spacing*cam.zoom/3);
                    for(int j=0;j<count;++j){
                        V s=d+(l-d)*(float(j)/count);
                        b.box(rounded(s.x),rounded(s.y),2,2,fans[(j*3+n*5+int(offset))&7]);
                    }
                }
            }
        }
    }
    for(int i=ix-before;i<=ix+after;++i){
        auto& q=tr.at(i);auto& z=tr.at(i+1);
        V a=cam.pos(q.c),e=cam.pos(z.c);
        V u=cam.orient(toward(q.f))*cam.zoom,v=cam.orient(toward(z.f))*cam.zoom;
        if((a.y>H+60&&e.y>H+60)||(a.y< -62&&e.y< -62))continue;
        int n=(i&255);
        auto band=[&](float l,float right,Ink color){
            quad(b,a+u*l,e+v*l,e+v*right,a+u*right,color);
        };
        auto stripe=[&](float d,Ink c){b.seg(a+u*d,e+v*d,c);};
        Ink tarmac=venue.road;
        band(-h,h,tarmac);
        band(-.61f*h,.61f*h,dim(tarmac,30));
        for(int dir:{-1,1}){
            float sign=dir;
            float edge=h*sign;
            band(edge,edge+1.6f*sign,steel);
            band(edge+.18f*sign,edge+1.03f*sign,((n/3)&1)?venue.rail:dim(venue.rail,25));
            if(n%4==0){
                V led=a+u*(edge+1.45f*sign);
                b.disc(ir(led.x),ir(led.y),2,steel);b.disc(ir(led.x),ir(led.y),1,venue.sign);
            }
            bool kerb=dir*q.k>.004f;
            band(edge-1.05f*sign,edge,kerb?((i&1)?hot:ice):dim(tarmac,20));
            stripe(edge-1.22f*sign,kerb?ice:dir>0?cloud:sun);
            stripe(edge*.63f,dim(tarmac,23));
            stripe(edge*.31f,dim(tarmac,26));
            if(n%2){
                V t=a+u*(edge*.34f);
                b.seg(t,t+(e+v*(edge*.34f)-t)*.53f,dim(ice,22));
            }
            if(n>245&&n<256){
                V pa=a+u*edge*.28f;
                V wide=u*1.72f;
                b.seg(pa-wide,pa+wide,gray);
                b.seg(pa-wide,pa-wide+(e-a)*.16f,gray);b.seg(pa+wide,pa+wide+(e-a)*.16f,gray);
            }
            if((n&3)==0){
                V pin=a+u*(edge+2.35f*sign);
                b.box(ir(pin.x)-2,ir(pin.y)-2,5,5,coal);
                b.box(ir(pin.x)-1,ir(pin.y)-1,3,2,n&4?hot:ice);
            }
        }
        if(n==0){
            float delta=(2*h-3)/26;
            for(int j=0;j<26;++j)for(int row=0;row<2;++row){
                V o=a+u*(1.5f-h+j*delta)+cam.orient(q.f)*(row*delta*cam.zoom);
                V l=u*delta,z1=cam.orient(q.f)*(delta*cam.zoom);
                quad(b,o,o+l,o+l+z1,o+z1,(row+j)%2?ice:coal);
            }
        }
    }
}
inline void sprite(Screen& b,V pos,V f,const Car& c,float scale,bool player,int tick){
    int x=rounded(pos.x),y=rounded(pos.y);
    if(x< -20||x>W+20||y<4||y>H+8)return;
    float w=scale*1.28f,h=scale*2.7f;
    int radius=int(h+4);
    auto& t=teams[c.team];
    V right=toward(f);
    if(c.skid>.15f||c.brake>.28f){
        for(int dir:{-1,1}){
            V a=pos-f*(h*.62f)+right*(dir*w*.78f);
            b.seg(a,a-f*12,dim(coal,26));
            if(c.skid>.56f){
                int drift=(tick+dir*3+12)%12;
                V smoke=a-f*(3+drift);
                b.disc(rounded(smoke.x),rounded(smoke.y),1+drift/4,dim(ice,18+drift/2));
            }
        }
    }
    V r=right*(w+.55f),up=f*(h+.55f),foot=pos+V{1,1};
    quad(b,foot-r-up,foot+r-up,foot+r+up,foot-r+up,coal);
    for(int dy=-radius;dy<=radius;++dy){
        for(int dx=-radius;dx<=radius;++dx){
            float fi=f.x*dx+f.y*dy,ri=right.x*dx+right.y*dy;
            if(fabsf(fi)>h||fabsf(ri)>w)continue;
            int u=rounded(ri*18/w),v=ir(38-fi*38/h),a=abs(u);
            if(a>14&&(v<3||v>72))continue;
            Ink col=paint(c.team,u,v);
            if((v>=18&&v<=30)||(v>45&&v<56)){
                if(a<14)col=v<22?rgb(101,152,174):visor;
            }else if(v>30&&v<46)col=a<11?t.body:visor;
            if(a>=15)col=a>17?coal:(u>0?dim(t.body,17):mix(t.body,ice,11));
            if(v<8&&a>=7&&a<16)col=ice;
            if(v>63&&v<=71&&a>=7)col=c.brake>.2f?hot:rgb(173,8,24);
            if(v>=72)col=coal;
            b.dot(x+dx,y+dy,col);
        }
    }
    static constexpr uint16_t figures[]={0x7b6f,0x2492,0x73e7,0x73cf,0x5bc9,0x79cf,0x79ef,0x7249,0x7bef,0x7bcf};
    if(w>=3.65f){
        int no=roster[c.pilot].no;
        b.box(x-3,y-2,7,5,t.body);
        for(int z=0;z<2;z++){
            int n=(z?no%10:no/10);
            for(int j=0;j<15;++j)if(figures[n]&(1<<(14-j)))b.dot(x-3+4*z+j%3,y-2+j/3,contrast(t.body));
        }
    }
    if(c.brake>.2f)for(int z:{-1,1}){
        V s=pos-f*(h*.78f)+right*(z*w*.64f);
        b.box(ir(s.x)-1,ir(s.y)-1,3,2,hot);
    }
    if(player){
        Ink beacon=c.wall?hot:c.slipstream>.24f?cyan:sun;
        for(int z:{-1,1}){
            int xx=x+z*(ir(w)+2);
            b.box(xx-1,y-1,3,3,beacon);b.box(xx+z*2,y-2,1,5,beacon);
        }
        int by=y+ir(h)+3;
        for(int i=0;i<4;i++)b.box(x-i,by+i,1+2*i,1,beacon);
        if(c.wall>22)for(int j=0;j<7;j++){
            int side=c.d>0?1:-1;int zz=(j*31+tick*3)%17;
            b.box(x+side*(4+zz%5),y+zz,1,2,j%2?sun:hot);
        }
    }
}
inline void raceScene(Screen& b,const Race& r){
    Camera cam(r);
    road(b,r,cam);
    for(int i=r.count-1;i>=0;--i){
        const auto& c=r.cars[i];
        if(i&&c.finish)continue;
        Point q=r.track.get(c.s);
        V norm=toward(q.f);
        V center=cam.pos(q.c+norm*c.d);
        if(center.y< -16||center.y>260||center.x< -20||center.x>W+20)continue;
        V head=(q.f+norm*(c.side/fmaxf(17,c.v)+c.steer*.055f)).unit();
        sprite(b,center,cam.orient(head),c,cam.zoom,!i,r.ticks);
    }
}
} // namespace stock
