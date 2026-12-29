#pragma once
#include "MapsCore.h"
#include "Font.h"
#include <stdio.h>
#include <ctype.h>
namespace BW {
enum Col:uint8_t { BG, PANEL, TEXT, MUTED, LOCAL, MINOR, MAIN, HIGHWAY, ROUTE, START, END, GRID, SHADOW };
static constexpr uint16_t RGB[13]={0x08a3,0x1065,0xe75d,0x8c73,0x3188,0x53ad,0x9cd2,0xf5c8,0x07df,0x57cc,0xf9a8,0x2146,0x0000};
struct Canvas {
 static constexpr int W=135,H=240;uint8_t buf[H][W]{};uint16_t scan[240]{};
 void clear(uint8_t c=BG){memset(buf,c,sizeof(buf));}
 void pix(int x,int y,uint8_t c){if(x>=0&&x<W&&y>=0&&y<H)buf[y][x]=c;}
 void rect(int x,int y,int w,int h,uint8_t c){int l=maxI(0,x),r=minI(W,x+w),t=maxI(0,y),b=minI(H,y+h);for(int j=t;j<b;j++)if(l<r)memset(&buf[j][l],c,r-l);}
 // Cohen-Sutherland clipping first; offscreen world-length lines never cause long loops.
 int code(int x,int y,int l,int t,int r,int b){return (x<l?1:x>r?2:0)|(y<t?4:y>b?8:0);}
 void line(int x,int y,int xx,int yy,uint8_t c,int l=0,int t=0,int r=W-1,int b=H-1){
  for(int tries=0;tries<8;tries++){int a=code(x,y,l,t,r,b),d=code(xx,yy,l,t,r,b);if(!(a|d))break;if(a&d)return;int v=a?a:d;int nx=0,ny=0;
   if(v&8){if(yy==y)return;ny=b;nx=x+int(int64_t(xx-x)*(b-y)/(yy-y));}else if(v&4){if(yy==y)return;ny=t;nx=x+int(int64_t(xx-x)*(t-y)/(yy-y));}
   else if(v&2){if(xx==x)return;nx=r;ny=y+int(int64_t(yy-y)*(r-x)/(xx-x));}
   else{if(xx==x)return;nx=l;ny=y+int(int64_t(yy-y)*(l-x)/(xx-x));}
   if(a){x=nx;y=ny;}else{xx=nx;yy=ny;}
  }
  if(code(x,y,l,t,r,b)||code(xx,yy,l,t,r,b))return;
  int dx=abs(xx-x),sx=x<xx?1:-1,dy=-abs(yy-y),sy=y<yy?1:-1,e=dx+dy;
  while(true){pix(x,y,c);if(x==xx&&y==yy)break;int e2=e*2;if(e2>=dy){e+=dy;x+=sx;}if(e2<=dx){e+=dx;y+=sy;}}
 }
 unsigned cp(const char*&p){uint8_t a=*p++;if(a<128){if(a>='a'&&a<='z')a-=32;return a;}if((a&0xe0)==0xc0&&*p){uint16_t c=((a&0x1f)<<6)|(uint8_t(*p++)&63);if(c>=0x430&&c<=0x44f)c-=32;if(c==0x451)c=0x401;if(c==0xe4)c=0xc4;if(c==0xf6)c=0xd6;if(c==0xfc)c=0xdc;return c;}while((*p&0xc0)==0x80)p++;return '?';}
 int glyph(unsigned c){if(c>=32&&c<=126)return c-32;if(c>=0x410&&c<0x430)return 95+c-0x410;if(c==0x401)return 127;if(c==0xc4)return 128;if(c==0xd6)return 129;if(c==0xdc)return 130;return '?' -32;}
 int chars(const char*s){int n=0;while(*s){cp(s);n++;}return n;}
 void text(const char*s,int x,int y,uint8_t color=TEXT,int max=22){
  while(*s&&max--&&x<W){int g=glyph(cp(s));for(int j=0;j<11;j++){uint8_t a=pgm_read_byte(&glyphs[g][j]);for(int i=0;i<6;i++)if(a&(1<<(5-i)))pix(x+i,y+j,color);}x+=6;}
 }
 void center(const char*s,int y,uint8_t color=TEXT){int n=minI(chars(s),22);text(s,(W-n*6)/2,y,color,n);}
 template<class LCD> void present(LCD&lcd,bool flip=false){
  int dw=lcd.width(),dh=lcd.height();if(dw<=0||dh<=0||dw>240)return;bool land=dw>dh;int sw=land?H:W,sh=land?W:H;
  lcd.startWrite();for(int y=0;y<dh;y++){int sy=y*sh/dh;for(int x=0;x<dw;x++){int sx=x*sw/dw,lx=land?W-1-sy:sx,ly=land?sx:sy;if(flip){lx=W-1-lx;ly=H-1-ly;}scan[x]=RGB[buf[ly][lx]];}lcd.pushImage(0,y,dw,1,scan);}lcd.endWrite();
 }
};
static constexpr int MAPTOP=22,MAPBOTTOM=197,MX=67,MY=109;
static constexpr int scales[]={2,4,8,16,32,64,128,256,512,1024,2048};
struct MapView {
 Canvas&cv;
 Pt center=project(48.8922,8.6946);int zoom=3;bool lang=false;
 int scale()const{return scales[zoom];}
 int sx(int32_t x)const{return MX+(x-center.x)/scale();}
 int sy(int32_t y)const{return MY-(y-center.y)/scale();}
 const char* tr(const char*ru,const char*de)const{return lang?de:ru;}
 void pan(int x,int y,const Meta&m){center.x=clampI(center.x+x*scale()*24,m.minX,m.maxX);center.y=clampI(center.y+y*scale()*24,m.minY,m.maxY);}
 void clamp(const Meta&m){center.x=clampI(center.x,m.minX,m.maxX);center.y=clampI(center.y,m.minY,m.maxY);}
 void zoomBy(int d){zoom=clampI(zoom+d,0,10);}
 void fit(const RouteResult&r){if(!r.points)return;center={int32_t((int64_t(r.min.x)+r.max.x)/2),int32_t((int64_t(r.min.y)+r.max.y)/2)};int s=maxI((r.max.x-r.min.x+99)/100,(r.max.y-r.min.y+139)/140);zoom=0;while(zoom<10&&scale()<s)zoom++;}
 void segment(Pt a,Pt b,uint8_t c,bool thick=false){int x=sx(a.x),y=sy(a.y),xx=sx(b.x),yy=sy(b.y);cv.line(x,y,xx,yy,c,0,MAPTOP,134,MAPBOTTOM);if(thick)cv.line(x+1,y,xx+1,yy,c,0,MAPTOP,134,MAPBOTTOM);}
 int tileLowX(int tile){return clampI((center.x-(MX+1)*scale())/tile,0,MAXX/tile-1);}
 int tileHighX(int tile){return clampI((center.x+(135-MX)*scale())/tile,0,MAXX/tile-1);}
 int tileLowY(int tile){return clampI((center.y-(MAPBOTTOM-MY+1)*scale())/tile,0,MAXX/tile-1);}
 int tileHighY(int tile){return clampI((center.y+(MY-MAPTOP+1)*scale())/tile,0,MAXX/tile-1);}
 template<class IO,class Yield> bool roads(IO&io,Yield&pause){
  const int lvl=scale()<=16?0:scale()<=64?1:scale()<=256?2:3;const int tile=lvl==0?2048:lvl==1?8192:lvl==2?32768:65536;int N=MAXX/tile,ix=MAP0_IDX+lvl*2,bin=ix+1;uint32_t drawn=0;
  cv.clear(BG);
  for(int yy=tileLowY(tile);yy<=tileHighY(tile);yy++)for(int xx=tileLowX(tile);xx<=tileHighX(tile);xx++){
   Idx d{};if(!item(io,ix,yy*N+xx,d)||uint64_t(d.off)+d.count>io.size(bin)/sizeof(Segment))return false;
   int x=xx*tile,y=yy*tile;
   for(uint32_t j=0;j<d.count;j++){Segment v;if(!item(io,bin,d.off+j,v)||v.style>3)return false;segment({x+v.x1,y+v.y1},{x+v.x2,y+v.y2},LOCAL+v.style,v.style==3&&scale()<=64);if(++drawn%1024==0)pause();}
  }return true;
 }
 struct Box{int16_t x1,y1,x2,y2;};Box boxes[12];int labelCount=0;
 void placeLabel(const Place&p){
  if(labelCount>=12)return;int x=sx(p.x),y=sy(p.y);if(x<1||x>133||y<MAPTOP+3||y>MAPBOTTOM-14)return;
  int len=minI(cv.chars(p.name),18),w=len*6;int tx=clampI(x-w/2,1,134-w),ty=y+3;
  for(int i=0;i<labelCount;i++){auto&b=boxes[i];if(tx<b.x2+1&&tx+w>b.x1-1&&ty<b.y2+1&&ty+11>b.y1-1)return;}
  cv.rect(tx-1,ty-1,w+2,12,BG);cv.text(p.name,tx,ty,p.rank>=2?TEXT:MUTED,len);cv.rect(x-1,y-1,3,3,p.rank>=2?TEXT:MUTED);boxes[labelCount++]={int16_t(tx),int16_t(ty),int16_t(tx+w),int16_t(ty+11)};
 }
 template<class IO> bool labels(IO&io,const Meta&m){
  labelCount=0;int threshold=scale()<=8?0:scale()<=64?1:scale()<=256?2:3;
  if(scale()>=128){for(uint32_t i=0;i<m.places;i++){Place p;if(!item(io,PLACES,i,p))return false;if(p.rank<threshold)break;p.name[51]=0;placeLabel(p);}return true;}
  int N=MAXX/8192;
  for(int rank=3;rank>=threshold;rank--)for(int yy=tileLowY(8192);yy<=tileHighY(8192);yy++)for(int xx=tileLowX(8192);xx<=tileHighX(8192);xx++){
    Idx d{};if(!item(io,PLACE_IDX,yy*N+xx,d)||uint64_t(d.off)+d.count>m.places)return false;
    for(uint32_t j=0;j<d.count;j++){Place p;if(!item(io,PLACE_BIN,d.off+j,p))return false;if(p.rank!=rank)continue;p.name[51]=0;placeLabel(p);}
  }return true;
 }
 void marker(const Snap&s,uint8_t c,const char*tag){int x=sx(s.x),y=sy(s.y);if(x<5||x>129||y<MAPTOP+6||y>MAPBOTTOM-6)return;cv.rect(x-5,y-5,11,11,BG);cv.rect(x-4,y-4,9,9,c);cv.text(tag,x-3,y-5,BG,1);}
 void overlay(bool start,bool end,const Snap&a,const Snap&b,const RouteResult&r,const char*status){
  cv.rect(0,0,135,MAPTOP,PANEL);cv.text("FREEzzz MAPS / BW",3,1,TEXT);char bfr[32];snprintf(bfr,sizeof(bfr),"%d M/PX  OFFLINE",scale());cv.text(bfr,3,12,MUTED);cv.line(0,MAPTOP-1,134,MAPTOP-1,MINOR);
  if(start)marker(a,START,"1");if(end)marker(b,END,"2");
  cv.line(MX-7,MY,MX-2,MY,TEXT);cv.line(MX+2,MY,MX+7,MY,TEXT);cv.line(MX,MY-7,MX,MY-2,TEXT);cv.line(MX,MY+2,MX,MY+7,TEXT);cv.pix(MX,MY,ROUTE);
  cv.rect(0,MAPBOTTOM+1,135,240-MAPBOTTOM-1,PANEL);cv.line(0,MAPBOTTOM+1,134,MAPBOTTOM+1,MINOR);
  if(*status){cv.text(status,3,201,ROUTE,21);}
  else if(r.status==OK&&start&&end){snprintf(bfr,sizeof(bfr),"%.1f KM  %uH %02uM",double(r.meters)/1000,r.seconds/3600,(r.seconds/60)%60);cv.text(bfr,3,201,ROUTE);}
  else{snprintf(bfr,sizeof(bfr),"%.4f %.4f",47.+center.y/111000.,7.+center.x/74000.);cv.text(bfr,3,201,MUTED);}
  cv.text(tr("1 СТАРТ 2 ФИНИШ","1 START 2 ZIEL"),3,214,TEXT);
  cv.text("F SEARCH H HELP OSM",3,227,MUTED);
 }
};
inline bool containsIgnore(const char*s,const char*q){
 if(!*q)return true;for(;*s;s++){const char*a=s,*b=q;while(*a&&*b&&tolower((unsigned char)*a)==tolower((unsigned char)*b)){a++;b++;}if(!*b)return true;}return false;
}
template<class IO,class Yield> uint32_t findPlaces(IO&io,const Meta&m,const char*q,Place*out,uint32_t cap,Yield&pause){
 uint32_t count=0;for(uint32_t i=0;i<m.places&&count<cap;i++){Place p;if(!item(io,PLACES,i,p))break;p.name[51]=0;if(containsIgnore(p.name,q))out[count++]=p;if(i%256==0)pause();}return count;
}
}
