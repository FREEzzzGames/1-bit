#pragma once
#include "Pixel.h"
#include "Texture.h"
namespace aq {
inline uint16_t mix16(uint16_t a,uint16_t b,int f){
 if(f<=0)return a;
 if(f>=252)return b;
 unsigned x=(a|(uint32_t(a)<<16))&0x07e0f81fU,y=(b|(uint32_t(b)<<16))&0x07e0f81fU;
 unsigned v=(((x<<5)+(y-x)*unsigned((f+4)>>3))>>5)&0x07e0f81fU;
 return uint16_t(v|(v>>16));
}
inline uint16_t modulate(uint16_t c,int r,int g,int b){
 return uint16_t(low(31,((c>>11)*r)>>8)<<11|low(63,(((c>>5)&63)*g)>>8)<<5|low(31,((c&31)*b)>>8));
}
struct Canvas:Pixel{
 int16_t sine[256]{};
 void initLight(){
  for(int i=0;i<256;i++)sine[i]=int(sinf(i*.0245436926f)*256);
 }
 int wave(int n)const{return sine[n&255];}
 void blend(int x,int y,RGB col,int opacity){
  if(unsigned(x)<135&&unsigned(y)<240)pix[y][x]=mix16(pix[y][x],rgb565(col),opacity);
 }
 void wash(int x,int y,int w,int h,RGB col,int opacity){
  for(int j=high(0,y);j<low(y+h,H);j++)for(int i=high(0,x);i<low(x+w,W);i++)blend(i,j,col,opacity);
 }
 void shadow(int cx,int cy,int w,int h,int opacity){
  for(int y=-h;y<=h;y++)for(int x=-w;x<=w;x++){
   int a=256-(x*x*256)/(w*w)-(y*y*256)/(h*h);
   if(a>0)blend(cx+x,cy+y,0x0b1413,opacity*a/256);
  }
 }
 // The texture atlas is held in flash. Single-pass oriented sampling, no heap.
 void paint(const Icon&m,int cx,int cy,bool flip,float tilt=0,int fog=0,int opacity=255){
  int w=m.w,h=m.h;
  if(fabsf(tilt)<.045f){
   int l=cx-w/2,t=cy-h/2;
   for(int y=high(0,-t);y<low(h,H-t);y++){
    for(int x=high(0,-l);x<low(w,W-l);x++){
     auto p=texels+m.start+3*(y*w+(flip?w-1-x:x));if(!p[2])continue;
     auto&d=pix[y+t][l+x];d=mix16(d,uint16_t(p[0]|(p[1]<<8)),(int(p[2])*(opacity-fog)+127)/255);
    }
   }
   return;
  }
  int co=int(cosf(tilt)*256),si=int(sinf(tilt)*256);
  int hw=(w*co+h*abs(si))/512+2,hh=(w*abs(si)+h*co)/512+2;
  for(int y=high(-hh,-cy);y<=low(hh,H-1-cy);y++){
   int xi=high(-hw,-cx),stop=low(hw,W-1-cx);
   int u=w*128+co*xi+y*si,v=h*128-si*xi+y*co;
   for(int x=xi;x<=stop;x++,u+=co,v-=si){
    int a=u>>8,b=v>>8;
    if(unsigned(a)>=m.w||unsigned(b)>=m.h)continue;
    auto p=texels+m.start+3*(b*w+(flip?w-1-a:a));if(!p[2])continue;
    auto&d=pix[cy+y][cx+x];d=mix16(d,uint16_t(p[0]|(p[1]<<8)),int(p[2])*(opacity-fog)/255);
   }
  }
 }
 static const Icon& specimen(int kind,int size,int pose){
  return sprites[(kind*3+size)*17+pose];
 }
 static const Icon& ornament(int kind,int size){return sprites[612+kind*3+size];}
 void fishAt(const Resident&f,const Swimmer&b,bool mark=false){
  bool left=b.left;int pose=int(b.phase)%12;
  if(b.turn>0){
   int turn=clip(int((.42f-b.turn)*25),0,10);
   if(turn>5)left=!left;
   int angle=low(turn,10-turn);if(angle)pose=11+angle;
  }
  int x=int(b.x+.5f),y=int(b.y+.5f);
  auto&m=specimen(f.kind,f.size,pose);
  if(y>161)shadow(x,219+(x%5),m.w*2/5+2,2,clip(y-136,0,85));
  paint(m,x,y,left,b.tilt*(left?-1:1),b.layer==0?31:b.layer==1?7:0);
  if(!b.turn){
   static const uint8_t eye[][2]={{90,53},{87,43},{90,54},{91,45},{87,49},{92,39},{90,42},{83,41},{88,40},{88,56},{89,42},{84,44}};
   float u=(m.w-2)*(eye[f.kind][0]*.01f-.5f)*(left?-1:1);
   float v=(m.h-2)*(eye[f.kind][1]*.01f-.5f),a=b.tilt*(left?-1:1);
   int ex=int(x+u*cosf(a)-v*sinf(a)+.5f),ey=int(y+u*sinf(a)+v*cosf(a)+.5f);
   blend(ex,ey,0x03121a,199);
   if(m.w>30)blend(ex,ey-1,0xf2fbff,169);
  }
  if(mark)corners(x,y,m.w,m.h);
 }
 void corners(int x,int y,int w,int h){
  int l=clip(x-w/2-3,1,132),r=clip(x+w/2+3,2,133),t=clip(y-h/2-3,1,237),b=clip(y+h/2+3,2,238);
  for(int u:{l,r})for(int v:{t,b}){
   span(u==r?u-4:u,v,5,white);box(u,v==b?v-4:v,1,5,white);
   dot(u,v,mint);
  }
 }
 void plant(const Decoration&d,int tm){
  int h=(d.size+2)*(d.kind==16?23:d.kind==17?18:22);
  for(int branch=-4;branch<=4;branch++){
   int seed=branch*119+int(d.x)*47;
   int height=high(13,h-abs(branch)*5+wave(seed)/24);
   int r=wave(seed+14)/50;
   RGB c=d.kind==16?0x6bb92a:d.kind==17?0x229648:0x9d522c;
   c=tint(c,0x012b21,60+abs(branch)*15+r*5);
   RGB edge=tint(c,d.kind==18?0xffbe47:0xb4fd5d,100+r*11);
   int last=d.x;
   for(int j=0;j<height;j++){
    int swing=wave(tm+seed+j*3)*j/4096+wave(tm/2+j*2)*j/3400;
    int x=d.x+branch*j*5/height+swing*(d.flip?-1:1)+branch/2+wave(seed+4*j+tm/3)*j/(height*62);
    int y=d.y-j;
    int width=d.kind==17?1:1+(wave(128*j/height)*(d.kind==16?2:3))/256;
    int peak=wave(128*j/height);
    RGB curve=tint(c,edge,clip(22+peak/6+wave(tm+seed+j*4)/6,0,180));
    span(low(x,last)-width,y,width*2+abs(x-last),curve);
    blend(x-width,y,edge,188);blend(x+width,y,c,136);
    if(d.kind!=17&&j<height*4/5)dot(x,y,tint(c,edge,90));
    if(d.kind==17&&j%5==1){
     int dir=j%2?1:-1;
     line(x,y,x+dir*5,y-3,c);line(x,y-1,x+dir*4,y-4,edge);
     line(x,y,x-dir*3,y-3,tint(c,edge,75));span(x-2,y,4,curve);
    }
    last=x;
   }
  }
 }
 void objectAt(const Decoration&d,int tm,bool selected=false,bool preview=false){
  int x=d.x,y=d.y,w=0,h=0;
  if(d.kind<16){
   auto&m=ornament(d.kind,d.size);w=m.w;h=m.h;
   if(!preview)shadow(x,y-2,w/2+2,3+d.size,113);
   paint(m,x,y-h/2+(preview?0:1),d.flip,0,preview?0:clip(224-y,0,34));
   if(d.kind==3||d.kind==7)blend(x+(d.flip?-1:1)*2,y-h/3,white,high(0,wave(tm*3)));
  }else if(d.kind==19){
   w=14+6*d.size;h=6;
   shadow(x,y,w/2,3,118);box(x-w/2,y-5,w,5,0x253741);span(x-w/2+1,y-5,w-2,0x8db3ba);
   for(int i=2;i<w-1;i+=3)box(x-w/2+i,y-4,1,3,0x536874);
  }else{
   w=42;h=(d.size+2)*(d.kind==16?23:d.kind==17?18:22);
   if(!preview)shadow(x,y,16,3,130);
   plant(d,tm);
  }
  if(selected)corners(x,y-h/2,w,h);
 }
 void bubble(int x,int y,int r){
  if(r<2){blend(x,y,0xecffff,165);blend(x+1,y+1,0x7dc7d4,100);return;}
  for(int a=-r;a<=r;a++)for(int b=-r;b<=r;b++){
   int v=a*a+b*b;
   if(v<=r*r+1&&v>=(r-1)*(r-1))blend(x+a,y+b,0xa9efff,b>0?155:94);
   else if(v<(r-1)*(r-1))blend(x+a,y+b,0x007aa5,52);
  }
  blend(x-1,y-r+1,white,254);blend(x,y-r+1,white,199);
 }
 void stream(const Decoration&d,int tm,int power){
  int n=(7+d.size*4)-(power==2?3:0);
  for(int i=0;i<n;i++){
   int a=(tm*(3+i%3)/4+i*41+i*i*13)%d.y;
   int x=d.x+wave(tm+i*13)/57+wave(a*2+tm+i*42)/68+(i%7-3)*d.size;
   int y=d.y-a;if(y<d.y-6)bubble(x,y,1+(i%3==0)+(a>105&&i%4==0));
  }
 }
 void background(int id,int tm,int power,bool details){
  const uint16_t*p=water[id];
  memcpy(pix,p,sizeof pix);
  if(!details)return;
  // Surface caustics are evaluated in strips to fit the 240 MHz frame budget.
  int inc=power==0?2:4;
  for(int y=0;y<240;y+=inc){
   int phase=wave(y+tm/2)/10+wave(tm+y*2)/12;
   for(int x=0;x<135;x+=inc){
    int ray=wave(x*7-2*y+phase+tm/3)+wave(x*5-y+tm/2);
    int band=wave(x*11+y*18+phase+tm)+wave(x*14-y*10+tm/2);
    int v=high(0,ray-226)*(244-y)/2310;
    if(y>=190||y<21)v+=high(0,band-239)/6;
    if(v>1)wash(x,y,inc,inc,0xc3fffb,v);
   }
  }
  if(power!=2)for(int j=0;j<32;j++){
   int y=(j*173+tm/6+j*j)%239,x=(j*71+wave(j*39+tm)/34+70)%135;
   blend(x,y,0xddfdf4,65+wave(j*17+tm)/6);
  }
 }
 void illumination(int lighting,uint32_t seconds){
  int dusk=lighting==1?256:0,night=lighting==2?256:0;
  if(lighting==3){
   // Twelve minute offline cycle, with gradual dawn and dusk.
   int t=seconds%720;
   night=clip(low(t-330,720-t)*3,0,256);
   dusk=clip(256-abs(t-327)*4,0,256);
  }
  if(!dusk&&!night)return;
  int r=256-night*3/4+dusk/3,g=256-night*3/5-dusk/4,b=256-night/4-dusk/2;
  for(auto&row:pix)for(auto&c:row)c=modulate(c,r,g,b);
 }
 void scene(const Life&life,uint32_t t,int power,int editing=-1,const Decoration*cursor=nullptr,int mark=-1){
  int tm=int(t/25);const auto&state=life.state;auto&b=life.tank();
  background(state.slot,tm,power,state.details);
  int order[MAX_D];int n=0;
  for(int i=0;i<b.decor;i++)if(i!=editing){
   int j=n++;while(j&&b.prop[order[j-1]].y>b.prop[i].y){order[j]=order[j-1];j--;}order[j]=i;
  }
  if(state.air)for(int a=0;a<n;a++){
   auto&d=b.prop[order[a]];if(d.kind==19)stream(d,tm,power);
  }
  for(int layer=0;layer<=2;layer++){
   for(int a=0;a<n;a++){
    auto&d=b.prop[order[a]];
    if((d.y<212?0:d.y<222?1:2)==layer)objectAt(d,tm);
   }
   for(int i=0;i<b.number;i++)if(life.body[i].layer==layer)fishAt(b.fish[i],life.body[i],mark==i);
  }
  for(auto&f:life.flakes)if(f.age){
   int x=int(f.x),y=int(f.y);
   box(x,y,2,2,0x923c1e);span(x,y,2,0xffcb59);dot(x,y-1,0xffefb7);
  }
  for(auto&r:life.rip)if(r.ms>0){
   int size=2+(410-r.ms)/56;
   for(int j=0;j<256;j+=12)blend(int(r.x)+wave(j)*size/256,int(r.y)+wave(j+64)*size/390,0xeeffff,r.ms/3);
  }
  illumination(b.light,b.seconds);
  if(cursor)objectAt(*cursor,tm,true);
 }
};
} // namespace aq
