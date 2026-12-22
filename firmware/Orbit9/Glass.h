#pragma once
#include "Common.h"

namespace orbit {
// Clip a disk by the perpendicular bisectors between the impact sites.
// Adjacent cells share a crack. When the sheet breaks each cell is animated
// as one rigid splinter, then chips into small spinning triangles.
struct Glass {
    static constexpr int total=18,capacity=24;
    struct Tile {
        V p,vertex[capacity];
        int n=0,age=0;
        float speed=0;
    } tiles[total];
    V cursor;
    int hits=0,shattered=0,wait=0,show=0;
    void reset(Session& s){
        hits=shattered=wait=0;show=94;cursor={};
        float a=s.rng.noise()*tau;
        for(int i=0;i<total;++i){
            Tile &t=tiles[i];t.age=0;t.n=0;t.speed=s.rng.noise();
            if(i==0)t.p={s.rng.noise()*4,s.rng.noise()*4};
            else if(i<7)t.p=polar(a+i*tau/6+.13f*s.rng.noise(),24+4*s.rng.noise());
            else t.p=polar(a+i*tau/11+.105f*s.rng.noise(),49+5*s.rng.noise());
        }
        V v[2][88];
        for(auto& t:tiles){
            int n=56,side=0;
            for(int i=0;i<n;++i)v[0][i]=polar(tau*i/n,61.5f);
            for(auto& other:tiles)if(&t!=&other){
                V normal=other.p-t.p,mid=(other.p+t.p)*.5f;
                V* src=v[side];side^=1;V* out=v[side];int m=0;
                for(int i=0;i<n;++i){
                    V p=src[i],q=src[(i+1)%n];
                    float e=(p-mid).dot(normal),f=(q-mid).dot(normal);
                    if(e<=0)out[m++]=p;
                    if((e<=0)!=(f<=0))out[m++]=p+(q-p)*(e/(e-f));
                }
                n=m;
            }
            t.n=bound(n,0,capacity);
            for(int i=0;i<t.n;++i)t.vertex[i]=v[side][i]-t.p;
        }
    }
    void hit(Session& s){
        int points=hits==0?4:3;
        for(int k=0;k<points;++k){
            float best=1.e7f;int nearest=-1;
            for(int j=0;j<total;++j)if(!tiles[j].age){
                float dist=(tiles[j].p-cursor).len2();
                if(dist<best){nearest=j;best=dist;}
            }
            if(nearest==-1)break;
            tiles[nearest].age=1+k;++hits;
        }
        s.burst(cursor,s.b,5,39);s.sound(Shard,390+hits*31);wait=23;
        if(hits>=total)shattered=1;
    }
    void tick(Session& s,const Input& in){
        if(show>0)--show;
        if(wait>0)--wait;
        for(auto& t:tiles)if(t.age>0&&t.age<35)++t.age;
        if(shattered){
            if(++shattered==26){
                ++s.score;s.burst({},s.b,32,146);s.sound(Shard,275,6);
            }
            if(shattered==46)s.sound(Shard,617);
            if(shattered==62)s.sound(Shard,860);
            if(shattered>115)reset(s);
            return;
        }
        V dv={in.dx(),in.dy()};
        if(dv.len2()>.01f){cursor=inside(cursor+dv*(step*75),55);show=60;}
        if(in.shake)cursor=polar(s.rng.noise()*tau,32);
        if(in.hit(press)||in.shake||(in.on(press)&&!wait))hit(s);
    }
    static void polygon(Screen& d,V* p,int n,Ink c){
        // Convex polygon, in framebuffer coordinates.
        int top=H,bottom=0;
        for(int i=0;i<n;++i){int y=ir(p[i].y);if(y<top)top=y;if(y>bottom)bottom=y;}
        for(int y=top;y<=bottom;++y){
            float l=300,r=-300;
            for(int i=0;i<n;++i){
                V a=p[i],b=p[(i+1)%n];
                if((a.y>y)==(b.y>y))continue;
                float x=a.x+(y-a.y)*(b.x-a.x)/(b.y-a.y);
                l=fminf(l,x);r=fmaxf(r,x);
            }
            if(l<=r)d.box(ir(l),y,ir(r)-ir(l)+1,1,c);
        }
    }
    void draw(Screen& d,const Session& s)const{
        for(int i=0;i<total;++i){
            const auto& t=tiles[i];if(!t.age||!t.n)continue;
            if(shattered<25){
                float limit=bound(t.age/22.f,0.f,1.f)*t.n;
                for(int j=0;j<limit&&j<t.n;++j){
                    V a=t.vertex[j],b=t.vertex[(j+1)%t.n];
                    stroke(d,t.p+a,t.p+a+(b-a)*fminf(1,limit-j),dim(s.b,t.age<16?31:21));
                }
            }else{
                float u=(shattered-25)/90.f;
                V c=t.p*(1+.29f*u)+V{t.speed*u*7,u*u*21};
                int life=27+(i*11)%40;
                if(shattered-25<life){
                    V turn=polar(t.speed*u*1.72f,1.f-u*.85f);
                    V point[capacity];
                    for(int j=0;j<t.n;++j)point[j]=hub+c+rotated(t.vertex[j],turn);
                    polygon(d,point,t.n,dim(s.a,7+i%5));
                    for(int j=0;j<t.n;++j)d.seg(point[j],point[(j+1)%t.n],dim(s.b,23));
                }else if(shattered-25<life+22){
                    float f=float(shattered-25-life)/22;
                    for(int k=0;k<3;++k){
                        V q=c+polar(i*2+k*tau/3,10*f+2);
                        V n=polar(t.speed*10*f+k,2.4f*(1-f));
                        d.seg(hub+q+n,hub+q-n,s.b);d.seg(hub+q,hub+q+V{n.y,-n.x},s.a);
                    }
                }
            }
        }
        if(!shattered&&(show||hits==0)){
            int r=4+(hits==0?(s.ticks/30)%3:0);
            d.ring(ir(67+cursor.x),ir(116+cursor.y),r,dim(s.a,17));
            ball(d,cursor,1,s.b);
        }
    }
};
} // namespace orbit
