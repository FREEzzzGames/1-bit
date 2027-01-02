#pragma once
#include "Scenery.h"
namespace air {
struct Model:Scenery{
 V origin,wing,body,up;
 V at(float x,float y,float z)const{return origin+wing*x+body*y+up*z;}
 void rod(V p,V q,C c){wire(at(p.x,p.y,p.z),at(q.x,q.y,q.z),c);}
 void skin(V p,V q,V r,V s,C c){
  quad(at(p.x,p.y,p.z),at(q.x,q.y,q.z),at(r.x,r.y,r.z),at(s.x,s.y,s.z),c);
 }
 // Faceted elliptical sections along the aircraft axis, in half-span units.
 void tube(float x,float y,float z,float r,float h,float y2,float z2,float r2,float h2,C color){
  V p=at(x+r,y,z),q=at(x+r2,y2,z2);
  for(int j=1;j<=10;j++){
   float a=tau*j*.1f,dx=cs(a),dy=sn(a);
   V s=at(x+r*dx,y,z+h*dy),t=at(x+r2*dx,y2,z2+h2*dy);
   int light=int(11*sn(a-.56f)-4*cs(a));
   quad(p,q,t,s,light>0?tint(color,snow,light):tint(color,ink,4-light));p=s;q=t;
  }
 }
 void panel(int dir,float y,float z,float width,float depth0,float depth1,float sweep,float rise,C base,C trim,bool mainWing,bool checks){
  float prev=0;
  for(int i=0;i<5;i++){
   const float breaks[]={.42f,.61f,.75f,.91f,1.f};
   float t=breaks[i],d=(depth0+(depth1-depth0)*prev)*.5f,e=(depth0+(depth1-depth0)*t)*.5f;
   float x=dir*width*prev,u=dir*width*t,fy=y-sweep*prev,gy=y-sweep*t,za=z+rise*prev,zb=z+rise*t;
   C top=(i==4||(mainWing&&i==2))?trim:base;
   if(i==1&&checks)top=trim;
   V a={x,fy+d,za},b={u,gy+e,zb},c={u,gy-e,zb},d0={x,fy-d,za};
   V p={x,fy+.46f*d,za+.023f},q={u,gy+.46f*e,zb+.018f};
   skin(a,b,q,p,tint(top,snow,9));skin(p,q,c,d0,top);
   skin(a,b,c,d0,tint(top,ink,14));
   rod(d0,c,tint(top,ink,20));
   if(checks){
    for(int k=0;k<4;k++){
     float t0=.42f+k*.08f,t1=t0+.08f;
     if(i!=1)break;
     float xx=dir*width*t0,uu=dir*width*t1;
     float b0=z+rise*t0+.022f,b1=z+rise*t1+.022f;
     float yc=y-sweep*t0,yd=y-sweep*t1;
     skin({xx,yc,b0},{uu,yd,b1},{uu,yd-e,b1-.016f},{xx,yc-d,b0-.016f},k%2?trim:base);
    }
   }
   prev=t;
  }
 }
 void model(const Sim& sim,bool hangar){
  int type=sim.log.plane;
  const Plane &spec=sim.plane();
  const auto& f=sim.f;
  bool jet=type==5,twin=type==2,pitts=type==3,high=type<2,extra=type==4;
  C base=spec.paint,trim=spec.stripe;
  float len=spec.len/spec.span;
  clearZ();cut=.35f;zScale=105000.f;bias=0;
  Axes orient;
  if(hangar){
   cam.orient(0,-.335f,0);orient.orient(-1.04f+sim.age*.009f,.048f,.09f);
   sx=164;sy=51;focal=158;origin={0,jet?3.48f:3.01f,0};
  }else{
   cam.orient(0,-(f.ground?.138f:.273f)+.035f*sn(f.pitch),0);
   orient.orient(-sn(f.bank)*.086f,limit(.07f*sn(f.pitch),-.07f,.07f),f.bank-.24f*sn(f.bank));
   sx=120;sy=f.ground?90:86;focal=150;origin={0,jet?4.22f:3.96f,0};
  }
  wing=cam.to(orient.right);body=cam.to(orient.fwd);up=cam.to(orient.up);
  float tail=-len*.98f,front=len*.88f;
  float fat=jet?.133f:high?.119f:pitts?.162f:twin?.084f:.128f;
  float aft=jet?.075f:.032f;
  tube(0,tail-.04f,.035f,0,0,tail,.035f,aft,aft,jet?ink:trim);
  tube(0,tail,.035f,aft,aft,-len*.24f,0,fat,fat,base);
  tube(0,-len*.24f,0,fat,fat,len*.32f,0,fat,fat,base);
  tube(0,len*.32f,0,fat,fat,front,.002f,jet?.055f:fat*.83f,fat*.77f,base);
  tube(0,front,.002f,jet?.055f:fat*.83f,fat*.77f,len,.005f,0,0,jet?ink:trim);
  if(jet){
   tube(0,tail-.048f,.035f,.055f,.055f,tail,.035f,aft,aft,mid);
   tube(0,tail-.055f,.035f,0,0,tail-.048f,.035f,.053f,.053f,f.throttle>.85f?amber:ink);
  }
  float cabinBack=jet?.014f:high?-.26f:-.28f,cc=jet?.35f:.044f;
  float cabinFront=jet?.78f:high?.28f:.34f,caph=high?fat*1.52f:fat*1.32f;
  tube(0,cabinBack,fat*.59f,fat*.68f,.03f,cc,caph,fat*.92f,fat*.81f,hex(0x1d425a));
  tube(0,cc,caph,fat*.92f,fat*.81f,cabinFront,fat*.6f,fat*.51f,.017f,hex(0x285776));
  rod({-.028f,cabinBack+.07f,fat*1.15f},{-.04f,cc,caph+fat*.83f},hex(0x9fe5f5));
  rod({-.04f,cc,caph+fat*.83f},{-.023f,cabinFront-.042f,fat*1.18f},grey);
  float wZ=high?.20f:pitts?-.085f:-.045f;
  float wY=jet?-.06f:high?.072f:.058f;
  float sweep=jet?.325f:twin?.085f:.019f;
  for(int dir=-1;dir<=1;dir+=2){
   float s=float(dir);
   C side=tint(base,ink,15);
   rod({s*aft,tail,.047f},{s*fat,-.18f,.008f},trim);
   rod({s*fat,-.18f,.008f},{s*fat,front*.72f,.015f},trim);
   panel(dir,wY,wZ,1,jet?.555f:twin?.298f:.38f,jet?.214f:twin?.098f:.24f,sweep,jet?.025f:.055f,base,trim,true,pitts||extra);
   if(high){
    rod({s*.112f,.055f,-.09f},{s*.592f,.082f,wZ+.025f},side);
    rod({s*.106f,.18f,.034f},{s*.098f,.14f,wZ},base);
    if(type==1)for(int j=0;j<5;j++)rod({s*.119f,-.26f+j*.094f,.063f},{s*.119f,-.20f+j*.094f,.063f},ink);
   }
   if(pitts){
    panel(dir,.156f,.33f,1.04f,.38f,.278f,.014f,.004f,base,trim,true,true);
    for(int k=0;k<2;k++){
     float x=s*(.24f+.51f*k);
     rod({x,-.01f,wZ+.03f},{x,.244f,.33f},ink);
     rod({x,.141f,wZ+.03f},{x,.015f,.33f},side);
    }
   }
   if(twin||jet){
    float px=jet?s*.98f:s*.342f,py=jet?-.31f:.129f,pz=jet?-.014f:.023f;
    float wide=jet?.052f:.079f;
    tube(px,py-.38f,pz,0,0,py,pz,wide,wide,trim);
    tube(px,py,pz,wide,wide,py+.254f,pz,0,0,base);
    if(jet){
     tube(s*.13f,-.63f,0,.026f,.036f,.28f,0,.086f,.11f,base);
     tube(s*.13f,.28f,0,.086f,.11f,.292f,0,0,0,ink);
    }else{
     rod({s*.943f,-.09f,.016f},{s*.99f,-.12f,.119f},trim);
     rod({px,py+.254f,pz-.125f},{px,py+.254f,pz+.142f},mid);
    }
   }
   if((!jet&&!twin)||f.ground||(!hangar&&f.agl<75)){
    float strut=high?.26f:pitts?.33f:.226f;
    rod({s*.075f,.014f,-.074f},{s*.187f,0,-strut},side);
    tube(s*.19f,-.072f,-strut,.013f,.02f,0,-strut,.037f,.053f,ink);
    tube(s*.19f,0,-strut,.037f,.05f,.073f,-strut,0,0,ink);
    mark(at(s*.19f,-.036f,-strut),ink);
   }
   float level=twin?.31f:jet?.12f:.062f;
   panel(dir,tail+.15f,level,jet?.48f:pitts?.435f:.377f,jet?.36f:.235f,.127f,jet?.164f:.062f,.006f,base,trim,false,false);
   mark(at(s,wY-sweep,wZ+.065f),dir<0?red:hex(0x35ff9f),timer%58<5?1:0);
  }
  float tip=jet?.56f:twin?.315f:pitts?.364f:.315f;
  float tipY=jet?tail-.065f:tail+.016f;
  for(int side=-1;side<=1;side+=2){
   float dx=side*.013f;
   skin({dx,tail,.04f},{dx,tail+(jet?.59f:.36f),.041f},{dx,tipY+.156f,tip},{dx,tipY,tip},base);
   dx*=1.33f;
   skin({dx,tail+.024f,tip*.62f},{dx,tipY+.2f,tip*.62f},{dx,tipY+.165f,tip*.88f},{dx,tipY+.012f,tip*.88f},trim);
  }
  rod({0,tail,.05f},{0,tipY,tip},trim);
  rod({0,tipY,tip},{0,tipY+.156f,tip},ink);
  if(!jet&&!twin){
   float r=timer*(hangar?.15f:.27f+f.throttle*.46f),u=.255f*cs(r),v=.255f*sn(r);
   rod({-u,len-.015f,-v},{u,len-.015f,v},mid);mark(at(0,len,0),snow);
  }
 }
};
}
