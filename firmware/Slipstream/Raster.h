#pragma once
#include "Flight.h"
#include "Font.h"
namespace air {
constexpr int W=240,H=135;
inline C tint(C a,C b,int n){
 n=limit(n,0,32);
 U x=(a|(U(a)<<16))&0x07e0f81fu,y=(b|(U(b)<<16))&0x07e0f81fu;
 x=(x+(((y-x)*U(n))>>5))&0x07e0f81fu;
 return C(x|(x>>16));
}
struct Point{float x,y,z;};
struct Paint{
 C pix[W*H],depth[W*H];

 void pixel(int x,int y,C c){if(unsigned(x)<W&&unsigned(y)<H)pix[y*W+x]=c;}
 void bar(int x,int y,int w,int h,C c){
  int x1=small(W,x+w),y1=small(H,y+h);
  for(int j=big(0,y);j<y1;j++)for(int i=big(0,x);i<x1;i++)pix[j*W+i]=c;
 }
 void band(int x,int y,int w,int h,C c,int rate=3){
  for(int j=0;j<h;j++)bar(x+(h-1-j)/rate,y+j,w,1,c);
 }
 void clearZ(){for(int i=0;i<W*H;i++)depth[i]=0;}
 void line(int x,int y,int a,int b,C c){
  int dx=mag(a-x),dy=-mag(b-y),i=x<a?1:-1,j=y<b?1:-1,err=dx+dy;
  for(;;){
   pixel(x,y,c);if(x==a&&y==b)break;
   int t=err*2;if(t>=dy){err+=dy;x+=i;}if(t<=dx){err+=dx;y+=j;}
  }
 }
 void oval(int x,int y,int rx,int ry,C c,int alpha=32){
  if(ry<1||rx<1)return;
  for(int j=big(-ry,-y);j<=small(ry,H-1-y);j++){
   int half=int(rx*root(1.f-float(j*j)/float(ry*ry))+.4f);
   if(alpha==32)bar(x-half,y+j,2*half+1,1,c);
   else for(int i=big(0,x-half);i<=small(W-1,x+half);i++){C& t=pix[(j+y)*W+i];t=tint(t,c,alpha);}
  }
 }
 void shade(int x,int y,int w,int h,C c,int alpha){
  for(int j=big(y,0);j<small(H,y+h);j++)for(int i=big(x,0);i<small(W,x+w);i++){
   auto &t=pix[j*W+i];t=tint(t,c,alpha);
  }
 }
 static int width(const char*s,int k=1){return (length(s)*6-1)*k;}
 void text(int x,int y,const char*s,C color,int k=1,int slant=0){
  while(*s){
   const B* f=font[letter(s)];
   for(int j=0;j<7;j++){
    int shift=slant?(6-j)*k/slant:0;
    for(int i=0;i<5;i++)if(f[j]&(16>>i)){
     if(k==1)pixel(x+i+shift,y+j,color);else bar(x+i*k+shift,y+j*k,k,k,color);
    }
   }
   x+=6*k;
  }
 }
 void midText(int x,int y,const char*s,C c,int k=1,int slant=0){text(x-width(s,k)/2-(slant?k*3/slant:0),y,s,c,k,slant);}
 void rightText(int x,int y,const char*s,C c,int k=1){text(x-width(s,k),y,s,c,k);}
 void num(int x,int y,int a,C c,int k=1,int align=0,int digits=1){
  char buf[12]={};int j=10;a=big(0,a);
  do{buf[j--]=char(48+a%10);a/=10;digits--;}while(j>=0&&(a||digits>0));
  const char*s=buf+j+1;
  text(x-(align==1?width(s,k)/2:align==2?width(s,k):0),y,s,c,k);
 }
 int twice=0;
 void frame(int x,int y,int w,int h,C c){
  bar(x,y,w,1,c);bar(x,y+h-1,w,1,c);bar(x,y,1,h,c);bar(x+w-1,y,1,h,c);
 }
 void stroke(int x,int y,const char*s,C c){
  text(x-1,y,s,ink);text(x+1,y,s,ink);text(x,y-1,s,ink);text(x,y+1,s,ink);text(x,y,s,c);
 }
 void banner(int y,const char* s,C c){
  int w=width(s);bar(116-w/2,y-2,w+8,11,ink);midText(120,y,s,c);
 }
 void ti(int x,int y,int ms,C c){
  num(x+18,y,ms/60000,c,1,2,2);text(x+18,y,":",c);
  num(x+35,y,(ms/1000)%60,c,1,2,2);text(x+35,y,".",c);num(x+41,y,(ms/100)%10,c);
 }
 static inline int zPack(int z){
  if(z<48000)return z;
  return z<240000?48000+((z-48000)>>4):60000+((z-240000)>>9);
 }
 // Interpolate inverse depth on a sub-pixel grid. Clip the span before touching either buffer.
 void tri(Point a,Point b,Point c,C color){
  if((a.x<0&&b.x<0&&c.x<0)||(a.x>W&&b.x>W&&c.x>W))return;
  if(a.y>b.y){auto q=a;a=b;b=q;}if(b.y>c.y){auto q=b;b=c;c=q;}if(a.y>b.y){auto q=a;a=b;b=q;}
  int lo=big(0,int(a.y+.5f)),hi=small(H,int(c.y+.5f));
  if(lo>=hi||c.y-a.y<.001f)return;
  int split=limit(int(b.y+.5f),lo,hi);
  float iz=1.f/(c.y-a.y),dx=(c.x-a.x)*iz,dz=(c.z-a.z)*iz;
  for(int half=0;half<2;half++){
   int start=half?split:lo,end=half?hi:split;
   if(start==end)continue;
   Point p=half?b:a,q=half?c:b;
   if(q.y-p.y<.0001f)continue;
   float len=1.f/(q.y-p.y),ex=(q.x-p.x)*len,ez=(q.z-p.z)*len;
   float l=a.x+(start+.5f-a.y)*dx,r=p.x+(start+.5f-p.y)*ex;
   float z=a.z+(start+.5f-a.y)*dz,t=p.z+(start+.5f-p.y)*ez;
   for(int y=start;y<end;y++,l+=dx,r+=ex,z+=dz,t+=ez){
    int u=big(0,int(small(l,r)+.5f)),v=small(W,int(big(l,r)+.5f));
    if(u>=v)continue;
    int pos=y*W+u;
    float slope=(t-z)/(r-l);
    // Clip to valid endpoint depths to absorb narrow subpixel wedges.
    float zz=limit(z+slope*(u+.5f-l),small(z,t),big(z,t));
    int qz=int(zz*64),inc=u+1<v?int(slope*64):0;
    for(int x=u;x<v;x++,pos++,qz+=inc){
     int k=zPack(qz>>6);
     if(k>=int(depth[pos])){depth[pos]=C(k);pix[pos]=color;}
    }
   }
  }
 }
 Axes cam;
 V eye;
 float focal=136,sx=120,sy=67,cut=1.35f,zScale=1792000.f,bias=0;
 V local(V p)const{return cam.to(p-eye);}
 Point project(V v)const{
  float k=1.f/big(cut,v.y);return {sx+v.x*(focal*k),sy-v.z*(focal*k),zScale*k+bias};
 }
 int side(V v)const{
  if(v.y<cut)return 16;
  float x=focal*v.x,z=focal*v.z;
  return (x< -sx*v.y)|((x>(W-sx)*v.y)<<1)|((z>sy*v.y)<<2)|((z<(sy-H)*v.y)<<3);
 }
 // Convex polygons in camera space. Clip faces against the near plane, including during loops.
 void poly(const V* p,int n,C color){
  int mask=31,all=0;
  for(int i=0;i<n;i++){int b=side(p[i]);mask&=b;all|=b;}
  if(mask)return;
  Point v[8];int count=0;
  if(!(all&16)){
   for(int i=0;i<n;i++)v[count++]=project(p[i]);
  }else{
   V prev=p[n-1];
   for(int i=0;i<n;i++){
    V cur=p[i];
    if((prev.y>=cut)!=(cur.y>=cut))v[count++]=project(mix(prev,cur,(cut-prev.y)/(cur.y-prev.y)));
    if(cur.y>=cut)v[count++]=project(cur);
    prev=cur;
   }
  }
  for(int i=2;i<count;i++)tri(v[0],v[i-1],v[i],color);
 }
 void face(V a,V b,V c,C col){V p[]={a,b,c};poly(p,3,col);}
 void quad(V a,V b,V c,V d,C col){V p[]={a,b,c,d};poly(p,4,col);}
 void mark(V v,C c,int r=0){
  if(side(v))return;
  Point p=project(v);
  for(int y=big(0,int(p.y)-r);y<=small(H-1,int(p.y)+r);y++){
   for(int x=big(0,int(p.x)-r);x<=small(W-1,int(p.x)+r);x++){
    int i=y*W+x,k=zPack(int(p.z));
    if(k>=depth[i]){pix[i]=c;depth[i]=C(k);}
   }
  }
 }
 void wire(V a,V b,C c,int r=0){
  if(side(a)&side(b))return;
  if(a.y<cut)a=mix(a,b,(cut-a.y)/(b.y-a.y));
  if(b.y<cut)b=mix(b,a,(cut-b.y)/(a.y-b.y));
  Point u=project(a),v=project(b);
  float dx=v.x-u.x,dy=v.y-u.y,dz=v.z-u.z;
  float l=0,h=1;
  if(ab(dx)>.01f){
   float ta=(0-u.x)/dx,tb=(W-u.x)/dx;l=big(l,small(ta,tb));h=small(h,big(ta,tb));
  }
  if(ab(dy)>.01f){
   float ta=(0-u.y)/dy,tb=(H-u.y)/dy;l=big(l,small(ta,tb));h=small(h,big(ta,tb));
  }
  if(h<l)return;
  int steps=limit(int(big(ab(dx),ab(dy))*(h-l))+1,1,260);
  float dt0=(h-l)/steps;
  for(int i=0;i<=steps;i++){
   float k=l+dt0*i;
   int x=int(u.x+dx*k),y=int(u.y+dy*k),q=zPack(int(u.z+dz*k))+2;
   for(int j=big(0,y-r);j<=small(H-1,y+r);j++)for(int t=big(0,x-r);t<=small(W-1,x+r);t++){
    int idx=j*W+t;if(q>=depth[idx]){depth[idx]=C(q);pix[idx]=c;}
   }
  }
 }
};
}
