#pragma once
#include "Raster.h"
namespace bx {
struct Boxers: Paint {
 void face(V head,V f,V l,V up,const Profile &s,bool close){
  U skin=s.skin,hair=s.hair;
  auto local=[&](float x,float y,float z){return head+f*x+l*y+up*z;};
  Section skull[]={{-12,0,0,4},{-10,7,7,2},{-5,10,9,.5f},{2,10.8f,9.7f},{7,10.5f,9.4f,-.5f},{11,8,7.7f,-1},{13,0,0,-1}};
  loft(head,f,l,up,skin,skull,7);
  for(int n=-1;n<=1;n+=2){
   float t=float(n);
   egg(local(-1.3f,t*9.3f,-1),f,l,up,2.4f,1.7f,3.8f,skin,6);
   // Angular brow ridge, sockets, brow and eyes.
   plate(local(11.25f,t*.6f,2),local(8.15f,t*6.8f,3.5f),local(8.4f,t*6.8f,.9f),local(11.2f,t*.6f,-.3f),0x43252a);
   plate(local(11.4f,t*.7f,2.6f),local(8.25f,t*6.9f,3.8f),local(8.3f,t*6.9f,2.55f),local(11.5f,t*.7f,1.48f),hair);
   plate(local(10.98f,t*1.6f,1.05f),local(9.f,t*5.9f,1.95f),local(9.25f,t*5.6f,.68f),local(11.f,t*1.6f,-.10f),0xffe6c6);
   if(close){
    plate(local(11.38f,t*2.55f,1.62f),local(10.76f,t*4.5f,1.94f),local(10.84f,t*4.5f,-.21f),local(11.41f,t*2.55f,-.21f),0x18161f);
    plate(local(10.9f,t*1.9f,-1.7f),local(8.7f,t*6,-.6f),local(8.3f,t*6.7f,-2.25f),local(10.4f,t*3,-3.3f),brightSkin(skin));
    tube(local(-1,t*10.15f,-2.4f),local(-.7f,t*10.45f,.5f),.65f,.7f,0x75372e);
   }
   if(s.beard==2){
    plate(local(8,t*5,-5),local(0,t*9.6f,-1),local(0,t*8.6f,-7),local(7,t*5.5f,-10),hair);
   }
  }
  Section nose[]={{-4.1f,0,0,.4f},{-3.1f,2.9f,2.45f,1},{-1,2.2f,1.3f,1.2f},{2,1.1f,1,.2f},{3,0,0,0}};
  loft(local(10,0,0),f,l,up,skin,nose,5,6);
  if(s.beard){
   Section beard[]={{-13,0,0,3},{-11,7,6,3},{-8,8.5f,7.9f,1.6f},{-5.7f,8.5f,8.8f,1.4f}};
   if(s.beard==2)loft(head,f,l,up,hair,beard,4);
   else egg(local(8,0,-10),f,l,up,2.5f,4.2f,2.5f,hair,6);
   plate(local(10.65f,-4,-5.7f),local(10.65f,4,-5.7f),local(10.85f,3,-4.4f),local(10.85f,-3,-4.4f),hair);
  }
  plate(local(10.8f,-4,-6.9f),local(10.8f,4,-6.9f),local(11,3.5f,-5.95f),local(11,-3.5f,-5.95f),0x391c24);
  if(s.cut){
   float tall=s.cut==2?5.f:s.cut==3?3.f:0.f;
   Section cap[]={{4.6f,11,10,-.6f},{9.5f+tall,11.4f,10.15f,-.5f},{12+tall,8.6f,8,0},{13.6f+tall,0,0}};
   loft(head,f,l,up,hair,cap,4);
   Section back[]={{-4.6f,5.6f,6.7f,-4.5f},{1.4f,8,10,-3.45f},{7,9,10.5f,-2.4f}};
   loft(head,f,l,up,hair,back,3);
   if(s.cut==3||s.cut==4){
    egg(local(2,0,12+tall),f,l,up,10.5f,s.cut==4?3.5f:9.f,4.8f,hair);
   }
  }
 }
 static U brightSkin(U c){return (small(255,int(c>>16)+21)<<16)|(small(255,int((c>>8)&255)+12)<<8)|small(255,int(c&255)+6);}
 void arm(V shoulder,V wrist,V fist,V elbow,V side,U skin,U glove,bool close){
  V upper=elbow-shoulder,low=wrist-elbow;
  V m=upper.norm(),u=side.cross(m).norm(),v=m.cross(u);
  float h=upper.len();
  Section bicep[]={{-7,0,0},{1,9.5f,9.3f},{h*.32f,9.9f,9},{h*.63f,8.6f,7.2f},{h,5.8f,5.4f},{h+4,0,0}};
  loft(shoulder,u,v,m,skin,bicep,6);
  m=low.norm();u=side.cross(m).norm();v=m.cross(u);h=low.len();
  Section fore[]={{-5,0,0},{0,6,5.8f},{h*.33f,7.5f,7.4f},{h,4.7f,5}};
  loft(elbow,u,v,m,skin,fore,4);
  m=(fist-wrist).norm();u=side.cross(m).norm();v=m.cross(u);h=(fist-wrist).len();
  Section mitt[]={{-3,0,0},{-2,6.7f,6.9f},{0,7,7,0,0x19172b},{2,7.3f,7.3f,0,0xf5ebd6},
    {6.2f,7.4f,7.7f},{8,7.6f,7.6f,0,0xfeecd9},{9,7.8f,8.2f,0,0x251d31},
    {h,10.3f,9.7f,1},{h+6,9,9,1},{h+10,5.5f,6,1},{h+11,0,0,1}};
  loft(wrist,u,v,m,glove,mitt,11);
  egg(fist-v*6.f-m*2.f-u*3.3f,u,v,m,5,5,7.1f,glove,6);
  if(close){
   V a=wrist+v*7.75f+m*4;
   plate(a-u*3-m*1.42f,a+u*3-m*1.42f,a+u*3+m*1.42f,a-u*3+m*1.42f,0xe6ecdd);
  }
 }
 void leg(V hip,V knee,V heel,V f,V up,float t,const Profile&s,int idx){
  U shoe=idx?0xebe7dc:0x242337;
  V toe=f.yaw(.22f*t);
  V a=(knee-hip).norm(),u=toe.side().cross(a).norm(),v=a.cross(u);
  float h=(knee-hip).len();
  tube(hip,knee,11,7.2f,s.skin);
  Section shorts[]={{-7,11,11},{7,13.4f,13.6f},{h*.65f,13.9f,12},{h*.74f,14.4f,12.5f,0,s.trim},{h*.76f,14,12}};
  loft(hip,u,v,a,s.trunks,shorts,5,8,t>0?1:6,s.trim);
  V b=heel-knee;
  tube(knee,knee+b*.42f,7.2f,7,s.skin);
  tube(knee+b*.4f,heel,6.9f,4.6f,0xf8f2e6);
  tube(knee+b*.48f,knee+b*.55f,7,6.9f,s.trim);
  tube(knee+b*.64f,heel,6.4f,6.1f,shoe);
  V base=heel-up*7;
  Section boot[]={{0,0,0,6},{.7f,14,6.6f,6},{3.1f,14.2f,6.6f,6,0x141627},{8,13,6.2f,6},{12,8,6,1},{15,0,0,0}};
  loft(base,toe,up.cross(toe),up,shoe,boot,6);
 }
 void boxer(const Pose &p,int idx,V f,float range,U tm,bool close=false,int victory=0){
  auto &s=roster[p.id];V l=f.side();float sign=idx?-1.f:1.f;
  float t=tm%12000*.133f+idx*2.28f,breath=sn(t),step=sn(p.foot*(PI_/16.f))*p.walk*.25f;
  float duck=p.duck*.25f,guard=p.cover*.25f;
  float slip=sn(p.slip*(PI_/13.f)),hit=sn(p.hit*(PI_/10.f));
  float fall=ease((p.down-4.f)/23.f),fold=sn(fall*PI_);
  float shot=0,wind=0,arc=0;
  if(p.move){
   float z=float(p.age)/big(1,int(p.wind));
   float r=(int(p.age)-int(p.wind)-1.f)/big(1,int(p.recover)-1);
   shot=ease((z-.24f)*1.32f)*(1-ease(r*1.35f));
   wind=sn(PI_*unit(z*1.58f));
   arc=sn(PI_*shot);
  }
  bool lead=p.move==JAB||p.move==HOOK;
  float rot=-.56f+(lead?-1:1)*(.78f*shot-.30f*wind)+.1f*breath;
  float crouch=13*duck+11*slip+(p.move==UPPER?8*wind:0)+9*fold;
  float lean=.12f+.10f*duck+.09f*shot-.25f*hit-.04f*wind;
  float tilt=lean*(1-fall)-1.51f*fall;
  V top=Z*cs(tilt)+f*sn(tilt),across=f*cs(tilt)-Z*sn(tilt);
  V tf=across*cs(rot)+l*sn(rot),tl=top.cross(tf);
  float hgt=91+2*breath+step*2+s.reach*.8f-crouch;
  V origin=p.pos+f*(2.5f*breath+shot*6-wind*3-6*hit-24*fall);
  V pelvis=origin+Z*(hgt*(1-fall)+15*fall)+l*(3*step);
  V bend=l*(slip*16+step*1.3f);
  V rib=pelvis+top*38+bend*.7f;
  V neck=pelvis+top*56+bend;
  V hd=neck+top*12+across*(5.6f+duck*2-hit*6)+l*(hit*4);
  V hf=across*cs(.14f-.41f*hit)-top*sn(.14f-.41f*hit);
  V hu=hf.cross(l);
  float wide=float(s.build);
  if(!close){
   for(int j=0;j<2;j++){
    float q=j?1.f:-1.f;
    float stride=step*q;
    V hp=pelvis+l*(10*q)+across*(5*q);
    V heel=p.pos+l*(q*(20+5*fall))+f*((q*26+stride*9)*(1-fall)+58*fall+q*7*fall)+Z*(7.6f+big(0.f,stride)*6+fall*2);
    V knee=(hp+heel)*.5f+Z*(4+fold*25+fall*3)+f*((12+q*7.5f+crouch*.8f)*(1-fall))+l*(4*q);
    leg(hp,knee,heel,f,Z,q,s,idx);
   }
  }
  Section torso[]={{-4,9,15},{10,11.6f,14.7f+wide},{22,11.7f,16.9f+wide},{37,14+wide*.40f,22+wide,1},{46,12,23+wide},{52,8.8f,17+wide},{57,6,7}};
  V spine=top+bend*(1.f/56);
  loft(pelvis,tf,tl,spine,s.skin,torso,7);
  // Raised pectorals, collarbone and shoulder caps share the torso basis.
  for(int j=0;j<2;j++){
   float q=j?1.f:-1.f;
   egg(rib+tf*9.2f+tl*(q*9.5f)+top*1.5f,tf,tl,top,6.3f+wide*.4f,11+wide*.35f,8.6f,s.skin);
   if(close)tube(neck+tl*5*q-top*4+tf*4,rib+tl*q*19+tf*5+top*10,3.8f,3.4f,s.skin);
  }
  if(!close){
   Section belt[]={{-7,12.5f,21.5f},{6,13.6f,19},{8.5f,13.8f,18.3f,0,s.trim},{13,13.2f,17.1f,0,s.trim},{14,13,17,0,s.trunks},{14.1f,0,0}};
   loft(pelvis,tf,tl,spine,s.trunks,belt,6);
  }
  tube(neck-top*8,hd-top*5,9,7.7f,s.skin);
  face(hd,hf,l,hu,s,close);
  for(int j=0;j<2;j++){
   float q=j?1.f:-1.f;
   bool punching=p.move&&(lead==bool(j));
   float ext=punching?shot:0,load=punching?wind:0;
   V shoulder=rib+tl*(q*(22+wide))+top*6+tf*(3+ext*4);
   egg(shoulder,tf,tl,top,10.5f+wide*.32f,10.5f+wide*.4f,10.2f+wide*.25f,s.skin);
   float lift=6*guard-3*duck-4*hit+1.6f*sn(t*1.4f+q);
   V chin=hd+across*((j?23.f:12.f)-guard*(j?8:1))+l*(q*(14-guard*6))+top*((j?-10.f:-6.f)+lift);
   V fist=chin;
   V handDir=(across*(j?.40f:.12f)+top-l*(q*.25f)).norm();
   if(close){
    fist=hd+across*(j?17.f:12.f)+l*(q*19)+top*((j?-17.f:-20.f)+lift);
    handDir=(across*.16f+top-l*(q*.18f)).norm();
   }
   if(punching){
    float reach=small(float(attacks[p.move].range+s.reach)-9.f,range-14);
    float aim=p.low?119.f:158.f;
    V end=p.pos+f*reach+Z*aim+l*(q*(p.move==HOOK?6:1));
    float swing=p.move==HOOK?29.f:3.f;
    fist=mix(chin,end,ext)+l*(q*swing*arc)-f*(9*load)-top*((p.move==UPPER?26.f:6.f)*load+(p.move==UPPER?22.f:1.f)*arc);
    V dir=p.move==UPPER?(across*.44f+top).norm():p.move==HOOK?(across*.6f-l*(q*.8f)).norm():(across-top*(p.low?.27f:0)).norm();
    handDir=mix(handDir,dir,ext).norm();
   }
   if(victory){
    fist=shoulder+top*(61+sn(t)*3)+tl*q*21;handDir=top;
   }
   if(p.down){
    fist=mix(fist,pelvis+top*20+tl*q*56+across*2,fall);handDir=mix(handDir,tl*q,fall).norm();
   }
   V wrist=fist-handDir*16;
   V axis=wrist-shoulder;float span=axis.len();axis=axis.norm();
   V toward=l*q*(.24f+(punching&&p.move==HOOK?ext*2.f:0)+.58f*load)-top+across*(.16f+.33f*guard);
   V bendDir=(toward-axis*toward.dot(axis)).norm();
   float drop=root(big(1.f,33.f*33-span*span*.25f));
   V elbow=(shoulder+wrist)*.5f+bendDir*drop;
   if(p.down)elbow=mix(elbow,pelvis+top*23+tl*q*39,fall);
   arm(shoulder,wrist,fist,elbow,l*q,s.skin,sign>0?0xf1261c:0x1e70ff,close);
  }
 }
};
} // bx
