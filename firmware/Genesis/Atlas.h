#pragma once
#include "Pixel.h"
namespace gen {
struct Atlas : Art {
 void cursor(int x,int y,int d,RGB c){
  for(int s:{-1,1})for(int t:{-1,1}){
   int a=x+s*d,b=y+t*d;
   span(a-(s>0?4:0),b+1,5,ink);box(a+1,b-(t>0?4:0),1,5,ink);
   span(a-(s>0?4:0),b,5,c);box(a,b-(t>0?4:0),1,5,c);
  }
  dot(x,y,c);
 }
 void ship(int x,int y){
  span(x-5,y+2,11,0x1a72aa);span(x-3,y+1,9,0x85e2ec);
  span(x-3,y,7,0x472836);span(x-4,y-1,9,0xb96832);box(x,y-8,1,7,0x513b36);
  for(int j=0;j<5;j++)span(x+1,y-7+j,j/2+1,0xfff7cc);
  box(x-2,y-5,2,3,0xffe094);dot(x+1,y-8,red);
 }
 void townIcon(int x,int y,int d,const City&c,const State&s,bool capital){
  bool big=c.pop>320||capital;
  if(d==2){
   if(c.pop>1900)cottage(x+6,y-2,7,1,0xff7c1d,false);
   if(big)cottage(x-4,y+2,7,1,0xc0382a,false);
   cottage(x+2,y+3,8,s.era,0xff5122,false);
   if(capital){box(x,y-6,4,8,ink);box(x+1,y-6,2,7,0xffdfb1);span(x-1,y-6,6,0xb9362a);}
   banner(x+1,y-4,flag[c.k],8);
  }else{
   if(big)cottage(x-7,y-4,11,s.era,0xd54724,true);
   if(c.pop>600)cottage(x+8,y,12,s.era,0xf89027,false);
   cottage(x,y+5,13,s.era,0xff6027,false);
   banner(x+4,y-4,flag[c.k],13);
  }
  if(c.duration&&c.hazard>=METEOR){
   for(int j=0;j<5;j++)box(x+j*2-4,y-3-wave(time/2+j,4),2,3,j&1?flame:lamp);
  }
 }
 RGB ground(int t,int n){
  switch(t){
   case DEEP:return n<2?0x0b489f:0x0c41a1;
   case SEA:return n<2?0x126ad1:0x125ec0;
   case REEF:return n<3?0x1cc6e4:0x119edf;
   case STREAM:return 0x37bde8;
   case BEACH:return n<4?0xffec94:0xf9cf63;
   case SAND:return n<4?0xffb358:0xffce65;
   case GRASS:return season==3?(n<4?0xc0e4eb:0xe9f9ee):season==2?(n<4?0xd39b32:0xe1b93f):
     season==0?(n<4?0x8dd736:0x9fe23e):(n<4?0x7cc436:0x8dd336);
   case WOOD:return season==3?0x7ab5b7:season==2?0xbe5024:n<4?0x268632:0x479c32;
   case PEAK:case ICE:return n<4?0xb7e6ea:0xf1fffa;
   case ROCK:return n<4?0x767589:0x959097;
   case ASH:return n<4?0x42343c:0x5b4550;
   case CRATER:return flame;
   default:return 0x866679;
  }
 }
 void atlas(const World&w,int cx,int cy,int d,bool cross,int power){
  int x0=67-cx*d,y0=120-cy*d;
  int left=high(0,cx-68/d-2),top=high(0,cy-122/d-2);
  int right0=low(127,cx+68/d+2),bottom=low(127,cy+122/d+7);
  box(0,0,W,H,0x0c41a1);
  for(int i=0;i<165;i++){
   int u=noise(i,0,w.seed)%135,v=noise(0,i,w.seed)%240;
   span(u,v,1+(i%3),0x1052b3);
  }
  for(int y=top;y<=bottom;y++)for(int x=left;x<=right0;x++){
   int u=x0+x*d-d/2,v=y0+y*d-d/2,t=w.map[y][x];
   uint32_t h=noise(x,y,w.seed);
   RGB base=ground(t,h&15);
   box(u,v,d,d,base);
   if(!land(t)){
    if(t==REEF||t==SEA||t==STREAM){
     if(land(w.at(x,y-1)))span(u,v,d,0xc2ffff);
     if(land(w.at(x-1,y)))box(u,v,1,d,0xb0f9f8);
     if(land(w.at(x,y+1)))span(u,v+d-1,d,0x76ebed);
     if(land(w.at(x+1,y)))box(u+d-1,v,1,d,0x8ef8ed);
    }
    int z=(h+time/3)&63;
    if(z<3)span(u+z-1,v+d/2,d,t==DEEP?0x2875cb:t==SEA?0x4ea2eb:0xd9ffff);
    if(t==SEA&&h%479==0&&d>2)ship(u+wave(time/4+x,10)-5,v);
   }else{
    if(t==GRASS||t==SAND||t==ICE){
     if((h&7)<3)span(u+(h%2),v+d/2,1+d/3,tint(base,white,74));
     if(d>2&&h%6==0)dot(u+1,v+2,0xffff91);
    }
    if(t==ORE){box(u,v,2,2,0xd6843c);dot(u,v,gold);}
   }
  }
  for(int y=top;y<=bottom;y++)for(int x=left;x<=right0;x++){
   int u=x0+x*d,v=y0+y*d,t=w.map[y][x];uint32_t h=noise(x,y,w.seed);
   if(t==WOOD&&h%(d>2?2:4)==0)pine(u,v,d+1+h%4,(h>>5)&1);
   if((t==ROCK||t==PEAK)&&h%(d==2?10:4)==0)hill(u,v,d*2+2+h%7,t==PEAK||season==3);
   if(t==CRATER&&((h&1)||w.at(x-1,y)!=CRATER)){
    hill(u,v,d*2+4,false);span(u-2,v-d*2-3,5,flame);smoke(u,v-d*2-4,5);
   }
  }
  for(int i=0;i<NC;i++){
   auto&c=w.city[i];if(!c.pop)continue;
   int x=x0+c.x*d,y=y0+c.y*d;
   auto&s=w.nation[c.k];
   int j=w.nearest(c.x,c.y,29,c.k,i);
   if(j>=0){
    auto&r=w.city[j];int u=x0+r.x*d,v=y0+r.y*d;
    int steps=high(abs(x-u),abs(y-v));
    for(int t=0;t<steps;t++){
     int a=x+(u-x)*t/steps,b=y+(v-y)*t/steps;
     if(land(w.at((a-x0+d/2)/d,(b-y0+d/2)/d))){
      dot(a,b,s.era>=5?0x593e39:0xeabe78);if(d>2)dot(a,b+1,0x92653c);
     }
    }
    int f=(time+i*33)%100;
    box(x+(u-x)*f/100,y+(v-y)*f/100,2,2,lamp);
   }
   if(s.capital==i){
    for(int b=c.k+1;b<NK;b++)if(w.ties[c.k][b]){
     auto&r=w.city[w.nation[b].capital];int u=x0+r.x*d,v=y0+r.y*d;
     bool war=w.ties[c.k][b]<0;
     if(war)line(x,y,u,v,red,3,time/3);
     int f=(time+i*17+b*4)%150,a=x+(u-x)*f/150,h=y+(v-y)*f/150;
     if(war){box(a-1,h-1,3,3,ink);dot(a,h,red);}
     else if(!land(w.at((a-x0)/d,(h-y0)/d)))ship(a,h);
    }
   }
  }
  for(int i=0;i<NC;i++){
   auto&c=w.city[i];if(!c.pop)continue;int x=x0+c.x*d,y=y0+c.y*d;
   if(x<-20||y<-10||x>155||y>265)continue;
   townIcon(x,y,d,c,w.nation[c.k],w.nation[c.k].capital==i);
  }
  light();
  if(season==3)weather(false);
  if(cross)cursor(67,120,d+6,power<0?white:power<METEOR?mint:red);
 }
 void weather(bool rain){
  for(int i=0;i<95;i++){
   int x=(i*67+wave(time/3+i,23)+i*i)%W,y=(i*53+time*(rain?6:1)+i*i*3)%H;
   if(rain)line(x,y,x-1,y+3,0x80bbed);
   else dot(x,y,0xeaffff);
  }
 }
 void borders(const World&w,int selected,int cx,int cy){
  // Paint outer rings first. Adjacent cities meet along discrete Voronoi borders.
  for(int y=0;y<128;y++)for(int x=0;x<128;x++){
   int t=w.at(x,y);
   dot(x+3,y+24,land(t)?0x45495a:ground(t,7));
  }
  for(int radius=16;radius>=0;radius--){
   for(int i=0;i<NC;i++){
    auto&c=w.city[i];if(!c.pop)continue;
    int r=radius;
    if(r>7+w.nation[c.k].era+c.homes/8)continue;
    RGB col=tint(flag[c.k],ink,c.k==selected?12:85);
    for(int b=-r;b<=r;b++)for(int a=-r;a<=r;a++){
     int d=a*a+b*b;if(d<=r*r&&(r==0||d>squareInt(r-1))&&land(w.at(c.x+a,c.y+b)))dot(c.x+a+3,c.y+b+24,col);
    }
   }
  }
  for(int i=0;i<NC;i++){
   auto&c=w.city[i];if(!c.pop)continue;
   int x=c.x+3,y=c.y+24;
   if(w.nation[c.k].capital==i){box(x-2,y-2,5,5,ink);box(x-1,y-1,3,3,white);dot(x,y,flag[c.k]);}
   else box(x-1,y-1,2,2,ink);
  }
  cursor(cx+3,cy+24,5,white);
 }
};
} // namespace gen
