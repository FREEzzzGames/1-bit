#pragma once
#include "Base.h"
#include "Font.h"
namespace bx {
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
 V right,forward,center;
 float focus,dist,sx,sy,slope;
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
 void view(V middle,V horizontal,float zoom,float distance,float x,float y,float tilt){
  right=horizontal;forward=right.side();center=middle;focus=zoom*distance;dist=distance;sx=x;sy=y;slope=tilt;
 }
 Point proj(V p)const{
  V v=p-center;float d=v.dot(forward)-v.z*slope;
  float k=focus/big(60.f,dist+d);
  return {sx+v.dot(right)*k,sy-(v.z+v.dot(forward)*slope)*k,32000.f-d*62.f};
 }
 // Subpixel edge sampling and interpolated depth. No heap allocations during a frame.
 void tri(Point a,Point b,Point c,C color,bool zbuf=true){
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
    if(!zbuf){for(int x=u;x<v;x++)pix[pos++]=color;continue;}
    float step=(r-l<.001f&&r-l>-.001f)?0.f:(t-z)/(r-l);int qz=int(z+step*(u+.5f-l)),inc=int(step);
    for(int x=u;x<v;x++,pos++,qz+=inc){
     if(int(depth[pos])<=qz){depth[pos]=C(qz);pix[pos]=color;}
    }
   }
  }
 }
 void quad(Point a,Point b,Point c,Point d,C color,bool z=true){
  tri(a,b,c,color,z);tri(a,c,d,color,z);
 }
 C light(U color,V n)const{
  // Warm key from the left, cool rim from the far stands and a narrow specular.
  float x=n.dot(right),y=n.dot(forward),z=n.z;
  float key=big(0.f,-.48f*x-.45f*y+.75f*z),rim=big(0.f,.67f*x+.67f*y+.33f*z);
  float spec=big(0.f,-.35f*x-.76f*y+.55f*z);
  spec*=spec;spec*=spec;spec*=spec;spec*=spec;spec*=spec;
  float r=rim*rim;r*=r;float luminous=big(0.f,.86f*z+.48f*y);luminous*=luminous;luminous*=luminous;
  int m=int(82+208*key+26*z+66*luminous);
  int shine=int(62*spec+35*luminous);
  int R=((int(color>>16)*m)>>8)+shine+int(30*r)+6;
  int G=((int((color>>8)&255)*m)>>8)+shine+int(84*r)+3;
  int B0=((int(color&255)*m)>>8)+shine+int(137*r)+12;
  return rgb(small(255,R),small(255,G),small(255,B0));
 }
 void plate(V a,V b,V c,V d,U color){
  quad(proj(a),proj(b),proj(c),proj(d),hex(color));
 }
 struct Section{float along,wide,deep,shift=0;U color=0;};
 // Cross-section loft. u and v form a right handed basis normal to the axis.
 void loft(V base,V u,V v,V axis,U color,const Section *s,int count,int sides=8,int stripe=-1,U mark=0){
  constexpr float co[]={1,.707107f,0,-.707107f,-1,-.707107f,0,.707107f,1};
  constexpr float si[]={0,.707107f,1,.707107f,0,-.707107f,-1,-.707107f,0};
  constexpr float c6[]={1,.5f,-.5f,-1,-.5f,.5f,1};
  constexpr float s6[]={0,.8660254f,.8660254f,0,-.8660254f,-.8660254f,0};
  const float *cc=sides==8?co:c6,*ss=sides==8?si:s6;
  Point pr[2][8];V at[2][8];
  for(int k=0;k<count;k++){
   int h=k&1,g=1-h;V o=base+axis*s[k].along+u*s[k].shift;
   V a=u*s[k].wide,b=v*s[k].deep;
   for(int j=0;j<sides;j++){
    V p=o+a*cc[j]+b*ss[j];at[h][j]=p;pr[h][j]=proj(p);
   }
   if(!k)continue;
   for(int j=0;j<sides;j++){
    int t=j+1==sides?0:j+1;
    auto A=pr[g][j],D=pr[h][j],B0=pr[g][t],C0=pr[h][t];
    float cross=(C0.x-A.x)*(D.y-B0.y)-(C0.y-A.y)*(D.x-B0.x);
    if(cross>=-.022f)continue;
    V n=(at[h][t]-at[g][j]).cross(at[h][j]-at[g][t]).norm();
    U col=s[k].color?s[k].color:color;
    if(j==stripe||((stripe==sides)&&(j==0||j==sides-1)))col=mark;
    quad(A,B0,C0,D,light(col,n));
   }
  }
 }
 void egg(V c,V u,V v,V up,float w,float d,float h,U col,int n=8){
  Section s[]={{-h,0,0},{-h*.48f,w*.9f,d*.86f},{h*.31f,w,d},{h*.83f,w*.62f,d*.60f},{h,0,0}};
  loft(c,u,v,up,col,s,5,n);
 }
 void tube(V a,V b,float w,float r,U color,int n=6){
  V f=(b-a).norm();V u=(f.z>.85f||f.z<-.85f?X:Z).cross(f).norm(),v=f.cross(u);
  float h=(b-a).len();
  Section s[]={{-w*.45f,0,0},{0,w,w},{h,r,r},{h+r*.45f,0,0}};
  loft(a,u,v,f,color,s,4,n);
 }
};
} // bx
