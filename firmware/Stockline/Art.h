#pragma once
#include "Race.h"

namespace stock {
constexpr Ink coal=rgb(9,12,19),steel=rgb(28,36,49),cloud=rgb(191,205,217),
              flame=rgb(255,60,30), azure=rgb(0,200,255), visor=rgb(12,21,34);
inline Ink contrast(Ink c){return (c>>11)*2+int((c>>5)&63)*3+(c&31)>139?coal:ice;}
inline void fmtTime(char* buf,size_t len,uint32_t ms){
    if(ms)snprintf(buf,len,"%u:%02u.%02u",unsigned(ms/60000),unsigned(ms/1000%60),unsigned(ms/10%100));
    else snprintf(buf,len,"-:--.--");
}
inline void checks(Screen& b,int x,int y,int w,int h,int r,Ink c,Ink bg=dark){
    for(int j=0;j<h;++j)for(int i=0;i<w;++i)b.box(x+i*r,y+j*r,r,r,(i+j)&1?bg:c);
}
inline void slant(Screen& b,int x,int y,int w,int h,Ink c){
    for(int i=0;i<h;i++)b.box(x+(h-i)/3,y+i,w,1,c);
}
inline void fastText(Screen& b,int x,int y,const char* s,Ink c,int z=2){
    while(*s){
        auto glyph=b.glyph(*s++);
        for(int i=0;i<5;i++)for(int j=0;j<7;j++)if(glyph[i]&(1<<j))
            for(int k=0;k<z;k++)b.box(x+i*z+(7*z-j*z-k)/4,y+j*z+k,z+1,1,c);
        x+=6*z;
    }
}
// Driver bust. Each unique paint scheme continues around the chin guard.
// Collar, shoulder panels, chest piping and sponsor patch follow the constructor.
inline void portrait(Screen& b,int x,int y,int id,int team){
    const auto& d=roster[id];const auto& t=teams[team];
    Ink col=t.body,edge=t.trim;
    for(int j=32;j<72;j++){
        int r=smaller(29,12+(j-32)*2);
        if(j>44)r=smaller(30,26+(j-44)/5);
        for(int i=-r;i<=r;++i){
            int a=abs(i),v=j-32;
            Ink c=col;
            if(a>r-2||a==18+(v<12?12-v:0))c=dim(col,12);
            else if(a>18)c=mix(col,edge,a>22&&a<26?28:10);
            else if(a==1||a==17||a==0)c=dim(col,16);
            else if((v-a/2>=9&&v-a/2<12)||(v-a/2==13))c=edge;
            else if(a<8&&v<9)c=visor;
            if(i< -2&&i> -14)c=mix(c,ice,4);
            if(i>10)c=dim(c,26);
            if(j>67)c=dim(c,32-(j-67)*5);
            b.dot(x+i,y+j,c);
        }
    }
    b.box(x-15,y+51,12,6,ice);b.box(x-13,y+52,4,4,hot);b.box(x-8,y+52,3,4,coal);
    b.box(x+5,y+51,10,6,coal);checks(b,x+6,y+52,4,2,2,ice);
    b.box(x-14,y+60,28,5,edge);
    for(int n=-12;n<10;n+=4)b.box(x+n,y+61,2,3,contrast(edge));
    // Moulded shell with five crown patterns and four distinct chin layouts.
    for(int j=0;j<41;j++){
        int r=j<18?ir(sqrtf(float(400-(19-j)*(19-j)))):j<27?20:j<=34?19-(j-27)/2:15-(j-34)*2;
        for(int i=-r;i<=r;++i){
            int a=abs(i),u=i+20;
            Ink c=d.helmet;
            bool line=false;
            switch(id%5){
                case 0:line=a<4||a==6;break;
                case 1:line=(u+j/2)%12<5;break;
                case 2:line=a>9-j/2&&a<15-j/2;break;
                case 3:line=((a/4+j/4)&1)&&a<13;break;
                case 4:line=(a+j)%15<7;break;
            }
            if(line)c=d.mark;
            if(j<14&&((a+j+id)%14==2))c=d.detail;
            if(j>=26){
                if(id/5==0&&a<j-27)c=d.mark;
                if(id/5==1&&j-a/3>27&&j-a/3<31)c=d.mark;
                if(id/5==2&&(a+j)%10<6)c=d.mark;
                if(id/5==3&&a>5&&a<11)c=d.mark;
                if(a>8&&j+a/2<38&&j+a/2>34)c=visor;
                if(j>=35&&j<=37&&a<=5)c=visor;
                if(j==33&&a<=2)c=d.detail;
            }
            if(j==11||j==12)c=d.detail;
            if(a>r-2||j>=39)c=dim(c,12);
            else if(i>10||j>35)c=dim(c,22);
            if(i< -6&&i> -10&&j>=5&&j<=10)c=mix(c,ice,13);
            if(j==13&&a<18)c=coal;
            if(j>=14&&j<28&&a<=19){
                c=coal;
                if(a<=17&&j<26-a/9&&j>14){
                    c=mix(visor,d.detail,26-(j-15)*2);
                    if(u+j/2<19&&u+j/2>11)c=mix(c,ice,14);
                    if(j==16||u+j/2==21)c=mix(c,ice,12);
                    if(j>=21)c=dim(c,19);
                }
                if(j==19&&a==18)c=cloud;
            }
            b.dot(x+i,y+j,c);
        }
    }
    b.line(x-12,y+4,x-9,y+3,ice);b.line(x-11,y+17,x-6,y+17,ice);
    b.box(x-7,y+7,15,4,coal);
    b.box(x-5,y+8,5,2,d.detail);b.box(x+1,y+8,4,2,ice);
    for(int z:{-1,1}){b.box(x+z*19-1,y+19,3,8,d.helmet);b.dot(x+z*19,y+21,ice);}
}
inline Ink paint(int t,int x,int y){
    auto &m=teams[t];
    int a=abs(x);
    switch(t){
        case 0:return (a<7&&a>1)?m.trim:(a==8?m.stripe:m.body);
        case 1:return a<4||a>14||((a+y/3)%16==5)?m.trim:m.body;
        case 2:return (x>8-y/2&&x> -7&&x<8)?m.trim:(a>12?m.stripe:m.body);
        case 3:return ((x>2&&x<7)||(x>8&&x<13))?m.trim:m.body;
        case 4:return (a>13&&a<16)?m.trim:(a==12?m.stripe:m.body);
        case 5:return (x< -6||x>4)?m.body:(x< -2?m.stripe:x<2?rgb(11,42,128):m.trim);
        case 6:return a>13||a==3?m.trim:(a==5?m.stripe:m.body);
        case 7:return (a>6&&a<10)||(a+y/2>20&&y<18)?m.trim:m.body;
        case 8:return a<4||a>14||(y<19&&a+2*y>27&&a+2*y<35)?m.trim:m.body;
        default:return a>13||(y>5&&y<8)||a==0?m.trim:m.body;
    }
}
// A high resolution cutout for the garage. Matching livery used on the track.
inline void showCar(Screen& b,int x,int y,int team,int id){
    auto& t=teams[team];
    for(int z:{-1,1})for(int dy:{10,54})b.box(x+18*z-2,y+dy,5,15,coal);
    int nose=(team%3)+1;
    for(int j=0;j<79;j++){
        int w=j<6?18-(6-j)*(nose+1)/3:j<25?19:j<49?17:19;
        if(j>74)w-=(j-74);
        b.box(x-w+3,y+j+3,2*w+1,1,dim(coal,15));
        for(int i=-w;i<=w;++i){
            int a=abs(i);Ink c=paint(team,i,j);
            if(a>=w-2)c=dim(c,19);
            if(a==w)c=coal;
            if(a==w-3&&i<0)c=mix(c,ice,15);
            if(a<w-3&&a>w-6&&j>7&&j<20)c=dim(c,26);
            if(j<2||j==75)c=coal;
            if(j>=3&&j<7&&a>8&&a<w-1)c=j==3?cloud:ice;
            if(j>=3&&j<=5&&a<=7)c=coal;
            if(j==15&&a<=6)c=visor;
            if(j==16&&a<=6)c=dim(visor,23);
            if(a>=12&&a<16&&j>25&&j<55&&j!=38)c=visor;
            if(a==15&&j>=28&&j<=53)c=rgb(52,83,98);
            if((j>=21+a/7&&j<33&&a<=14-(j-22)/4)||(j>47&&j<=59-a/6&&a<12+(j-47)/3)){
                c=rgb(21,36,52);
                if(((j+i+40)%18)<6)c=rgb(48,72,93);
                if(j==24||j==49)c=rgb(100,154,177);
                if(j==23||j==31||j==57)c=coal;
            }
            if(a<=10&&j>=33&&j<48)c=t.body;
            if(j>=69&&j<74&&a>9)c=j==71?rgb(255,129,75):rgb(164,6,11);
            if(j>=76)c=coal;
            b.dot(x+i,y+j,c);
        }
    }
    for(int z:{-1,1}){b.box(x+z*19-2,y+28,5,3,t.trim);b.box(x+z*12-1,y+10,3,2,visor);}
    b.box(x-19,y+72,39,4,coal);b.box(x-18,y+72,37,1,t.trim);
    b.box(x-14,y+77,6,1,gray);b.box(x+9,y+77,6,1,gray);
    b.number(x,y+37,roster[id].no,contrast(t.body),1,2);
    b.box(x-6,y+61,13,3,t.trim);
    for(int j=0;j<3;j++)b.box(x-4+3*j,y+62,2,1,contrast(t.trim));
    b.box(x-6,y+26,13,2,ice);
}
inline void tinyHelmet(Screen& b,int x,int y,int id){
    auto d=roster[id];b.disc(x,y,5,d.helmet);b.box(x-1,y-5,3,8,d.mark);
    b.box(x-4,y-1,9,3,coal);b.box(x-3,y-1,5,1,d.detail);b.box(x-3,y+3,7,2,d.mark);
}
inline void cupArt(Screen& b,int x,int y){
    for(int dir:{-1,1}){
        b.ring(x+dir*11,y+7,6,sun);b.ring(x+dir*11,y+7,5,gold);
    }
    b.box(x-3,y+14,7,9,gold);b.box(x-9,y+22,19,3,sun);b.box(x-12,y+25,25,4,steel);
    for(int j=0;j<17;j++){
        int w=12-(j*j/31);b.box(x-w,y+j,2*w+1,1,gold);
        b.box(x-w,y+j,w,1,sun);b.box(x-w+2,y+j,2,1,ice);b.box(x+w-2,y+j,3,1,rgb(218,103,23));
    }
    b.box(x-13,y,27,2,ice);b.number(x,y+5,1,coal);
}
inline V mapPos(const Track& tr,V p,int x,int y,int w,int h){
    float scale=fminf(w/tr.span.x,h/tr.span.y);
    return V{float(x),float(y)}+(p-tr.middle)*scale;
}
inline void mapTrack(Screen& b,const Track& tr,int x,int y,int w,int h,Ink c,bool large){
    V start=mapPos(tr,tr.at(0).c,x,y,w,h),a=start;
    for(int i=4;i<=samples;i+=4){
        V p=mapPos(tr,tr.at(i).c,x,y,w,h);
        if(large)b.tube(a,p,2,c);
        else b.seg(a,p,c);
        a=p;
    }
    if(large){checks(b,ir(start.x)-4,ir(start.y)-4,4,4,2,ice);b.text(ir(start.x)+7,ir(start.y)-3,">",sun);}
}
} // namespace stock
