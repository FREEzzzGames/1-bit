#pragma once
#include <stdint.h>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <string>
using std::min;using std::max;
#define PROGMEM
inline uint8_t pgm_read_byte(const uint8_t* p){return *p;}
struct Config{bool internal_imu,internal_spk,internal_mic;};
struct M5Type{Config config(){return{};}};static M5Type M5;
struct DisplayType{
 int w=240,h=135,rot=0,writes=0;bool swap=false;std::vector<uint16_t> buf;
 void size(int W,int H){w=W;h=H;buf.assign(w*h,0);}
 int width(){return w;}int height(){return h;}
 void setRotation(int r){if(r!=0)std::abort();rot=r;if(buf.empty())size(w,h);}
 void setBrightness(int){}
 void setSwapBytes(bool b){swap=b;}
 void fillScreen(int c){std::fill(buf.begin(),buf.end(),uint16_t(c));}
 void print(const char*){std::abort();}
 void startWrite(){writes++;}
 void endWrite(){writes--;}
 void pushImage(int x,int y,int W,int H,const uint16_t* p){
   if(writes<=0||x<0||y<0||x+W>w||y+H>h)std::abort();
   for(int j=0;j<H;j++)for(int i=0;i<W;i++)buf[(y+j)*w+x+i]=p[j*W+i];
 }
};
struct Btn{bool wasPressed(){return false;}};
struct Keys{bool del=false,enter=false,space=false;std::string word;};
struct KeyboardType{bool isChange(){return false;}bool isPressed(){return false;}Keys keysState(){return{};}};
struct CardType{DisplayType Display;Btn BtnA;KeyboardType Keyboard;void begin(Config,bool){}void update(){}};static CardType M5Cardputer;
inline void delay(int){}
class M5Canvas{
public:int w=0,h=0,oob=0;std::vector<uint16_t> buf;
 explicit M5Canvas(DisplayType*){}
 void setColorDepth(int){}
 bool createSprite(int W,int H){w=W;h=H;buf.resize(w*h);return true;}
 void drawPixel(int x,int y,uint16_t c){if(x<0||y<0||x>=w||y>=h){oob++;return;}buf[y*w+x]=c;}
 void fillSprite(uint16_t c){std::fill(buf.begin(),buf.end(),c);}
 void drawFastHLine(int x,int y,int n,uint16_t c){for(int i=0;i<n;i++)drawPixel(x+i,y,c);}
 void fillRect(int x,int y,int a,int b,uint16_t c){for(int j=0;j<b;j++)drawFastHLine(x,y+j,a,c);}
 void drawRect(int x,int y,int a,int b,uint16_t c){drawFastHLine(x,y,a,c);drawFastHLine(x,y+b-1,a,c);for(int i=0;i<b;i++){drawPixel(x,y+i,c);drawPixel(x+a-1,y+i,c);}}
 void drawLine(int x,int y,int x2,int y2,uint16_t c){int dx=abs(x2-x),sx=x<x2?1:-1,dy=-abs(y2-y),sy=y<y2?1:-1,err=dx+dy;while(true){drawPixel(x,y,c);if(x==x2&&y==y2)break;int e=2*err;if(e>=dy){err+=dy;x+=sx;}if(e<=dx){err+=dx;y+=sy;}}}
 void fillCircle(int x,int y,int r,uint16_t c){for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)if(i*i+j*j<=r*r)drawPixel(x+i,y+j,c);}
 void drawCircle(int x,int y,int r,uint16_t c){for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++){int q=i*i+j*j;if(q<=(r+0.5)*(r+0.5)&&q>=(r-0.6)*(r-0.6))drawPixel(x+i,y+j,c);}}
 void fillTriangle(int x,int y,int x1,int y1,int x2,int y2,uint16_t c){auto cr=[](int a,int b,int x,int y,int u,int v){return (b-y)*(u-x)-(a-x)*(v-y);};for(int j=min(y,min(y1,y2));j<=max(y,max(y1,y2));j++)for(int i=min(x,min(x1,x2));i<=max(x,max(x1,x2));i++){int p=cr(i,j,x,y,x1,y1),q=cr(i,j,x1,y1,x2,y2),r=cr(i,j,x2,y2,x,y);if((p>=0&&q>=0&&r>=0)||(p<=0&&q<=0&&r<=0))drawPixel(i,j,c);}}
 void pushSprite(int,int){}
 void ppm(const char*p){FILE*f=fopen(p,"wb");if(!f)abort();fprintf(f,"P6\n%d %d\n255\n",w,h);for(auto c:buf){unsigned char rgb[3]={(unsigned char)(c?255:0),(unsigned char)(c?255:0),(unsigned char)(c?255:0)};fwrite(rgb,1,3,f);}fclose(f);}
};
inline void yield(){}
