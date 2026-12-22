#pragma once
#include "Common.h"

namespace dice {
struct P3 {
    float x,y,z;
    P3 operator-(P3 q)const{return {x-q.x,y-q.y,z-q.z};}
    P3 cross(P3 q)const{return {y*q.z-z*q.y,z*q.x-x*q.z,x*q.y-y*q.x};}
    P3 norm()const{float k=1/sqrtf(x*x+y*y+z*z);return {x*k,y*k,z*k};}
};
struct Face {uint8_t n,p[5];};
struct Mesh {int verts,faces;const P3* v;const Face* f;};
}
#include "Mesh.h"

namespace dice {
inline const Mesh& shape(int sides){
    switch(sides){
        case 4:return m4;
        case 6:return m6;
        case 8:return m8;
        case 10:return m10;
        case 12:return m12;
        case 20:return m20;
        case 24:return m24;
        case 30:return m30;
        default:return m12;
    }
}
inline void ellipse(Screen& b,int x,int y,int rx,int ry,Ink c){
    rx=maxI(1,rx);ry=maxI(1,ry);
    for(int j=0;j<=ry;j++){
        int dx=ir(rx*sqrtf(float(ry*ry-j*j))/ry);
        b.box(x-dx,y-j,2*dx+1,1,c);
        if(j)b.box(x-dx,y+j,2*dx+1,1,c);
    }
}
inline void fillPoly(Screen& b,const V* points,int count,Ink c){
    // Convex scan conversion in fixed point.
    struct E {int x,dx,lo,hi;};
    E edge[5];int n=0,from=H,to=0;
    for(int i=0;i<count;i++){
        V a=points[i],z=points[(i+1)%count];
        if(a.y>z.y){V tmp=a;a=z;z=tmp;}
        int ay=rnd(a.y),zy=rnd(z.y);
        if(zy<=ay||zy<=0||ay>=H)continue;
        int dx=(rnd(z.x)-rnd(a.x))*1024/(zy-ay);
        int start=maxI(ay,0),end=minI(zy,H);
        edge[n++]={rnd(a.x)*1024+512+(start-ay)*dx,dx,start,end};
        from=minI(from,start);to=maxI(to,end);
    }
    for(int j=from;j<to;j++){
        int left=W,right=-1;
        for(int i=0;i<n;++i){
            auto& e=edge[i];
            if(j<e.lo||j>=e.hi)continue;
            left=minI(left,e.x>>10);right=maxI(right,e.x>>10);e.x+=e.dx;
        }
        if(left<=right)b.box(left,j,right-left+1,1,c);
    }
}
inline void pips(Screen& b,int number,V a,V u,V v,int radius,Ink c,bool bold){
    auto dot=[&](int i,int j){
        V p=a+u*(i*.30f)+v*(j*.30f);
        int x=rnd(p.x),y=rnd(p.y),r=number==1&&radius>=2?radius+1:radius;
        if(r>2)b.disc(x,y+1,r,dim(ice,24));
        b.disc(x,y,r,number==1&&bold?rgb(216,34,71):c);
        if(r>3)b.dot(x-1,y-2,mix(c,ice,12));
    };
    if(number%2)dot(0,0);
    if(number>=2){dot(-1,-1);dot(1,1);}
    if(number>=4){dot(1,-1);dot(-1,1);}
    if(number==6){dot(-1,0);dot(1,0);}
}
inline void flatDie(Screen& b,int x,int y,int side,int n,Ink color){
    int r=side/2;
    b.box(x-r+1,y-r,side-2,side+1,color);b.box(x-r,y-r+1,side,side-1,color);
    if(n>=1&&n<=6)pips(b,n,{float(x),float(y)},{float(side),0},{0,float(side)},side>18?2:1,abyss,true);
}
inline void coin(Screen& b,int x,int y,int r,int n,float angle){
    int w=maxI(2,ir(r*.86f*fabsf(cosf(angle)))),h=ir(r*.87f);
    Ink face=n==1?lemon:rgb(188,216,248);
    for(int j=maxI(2,r/9);j>=0;j--)ellipse(b,x+j,y,w,h,dim(face,j?14:32));
    ellipse(b,x,y,w-2,h-2,dim(face,23));ellipse(b,x,y,w-3,h-3,face);
    if(w>12){
        for(int i=0;i<16;++i){
            float phi=i*tau/16;
            b.disc(x+rnd((w-6)*cosf(phi)),y+rnd((h-6)*sinf(phi)),1,dim(face,18));
        }
    }
    if(w>7){
        int z=r>36?3:r>21?2:1;
        b.center(y-7*z/2,n==1?"О":"Р",dim(face,10),z,x);
    }
}
struct Rotor {
    float ax,bx,ay,by,az,bz;
    Rotor(float x,float y,float z):ax(cosf(x)),bx(sinf(x)),ay(cosf(y)),by(sinf(y)),az(cosf(z)),bz(sinf(z)){}
    P3 operator()(P3 a)const{
        float yy=ax*a.y-bx*a.z,z=bx*a.y+ax*a.z;
        float xx=ay*a.x+by*z;
        return {az*xx-bz*yy,bz*xx+az*yy,ay*z-by*a.x};
    }
};
inline int cubeLabel(int front,int face){
    // Each face and its opposite sum to seven, independent of orientation.
    static constexpr int right[]={0,3,1,2,2,1,3};
    static constexpr int top[]={0,2,3,1,6,4,5};
    int sides[]={front,right[front],top[front],7-top[front],7-right[front],7-front};
    return sides[face];
}
inline void solid(Screen& b,int x,int y,int radius,int side,int result,Ink base,float rx,float ry,float rz,
                  bool resting,bool symbols=false,bool tens=false){
    if(side==2&&!symbols){coin(b,x,y,radius,result,ry);return;}
    bool cube=side==6&&!symbols&&result>=1&&result<=6;
    auto& m=shape(symbols?6:side);
    P3 pos[32];
    Rotor rotate(rx,ry,rz);
    for(int j=0;j<m.verts;++j)pos[j]=rotate(m.v[j]);
    int firstX=x,firstY=y;
    for(int i=m.faces-1;i>=0;--i){
        auto& f=m.f[i];
        P3 a=pos[f.p[0]],v=pos[f.p[1]]-a,w=pos[f.p[2]]-a;
        auto normal=v.cross(w);
        if(normal.z<=.00001f)continue;
        normal=normal.norm();
        V point[5],mid{};
        for(int j=0;j<f.n;j++){
            P3 p=pos[f.p[j]];
            point[j]={x+p.x*radius,y+p.y*radius};mid=mid+point[j];
        }
        mid=mid*(1.f/f.n);
        if(i==0){firstX=rnd(mid.x);firstY=rnd(mid.y);}
        float light=bound(.52f*normal.z-.30f*normal.x-.48f*normal.y,0.f,1.f);
        int tone=ir(7+light*25);
        Ink face=dim(base,tone);
        if((cube||symbols)&&normal.z>.6f)face=mix(base,ice,ir(24*normal.z));
        if(!i&&resting&&!cube&&!symbols)face=mix(base,ice,6);
        Ink seam=mix(face,ice,light>.52f?13:5);
        fillPoly(b,point,f.n,face);
        for(int j=0;j<f.n;++j){
            V l=point[j],q=point[(j+1)%f.n];
            b.line(rnd(l.x),rnd(l.y),rnd(q.x),rnd(q.y),seam);
            if(radius>=27){
                V inner=l+(mid-l)*.11f,other=q+(mid-q)*.11f;
                b.seg(inner,other,dim(face,27));
            }
        }
        if(cube&&normal.z>.16f){
            int digit=cubeLabel(result,i);
            pips(b,digit,mid,point[1]-point[0],point[3]-point[0],
                 maxI(1,ir(radius*.087f*sqrtf(normal.z))),normal.z>.5f?abyss:dim(base,6),normal.z>.78f);
        }else if(!cube&&normal.z>.49f&&(!resting||i)&&radius>31){
            int digit=symbols?0:((result+i-1)%side)+1;
            if(symbols)b.center(ir(mid.y)-3,i%2?"+":"-",abyss,1,ir(mid.x));
            else if(radius>42||normal.z>.82f)b.number(ir(mid.x),ir(mid.y)-3,digit,normal.z>.81f?abyss:dim(base,9));
        }
    }
    if(!cube&&resting){
        char txt[12];
        if(symbols)snprintf(txt,sizeof(txt),"%s",result==0?"0":result<0?"-":"+");
        else if(tens)snprintf(txt,sizeof(txt),"%d0",result);
        else snprintf(txt,sizeof(txt),"%d",result);
        int len=b.length(txt);
        if(radius<=14&&len>=4){
            constexpr uint16_t glyphs[]={0x7b6f,0x2492,0x73e7,0x73cf,0x5bc9,0x79cf,0x79ef,0x7249,0x7bef,0x7bcf};
            int left=x-2*len+1;
            b.box(left-1,y-3,4*len+1,7,abyss);
            for(int j=0;j<len;j++)for(int k=0;k<15;k++)
                if(glyphs[txt[j]-'0']&(1<<(14-k)))b.dot(left+j*4+k%3,y-2+k/3,ice);
            return;
        }
        int z=radius>=43&&len<=2?2:1;
        if(symbols&&radius>=31)z=2;
        if(len>2&&radius>=48)z=2;
        if((side>12&&side!=20)||radius<36||side==20||len>2){
            int ww=(len*6-1)*z+4;
            b.box(firstX-ww/2,firstY-(7*z+4)/2,ww,7*z+4,abyss);
            b.center(firstY-7*z/2,txt,ice,z,firstX);
        }else b.center(firstY-7*z/2,txt,abyss,z,firstX);
    }
}
struct Toss {
    int time=0,duration=0;
    uint32_t mask=0,seed=1;
    bool active()const{return time<duration;}
    void start(int speed,int count,uint32_t locked,uint32_t cosmetic){
        const int length[]={50,30,1};
        duration=length[speed];time=0;mask=((1u<<count)-1)&~locked;seed=cosmetic;
    }
    void advance(Session& s){
        if(!active())return;
        ++time;
        if(duration>6){
            if(time==duration*49/100)s.sound(Knock,326+int(seed%93),1,s.a);
            if(time==duration*76/100)s.sound(Tock,356+int(seed%107),2,s.a);
            if(time==duration*92/100)s.sound(Tock,499,4,s.a);
        }
    }
    float progress(int id)const{
        if(!active()||!(mask&(1u<<id)))return 1;
        return bound(float(time)/duration*(1+.035f*((seed+id*13)%5)),0.f,1.f);
    }
    // Ballistic segments with diminishing rebound height and angular speed.
    void draw(Screen& b,int id,int x,int y,int r,int side,int val,Ink col,bool symbols=false,bool tens=false)const{
        float t=progress(id),z=0,dx=0,direction=(id+seed)%2?-1:1;
        if(t<1){
            float phase=t<.49f?t/.49f:t<.76f?(t-.49f)/.27f:(t-.76f)/.24f;
            z=4*phase*(1-phase)*(t<.49f?.55f:t<.76f?.22f:.069f);
            dx=sinf(t*tau)*(1-t)*direction*r*.27f;
        }
        ellipse(b,x+rnd(dx)+1,y+r*2/3,maxI(2,ir(r*(.68f-.36f*z))),maxI(1,r/7),rgb(4,5,14));
        float a=(1-t)*(1-t)*tau*(1.55f+float((id*71+seed)%7)*.135f);
        float pitch=(side==6||symbols)?-.215f:.012f;
        float tilt=(side==6||symbols)?-.245f:.055f;
        float yaw=side==6?direction*.052f:0;
        solid(b,x+rnd(dx),y-ir(z*r),r+ir(z*r*.12f),side,val,col,pitch+a,tilt+direction*a*1.38f,yaw+a*.53f,t>=1,symbols,tens);
    }
};
} // namespace dice
