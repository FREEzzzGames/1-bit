#pragma once
#include "Pixel.h"
#include "Control.h"
namespace rl {
constexpr RGB tints[]={0,0xff3e50,0xffae2b,0xb7f743,0x569bff,0x38f5ff,0xff4b99,0xf2f6ff,0x3decad,0xb990ff,0xfad394,0xff7022,0xdafb04};
constexpr RGB needles[]={0xff4a2d,0xffffff,0xff3120,0xffd120,0x26c4ff};
constexpr RGB hot=0xff3535;
struct Cluster:Pixel,Control {
 RGB bg=0,fg=0,dim=0,lowlight=0,accent=0,needle=0,plate=0,quiet=0;
 int id=0,style=0,edition=0,sp=0,rev=0,scaleMax=0,showGear=0;
 float progress=0,speedRatio=0,redAt=0;
 char gearText[13]={};
 const char*unitName()const{return o.s[UNITS]?"MPH":"KM/H";}
 void centered(int x,int y,const char*str,RGB col,int sz=1,int pad=1){
  text(x-(length(str)*(5*sz+pad)-pad)/2,y,str,col,sz,pad);
 }
 void prepare(){
  auto&c=d.spec();auto*s=o.s;
  id=face();style=id%18;edition=id/18;
  bool day=s[THEME]==1;
  accent=s[TONE]?tints[s[TONE]]:c.accent;
  if(day)accent=tint(accent,0x06102a,117);
  bg=day?0xe1e7eb:s[THEME]==2?0x121931:0x030507;
  fg=day?0x09131f:edition==0&&style==0?0xffe6bd:0xf4f8fc;
  plate=tint(bg,accent,day?27:s[THEME]==2?40:19);
  lowlight=tint(bg,fg,57);quiet=tint(bg,fg,33);dim=tint(bg,fg,171);
  needle=o.s[POINTER]?needles[o.s[POINTER]]:edition==1?accent:style==0?0xff752f:0xff3722;
  sp=displaySpeed(d.speed,o);rev=nearint(d.rpm);
  scaleMax=high(1,(displaySpeed(c.vmax,o)+19)/20)*20;
  if(scaleMax%40)scaleMax+=20;
  float full=(c.limit/1000+1)*1000.f;
  redAt=c.limit/full;progress=unit(d.rpm/full);speedRatio=unit(float(sp)/scaleMax);
  if(sweep>0){
   float q=sinf(3.14159265f*sweep/85.f);
   progress=fmaxf(progress,q);speedRatio=q;
  }
  showGear=d.gear;
  if(showGear>0)snprintf(gearText,sizeof gearText,"%d",showGear);
  else strcpy(gearText,showGear==0?"N":"R");
 }
 void number(int x,int y,int value,int height,RGB c,int minDigits=1,int typ=-1){
  if(typ<0)typ=o.s[NUMERALS]?o.s[NUMERALS]-1:(style+edition*3)%4;
  char buf[12];snprintf(buf,sizeof buf,"%0*d",minDigits,clip(value,0,99999));
  int n=strlen(buf),w=(height*6+5)/10,stroke=high(2,height/(typ==1?5:7)),gap=high(2,height/10);
  if(typ==2){
   int z=high(1,low(height/7,119/(6*n)));
   centered(x,y+(height-z*7)/2,buf,c,z,high(1,z-1));return;
  }
  int origin=x-(n*(w+gap)-gap)/2-(typ==3?height/12:0);
  for(int i=0;i<n;i++){
   static const uint8_t seg[]={63,6,91,79,102,109,125,7,127,111};
   int flags=seg[buf[i]-'0'],xx=origin+i*(w+gap);
   for(int a=0;a<7;a++){
    if(!(flags&(1<<a)))continue;
    int middle=(height-stroke)/2;
    bool horizontal=a==0||a==3||a==6;
    int r1=horizontal?(a==0?0:a==6?middle:height-stroke):(a==1||a==5?1:height/2+1);
    int h=horizontal?stroke:height/2-2;
    int c1=horizontal?(typ==1?0:1):(a==1||a==2?w-stroke:0);
    int width=horizontal?w-2*c1:stroke;
    for(int row=0;row<h;row++){
     int cutout=typ==1?0:horizontal?abs(2*row+1-h)/2:row==0||row==h-1?1:0;
     int slant=typ==3?(height-r1-row)/6:0;
     span(xx+c1+slant+cutout,y+r1+row,width-cutout*2,c);
    }
   }
  }
 }
 void ribbon(int x,int y,int width,int h,float rate,RGB color,int blocks=1){
  int w=nearint(width*unit(rate));
  box(x,y,width,h,quiet);box(x,y,w,h,color);
  if(blocks>1)for(int j=1;j<blocks;j++)box(x+j*width/blocks,y,1,h,bg);
 }
 void arctick(int x,int y,float a,int start,int end,RGB c){
  float sn=sinf(a),cs=cosf(a);
  line(nearint(x+cs*start),nearint(y+sn*start),nearint(x+cs*end),nearint(y+sn*end),c);
 }
 void arc(int x,int y,int r,int width,float a,float b,RGB c){
  if(b<=a)return;
  int n=high(1,int(r*(b-a)*1.4f));
  for(int j=0;j<=n;j++)arctick(x,y,a+(b-a)*j/n,r-width+1,r,c);
 }
 void pointer(int x,int y,float a,int radius,bool thick=true){
  float sn=sinf(a),cs=cosf(a);
  int bx=nearint(x-(thick?9:4)*cs),by=nearint(y-(thick?9:4)*sn);
  int xx=nearint(x+cs*radius),yy=nearint(y+sn*radius);
  int h=thick?2:1;
  for(int i=-h;i<=h;i++)line(nearint(bx-sn*i),nearint(by+cs*i),xx,yy,i==0?tint(needle,white,105):needle);
  disc(x,y,h+3,lowlight);disc(x,y,h+2,0x0b1014);disc(x,y,h,needle);
 }
 void gearBadge(int x,int y,int h,bool solid){
  int w=h+6;
  if(solid){box(x-w/2,y,w,h,accent);box(x-w/2,y,3,3,bg);box(x+w/2-3,y+h-3,3,3,bg);}
  else{box(x-w/2,y,w,h,bg);frame(x-w/2,y,w,h,lowlight);}
  int scale=h>25?3:2;
  if(d.gear>=10)scale--;
  centered(x,y+(h-7*scale)/2,gearText,solid?bg:accent,scale);
 }
 void primary(int y,bool readsRPM=false,bool flipped=false){
  int gx=flipped?23:110,sx=flipped?87:47;
  box(4,y,127,39,plate);
  if(edition>=2){
   for(int i=0;i<4;i++){span(4,y+i,5-i,bg);span(126+i,y+38-i,5-i,bg);}
   span(12,y,111,lowlight);
  }
  if(readsRPM){number(sx,y+3,rev,24,fg,1);centered(sx,y+30,"RPM",accent);}
  else{number(sx,y+2,sp,27,fg,edition==3?3:1);centered(sx,y+30,unitName(),dim);}
  gearBadge(gx,y+2,26,edition!=0);centered(gx,y+30,o.s[BOX]?"MAN":"AUTO",dim);
 }
 void title(){
  const auto&c=d.spec();
  int w=length(c.brand)*6;
  if(edition==1||edition==3){
   mid(3,c.name,fg);mid(14,c.brand,accent,1,2);
  }else{
   mid(3,c.brand,accent,1,2);mid(14,c.name,fg);
  }
  if(w<55){span(20,6,14,lowlight);span(101,6,14,lowlight);}
  for(int dir:{-1,1}){
   bool isOn=(indicator&(dir<0?1:2))&&lit();
   RGB col=isOn?0x46f676:quiet;
   int x=67+dir*56;box(x-5,6,11,3,col);
   for(int r=-4;r<=4;r++)span(dir<0?x-8+abs(r):x+3,7+r,6-abs(r),col);
  }
  for(int j=0;j<13;j++){
   float q=d.rpm/d.spec().limit;
   float t=(j+1)/13.f;
   bool enabled=o.s[LEDS]&&(o.s[LEDS]==1?q>.55f+.40f*t:q>=t*.96f);
   RGB col=enabled?(j>9?hot:j>6?0xffbf22:0x38e580):quiet;
   if(d.cut||d.rpm>=d.spec().limit*.965f)if(o.s[LEDS])col=(clock/6)%2?hot:fg;
   if(!o.s[LEDS])span(5+10*j,26,6,lowlight);
   else box(4+10*j,24,7,4,col);
  }
 }
 // Circular instrument with configurable sweep, ticks, bezel and sub-dial.
 void dial(int y,int kind){
  int cx=67,cy=y+59;bool velocity=kind==1||kind==10;
  bool steel=kind==10||kind==0,cutGlass=kind==4;
  float a=kind==6?2.16f:kind==4?2.51f:kind==16?2.40f:2.38f;
  a+=.042f*edition;
  float delta=9.424778f-2*a;
  float v=velocity?speedRatio:progress;
  int divisions=velocity?scaleMax/40:d.spec().limit/1000+1;
  if(cutGlass){
   for(int i=-57;i<=57;i++){
    int half=low(62,95-abs(i));
    span(cx-half,cy+i,2*half+1,abs(i)>54?accent:lowlight);
    if(abs(i)<55)span(cx-half+2,cy+i,2*half-3,plate);
   }
  }else{
   disc(cx,cy,59,steel?dim:lowlight);disc(cx,cy,58,quiet);
   if(steel){
    arc(cx,cy,58,2,3.8f,5.55f,fg);arc(cx,cy,58,2,.81f,2.14f,dim);
    disc(cx,cy,56,bg);
   }
   disc(cx,cy,55,plate);disc(cx,cy,45,bg);
  }
  if(kind==6||kind==1||kind==16){
   arc(cx,cy,56,4,a,a+delta,quiet);
   arc(cx,cy,56,4,a,a+delta*v,accent);
  }else arc(cx,cy,54,1,a,a+delta,accent);
  if(!velocity)arc(cx,cy,55,6,a+delta*redAt,a+delta,hot);
  int minor=velocity?8:5;
  for(int i=0;i<=divisions*minor;i++){
   float t=float(i)/(divisions*minor),an=a+t*delta;
   bool major=i%minor==0;
   RGB color=!velocity&&t>=redAt?hot:major?fg:dim;
   arctick(cx,cy,an,major?44:49,52,color);
   if(major){
    if(edition!=0)arctick(cx,cy,an+.019f,44,52,color);
    if(velocity&&divisions>=8&&(i/minor)%2&&i!=divisions*minor)continue;
    char str[16];snprintf(str,sizeof str,"%d",i/minor*(velocity?40:1));
    int r=velocity?36:37;
    centered(nearint(cx+r*cosf(an)),nearint(cy+r*sinf(an))-3,str,color);
   }
  }
  if(kind==16||kind==10){
   arc(cx,cy,25,3,a,a+delta,quiet);
   arc(cx,cy,25,3,a,a+delta*(velocity?progress:speedRatio),accent);
  }
  if(kind==6||kind==4){
   centered(cx,cy-18,motifs[d.spec().motor],accent);centered(cx,cy+13,"X1000",dim);
  }else{
   centered(cx,cy-15,velocity?unitName():"X1000",accent);
   centered(cx,cy+10,velocity?"SPEED":"RPM",dim);
  }
  pointer(cx,cy,a+delta*v,49);
  if(velocity){number(cx,cy+29,sp,16,fg);centered(cx,cy+46,unitName(),accent);}
  else if(kind==6||kind==4){
   number(cx,cy+28,rev,14,fg,1,1);centered(cx,cy+44,"RPM",accent);
   span(cx-12,cy+53,25,lowlight);
  }else{
   number(cx,cy+30,rev,14,fg,1,kind==0?2:0);centered(cx,cy+46,"RPM",accent);
  }
 }
 void smallDial(int x,int y,bool velocity,int rad=29){
  float v=velocity?speedRatio:progress;
  disc(x,y,rad,lowlight);disc(x,y,rad-1,plate);disc(x,y,rad-5,bg);
  arc(x,y,rad-2,2,2.36f,7.06f,quiet);
  arc(x,y,rad-2,2,2.36f,2.36f+v*4.7f,accent);
  if(!velocity)arc(x,y,rad-2,3,2.36f+redAt*4.7f,7.06f,hot);
  for(int i=0;i<=24;i++)arctick(x,y,2.36f+4.70f*i/24,rad-(i%3?5:8),rad-3,i%3?dim:fg);
  pointer(x,y,2.36f+v*4.7f,rad-4,false);
  char valueText[12];snprintf(valueText,sizeof valueText,"%d",velocity?sp:rev);
  centered(x,y+9,valueText,fg);centered(x,y+rad+3,velocity?unitName():"RPM",dim);
 }

 void speedRead(int x,int y,int h){
  number(x,y,sp,h,fg,edition==3?3:1);
  centered(x,y+h+3,unitName(),dim);
 }
 void rpmRead(int x,int y,int h){
  number(x,y,rev,h,rev>d.spec().limit*.94f?hot:accent,1,1);
  centered(x,y+h+3,"RPM",dim);
 }
 void stack(int y){
  int type=style;
  bool flip=edition>=2;
  if(type==2||type==14){
   int offset=type==14?49:3;
   smallDial(34,y+offset+29,flip);smallDial(100,y+offset+29,!flip);
   int top=y+(type==14?2:78);
   box(5,top,125,39,plate);
   centered(67,top+4,"POWER    TORQUE",dim);
   char unit[40];snprintf(unit,sizeof unit,"%d PS    %d NM",nearint(d.power),nearint(d.torque));
   centered(67,top+17,unit,fg);
   ribbon(9,top+29,54,5,d.power/d.spec().ps,accent,12);
   ribbon(72,top+29,54,5,d.torque/d.spec().nm,accent,12);
   return;
  }
  if(type==8){
   for(int i=0;i<2;++i){
    bool velocity=(i==0)==flip;
    int yy=y+2+60*i;
    float q=velocity?speedRatio:progress;
    box(3,yy,129,55,plate);
    arc(67,yy+71,69,4,3.83f,5.595f,lowlight);
    arc(67,yy+71,69,4,3.83f,3.83f+q*1.765f,accent);
    for(int j=0;j<=32;j++)arctick(67,yy+71,3.83f+j*.05516f,j%4?62:58,65,j%4?dim:fg);
    if(velocity)speedRead(67,yy+17,23);else rpmRead(67,yy+17,23);
    for(int j=0;j<7;j++){
     RGB z=q>j/7.f?accent:quiet;
     box(8,yy+45-j*5,9,3,z);box(118,yy+45-j*5,9,3,z);
    }
   }
   return;
  }
  if(type==5||type==13||type==17){
   int yy=y+64;
   if(type==13){
    for(int k=-60;k<=60;k++){
     int h=6+abs(k)*abs(k)/93;box(67+k,y+44-h,1,h,plate);
    }
    for(int i=0;i<36;i++){
     int x=i*3+13,dy=(x-67)*(x-67)/89;
     RGB z=i/36.f>=redAt?hot:accent;
     box(x,y+36-dy,2,9,i<progress*36?z:lowlight);
    }
    rpmRead(67,y+5,18);speedRead(67,y+55,43);
   }else{
    int rad=58;
    disc(67,yy,rad,plate);disc(67,yy,rad-5,bg);
    arc(67,yy,rad,5,2.77f,6.65f,lowlight);
    arc(67,yy,rad,5,2.77f,2.77f+progress*3.88f,accent);
    for(int j=0;j<=48;j++){
     float an=2.77f+j*.08083333f;
     arctick(67,yy,an,rad-(j%6?9:13),rad-6,j/48.f>=redAt?hot:j%6?dim:fg);
    }
    if(type==5){
     rpmRead(67,y+26,15);speedRead(67,y+55,32);
     for(int j=0;j<5;j++)span(57+j,y+103+j,21-2*j,accent);
    }else{
     speedRead(67,y+31,34);rpmRead(67,y+81,16);
     for(int j=0;j<4;j++)span(10,y+98+4*j,7+2*j,accent);
     for(int j=0;j<4;j++)span(118-2*j,y+98+4*j,7+2*j,accent);
    }
   }
   return;
  }
  if(type==9||type==11){
   for(int z=0;z<2;z++){
    int x=z?117:5;
    float q=(type==11||!z)?progress:speedRatio;
    for(int i=0;i<23;i++){
     int width=type==11?7+abs(i-11):13,xx=z?130-width:x;
     RGB col=i>=20&&(!z||type==11)?hot:accent;
     box(xx,y+113-i*5,width,3,q*23>i?col:quiet);
    }
   }
   if(type==9){
    speedRead(67,y+9,38);
    span(28,y+65,79,lowlight);rpmRead(67,y+76,23);
   }else{
    rpmRead(67,y+11,21);speedRead(67,y+57,37);
    for(int k=0;k<4;k++){
     line(35,y+40+k*2,44,y+47+k*2,accent);line(99,y+40+k*2,90,y+47+k*2,accent);
    }
   }
   return;
  }
  if(type==3||type==12){
   int orientation=type==3?1:-1;
   for(int j=0;j<40;j++){
    int x=orientation==1?7+j*3:126-j*3;
    int h=6+low(23,j*2);
    RGB q=(j>=int(redAt*40)?hot:accent);
    box(x,y+36-h,2,h,j<progress*40?q:quiet);
    if(j%5==0)span(x,y+38,2,q);
   }
   span(6,y+42,122,lowlight);
   speedRead(67,y+49,32);
   label(-1,y+102,accent,"%d RPM",rev);
   return;
  }
  if(type==7||type==15){
   int yy=y+2;
   for(int i=0;i<5;i++){
    box(5,yy+i*5,125,3,quiet);
    for(int j=0;j<25;j++)if(j<progress*25)box(5+j*5,yy+i*5,4,3,j>=22?hot:j>=18?gold:accent);
   }
   if(type==7){
    speedRead(67,y+34,39);box(5,y+93,125,22,plate);
    label(-1,y+101,accent,"RPM   %04d",rev);
   }else{
    for(int i=0;i<5;i++){
     line(8+i*6,y+36,4+i*6,y+43,accent);line(126-i*6,y+36,130-i*6,y+43,accent);
    }
    rpmRead(67,y+33,17);speedRead(67,y+68,33);
   }
  }
 }
 void footer(){
  ribbon(5,193,60,3,d.throttle,mint,12);ribbon(70,193,60,3,d.brake,hot,12);
  auto flag=[&](int x,const char*t,RGB col,bool active){
   if(active)box(x-2,199,length(t)*6+3,11,col);
   text(x,201,t,active?bg:dim);
  };
  flag(6,"TC",gold,d.tc);flag(28,"ABS",gold,d.absLamp);flag(56,"P",hot,input.hand);
  flag(72,"L",blue,lampOn);flag(88,"OIL",hot,!d.ignition||d.oil>135);
  flag(115,"S",hot,mute||o.s[VOLUME]==0||audioError);
  if(toast>0){
   box(3,214,129,23,plate);mid(222,notice,accent);return;
  }
  if(!d.ignition){mid(216,"МОТОР ВЫКЛ",hot);mid(229,"SPACE  ЗАПУСК",fg);return;}
  if(saveError||audioError){mid(218,saveError?"ОШИБКА ЗАПИСИ":"ОШИБКА ЗВУКА",hot);return;}
  int v=o.s[INFO];int p=5,q=131;
  auto stat=[&](const char*l,const char*r){text(p,215,l,dim);right(q,215,r,dim);};
  if(v==0){
   stat("POWER",d.spec().turbo()?"BOOST":"OIL TEMP");
   label(5,228,fg,"%d PS",nearint(d.power));
   if(d.spec().turbo()){int t=nearint(d.boost*high(6,low(25,d.spec().nm/d.spec().dl-5)));label(-2,228,accent,"%d.%d BAR",t/10,t%10);}
   else label(-2,228,accent,"%d C",nearint(d.oil));
  }else if(v==1){
   stat("0-100 KM/H","402 M");
   int a=d.lap.zero?d.lap.zero:d.lap.ticks,b=d.lap.quarter?d.lap.quarter:d.lap.ticks;
   label(5,228,fg,"%d.%02d S",a/100,a%100);label(-2,228,accent,"%d.%02d S",b/100,b%100);
  }else if(v==2){
   stat("WATER","BRAKES");
   label(5,228,fg,"%d C",nearint(d.coolant));label(-2,228,d.discs>490?hot:accent,"%d C",nearint(d.discs));
  }else if(v==3){
   stat("TRIP","FUEL");int m=nearint(d.distance/10);
   label(5,228,fg,"%d.%02d KM",m/100,m%100);label(-2,228,d.fuel<.1f?hot:accent,"%d%%",nearint(d.fuel*100));
  }else{
   stat("TORQUE","ACCEL");int g=nearint(fabsf(d.acc)*100/9.81f);
   label(5,228,fg,"%d NM",nearint(d.torque));label(-2,228,accent,"%s%d.%02d G",d.acc<0?"-":"",g/100,g%100);
  }
 }
 void pilots(int y){
  box(4,y,127,39,plate);
  int x=edition==2?25:edition==3?110:67;
  int l=x<50?69:24,r=x>85?67:110;
  gearBadge(x,y+2,26,true);centered(x,y+30,o.s[BOX]?"MAN":"AUTO",dim);
  centered(l,y+6,"OIL",dim);centered(r,y+6,"FUEL",dim);
  char str[16];snprintf(str,sizeof str,"%d C",nearint(d.oil));centered(l,y+18,str,fg);
  snprintf(str,sizeof str,"%d%%",nearint(100*d.fuel));centered(r,y+18,str,fg);
  ribbon(l-16,y+29,32,3,d.oil/140,accent,8);ribbon(r-16,y+29,32,3,d.fuel,accent,8);
 }
 void cluster(){
  box(0,0,W,H,bg);title();
  int y=edition%2?72:30,other=edition%2?30:151;
  bool velocity=style==1||style==10;
  if(style==0||style==4||style==6||style==16||velocity)dial(y,style);
  else stack(y);
  if(style==0||style==4||style==6||style==16||velocity)primary(other,velocity,edition>=2);else pilots(other);
  footer();
 }
};
}
