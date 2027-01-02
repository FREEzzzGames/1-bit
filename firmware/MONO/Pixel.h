#pragma once
#include "Model.h"
#include <stdarg.h>
namespace mono {
using Ink=uint16_t;
constexpr Ink rgb(uint32_t c){return Ink(((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&0x1f));}
constexpr Ink black=rgb(0x080a18),paper=rgb(0xf4f8ff),soft=rgb(0xb9c2de),smoke=rgb(0x8795ba);
constexpr Ink grid=rgb(0x28304c),panel=rgb(0x161b34),heat=rgb(0xff4869),gold=rgb(0xffc746);
constexpr uint32_t colors[4][8]={
 {0xff466e,0xff8844,0xffde55,0xadff4a,0x24f5bc,0x39d6ff,0xa484ff,0xff69d5},
 {0xf747a0,0xff4a68,0xff5746,0xff8a30,0xffb536,0xffdf63,0xffb598,0xff7299},
 {0xb783ff,0x938cff,0x55adff,0x51d4ff,0x5df8ff,0x53ffcd,0x7ab8ee,0xc994ff},
 {0xe4ff54,0x94ff4a,0x3eff86,0x47fccc,0x69daff,0x9480ff,0xdf67ff,0xff66b7}
};
inline Ink blend(Ink a,Ink b,int t){
 t=bound(t,0,256);
 return Ink(((((a&0xf800)*(256-t)+(b&0xf800)*t)>>8)&0xf800)|
           ((((a&31)*(256-t)+(b&31)*t)>>8)&31)|
           ((((a&0x07e0)*(256-t)+(b&0x07e0)*t)>>8)&0x07e0));
}
// Five-column hard-edged glyphs. Each byte runs from top to bottom.
static constexpr uint8_t face[][5]={
 {62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},{24,20,18,127,16},
 {39,69,69,69,57},{62,73,73,73,50},{1,113,9,5,3},{54,73,73,73,54},{38,73,73,73,62},
 {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,65,62},{127,73,73,73,65},
 {127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},{0,65,127,65,0},{32,64,65,63,1},
 {127,8,20,34,65},{127,64,64,64,64},{127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},
 {127,9,9,9,6},{62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
 {63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},{3,4,120,4,3},
 {97,81,73,69,67},{0,0,0,0,0},{8,8,8,8,8},{8,8,62,8,8},{64,32,16,8,4},{0,64,64,0,0},
 {0,0,36,0,0},{68,32,16,8,68},{99,19,8,100,99},{0,8,20,34,65},{65,34,20,8,0},
 {0,127,65,65,0},{0,65,65,127,0},{64,64,64,64,64},{0,0,95,0,0},{20,20,20,20,20},
 {0,0,127,0,0},{0,0,3,0,0},{0,80,48,0,0},{20,127,20,127,20},{2,1,81,9,6},
 {0,28,34,65,0},{0,65,34,28,0},{20,8,62,8,20},{2,4,8,16,32}
};
constexpr char symbols[]=" -+/. :~%<>[]_!=|',#?()*\\";
inline int glyph(char c){
 if(c>='0'&&c<='9')return c-'0';
 if(c>='a'&&c<='z')c-=32;
 if(c>='A'&&c<='Z')return c-'A'+10;
 const char*q=strchr(symbols,c);if(!q)return 36;
 int j=q-symbols;return 36+j-(j>=6);
}
struct Pixel {
 Ink* pixels=nullptr; Ink hues[8]{};uint32_t time=0;
 void palette(int style){for(int i=0;i<8;i++)hues[i]=rgb(colors[style%4][i]);}
 Ink color(int i)const{return hues[i&7];}
 Ink wheel(int n)const{int k=(n>>5)&7;return blend(hues[k],hues[(k+1)%8],(n&31)*8);}
 void dot(int x,int y,Ink c){if(unsigned(x)<240&&unsigned(y)<135)pixels[y*240+x]=c;}
 void box(int x,int y,int w,int h,Ink c){
  if(x<0){w+=x;x=0;}if(y<0){h+=y;y=0;}
  if(x+w>240)w=240-x;
  if(y+h>135)h=135-y;
  if(h<=0||w<=0)return;
  for(int j=0;j<h;j++){Ink*p=pixels+(y+j)*240+x;for(int k=0;k<w;k++)p[k]=c;}
 }
 void frame(int x,int y,int w,int h,Ink c){
  box(x+1,y,w-2,1,c);box(x+1,y+h-1,w-2,1,c);box(x,y+1,1,h-2,c);box(x+w-1,y+1,1,h-2,c);
 }
 void bevel(int x,int y,int w,int h,Ink c){
  box(x+1,y,w-2,h,c);box(x,y+1,w,h-2,c);
 }
 void fade(int x,int y,int w,int h,Ink a,Ink b){
  for(int i=0;i<h;i++)box(x,y+i,w,1,blend(a,b,i*256/h));
 }
 void line(int x,int y,int x1,int y1,Ink c){
  int dx=abs(x1-x),sx=x1>x?1:-1,dy=-abs(y1-y),sy=y1>y?1:-1,err=dx+dy;
  for(;;){dot(x,y,c);if(x==x1&&y==y1)break;int e=2*err;if(e>=dy){err+=dy;x+=sx;}if(e<=dx){err+=dx;y+=sy;}}
 }
 void label(int x,int y,const char*s,Ink c,int scale=1,int maxChars=40,bool bold=false){
  while(*s&&maxChars-->0){
   auto g=face[glyph(*s++)];
   for(int i=0;i<5;i++)for(int k=0;k<7;k++)if(g[i]&(1<<k)){
    if(scale==1&&!bold)dot(x+i,y+k,c);
    else box(x+i*scale,y+k*scale,scale+int(bold),scale,c);
   }
   x+=6*scale+int(bold);
  }
 }
 void fmt(int x,int y,Ink c,const char*format,...){
  char buf[56];va_list ap;va_start(ap,format);vsnprintf(buf,sizeof buf,format,ap);va_end(ap);label(x,y,buf,c);
 }
 void right(int x,int y,const char*str,Ink c){label(x-int(strlen(str))*6+1,y,str,c);}
 void center(int x,int y,const char*str,Ink c,int n=40){
  int len=bound(int(strlen(str)),0,n);label(x-len*3+1,y,str,c,1,n);
 }
 void icon(int x,int y,int what,Ink c){
  static constexpr uint8_t icons[][9]={
   {0,119,119,119,0,119,119,119,0},{8,8,40,42,127,42,42,8,8},
   {0,116,116,0,23,23,0,119,0},{34,42,42,42,42,107,107,127,0},
   {15,30,60,126,60,120,48,96,64},{0,124,68,124,31,17,31,0,0},
   {0,14,127,65,65,65,65,127,0},{28,28,28,93,65,34,28,8,28},
   {127,85,85,65,127,93,93,93,127},{8,28,54,99,107,99,54,28,8}
  };
  for(int i=0;i<9;i++)for(int j=0;j<7;j++)if(icons[what%10][i]&(64>>j))dot(x+j,y+i,c);
 }
 void wordmark(int x,int y,int z){
  static constexpr uint8_t logo[7][4]={
   {99,62,99,62},{119,127,115,127},{127,99,123,99},{107,99,127,99},{99,99,111,99},{99,127,103,127},{99,62,99,62}
  };
  for(int i=0;i<7;i++)for(int k=0;k<4;k++)for(int j=0;j<7;j++)if(logo[i][k]&(64>>j)){
   int l=x+(k*8+j)*z+(6-i)*z/3;
   Ink col=wheel((k*8+j)*6+42);
   if(z>1)box(l-1,y+i*z+z,z,z,color(7));
   box(l,y+i*z,z,z,col);
  }
 }
 void intro(uint32_t ms){
  palette(0);fade(0,0,240,135,black,rgb(0x1d0d39));
  for(int i=0;i<76;i++){
   int h=6+int(21*(1+sinf(i*.31f+ms*.006f))*(.4f+.5f*fabsf(cosf(i*1.72f-ms*.004f))));
   Ink c=wheel(i*3+ms/30);int x=6+3*i;
   for(int j=0;j<h;j+=3)box(x,91-j,2,2,blend(black,c,48+j*2));
   box(x,89-h,2,1,c);
  }
  for(int x=-340;x<570;x+=44)line(120,76,x,134,rgb(0x47245e));
  for(int y:{94,99,106,116,131})box(0,y,240,1,rgb(0x46245f));
  fade(0,35,240,51,black,panel);
  wordmark(37,42,5);center(120,20,"F R E E Z Z Z   /   A D V",soft);
  center(120,100,"P O C K E T   S A M P L E R",paper);
  for(int i=0;i<28;i++)box(37+i*6,117,5,3,i<int(ms/35)%29?wheel(12+i*7):grid);
 }
};
}

