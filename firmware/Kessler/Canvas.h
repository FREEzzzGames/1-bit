#pragma once
#include "Core.h"
#include "Font.h"
#include "Art.h"
namespace ks {
using Color=uint16_t;
constexpr Color rgb(int r,int g,int b){return Color(((r>>3)<<11)|((g>>2)<<5)|(b>>3));}
constexpr Color white=rgb(237,246,255), cyan=rgb(69,233,255), red=rgb(255,73,55),
 navy=rgb(6,13,28),lineBlue=rgb(37,71,98),ink=rgb(2,5,13),blue=rgb(135,174,208),
 gold=rgb(255,193,52),green=rgb(100,255,158),violet=rgb(206,123,255);
inline Color half(Color a){return (a&0xf7de)>>1;}
inline Color mix(Color a,Color b){return half(a)+half(b);}
struct Canvas {
 Color pix[H*W]={};
 void dot(int x,int y,Color c){if(unsigned(x)<W&&unsigned(y)<H)pix[y*W+x]=c;}
 void box(int x,int y,int w,int h,Color c){
  int ex=lo(W,x+w),ey=lo(H,y+h);x=hi(x,0);y=hi(y,0);
  for(;y<ey;++y)for(int i=x;i<ex;i++)pix[y*W+i]=c;
 }
 void outline(int x,int y,int w,int h,Color c){
  box(x,y,w,1,c);box(x,y+h-1,w,1,c);box(x,y,1,h,c);box(x+w-1,y,1,h,c);
 }
 void stroke(int x,int y,int xx,int yy,Color c,int dots=0){
  int dx=xx>x?xx-x:x-xx,dy=yy>y?y-yy:yy-y,u=x<xx?1:-1,v=y<yy?1:-1,err=dx+dy;
  for(int n=0;;n++){if(!dots||n%dots==0)dot(x,y,c);if(x==xx&&y==yy)break;
   int t=err*2;if(t>=dy){err+=dy;x+=u;}if(t<=dx){err+=dx;y+=v;}}
 }
 void circle(int x,int y,int radius,Color c,int period=1){
  int a=radius,b=0,k=1-radius;
  while(a>=b){
   if(b%period==0){
    dot(x+a,y+b,c);dot(x+a,y-b,c);dot(x-a,y+b,c);dot(x-a,y-b,c);
    dot(x+b,y+a,c);dot(x+b,y-a,c);dot(x-b,y+a,c);dot(x-b,y-a,c);
   }
   ++b;if(k<0)k+=2*b+1;else {--a;k+=2*(b-a)+1;}
  }
 }
 void fade(){for(auto &p:pix)p=half(half(p));}
 void txt(int x,int y,const char*s,Color c=white,int scale=1){
  while(*s){
   const auto &glyph=font[letter(s)];
   for(int a=0;a<7;a++)for(int b=0;b<5;b++)if(glyph[a]&(16>>b)){
    if(scale==1)dot(x+b,y+a,c);
    else box(x+b*scale,y+a*scale,scale,scale,c);
   }
   x+=6*scale;
  }
 }
 void mid(int x,int y,const char*s,Color c=white,int scale=1){txt(x-(length(s)*6-1)*scale/2,y,s,c,scale);}
 void right(int x,int y,const char*s,Color c=white){txt(x-length(s)*6+1,y,s,c);}
 void num(int x,int y,int n,Color c=white,int digits=1,bool align=false){
  char buf[14];int p=13;buf[p]=0;bool neg=n<0;if(neg)n=-n;
  do{buf[--p]=char('0'+n%10);n/=10;}while(n||13-p<digits);
  if(neg)buf[--p]='-';
  txt(align?x-(13-p)*6+1:x,y,buf+p,c);
 }
 void bar(int x,int y,int w,int h,int value,int maxV,Color c,int segments=0){
  box(x,y,w,h,rgb(29,46,69));box(x,y,lim(value,0,maxV)*w/maxV,h,c);
  if(segments)for(int j=segments;j<w;j+=segments)box(x+j,y,1,h,ink);
 }
 void sprite(int id,int x,int y,bool flip=false,int light=0){
  const Tex &a=art[id];int x0=x-a.w/2,y0=y-a.h/2;
  int i0=hi(0,-x0),i1=lo(a.w,W-x0),j0=hi(0,-y0),j1=lo(a.h,H-y0);
  for(int j=j0;j<j1;j++){
   const Color *p=texture+a.off+j*a.w;
   for(int i=i0;i<i1;i++){
    Color c=p[flip?a.w-1-i:i];if(!c)continue;
    if(light==1)c=mix(c,white);else if(light==2)c=mix(c,cyan);else if(light==3)c=half(c);
    pix[(j+y0)*W+i+x0]=c;
   }
  }
 }
 void tilt(int id,int x,int y,int phase,int tint){
  const Tex&a=art[id];int ca=int(256*wavelet(phase+256)),sn=int(256*wavelet(phase));
  int radius=int(mag(a.w,a.h)*.5f)+1;
  for(int j=hi(-radius,-y);j<=lo(radius,H-1-y);j++){
   int i=hi(-radius,-x),u=i*ca+j*sn+128*a.w,v=j*ca-i*sn+128*a.h;
   for(;i<=lo(radius,W-1-x);i++,u+=ca,v-=sn){
    int tx=u>>8,ty=v>>8;if(unsigned(tx)>=unsigned(a.w)||unsigned(ty)>=unsigned(a.h))continue;
    Color c=texture[a.off+ty*a.w+tx];
    if(c)pix[(y+j)*W+x+i]=tint?mix(c,tint==1?white:cyan):c;
   }
  }
 }
 void stars(int time){
  box(0,0,W,H,ink);for(int y=64;y<135;y+=4)box(0,y,W,4,rgb(2,(y-64)/5+5,13+(y-64)/2));
  uint32_t v=2710223;
  for(int i=0;i<122;i++){
   v=v*1664525u+1013904223u;int x=(v>>13)%W,y=(v%137+unsigned(time/(i%4+3)))%137;
   Color c=i%8==0?blue:lineBlue;
   if(((i*19+time)&127)<4){c=white;dot(x-1,y,blue);dot(x+1,y,blue);dot(x,y-1,blue);dot(x,y+1,blue);}
   dot(x,y,c);
  }
  sprite(54,120,117);
 }
 void deck(World&g,int select=-1,int dy=0){
  sprite(g.hp<38?56:55,120,128+dy);
  for(int i=0;i<5;i++){
   auto&a=g.t[i];int x=sx(i),y=sy(i)+dy;
   if(a.type>=0){
    bool flip=a.aim?a.aim<0:i>2;
    sprite(a.type,x+(a.type<5?(flip?-1:1):0),y-art[a.type].h/2+(a.kick>1),flip,g.hot&&a.type<SHIELD?3:0);
    for(int k=0;k<a.level;k++)box(x-a.level*2+4*k,y+2,3,2,a.branch==1?gold:a.branch==2?green:cyan);
    if(a.type==SHIELD&&a.shield>0){
     for(int p=-24;p<=24;p+=2)dot(x+p,y-11-int(__builtin_sqrtf(float(609-p*p))*.55f),cyan);
     for(int s=0;s<a.shield;s++)dot(x-5+2*s,y-27,cyan);
    }
   }
   if(select==i){
    box(x-11,y+5,23,2,gold);box(x-11,y+2,2,4,gold);box(x+10,y+2,2,4,gold);
    if(a.type==-1){box(x-5,y-9,11,3,gold);box(x-1,y-13,3,11,gold);}
   }
  }
 }
 void starburst(int x,int y,int r,Color c){
  stroke(x-r,y,x+r,y,c);stroke(x,y-r/2,x,y+r/2,c);box(x-1,y-1,3,3,white);
 }
 void hud(World&g,int speed){
  box(0,0,240,12,ink);txt(3,2,"W",blue);num(10,2,g.wave,white,2);
  sprite(57,36,5);bar(43,3,37,5,g.hp,100,g.hp<35?red:cyan,8);
  sprite(59,89,5);bar(96,3,30,5,g.heat,10000,g.heat>7300?red:gold,6);
  sprite(58,135,5);bar(142,3,25,5,lo(g.grid,g.power),g.grid,g.power>g.grid?red:green);
  sprite(60,179,5);num(211,2,g.cash,white,1,true);
  txt(224,2,"X",blue);num(231,2,speed);
 }
 void fight(World &g,int sel,int speed,int show){
  stars(g.frame);int dy=g.shake>2?((g.frame%3)-1):0;
  deck(g,sel,dy);
  Body *big=nullptr;
  for(auto &b:g.e)if(b.live()){
   int x=int(b.x),y=int(b.y)+dy;
   int k=b.art,tint=b.hit>1?1:b.chill?2:0;
   if(b.boss()){
    big=&b;
    if(b.wind){
     stroke(x,y,b.markX,115,b.wind%8<4?gold:red,4);sprite(61,b.markX,109);
    }
    sprite(k,x,y,false,tint);
    if((b.age&31)<6)starburst(x,y,5,k>=28?violet:gold);
   }else{
    if((k==12||k==13||k==22||k==14)&&b.y>6){
     int ex=x-int(b.vx*12),ey=y-int(b.r)-10;
     stroke(x,y,ex,ey,lineBlue);stroke(x,y,int(x-b.vx*6),y-int(b.r)-5,gold);
     for(int q=0;q<4;q++){int u=(g.frame+q*7+b.id)%21;dot(x-int(b.vx*u)+q-2,y-u,q<2?red:gold);}
    }
    if(k==21||k==17||k==20||k==32||k==36){
     int ex=x+int(b.r*.62f),ey=y-int(b.r*.63f);
     for(int q=0;q<15;q++){
      int f=q<8?q:14-q;box(ex+q,ey-q*2/3,1,1+f/2,q<5?gold:q<10?red:lineBlue);
     }
    }
    if(k==17||k==20||k==32||k==21)sprite(k,x,y,false,tint);
    else tilt(k,x,y,(b.age*(k==16||k==23?1:3)+(k==16?0:b.spin))*(b.id%2?1:-1),tint);
    if(b.hp<b.full&&b.r>=7)bar(x-8,y-int(b.r)-4,16,2,hi(1,int(b.hp*100/b.full)),100,b.chill?cyan:gold);
   }
   if(b.id==g.lock){sprite(61,x,y);box(x-2,y-13,5,2,red);}
   else if(y>88&&!b.boss()&&((g.frame/4)&1))dot(x,y+7,red);
  }
  for(auto&s:g.shots)if(s.ttl){
   int x=int(s.x),y=int(s.y);
   if(s.type==GATLING){stroke(x,y,x-int(s.vx*.6f),y-int(s.vy*.6f),gold);dot(x,y,white);}
   else if(s.type==CRYO){box(x-1,y-1,3,3,cyan);dot(x,y,white);}
   else sprite(s.type==MISSILE?46:44,x,y,s.type==MISSILE?s.vx<0:s.vx>0);
  }
  for(auto&f:g.fx)if(f.life){
   int x=int(f.x),y=int(f.y),a=int(f.vx),b=int(f.vy);
   if(f.kind==-1){dot(x,y,f.life>7?gold:red);if(f.life>10)dot(x+1,y,white);}
   else if(f.kind==-7)box(x,y,2,2,f.life>6?blue:lineBlue);
   else if(f.kind==-8){
    int w=1+f.life/3;
    box(x-w,0,2*w+1,y,gold);box(x-w/2,0,w,y,white);
    circle(x,y,(14-f.life)*3,gold);starburst(x,y,13,white);
   }else if(f.kind==-5){
    int u=x,v=y;
    for(int i=1;i<=5;i++){int X=x+(a-x)*i/5+(i<5?(i%2?4:-4):0),Y=y+(b-y)*i/5;stroke(u+1,v,X+1,Y,cyan);stroke(u,v,X,Y,white);u=X;v=Y;}
   }else if(f.kind<0){
    Color c=f.kind==-2?violet:f.kind==-3?cyan:f.kind==-6?green:red;
    stroke(x+1,y,a+1,b,f.life>1?c:half(c));stroke(x,y,a,b,f.life>1?white:c);
    if(f.kind==-3)sprite(45,x+(a-x)/4,y+(b-y)/4,a<x);
    starburst(x,y,3,c);if(f.kind!=-3)starburst(a,b,4,c);
   }else if(f.kind==52){
    if(f.life>=11)starburst(x,y,7,gold);
    else if(f.life>=5)sprite(52,x,y);
    else sprite(53,x,y-(5-f.life),false,3);
   }else sprite(f.kind,x,y);
  }
  if(g.ring){int r=(18-g.ring)*10;circle(120,126,r,cyan);circle(120,126,r-2,blue,2);}
  if(g.alarm)outline(0,12,240,123,red);
  if(g.flash>=6)outline(0,12,240,123,white);
  hud(g,speed);
  if(big){
   box(0,12,240,10,navy);txt(3,13,g.label(),gold);bar(65,14,170,5,hi(0,int(big->hp)),int(big->full),big->phase?violet:red,17);
  }else if(g.streak>=3){
   txt(4,16,"X",gold);num(11,16,g.streak,gold);
  }
  int row=big?24:15;
  if(g.hot)mid(120,row,"ПЕРЕГРЕВ",red);
  else if(show)mid(120,row,routing[g.focus],g.focus==1?gold:cyan);
  else if(g.frame<34&&!big)mid(120,row,g.label(),gold);
  box(3,126,14,9,ink);txt(3,126,"F",g.pulse?blue:cyan);
  if(g.pulse)num(16,126,(g.pulse+29)/30,blue,1,true);else txt(10,126,"+",cyan);
  if(g.focus)sprite(g.focus==1?58:68,201,128);
  box(222,126,18,9,ink);txt(222,126,"V",g.lance||g.cash<65?blue:gold);
  if(g.lance)num(239,126,(g.lance+29)/30,blue,1,true);else txt(230,126,g.cash>=65?"+":"-",gold);
 }
};
}

