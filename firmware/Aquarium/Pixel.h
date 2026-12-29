#pragma once
#include <initializer_list>
#include "Model.h"
#include "Font.h"
#include <stdarg.h>
namespace aq {
using RGB=uint32_t;
constexpr RGB ink=0x071226,pane=0x101f39,rule=0x284465,white=0xf5fbff,pale=0xacc7dd,
 gold=0xffd260,mint=0x65efbd,red=0xff6261,blue=0x56caff,lamp=0xffed85,flame=0xff6524;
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
}
