#pragma once
#include "Atlas.h"
namespace gen {
struct TownArt : Atlas {
 void tent(int x,int y,RGB cloth){
  for(int j=0;j<20;j++){
   int a=j*3/5;
   span(x-a-1,y-20+j,a*2+3,0x56332c);
   span(x-a,y-20+j,a*2+1,cloth);
   span(x-a,y-20+j,a,tint(cloth,0xffdb91,170));
   if(j>10)span(x-(j-10)/3,y-20+j,1+2*((j-10)/3),0x382536);
   if(j==8||j==9)span(x-a,y-20+j,a*2+1,0x994523);
  }
  line(x-4,y-22,x+10,y-2,0x5c362f);line(x+4,y-22,x-10,y-2,0x5c362f);
  span(x-12,y,25,0x3f4828);
 }
 void hearth(int x,int y){
  for(int j=-7;j<=7;j+=2){
   disc(x+j,y+abs(j)/3,1,0x635858);dot(x+j,y+abs(j)/3-1,0xe3c7a2);
   if(abs(j)<6){
    int h=3+wave(time+j+10,5);
    box(x+j,y-h,2,h,flame);box(x+j,y-h/2,1,h/2,lamp);
   }
  }
  smoke(x-2,y-9,3);
 }
 void wheat(int x,int y,int w,int h){
  box(x-1,y-1,w+2,h+2,0x765122);
  for(int j=0;j<h;j++){
   int u=x+(h-j)/3;
   span(u,y+j,w,season==3?0xcbdde5:0xb2752a);
   for(int a=0;a<w;a+=4){
    int dx=u+a;
    span(dx,y+j,2,season==3?white:season==0?0x9bd535:0xffc12d);
    if((a+j)%3==1)span(dx+wave((time/3+a),2),y+j,2,season==3?white:0xfff078);
   }
  }
  span(x,y+h,w,0x693824);span(x,y+h-3,w,0xffce78);
  for(int a=0;a<w;a+=7){box(x+a,y+h-5,2,7,0x582e20);box(x+a,y+h-5,1,6,0xc8904d);}
 }
 void mill(int x,int y){
  for(int j=0;j<25;j++){
   int w=5+j/6;
   span(x-w,y-25+j,2*w+1,0x452a2a);span(x-w+1,y-25+j,w,0xffedb5);
   span(x+1,y-25+j,w-1,0xb38a58);
  }
  box(x-2,y-7,5,7,ink);box(x-1,y-6,3,6,0x663124);
  for(int j=0;j<11;j++){span(x-j,y-35+j,j*2+1,0xa1331c);span(x-j,y-35+j,j,0xf95823);}
  span(x-10,y-24,21,0x532234);
  int cy=y-24;
  static constexpr int s[]={0,6,12,17,22,26,29,31,32,31,29,26,22,17,12,6,0,-6,-12,-17,-22,-26,-29,-31,-32,-31,-29,-26,-22,-17,-12,-6};
  for(int i=0;i<4;i++){
   int a=(time/3+8*i)&31,dx=s[a],dy=s[(a+8)&31];
   for(int b=0;b<=5;b++){
    int u=x+dy*b/32,v=cy-dx*b/32;
    line(u+dx*4/32,v+dy*4/32,u+dx*17/32,v+dy*17/32,b==0||b==5?0x522d2c:b==1?0xe3b777:0xfffbe0);
   }
   line(x,cy,x+dx*17/32,cy+dy*17/32,0x553239);
  }
  disc(x,cy,3,ink);disc(x,cy,2,0xc9792d);dot(x-1,cy-1,gold);
 }
 void tower(int x,int y,int w,int h,bool roof,RGB color){
  int l=x-w/2;
  box(l-1,y-h-1,w+2,h+2,ink);box(l,y-h,w,h,0x788099);box(l,y-h,w*2/3,h,0xd1d4d7);
  for(int j=0;j<h;j+=5){
   span(l,y-j,w,0x4f556b);
   for(int i=(j%2)*3;i<w;i+=6)box(l+i,y-j-4,1,4,0x9195a1);
  }
  for(int j=9;j<=h;j+=11){
   box(x-2,y-j,4,6,0xf5ebca);box(x-1,y-j,3,5,ink);
   box(x,y-j+1,1,3,night?lamp:0x3e657f);
  }
  if(roof){
   for(int j=0;j<=w;j++){
    span(x-j/2-1,y-h-w+j,j+3,ink);
    span(x-j/2,y-h-w+j,j+1,color);
    span(x-j/2,y-h-w+j,j/3+1,tint(color,0xffeb8b,110));
   }
  }else{
   box(l-2,y-h,w+4,3,ink);box(l-1,y-h,w+2,2,0xbcbdca);
   for(int i=-1;i<w;i+=5){box(l+i-1,y-h-4,5,5,ink);box(l+i,y-h-3,3,4,0xdce5df);}
  }
 }
 void fort(int x,int y,int level,RGB color){
  if(level<2){
   for(int i=-22;i<22;i+=4){
    box(x+i,y-10,4,11,0x402a22);box(x+i,y-12,2,12,0xc4884b);
    dot(x+i+1,y-13,0xffcb71);
   }
   cottage(x,y-4,29,level,0xd44920,true);
   banner(x+10,y-18,color,14);
   return;
  }
  tower(x-4,y-8,17,28,true,0x3968a6);
  tower(x+7,y-8,12,22,true,0x325588);banner(x-4,y-51,color,12);
  box(x-19,y-17,38,18,ink);box(x-19,y-16,38,16,0xab9e91);
  for(int i=-18;i<18;i+=5)box(x+i,y-19,3,5,0xe8decf);
  for(int j=0;j<4;j++)span(x-18,y-j*4,36,0x736578);
  disc(x,y-8,6,ink);box(x-6,y-8,13,9,ink);
  for(int i=-4;i<5;i+=2)box(x+i,y-10,1,11,0xb0602c);
  tower(x-18,y,11,23,level>3,0x375c9f);tower(x+18,y,11,23,false,color);
  box(x+13,y-17,5,10,color);span(x+14,y-14,3,white);box(x+15,y-16,1,5,white);
 }
 void block(int x,int y,int w,int h,int style){
  RGB edge=0x17223a,face=style==7?0x53c2d7:style==6?0x668aaa:0xbb5e33;
  int l=x-w/2;
  box(l-1,y-h-1,w+2,h+2,edge);box(l,y-h,w,h,face);box(x+2,y-h,w/2-2,h,tint(face,ink,96));
  for(int j=4;j<h-3;j+=6){
   span(l,y-h+j+3,w,0x394659);
   for(int i=2;i<w-1;i+=4){
    bool on=(noise(x+i,y+j,71)%5)>1;
    box(l+i,y-h+j,2,3,night&&on?lamp:on?0xb7e6fb:0x284c6f);
   }
  }
  span(l-1,y-h,w+2,0xe4f9f2);
  if(style==5){
   box(l+3,y-h-10,5,10,edge);box(l+4,y-h-10,2,10,0xcc6c45);
   smoke(l+4,y-h-10,6);
  }else{
   box(x-1,y-h-9,1,9,ink);dot(x-1,y-h-9,time%16<8?flame:0xcc1415);
   if(style==7)box(l,y-h+1,w,1,lamp);
  }
 }
 void stall(int x,int y){
  box(x-10,y-13,21,13,0x492838);box(x-8,y-10,17,6,0x7d4230);
  for(int j=0;j<6;j++){
   int w=9+j/2;
   span(x-w-1,y-17+j,w*2+3,ink);
   for(int a=-w;a<=w;a++)
    dot(x+a,y-17+j,((a+12)/4)%2?0xf64222:0xfff4ce);
  }
  for(int i=-9;i<10;i+=4)box(x+i,y-11,3,2,i%8==-1?0xd4351e:0xf8d78e);
  for(int i=-8;i<=8;i+=3)disc(x+i,y-6,1,i<0?0xa2e331:0xff7736);
  span(x-11,y-4,23,0xffbb60);box(x-9,y-3,19,3,0xad6d32);
 }
 int river(int y){return 11+wave(y+7,49)*4/5;}
 void bridge(){
  for(int a=-27;a<=27;a++){
   int x=river(168)+a;
   int y=164+a*a/140,h=abs(a)<13?7+a*a/25:14;
   box(x,y-1,1,h+3,0x263344);box(x,y,1,h,0x817776);
   box(x,y,1,4,0xe2c393);dot(x,y,0xfff5c2);
   if(a%5==0)box(x,y+5,1,h-4,0x494553);
   if(h>7)dot(x,y+7,0xcdbca3);
   dot(x,y+h,0xebe2ce);
   if(a%7==0)box(x,y-5,2,5,0x583228);
   dot(x,y-3,0x91542b);
  }
 }
 void sky(int horizon,bool eruption,uint32_t key){
  RGB top=night?0x040829:0x1786d5,bottom=night?0x5470ac:0xc2faff;
  if(!night&&dark>0){top=tint(top,0x373380,dark);bottom=tint(bottom,0xff8050,dark);}
  if(eruption)bottom=0xfc5639;
  gradient(0,horizon,top,bottom);
  if(night)for(int j=0;j<48;j++){
   int x=noise(j,0,key)%135,y=noise(0,j,key)%52;
   dot(x,y,(time/6+j)%12?0x879ff7:white);
   if(j%17==0){span(x-1,y,3,0x82abdc);box(x,y-1,1,3,0xeafbff);}
  }
  disc(108,32,9,night?0xf9f8d7:0xfff9ae);
  if(night)disc(105,29,8,tint(top,bottom,29*256/horizon));
  for(int i=0;i<5;i++){
   int x=((time/4+i*43)%195)-34,y=23+(i*19)%28;
   RGB c=night?0x344586:0xf4fffa;
   for(int j=0;j<4;j++)disc(x+5*j,y,2+(j+i)%4,c);
   span(x-6,y+3,29,night?0x293d7c:0xc5efff);
  }
  for(int i=0;i<3;i++){
   int x=((time/2+15*i)%190)-25,y=36+i*4+(time/6+i)%2;
   span(x-2,y,2,ink);dot(x,y+1,ink);span(x+1,y,2,ink);
  }
 }
 void eruptionFX(){
  for(int i=0;i<3;i++){
   int x=35;for(int j=0;j<42;j++){
    x+=i-1+(j%4==0?int(noise(j,i,3)%5)-2:0);
    span(x-1,44+j,4,0xc9200c);span(x,44+j,2,flame);if((j-time/2)%6==0)dot(x,44+j,lamp);
   }
  }
  for(int i=0;i<52;i++){
   int a=(time+i*17)%32,x=34+a*(i%13-6)/5,y=44-a*(32-a)/13+(i%7);
   span(x,y,2,i%4?flame:lamp);
  }
  span(30,44,12,lamp);
 }
 void town(const World&w,int i){
  auto&c=w.city[i];auto&s=w.nation[c.k];int level=s.era;
  int effect=c.duration?c.hazard:-1;
  bool volcano=effect==VOLCANO;
  bool burning=effect==FIRE||effect==BOLT||effect==METEOR;
  bool snowy=season==3||w.at(c.x,c.y)==ICE;
  RGB color=flag[c.k];
  uint32_t key=w.seed+i;
  sky(85,volcano,key);
  for(int j=0;j<8;j++)hill(j*22-7,80,22+noise(j,i,key)%16,true);
  hill(5,89,37,true);hill(94,90,31,true);
  if(volcano){hill(35,91,48,false);eruptionFX();}
  RGB grass=snowy?0xe2f8f5:effect==DROUGHT||season==2||w.at(c.x,c.y)==SAND?0xc89e33:season==0?0x92d443:0x79b839;
  RGB road=snowy?0xadbfbe:0xf6d284;
  box(0,84,W,156,grass);
  for(int j=0;j<44;j++){
   int x=j*4-12,y=88+noise(j,1,key)%8;
   pine(x,y,7+noise(0,j,key)%12,j%3);
  }
  if(level>=5)for(int j=0;j<9;j++)block(7+j*16,94,15,12+noise(j,9,key)%22,level);
  for(int a=0;a<1400;a++){
   uint32_t q=noise(a,42,key);int x=q%135,y=86+((q>>9)%154);
   span(x,y,1+(q>>21)%3,(q&1)?tint(grass,0x386f35,87):tint(grass,0xffef91,73));
   if(a%36==0){dot(x,y,white);dot(x+1,y+1,0xff8134);}
  }
  for(int y=89;y<240;y++){
   int x=river(y),r=4+(y-89)/10+(effect==FLOOD?11:0);
   span(x-r-3,y,r*2+7,0x47632e);span(x-r-2,y,r*2+5,0xffd883);
   span(x-r,y,r*2+1,0x43d3e2);span(x-r+2,y,r*2-3,0x168fd2);
   span(x-r/2,y,r,0x1568bf);
   uint32_t q=noise(y-time/2,1,key);
   if(q%3==0)span(x+int(q%(r*2))-r,y,1+q%5,q%2?white:0x69e2fa);
   if(night&&q%5==1)span(x+int(q%5),y,3,lamp);
   if(y<95)continue;
   int u=87+(y-115)/6+(y>160?-(y-160)/3:0)+wave(y,16)/2;
   int w0=4+(y-95)/13;
   span(u-w0-1,y,w0*2+3,0xbe9958);span(u-w0,y,w0*2+1,road);
   if(y%3==1)span(u+int(q%w0)-w0/2,y,3,0xd6ac60);
  }
  for(int j=0;j<3;j++){
   int y=119+j*44;
   for(int x=j==1?0:56;x<135;x++){
    int v=y+wave(x+j*13,22)/4;
    if(j==1&&abs(x-river(v))<=17)continue;
    box(x,v,1,8,road);
   }
  }
  if(level==0){
   for(int a=0;a<5;a++)pine(a*6,110+a*2,15+a,a%2);
   tent(81,99,0xb55833);tent(106,103,0xd78f32);
   banner(90,95,color,16);hearth(87,110);
  }else if(level<5){
   wheat(-2,99,30,20);
   if(level==1)tent(20,101,0xad6d32);else mill(24,104);
   fort(92,103,level,color);
  }
  else{
   for(int j=0;j<4;j++)block(51+j*22,105,19,28+noise(j,2,key)%33,level);
   banner(74,76,color,14);
   if(level>=6){block(22,107,19,39,level);
    int x=time%180-25;span(x,48,13,ink);span(x+3,47,7,white);line(x+5,45,x+8,51,white);dot(x,47,red);}
   else mill(19,111);
  }
  for(int j=0;j<4;j++)pine(122+j*5,112+j*3,15+j,j%2);
  if(level==0){tent(57,126,0xcf7c47);tent(114,131,0xc17a32);}
  else if(level<5){
   cottage(58,126,22,level,0xf5531e,true);cottage(113,131,25,level,0xc64025,false);
  }else{block(60,125,22,32,level);block(115,130,27,26,level);}
  if(c.homes>6)cottage(8,145,22,level,0xaa2d2a,false);
  else wheat(-5,131,21,17);
  for(int j=0;j<3;j++)pine(23+j*7,147-j*2,16+j,j%2);
  if(!level)tent(69,154,0xc88957);else if(level<6)cottage(69,154,23,level,0xff8324,true);else block(69,154,21,28,level);
  if(!level)hearth(115,149);else stall(115,156);
  bridge();
  if(level>4){
   span(0,169,135,0x444256);span(0,172,135,0x444256);
   for(int x=0;x<135;x+=6)box(x,169,2,4,0x583428);
   int x=(time*2)%230-60;
   for(int n=0;n<3;n++){box(x+n*16,162,14,7,0x872c21);box(x+n*16+1,163,12,3,night?lamp:0x80b9ce);}
  }
  if(c.homes>9)cottage(65,193,21,level,0xd23924,false);
  else wheat(57,179,19,12);
  if(!level)tent(117,194,0xe4b45c);else if(level<6)cottage(117,194,29,level,0xe83e1e,true);else block(118,194,28,33,level);
  for(int j=0;j<4;j++)pine(4+j*5,199+j*4,13+j*3,j%2);
  if(c.port)ship(river(190+wave(time/4,39)),190+wave(time/4,39));
  if(!level){tent(48,226,0xe48742);for(int j=0;j<5;j++)pine(109+j*5,220+j,18,j%2);}
  else{wheat(99,205,42,24);cottage(48,226,25,level,0xff6d22,true);}
  pine(68,229,17,0);pine(4,239,24,1);pine(116,242,22,0);pine(128,236,30,0);
  for(int j=0;j<4;j++){
   auto&p=c.people[j];
   int x=j==0?82+wave(time/3,17):j==1?5+wave(time/2,77):j==2?87+wave(time/4,14):69+wave(time/2,38);
   int y=j==0?112+wave(time/4,40):j==1?167+squareInt(x-40)/240:j==2?172+wave(time/4,40):132;
   citizen(x,y,p.hp<35?red:flag[(c.k+p.job+j)%NK],time/4+j);
  }
  if(w.enemy(c.k)>=0)for(int j=0;j<4;j++){
   int x=8+j*10+wave(time/3,47);
   citizen(x,159,color,time/3);box(x+3,147,1,12,ink);dot(x+3,146,white);
  }
  if(burning||volcano)for(int a=0;a<10;a++){
   int x=104+a*2,y=128;
   int h=6+wave(time+a*5,11);box(x,y-h,2,h,flame);box(x,y-h/2,2,h/2,lamp);
   if(a%3==0)smoke(x,y-h,6);
  }
  light();
  if(night){
   disc(108,32,8,lamp);disc(105,29,7,0x0b1949);
   for(int j=0;j<34;j++)dot(noise(j,0,key)%135,noise(0,j,key)%39,j%3?0xc0e0fc:white);
  }
  for(int j=0;j<6;j++){
   int x=j==0?17:j==1?60:j==2?79:j==3?101:j==4?94:104;
   int y=j<2?168:j==2?126:j==3?149:j==4?193:109;
   box(x,y-10,1,10,ink);box(x-1,y-11,3,4,ink);span(x-2,y-12,5,ink);
   if(night){
    for(int u=-8;u<=8;u++)for(int v=-8;v<=8;v++){
     int r=u*u+v*v;if(r>64)continue;
     auto&cold=pix[y-9+v][x+u];
     int glow=(64-r)/7;
     cold=(low(31,(cold>>11)+glow)<<11)|(low(63,((cold>>5)&63)+glow)<<5)|(cold&31);
    }
    box(x-1,y-11,3,3,lamp);dot(x,y-10,white);
    span(x-2,y,5,0xb38a5f);
   }else box(x,y-10,1,2,0xfdd585);
  }
  if(s.launched){
   int u=(time/2)%190-23;
   span(u-11,34,11,0x56b0cc);span(u-4,34,7,lamp);
   dot(u,33,white);dot(u,35,white);
  }
  if(i%2)for(auto&row:pix)for(int col=0;col<67;col++){
   auto pixel=row[col];row[col]=row[134-col];row[134-col]=pixel;
  }
  if(snowy||effect==RAIN||effect==FLOOD)weather(!snowy);
  if(effect==BOLT&&time%41<4){line(88,19,102,62,lamp);line(102,62,92,58,lamp);line(92,58,114,115,lamp);}
  if(effect==PLAGUE)for(int j=0;j<22;j++){int x=(j*31)%W,y=94+(time+j*17)%124;span(x-1,y,3,mint);box(x,y-1,1,3,mint);}
 }
};
} // namespace gen
