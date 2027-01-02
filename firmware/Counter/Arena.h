#pragma once
#include "Fighter.h"
#include "Fight.h"
namespace bx {
struct Arena: Boxers{
 void star(int x,int y,int r,C c){
  if(x< -r||x>=W+r||y<0||y>=H)return;
  bar(x-r,y,r*2+1,1,c);bar(x,y-r,1,2*r+1,c);bar(x-1,y-1,3,3,snow);
 }
 void house(int venue,int shift,U frame){
  static constexpr C lights[]={hex(0x56b6ff),hex(0xe44f37),hex(0x9176fa),hex(0xedb460)};
  C accent=lights[venue],bg=hex(0x0a0e20);
  for(int y=0;y<H;y++)bar(0,y,W,1,tint(bg,accent,big(0,8-mag(y-36)/3)));
  for(int i=-1;i<4;i++){
   int x=97*i+shift%97+7;
   if(x< -50||x>W+43)continue;
   for(int y=25;y<72;y++){
    int z=x+(y-26)/3;shade(z-(y-25)/3,y,10+(y-25)*2/3,1,accent,3);
   }
   bar(x-6,21,30,7,bg);
   for(int j=0;j<5;j++){
    int a=x+j*6-4;
    oval(a,24,7,6,accent,6);bar(a-1,23,3,3,accent);bar(a-1,23,3,2,snow);
   }
   if((frame/3+i*37)%57==0)star(x+11,24,6,accent);
  }
  bar(0,39,W,2,tint(bg,accent,16));
  for(int j=0;j<8;j++){
   int y=43+j*7;U seed=1831u+98897u*U(j);
   if(j==3){
    bar(0,y-3,W,4,ink);bar(0,y-3,W,1,tint(accent,bg,12));
    for(int i=-15;i<W;i+=9)bar(i+shift%9,y-2,5,1,accent);
   }
   int x0=shift%8+(j&1)*4;
   for(int i=-2;i<33;i++){
    int x=i*8+(roll(seed)%4)+x0;
    int a=y+(roll(seed)%4);
    C shirt=tint(ink,roll(seed)%5?accent:grey,2+roll(seed)%6);
    C skin=tint(shirt,roll(seed)%3?hex(0xeb9d74):grey,5+roll(seed)%8);
    bar(x-2,a+3,7,6,shirt);bar(x,a+1,3,3,skin);bar(x-1,a,4,2,bg);
    if(!(roll(seed)%7))bar(x+4,a,1,6,shirt);
   }
  }
  for(int i=0;i<5;i++){
   U seed=(frame/4+19)*191u+i*317u;
   if(roll(seed)%5<2){int x=roll(seed)%W,y=43+roll(seed)%36;star(x,y,2+roll(seed)%3,blue);}
  }
 }
 void tile(V p,V q,V r,V s,C col){quad(proj(p),proj(q),proj(r),proj(s),col,false);}
 void emblem(C logo){
  V prev=X;
  for(int j=1;j<=24;j++){
   V next=X.yaw(j*PI_/12);
   tile(prev*78,next*78,next*83,prev*83,logo);
   tile(prev*71,next*71,next*72,prev*72,logo);prev=next;
  }
  for(int j=-1;j<2;j++){
   V p=X*float(24*j);
   tile(p-X*24-Y*33,p-X*9-Y*33,p+X*24+Y*33,p+X*9+Y*33,logo);
  }
  for(int i=0;i<2;i++)for(int j=0;j<3;j++){
   V d=i?X:X*-1.f;V p=Y*(16.f*j-14);
   tile(p+d*90,p+d*(137.f+16*j),p+d*(148.f+16*j)+Y*10,p+d*90+Y*10,logo);
  }
 }
 void mat(int venue){
  const float size=264;
  static constexpr C mats[]={hex(0x518eb1),hex(0x887985),hex(0x6878a8),hex(0x488895)};
  C cloth=mats[venue],edge=tint(cloth,ink,13),logo=tint(cloth,snow,10);
  V a[4]={{-size,-size,0},{size,-size,0},{size,size,0},{-size,size,0}};
  tile(a[0],a[1],a[2],a[3],cloth);
  for(int i=0;i<4;i++){
   V p=a[i],q=a[(i+1)&3];
   tile(p,q,q*.925f,p*.925f,edge);
   tile(p*.912f,q*.912f,q*.905f,p*.905f,logo);
   tile(p*.679f,q*.679f,q*.674f,p*.674f,tint(cloth,edge,11));
  }
  emblem(logo);
  for(int i=0;i<4;i++){
   V p=a[i],q=a[(i+1)&3],u=(q-p).norm();
   if(u.side().dot(forward)>.02f)continue;
   static constexpr C ropes[]={hex(0x214787),hex(0xa6c0dc),hex(0xcedade),hex(0xd42e36)};
   for(int n=0;n<4;n++){
    float h=40+31*n;V d=Z*h;
    V old=p+d;
    for(int j=1;j<=4;j++){
     V next=mix(p,q,j*.25f)+d-Z*(j==2?4.f:j==4?0.f:3.f);
     tile(old-Z*2.7f,next-Z*2.7f,next+Z*2.7f,old+Z*2.7f,tint(ropes[n],ink,14));
     tile(old,next,next+Z*2.2f,old+Z*2.2f,ropes[n]);old=next;
    }
   }
   for(int k=1;k<=3;k++){
    V s=mix(p,q,k*.25f);
    tile(s-u*2+Z*37,s+u*2+Z*37,s+u*2+Z*132,s-u*2+Z*132,hex(0x9eaaca));
   }
  }
  for(int i=0;i<4;i++){
   V p=a[i];if((p-center).dot(forward)<-35)continue;
   C pad=i==2?blue:i==0?red:hex(0xd2d8e6);
   tile(p-right*8,p+right*8,p+right*8+Z*143,p-right*8+Z*143,ink);
   tile(p-right*13+Z*19,p+right*13+Z*19,p+right*13+Z*146,p-right*13+Z*146,tint(pad,ink,8));
   tile(p-right*12+Z*19,p-right*9+Z*19,p-right*9+Z*146,p-right*12+Z*146,pad);
   Point c=proj(p+Z*130);
   if(c.x>=0&&c.x<W)for(int j=0;j<3;j++)band(int(c.x)-3,int(c.y)+4*j,5,2,ink);
  }
 }
 void floorShadow(const Pose &p,V f){
  auto c=proj(p.pos-f*float(p.down));float scale=focus/(dist+(p.pos-center).dot(forward));
  oval(int(c.x),int(c.y),int((53+p.down*1.6f)*scale),int(11*scale),ink,10);
  for(int j=0;j<2;j++){
   float t=j?1.f:-1.f;
   V foot=p.pos+f*(t*26+t*sn(p.foot*PI_/16.f)*p.walk*2.25f)+f.side()*(t*20);
   auto b=proj(foot+f*4.f);
   if(p.down<8)oval(int(b.x),int(b.y),int(18*scale),int(5*scale),ink,16);
  }
 }
 void sparks(const Frame &pic,V f){
  if(!pic.fx)return;
  auto &p=pic.f[pic.left];V dir=pic.left?f:f*-1.f;
  Point hit=proj(p.pos-dir*15+Z*(pic.body?118.f:155.f));
  U seed=7331;float count=7.f-pic.fx;
  for(int i=0;i<(pic.force?17:8);i++){
   int dx=int(roll(seed)%22)-10,dy=int(roll(seed)%23)-15;
   int x=int(hit.x+dx*count*.42f),y=int(hit.y+dy*count*.38f+.25f*count*count);
   line(x,y,x+dx/4,y+dy/4,i%3==0?(pic.force?gold:blue):snow);
  }
 }
 void scene(const Engine &g){
  Frame live;
  bool replaying=g.page==REPLAY;
  if(!replaying)g.record(live);
  const Frame& pic=replaying?g.replay():live;
  auto &pa=pic.f[0];auto &pb=pic.f[1];V d=pb.pos-pa.pos,f=d.norm();float range=d.len();
  int v=replaying?2:g.sideView;
  float angle=v==1?-.77f:v==2?.40f:-.09f;
  angle+=.065f*sn((pic.time%3600)*.021f);
  if(replaying)angle=-.64f+g.age*.0065f;
  int down=big(int(pa.down),int(pb.down));
  float drop=ease(down/22.f);
  float zoom=(v==2?.54f:v==1?.73f:.632f)-.15f*drop;
  zoom=small(zoom,215.f/(range+70.f));
  float tilt=(v==2?.346f:v==1?.126f:.245f)+drop*.15f;
  float bump=(replaying?0:g.shake)*((pic.time&1)?-.48f:.48f);
  V aim=(pa.pos+pb.pos)*.5f+Z*((v==1?106.f:89.f)-15*drop);
  if(down)aim=aim+f*((pa.down?-1.f:1.f)*25*drop);
  view(aim,f.yaw(angle),zoom,515,120+bump,79+.5f*bump,tilt);
  int venue=g.rival/2;
  house(venue,int(forward.x*75+forward.y*125-aim.dot(right)*.27f),pic.time);
  mat(venue);floorShadow(pa,f);floorShadow(pb,f*-1.f);clearZ();
  boxer(pa,0,f,range,pic.time);boxer(pb,1,f*-1.f,range,pic.time);
  sparks(pic,f);
 }
};
} // bx
