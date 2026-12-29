#pragma once
#include <initializer_list>
#include "World.h"
#include "Font.h"
#include <stdarg.h>
namespace gen {
using RGB=uint32_t;
constexpr RGB ink=0x071226,pane=0x101f39,rule=0x284465,white=0xf5fbff,pale=0xacc7dd,
 gold=0xffd260,mint=0x65efbd,red=0xff6261,blue=0x56caff,lamp=0xffed85,flame=0xff6524;
constexpr RGB flag[NK]={0xff4242,0x24dfd0,0xf7b02f,0x4997ff,0xe876ef,0x9dea3d,
 0xff804d,0xaa81ff,0xff588a,0xadefff,0xffef89,0x83a1ba};
constexpr uint16_t rgb565(RGB c){return uint16_t(((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31));}
constexpr RGB tint(RGB a,RGB b,int f){
 return ((((a&0xff00ff)*(256-f)+(b&0xff00ff)*f)>>8)&0xff00ff)|
 ((((a&0xff00)*(256-f)+(b&0xff00)*f)>>8)&0xff00);
}
struct Pixel {
 static constexpr int W=135,H=240;
 uint16_t pix[H][W];
 void dot(int x,int y,RGB c){if(unsigned(x)<W&&unsigned(y)<H)pix[y][x]=rgb565(c);}
 void span(int x,int y,int w,RGB c){
  if(unsigned(y)>=H)return;
  int end=low(x+w,W);
  for(int i=high(x,0);i<end;i++)pix[y][i]=rgb565(c);
 }
 void box(int x,int y,int w,int h,RGB c){
  int end=low(x+w,W),bottom=low(y+h,H);x=high(x,0);
  for(int j=high(y,0);j<bottom;j++)for(int i=x;i<end;i++)pix[j][i]=rgb565(c);
 }
 void frame(int x,int y,int w,int h,RGB c){
  span(x,y,w,c);span(x,y+h-1,w,c);box(x,y,1,h,c);box(x+w-1,y,1,h,c);
 }
 void line(int x,int y,int u,int v,RGB c,int dash=0,int offset=0){
  int dx=abs(u-x),sx=x<u?1:-1,dy=-abs(v-y),sy=y<v?1:-1,e=dx+dy;
  for(;;){
   if(!dash||((offset++/dash)&1)==0)dot(x,y,c);
   if(x==u&&y==v)return;
   int t=e*2;if(t>=dy){e+=dy;x+=sx;}if(t<=dx){e+=dx;y+=sy;}
  }
 }
 void disc(int x,int y,int r,RGB c){
  int a=r;for(int b=0;b<=r;b++){while(a*a+b*b>r*r)a--;
   span(x-a,y+b,2*a+1,c);if(b)span(x-a,y-b,2*a+1,c);}
 }
 void gradient(int y,int h,RGB a,RGB b){
  for(int i=0;i<h;i++)span(0,i+y,W,tint(a,b,i*256/h));
 }
 void text(int x,int y,const char*s,RGB c,int size=1,int tracking=1){
  for(;*s&&x<W;x+=size*5+tracking){
   auto&g=font[letter(s)];
   for(int j=0;j<7;j++)for(int i=0;i<5;i++)if(g[j]&(16>>i)){
    if(size==1)dot(x+i,y+j,c);else box(x+i*size,y+j*size,size,size,c);
   }
  }
 }
 void mid(int y,const char*s,RGB c,int scale=1,int space=1){
  int w=length(s)*(scale*5+space)-space;text((W-w)/2,y,s,c,scale,space);
 }
 void right(int end,int y,const char*s,RGB c){text(end-length(s)*6+1,y,s,c);}
 void label(int x,int y,RGB c,const char*fmt,...){
  char buf[96];va_list args;va_start(args,fmt);vsnprintf(buf,sizeof buf,fmt,args);va_end(args);
  if(x==-1)mid(y,buf,c);else if(x==-2)right(130,y,buf,c);else text(x,y,buf,c);
 }
 void meter(int x,int y,int width,int value,int maxV,RGB c){
  box(x,y,width,4,rule);box(x,y,clip(value,0,maxV)*width/high(1,maxV),4,c);
 }
 // Rotate in software only when the LCD driver exposes landscape coordinates.
 template<class LCD> void present(LCD&lcd){
  lcd.startWrite();
  if(lcd.width()==135)lcd.pushImage(0,0,135,240,&pix[0][0]);
  else{
   static uint16_t strip[8][240];
   for(int y=0;y<135;y+=8){
    int h=low(8,135-y);
    for(int j=0;j<h;j++)for(int x=0;x<240;x++)strip[j][x]=pix[x][134-y-j];
    lcd.pushImage(0,y,240,h,&strip[0][0]);
   }
  }
  lcd.endWrite();
 }
};
inline int wave(int t,int half){return abs(t%(half*2)-half);}
struct Art : Pixel {
 int time=0,season=0,dark=0;
 bool night=false;
 void light(int start=0){
  if(!dark)return;
  // Dusk warms the highlights before the night palette rolls in.
  int sunset=128-abs(dark-128);
  int mr=256-dark*3/4+sunset/2,mg=256-dark*2/3,mb=256-dark/3-sunset/3;
  for(int y=start;y<H;y++)for(auto&c:pix[y]){
   if(c==rgb565(lamp)||c==rgb565(flame))continue;
   int r=low(31,((c>>11)*mr)>>8),g=(((c>>5)&63)*mg)>>8,b=low(31,((c&31)*mb+dark*5)>>8);
   c=(r<<11)|(g<<5)|b;
  }
 }
 void banner(int x,int y,RGB c,int h=11){
  box(x,y-h,1,h,0x271c32);dot(x,y-h-1,gold);
  box(x+1,y-h,5,4,c);span(x+1,y-h,5,tint(c,white,90));
  box(x+6,y-h+((time/5)%2),2,3,c);dot(x+3,y-h+2,white);
 }
 void pine(int x,int y,int size,int variety){
  bool snow=season==3||variety==3;
  RGB bright=snow?0xf9fcf6:season==2?0xffbe38:variety?0x99de39:0x42c572;
  RGB body=snow?0x9dcad8:season==2?0xd95c27:variety?0x4ca42e:0x138052;
  RGB shade=snow?0x32667b:season==2?0x94372c:0x095245;
  span(x-size/2,y,size+3,0x274f38);box(x-1,y-4,2,5,0x442d2d);
  int top=y-2-size;
  for(int j=0;j<size;j++){
   int w=low(j,(1+j*2/3+(j%4))/2);
   span(x-w,top+j,2*w+1,0x143531);
   if(w>0)span(x-w+1,top+j,w*2-1,shade);
   span(x-w,top+j,w+1,(j%4==0)?bright:body);
   if(j%3==1)dot(x-w,top+j,bright);
  }
  dot(x,top,bright);
 }
 void hill(int x,int base,int height,bool snow){
  for(int j=0;j<height;j++){
   int w=j*3/4+(j/3)%2;
   int ridge=(j/3)%3-j/6;
   int v=(j*7/height);
   span(x-w,base-height+j,2*w+1,0x263953);
   span(x-w,base-height+j,w+ridge+1,v<2&&snow?white:0xb6afb0);
   span(x+ridge+1,base-height+j,w-ridge-1,v<2&&snow?0x80b1d5:0x626482);
   if(j>2){
    span(x-w+1,base-height+j,1+j/6,v<3&&snow?white:0xe9d5bd);
    span(x+ridge,base-height+j,1+j/5,v<3&&snow?0xc2e3ed:0x464d69);
    dot(x+j/3,base-height+j,v<4&&snow?0xa9d2ec:0x9996a3);
   }
  }
 }
 void smoke(int x,int y,int n){
  for(int i=0;i<n;i++){
   int a=(time/2+i*4)%18;
   int b=x+wave(a,4)+a/3-2;
   span(b,y-a,1+a/6,a<9?0xfff9e7:0xc2c9bc);
  }
 }
 void cottage(int x,int y,int w,int style,RGB roof,bool chimney){
  int h=w*2/5,peak=w/3,l=x-w/2,r=l+w;
  RGB wall=style==0?0xc99955:0xffe6ae;
  RGB shadow=style==0?0x805337:0xb76d45;
  RGB ridge=style==0?0xd98b31:roof;
  RGB trim=0x392239;
  box(l-2,y-2,w+6,3,0x3f632f);box(l,y-h,w,h+1,trim);
  box(l+1,y-h+1,w-2,h-2,wall);box(x+1,y-h+1,r-x-2,h-2,shadow);
  span(l+1,y-h+1,w-2,0x9b5938);
  if(w>12){
   box(l+3,y-h+1,1,h-1,trim);box(x,y-h+1,1,h-1,trim);
   box(x+2,y-6,4,6,trim);box(x+3,y-5,2,5,0x683629);dot(x+4,y-3,0xe19840);
   box(l+5,y-6,4,4,trim);box(l+6,y-5,2,2,night?lamp:0x5a98b3);
   box(r-4,y-5,2,3,night?lamp:trim);
  }else{
   box(x,y-2,2,3,trim);dot(l+2,y-2,night?lamp:ink);
  }
  if(chimney){box(r-5,y-h-peak-2,3,5,trim);box(r-5,y-h-peak,2,3,shadow);smoke(r-4,y-h-peak-3,4);}
  for(int j=0;j<=peak;j++){
   int yy=y-h-peak+j,a=l+peak-j,b=r-peak/2+j/2;
   span(a-1,yy,b-a+3,trim);
   span(a,yy,b-a+1,j==0?tint(ridge,white,135):j%3==2?tint(ridge,trim,72):ridge);
   span(a,yy,j/2+1,tint(ridge,0xffde64,116));
   for(int p=a+3+(j%2);p<b;p+=5)if(j%3==0)dot(p,yy,tint(ridge,white,58));
   if(season==3&&j<2)span(a,yy,b-a+1,white);
  }
  span(l-1,y-h+1,w+2,trim);
 }
 void citizen(int x,int y,RGB coat,int pose,int scale=1){
  auto b=[&](int u,int v,int w,int h,RGB c){box(x+u*scale,y+v*scale,w*scale,h*scale,c);};
  b(-3,0,7,1,0x59432e);b(-2,-8,5,4,0x312034);b(-1,-9,3,1,0x312034);
  b(-1,-7,3,3,0xffcd86);b(pose&2?-1:1,-6,1,1,ink);
  b(-2,-4,5,4,ink);b(-1,-4,3,3,coat);b(0,-4,1,1,white);
  b(-2,-2,1,1,0xffb565);b(2,-3,1,1,0xffb565);
  b(-1,0,1,1,pose&1?ink:0x95613d);b(1,0,1,1,pose&1?0x95613d:ink);
 }
}; 
} // namespace gen
