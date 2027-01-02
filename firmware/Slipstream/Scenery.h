#pragma once
#include "Raster.h"
namespace air {
struct Sky{
 C top,mid,horizon,cloud,lit,sea,shoal,grass,pine,rock,ice,sun;
};
constexpr Sky skies[]={
 {hex(0x1465a5),hex(0x5bc6ef),hex(0xffebc3),hex(0xfffdf1),hex(0xffe194),hex(0x075986),hex(0x15b8bc),hex(0x93bd60),hex(0x256754),hex(0x67637b),hex(0xfaf4e7),hex(0xfffbdb)},
 {hex(0x332767),hex(0xb05d95),hex(0xffb76b),hex(0xffd5a5),hex(0xff9f4b),hex(0x302a63),hex(0x966483),hex(0xb67c48),hex(0x503749),hex(0x4b3b64),hex(0xffc7ba),hex(0xffebb2)},
 {hex(0x091332),hex(0x253d77),hex(0xb88098),hex(0x8795bf),hex(0xb8ceff),hex(0x0d2248),hex(0x235388),hex(0x395679),hex(0x182b48),hex(0x302949),hex(0xa6c1ee),hex(0xfff8db)}
};
struct Scenery:Paint {
 const Sky* pal=&skies[0];V light;
 int dusk=0,timer=0;
 C fog(C c,int k)const{return tint(c,pal->horizon,k);}
 void sky(){
  clearZ();
  light=nose(.49f)+Z*(dusk==0?.109f:dusk==1?.11f:.298f);
  const Sky& p=*pal;C stripes[240];
  for(int i=0;i<240;i++){
   if(i<44)stripes[i]=tint(fog(p.sea,21),p.horizon,i*32/44);
   else if(i<78)stripes[i]=tint(p.horizon,p.mid,(i-44)*32/34);
   else stripes[i]=tint(p.mid,p.top,small(32,(i-78)*32/70));
  }
  int dx=int(cam.right.z*256),dy=int(-cam.up.z*256);
  int left=int(256*(44+cam.fwd.z*focal+cam.up.z*sy-cam.right.z*sx));
  for(int y=0;y<H;y++,left+=dy){
   int k=left;
   for(int x=0;x<W;x++,k+=dx)pix[y*W+x]=stripes[limit(k>>8,0,239)];
  }
  if(dusk==2)for(int i=0;i<150;i++){
   U r=hash2(i,41+i/8);V v=cam.to(nose(i*.781f)+Z*((r%153)/90.f+.02f));
   if(v.y>.12f){Point a=project(v*50);pixel(int(a.x),int(a.y),tint(p.mid,snow,10+(r>>6)%23));}
  }
  V s=cam.to(light);
  if(s.y>.32f){
   Point q=project(s*100);
   int x=int(q.x),y=int(q.y),size=dusk==1?13:9;
   for(int n=4;n>=1;n--)oval(x,y,size+n*n*2,size+n*n*2,p.lit,3);
   oval(x,y,size,size,p.sun);
   if(dusk==1)for(int j=4;j<size;j+=3)bar(x-size+2,y+j,2*size-3,1,p.horizon);
  }
  // Billowing, layered patches of cloud in world directions.
  for(int i=0;i<34;i++){
   U rng=hash2(i,37);float a=i*2.39f+.045f*sn(timer*.001f+i);
   V n=nose(a),v=cam.to(n+Z*(.068f+(rng%88)*.007f));
   if(v.y<.39f)continue;
   Point q=project(v*500);
   if(q.y< -26||q.y>H+26||q.x< -48||q.x>W+48)continue;
   V u=cam.to(n.side());
   for(int j=-3;j<=3;j++){
    float m=.013f+(.037f-.009f*mag(j))*((roll(rng)%17+12)/27.f);
    Point pos=project((v+u*(j*.041f)+cam.to(Z)*m*.5f)*500);
    int w=int((m+.036f)*focal),h=big(1,int(m*focal));
    oval(int(pos.x),int(pos.y),w,h,tint(p.cloud,p.mid,4+mag(j)*4));
    oval(int(pos.x),int(pos.y)+h/2,w,big(1,h/2),tint(p.cloud,p.mid,14+mag(j)*3));
   }
  }
 }
 C terrain(float h,int lightness,U rnd)const{
  const auto& p=*pal;
  if(h<1)return p.sea;
  C c=h<14?tint(p.lit,p.grass,8):h<120?tint(p.grass,p.pine,(rnd>>12)%9):h<420?tint(p.pine,p.grass,(rnd>>5)%14):h<740?tint(p.pine,p.rock,16):h<925?p.rock:p.ice;
  int b=lightness+int(rnd%7)-3;
  return b>0?tint(c,p.lit,b):tint(c,ink,-b);
 }
 struct Node{V v;Point p;int h,out;};
 Node row[2][59];
 void landTri(const Node& a,const Node& b,const Node& c,C col){
  int k=a.out|b.out|c.out;
  if(a.out&b.out&c.out)return;
  if(k&16)face(a.v,b.v,c.v,col);
  else tri(a.p,b.p,c.p,col);
 }
 // Blend a sandy contour along the coast without changing the triangle's physical slope.
 void shore(const Node& a,const Node& b,const Node& c,C col,int haze){
  if(a.out&b.out&c.out)return;
  int wet=(a.h==0)+(b.h==0)+(c.h==0);
  if(!wet){landTri(a,b,c,col);return;}
  C sand=fog(tint(pal->lit,pal->cloud,10),haze);
  C surf=fog(tint(pal->sea,pal->shoal,21),haze);
  if(wet==3){landTri(a,b,c,fog(tint(pal->sea,pal->shoal,6),haze));return;}
  const Node* t[]={&a,&b,&c};int k=0;
  while((t[k]->h==0)!=(wet==1))++k;
  const Node &u=*t[k],&v=*t[(k+1)%3],&w=*t[(k+2)%3];
  auto section=[](const Node& l,const Node& h,float height){
   return mix(l.v,h.v,limit(height/h.h,.08f,.84f));
  };
  if(wet==1){
   V p=section(u,v,6),q=section(u,w,6),r=section(u,v,11),s=section(u,w,11);
   face(u.v,p,q,surf);quad(p,r,s,q,sand);quad(r,v.v,w.v,s,col);
  }else{
   V p=section(v,u,6),q=section(w,u,6),r=section(v,u,11),s=section(w,u,11);
   quad(v.v,w.v,q,p,surf);quad(p,q,s,r,sand);face(u.v,r,s,col);
  }
 }
 V east,north,vert;
 void block(V v,float w,float l,float h,C col,C roof){
  V a=east*w,b=north*l,r=vert*h,m=v-a-b,n=v+a-b,k=v+a+b,j=v-a+b;
  quad(m,n,n+r,m+r,col);quad(k,j,j+r,k+r,col);
  C dark=tint(col,ink,11);
  quad(n,k,k+r,n+r,dark);quad(j,m,m+r,j+r,dark);
  quad(m+r,n+r,k+r,j+r,roof);
 }
 void tower(V v,int kind,int haze){
  C c=fog(snow,haze),rc=fog(red,haze),shadow=fog(mid,haze);
  if(kind==0){
   for(int i=0;i<5;i++)block(v+vert*(i*18.f),13-i,13-i,18,i%2?rc:c,shadow);
   block(v+vert*90,14,14,8,shadow,c);
   mark(v+vert*104,timer%60>21?gold:snow,1);
  }else if(kind==1){
   wire(v,v+vert*119,c,0);
   V center=v+vert*119;mark(center,c,1);
   for(int i=0;i<3;i++){
    float t=.028f*timer+i*2.0944f;
    V ray=east*sn(t)+vert*cs(t),right=(east*cs(t)-vert*sn(t))*3;
    face(center-right,center+right,center+ray*53,c);
    wire(center,center+ray*53,c);
   }
  }else{
   block(v,10,10,50,shadow,c);block(v+vert*48,17,17,13,fog(hex(0x1d5268),haze),rc);
   wire(v+vert*59,v+vert*80,c);mark(v+vert*81,gold);
  }
 }
 void worldMesh(){
  int ox=int(eye.x/cell),oy=int(eye.y/cell);
  east=cam.to(X);north=cam.to(Y);vert=cam.to(Z);
  const int range=28;
  V flatPos=local({float(ox-range)*cell,float(oy-range)*cell,0});
  float top=big(0.f,eye.z);
  for(int j=0;j<=2*range;j++){
   Node* now=row[j&1],*old=row[1-(j&1)];V v=flatPos+north*(j*cell);
   for(int i=0;i<=2*range;i++,v=v+east*cell){
    Node& n=now[i];n.h=elev(ox+i-range,oy+j-range);n.v=v+vert*float(n.h);
    n.out=side(n.v);if(n.v.y>=cut)n.p=project(n.v);
    if(!i||!j)continue;
    Node &a=old[i-1],&b=old[i],&d=now[i-1];
    if(a.out&b.out&d.out&n.out)continue;
    int x=ox+i-range-1,y=oy+j-range-1;
    float dx=(x+.5f)*cell-eye.x,dy=(y+.5f)*cell-eye.y;
    float squareRange=dx*dx+dy*dy;
    if(squareRange>42771600.f)continue;
    int haze=limit(int(root(squareRange+top*top*.27f)*.0053f)-2,0,32);
    U rnd=hash2(x,y);
    int sum=a.h+b.h+n.h+d.h;
    if(!sum){
     int k=elev(x-1,y)+elev(x+2,y)+elev(x,y-1)+elev(x,y+2)>0?3:0;
     int shine=0;
     if(dy>0){float u=ab(dx-dy*.533f);shine=int(21.f*unit(1.f-u/(dy*.17f+50)));}
     C w=fog(tint(tint(pal->sea,pal->shoal,k+int((rnd>>6)%3)),pal->lit,shine/2),haze);
     landTri(a,b,n,w);landTri(a,n,d,w);
     if(squareRange<10000000.f){
      int count=squareRange<2600000?9:2;
      for(int l=0;l<count;l++){
       float u=float(20+(roll(rnd)%192)),v0=float(20+(roll(rnd)%192));
       V pos=a.v+east*u+north*v0+vert*.7f;
       if(side(pos))continue;
       C c=tint(w,shine?pal->sun:pal->shoal,4+int(rnd%9)+shine);
       if(l==0||squareRange<2150000.f)wire(pos,pos+east*(7.f+int((rnd>>8)%30)+4*sn(.048f*timer+l)),c);else mark(pos,c);
      }
     }
     continue;
    }
    int diffX=a.h-b.h+d.h-n.h,diffY=n.h-a.h+b.h-d.h;
    int light0=limit((diffX+diffY)/19,-15,14);
    C c1=terrain((a.h+b.h+n.h)/3.f,light0,rnd),c2=terrain((a.h+n.h+d.h)/3.f,light0+2,rnd>>4);
    if(!a.h&&!b.h&&!n.h)c1=pal->shoal;
    if(!a.h&&!n.h&&!d.h)c2=pal->shoal;
    shore(a,b,n,fog(c1,haze),haze);shore(a,n,d,fog(c2,haze),haze);
    if(squareRange>8800000||a.h<5||a.h>870||side(a.v)&side(a.v+vert*160))continue;
    bool runway=false;
    for(const auto& ar:airports)if(mag(ar.x-x)<2&&mag(ar.y-y)<7){runway=true;break;}
    if(runway)continue;
    if(rnd%29==0&&a.h<170){tower(a.v,0,haze);continue;}
    if(rnd%21==0&&a.h>240){tower(a.v,1,haze);continue;}
    if(mag(diffX)+mag(diffY)<118&&a.h<190&&rnd%3==0){
     for(int k=0;k<6;k++){
      float tx=(k%3)*53.f,ty=(k/3)*68.f;
      V w={(x*cell)+tx,(y*cell)+ty,0};w.z=floorZ(w)-8;
      U seed=roll(rnd);
      V home=local(w);
      float ht=24+(seed%71);
      block(home,16,19,ht,fog((seed>>8)%2?snow:grey,haze+3),fog(seed%3?amber:mid,haze));
      if(dusk==2)mark(home+vert*(ht*.68f)-north*20,gold);
     }
    }else if(squareRange<3200000.f){
     C fg=fog(tint(pal->pine,ink,8),haze);
     for(int k=0;k<5;k++){
      float tx=.01f*(roll(rnd)%85),ty=.01f*(roll(rnd)%85);
      V v0=a.v+(b.v-a.v)*big(0.f,tx-ty)+(d.v-a.v)*big(0.f,ty-tx)+(n.v-a.v)*small(tx,ty);
      if(side(v0))continue;
      int ht=17+rnd%29;
      V top=v0+vert*float(ht),half={ht*.23f,0,0};
      face(v0-half,top,v0+half,fg);face(v0,top,v0+half,tint(fg,ink,7));
     }
    }
   }
  }
 }
 void airfield(const Field& ar){
  V d=delta(ar.origin(),eye);if(d.dot(d)>40600000)return;
  V v=cam.to(d);
  int haze=limit(int(d.len()*.0049f)-2,0,30);
  auto paintStrip=[&](float x,float y,float a,float b,float z,C c){
   V p=v+east*x+north*y+vert*z,q=east*a,r=north*b;
   quad(p-q-r,p+q-r,p+q+r,p-q+r,fog(c,haze));
  };
  bias=4;paintStrip(0,0,45,1050,.28f,hex(0x414951));
  bias=7;
  for(int s=-1;s<=1;s+=2){
   paintStrip(40*s,0,1.4f,1047,.32f,snow);
   for(int i=-2;i<=2;i++)paintStrip(i*12.f,992.f*s,3,44,.34f,snow);
   for(int j=-10;j<=10;j++)mark(v+east*(45.f*s)+north*(103.f*j)+vert*2,mag(j)>8?red:gold,dusk==2&&d.len()<700?1:0);
  }
  for(int k=-10;k<=10;k++)paintStrip(0,k*90.f,1.5f,22,.33f,snow);
  bias=0;
  if(haze>20)return;
  tower(v+east*125-north*160,2,haze);
  for(int i=0;i<6;i++)block(v+east*163+north*(i*137.f+60),50,48,26,fog(grey,haze),fog(i%2?mid:red,haze));
  for(int i=0;i<3;i++)tower(v-east*220+north*(540+i*207.f),1,haze);
 }
 void ring(const Sim& sim,int i){
  const Marker& gate=sim.job().markers[i];V center=cam.to(delta(gate.pos(),eye));
  if(center.y< -gate.r||center.y>4750)return;
  bool active=i==sim.f.gate;
  V normal=sim.job().kind==SURVEY?flat(delta(gate.pos(),eye)).norm():sim.gateDir(i);
  V right=cam.to(normal.side());
  float thick=active?.065f:.032f;
  V p=center+vert*gate.r;
  V q=center+vert*(gate.r*(1-thick));
  for(int j=1;j<=32;j++){
   float t=tau*j/32;V dir=right*sn(t)+vert*cs(t);V o=center+dir*gate.r,u=center+dir*(gate.r*(1-thick));
   C c=active?(((j+timer/6)%8)<2?snow:sim.job().kind==SURVEY?blue:gold):fog(blue,10);
   quad(p,q,u,o,c);
   if(active||j%2)wire(p,o,c);
   p=o;q=u;
  }
 }
 void landscape(const Sim& sim,bool menu){
  const auto& f=sim.f;dusk=sim.log.light;pal=skies+dusk;timer=menu?sim.age:f.frames;
  cut=1.35f;zScale=1792000;bias=0;sx=120;sy=65;focal=139;
  if(menu){
   eye={46*cell,25*cell,440};cam.orient(.075f+.06f*sn(sim.age*.007f),-.146f,0);
  }else{
   bool cockpit=sim.log.cam;
   float down=cockpit?.061f:limit(.053f+f.agl*.00033f,.053f,.18f);
   float bank=cockpit?f.bank:.24f*sn(f.bank);
   cam.orient(f.yaw,f.pitch-down,bank);
   V dir=f.heading();
   float dist=sim.plane().span*1.74f;
   eye=cockpit?f.p+Z*2.7f:f.p-dir*dist+Z*(3.f+dist*.17f);
   eye.z=big(eye.z,floorZ(eye)+1.85f);
  }
  sky();worldMesh();
  for(auto& a:airports)airfield(a);
  if(!menu&&sim.objective())for(int i=small(sim.job().n-1,f.gate+4);i>=f.gate;i--)ring(sim,i);
  if(!menu&&f.smoke&&f.trailN>1){
   for(int j=1;j<f.trailN;j++){
    V p=cam.to(delta(f.trail[(f.trailHead+47-j)%46],eye)),q=cam.to(delta(f.trail[(f.trailHead+46-j)%46],eye));
    wire(p,q,fog(snow,j/2),j<22?1:0);
   }
  }
 }
};
}
