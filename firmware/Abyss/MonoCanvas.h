#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// The game is strictly bitonal. This canvas stores exactly one bit per logical
// pixel and never allocates a M5Canvas sprite or depends on native LCD rotation.
class MonoCanvas {
public:
 static constexpr int WIDTH=135, HEIGHT=240, STRIDE=(WIDTH+7)/8;
 // Keep the transfer buffer small and ordinary internal RAM; no DMA or heap.
 static constexpr int LINE_CAP=240;
 uint32_t oob=0;
private:
 uint8_t frame[HEIGHT][STRIDE]{};
 uint16_t line[LINE_CAP]{};
 static int imin(int a,int b){return a<b?a:b;}
 static int iabs(int a){return a<0?-a:a;}
public:
 void fillSprite(uint16_t c){memset(frame,c?0xff:0,sizeof(frame));}
 bool pixelBit(int x,int y)const{
  return x>=0&&x<WIDTH&&y>=0&&y<HEIGHT&&((frame[y][x>>3]>>(7-(x&7)))&1);
 }
 void drawPixel(int x,int y,uint16_t c){
  if(x<0||x>=WIDTH||y<0||y>=HEIGHT){++oob;return;}
  uint8_t m=uint8_t(1U<<(7-(x&7)));
  if(c)frame[y][x>>3]|=m;else frame[y][x>>3]&=uint8_t(~m);
 }
 void drawFastHLine(int x,int y,int n,uint16_t c){for(int i=0;i<n;++i)drawPixel(x+i,y,c);}
 void fillRect(int x,int y,int w,int h,uint16_t c){for(int j=0;j<h;++j)drawFastHLine(x,y+j,w,c);}
 void drawRect(int x,int y,int w,int h,uint16_t c){
  if(w<=0||h<=0)return;
  drawFastHLine(x,y,w,c);if(h>1)drawFastHLine(x,y+h-1,w,c);
  for(int j=1;j<h-1;++j){drawPixel(x,y+j,c);if(w>1)drawPixel(x+w-1,y+j,c);}
 }
 void drawLine(int x,int y,int x2,int y2,uint16_t c){
  int dx=iabs(x2-x),sx=x<x2?1:-1,dy=-iabs(y2-y),sy=y<y2?1:-1,err=dx+dy;
  while(true){drawPixel(x,y,c);if(x==x2&&y==y2)break;int e=2*err;if(e>=dy){err+=dy;x+=sx;}if(e<=dx){err+=dx;y+=sy;}}
 }
 // Native portrait: no transformation. Native landscape: rotate the logical
 // portrait counter-clockwise in software, so rotating the physical Cardputer
 // clockwise (keyboard on left) places the picture upright. Hardware stays 0.
 // Unexpected valid sizes are letterboxed, never rejected.
 template<class LCD> void present(LCD& lcd,bool flip=false,uint16_t bright=0xffff){
  const int dw=lcd.width(),dh=lcd.height();
  if(dw<=0||dh<=0)return;
  const bool landscape=dw>dh;
  const int srcw=landscape?HEIGHT:WIDTH,srch=landscape?WIDTH:HEIGHT;
  int ow=dw,oh=dw*srch/srcw;
  if(oh>dh){oh=dh;ow=dh*srcw/srch;}
  if(ow<1||oh<1)return;
  int ox=(dw-ow)/2,oy=(dh-oh)/2;
  if(ow!=dw||oh!=dh)lcd.fillScreen(0);
  lcd.startWrite();
  for(int y=0;y<oh;++y){
   int sy=y*srch/oh;
   for(int start=0;start<ow;start+=LINE_CAP){
    int n=imin(LINE_CAP,ow-start);
    for(int i=0;i<n;++i){
     int sx=(start+i)*srcw/ow;
     int lx=landscape?WIDTH-1-sy:sx;
     int ly=landscape?sx:sy;
     if(flip){lx=WIDTH-1-lx;ly=HEIGHT-1-ly;}
     line[i]=pixelBit(lx,ly)?bright:0x0000;
    }
    // Bright uses the LCD RGB565 color type.
    lcd.pushImage(ox+start,oy+y,n,1,line);
   }
  }
  lcd.endWrite();
 }
};
