#pragma once
#include "Game.h"
#include "Font.h"
#include "Scenes.h"
#include "People.h"
#ifdef CANOPY_TEST
#include <stdio.h>
#include <stdlib.h>
#endif
namespace canopy {
using Ink=uint16_t;
constexpr Ink rgb(int r,int g,int b){return Ink(((r>>3)<<11)|((g>>2)<<5)|(b>>3));}
constexpr Ink dark=rgb(7,14,18),paper=rgb(247,249,234),lime=rgb(185,251,68),
 jade=rgb(63,224,161),gold=rgb(255,195,77),coral=rgb(255,115,91),muted=rgb(162,185,184),
 baseInk=rgb(14,27,32),edge=rgb(38,61,64),water=rgb(109,209,255),black=0;
inline Ink mix(Ink a,Ink b,int f){
 uint32_t rb=((a&0xf81f)*(32-f)+(b&0xf81f)*f)>>5;
 uint32_t g=((a&0x07e0)*(32-f)+(b&0x07e0)*f)>>5;
 return (rb&0xf81f)|(g&0x07e0);
}
struct Str {
 char b[80]={};unsigned n=0;
 Str(const char*s=""){put(s);}
 Str& ch(char c){if(n<sizeof(b)-1){b[n++]=c;b[n]=0;}return *this;}
 Str& put(const char*s){while(*s)ch(*s++);return *this;}
 Str& num(U x,int places=1){
  char a[24];int i=0;
  do{a[i++]=char('0'+x%10);x/=10;}while(x||i<places);
  while(i)ch(a[--i]);
  return *this;
 }
 Str& fixed(U x,int digits=2){
  U unit=digits==1?10:100;num(x/unit);if(x%unit)ch('.').num(x%unit,digits);return *this;
 }
 Str& small(U x){
  if(x<10000)return num(x);
  U div=1000;int k=0;
  while(x/div>=1000&&k<4){div*=1000;k++;}
  if(x/div<10)fixed(x/(div/100));
  else if(x/div<100)fixed(x/(div/10),1);
  else num(x/div);
  return ch("KMBTQ"[k]);
 }
 Str& money(U cents){
  ch('$');if(cents<100000)return fixed(cents);
  return small(cents/100);
 }
 Str& time(U s){if(s>=3600)num(s/3600).ch(':');num(s/60%60,2).ch(':').num(s%60,2);return *this;}
 operator const char*()const{return b;}
};
static const uint16_t icons[][11]={
 {32,32,546,306,180,1021,510,112,168,292,32}, // leaf
 {7,13,9,15,30,56,112,224,448,384,0}, // wrench
 {0,15,7,13,153,240,352,576,512,1023,0}, // chart
 {0,120,72,1023,513,513,1023,561,513,1023,0}, // case
 {32,112,112,1022,508,248,248,476,396,0,0},
 {120,252,486,390,390,486,252,120,288,540,0}, // worker
 {0,8,12,1022,12,8,64,192,511,192,64}, // transfer
 {32,168,170,170,170,682,778,514,258,252,0}, // hand
 {0,48,204,771,1023,585,585,585,1023,0,0},
 {0,252,462,903,1023,510,252,120,48,0,0},
 {0,48,120,204,390,771,252,180,180,180,0},
 {0,120,132,306,378,306,132,120,0,0,0},
 {8,24,48,96,254,12,24,48,96,64,0},
 {0,0,1,3,6,524,792,432,224,64,0},
 {0,0,48,120,252,510,1023,0,0,0,0},
 {0,0,1023,510,252,120,48,0,0,0,0}
};
struct Canvas {
 Ink pix[135*240]={};int w=135,h=240;
 void dot(int x,int y,Ink c){if(unsigned(x)<unsigned(w)&&unsigned(y)<unsigned(h))pix[y*w+x]=c;}
 void rect(int x,int y,int dx,int dy,Ink c){
  int ex=lesser(w,x+dx),ey=lesser(h,y+dy);
  for(int j=larger(y,0);j<ey;j++)for(int i=larger(x,0);i<ex;i++)pix[j*w+i]=c;
 }
 void shade(int x,int y,int dx,int dy,Ink color,int f){
  for(int j=larger(0,y);j<lesser(y+dy,h);j++)for(int i=larger(0,x);i<lesser(x+dx,w);i++){
   auto &v=pix[j*w+i];v=mix(v,color,f);
  }
 }
 void line(int x,int y,int u,int v,Ink color){
  int dx=x<u?u-x:x-u,dy=y<v?y-v:v-y,ex=x<u?1:-1,ey=y<v?1:-1,err=dx+dy;
  for(;;){dot(x,y,color);if(x==u&&y==v)break;int e=err*2;
   if(e>=dy){err+=dy;x+=ex;}if(e<=dx){err+=dx;y+=ey;}}
 }
 void icon(int id,int x,int y,Ink c,int s=1){
  for(int row=0;row<11;row++)for(int b=0;b<10;b++)if(icons[id][row]&(512>>b))rect(x+b*s,y+row*s,s,s,c);
 }
 int size(const char*s,int k=1){return (length(s)*6-1)*k;}
 void text(int x,int y,const char*s,Ink c=paper,int zoom=1){
#ifdef CANOPY_TEST
  if(*s&&(x<0||y<0||x+size(s,zoom)>w||y+7*zoom>h)){fprintf(stderr,"Outside %dx%d at %d,%d z%d: %s\n",w,h,x,y,zoom,s);abort();}
#endif
  while(*s){
   const auto& g=font[letter(s)];
   for(int a=0;a<7;a++)for(int b=0;b<5;b++)if(g[a]&(16>>b)){
    if(zoom==1)dot(x+b,y+a,c);else rect(x+zoom*b,y+zoom*a,zoom,zoom,c);
   }
   x+=6*zoom;
  }
 }
 void center(int x,int y,const char*s,Ink c=paper,int z=1){text(x-size(s,z)/2,y,s,c,z);}
 void right(int x,int y,const char*s,Ink c=paper,int z=1){text(x-size(s,z)+1,y,s,c,z);}
 void big(int x,int y,const char*s,int maxw,Ink c=paper){
  if(size(s,2)<=maxw){text(x,y,s,c,2);return;}
  text(x,y+3,s,c);
 }
 void bar(int x,int y,int width,int height,U val,U cap,Ink c,Ink bg=edge){
  rect(x,y,width,height,bg);if(!cap)return;
  if(val)rect(x,y,larger(1,int(lesser(val,cap)*width/cap)),height,c);
 }
 void cut(int x,int y,int dx,int dy,Ink c){
  rect(x+2,y,dx-4,dy,c);rect(x,y+2,dx,dy-4,c);rect(x+1,y+1,dx-2,dy-2,c);
 }
 void chip(int x,int y,const char*s,Ink c,Ink fg=dark){cut(x,y,size(s)+8,13,c);text(x+4,y+3,s,fg);}
 void picture(int id,int x=0,int y=0,int side=135,bool face=false,int light=32){
  int side0=face?106:135;const Ink *src=face?people[id]:landscape[id];
  for(int j=0;j<side;j++){
   const Ink* p=src+(j*side0/side)*side0;
   if(side==side0&&light==32){
    for(int i=0;i<side;i++)pix[(y+j)*w+x+i]=p[i];
   }else for(int i=0;i<side;i++)dot(x+i,j+y,mix(black,p[i*side0/side],light));
  }
 }
 void photoFade(int y,int dy,bool up,int opacity=31){
  for(int j=0;j<dy;j++)shade(0,y+j,135,1,dark,(up?j:dy-1-j)*opacity/(dy-1));
 }
 void sparkle(int x,int y,Ink c){dot(x,y,c);dot(x-1,y,c);dot(x+1,y,c);dot(x,y-1,c);dot(x,y+1,c);}
 void logo(int y){
  // Wide block wordmark with cut corners.
  const char*s="CANOPY";
  int x=9;
  for(int i=0;i<6;i++){
   const auto& gl=font[letter(s)];
   for(int a=0;a<7;a++)for(int b=0;b<5;b++)if(gl[a]&(16>>b))
    rect(x+20*i+b*3+(6-a)/3,y+4*a,5,4,i<4?paper:lime);
  }
 }
};
}
