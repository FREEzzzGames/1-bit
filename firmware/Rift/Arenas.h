#pragma once
#include "Base.h"
namespace rift {
constexpr Ink sunlight[]={rgb(249,97,26),rgb(102,179,248),rgb(252,143,80),rgb(218,74,222),rgb(29,198,181),rgb(255,199,92)};
inline void sky(Screen& b,int y,int h,Ink from,Ink to){
    for(int j=0;j<h;j++)b.box(0,y+j,W,1,mix(from,to,j*32/h));
}
inline void hills(Screen& b,int base,int height,Ink tone,int shift,int seed){
    Rng q;q.state=seed;
    int x=-35+shift,v=q.pick(height);
    while(x<W){
        int w=11+q.pick(15),u=q.pick(height);
        for(int i=0;i<w;i++){
            int y=base+(v*(w-i)+u*i)/w+q.pick(3);
            b.box(x+i,y,1,107-y,tone);
        }
        v=u;x+=w;
    }
}
inline void arena(Screen& b,int stage,int t,int view=0){
    t%=50400;
    Ink sun=sunlight[stage],slab=mix(ink,sun,6),edge=mix(ink,sun,14);
    Rng q;q.state=2247927;
    int e=120+view;
    if(stage==0){
        sky(b,0,105,rgb(26,6,25),rgb(232,58,16));
        for(int x=-18+view;x<250;x+=33){
            int h=q.pick(28)+14;
            b.box(x,h,13,71,rgb(76,19,25));b.box(x-2,h,17,3,slab);
            for(int j=h+5;j<96;j+=11)b.box(x+3,j,6,2,sun);
        }
        b.box(e-36,4,73,95,rgb(54,16,24));b.box(e-42,18,85,6,ink);
        for(int i=0;i<50;i+=5)b.line(e-31+i,28,e-22+i,39,slab);
        for(int r=32;r>18;r-=3)b.disc(e,67,r,r==20?sun:r==23?dim(red,22):r==26?black:edge);
        b.box(e-20,67,41,31,sun);
        for(int x=-14;x<=14;x+=3){
            int len=32+ir(sinf((t+x*9)*.16f)*8);b.box(e+x,99-len,3,len,x%2?gold:amber);
        }
        for(int x=-18;x<=18;x+=9)b.box(e+x,45,3,44,slab);
        for(int d:{-1,1}){
            b.box(e+d*67-18,0,36,101,ink);
            b.box(e+d*67-15,0,30,101,slab);
            for(int j=0;j<90;j+=13){
                b.box(e+d*67-17,j,34,4,black);
                b.box(e+d*67-17,j+4,34,1,edge);b.dot(e+d*67+11,j+1,sun);
            }
            for(int i=0;i<15;i++){
                int x=e+d*30+d*i*4;
                b.rect(x,16+i*3,6,5,black);
                b.box(x,16+i*3,4,1,edge);
            }
            b.box(120+d*105-9,0,18,101,black);
        }
        for(int i=0;i<42;i++){
            int y=101-(t/2+q.pick(90))%90;
            b.box(q.pick(240)+(y%3),y,1,q.pick(3)+1,i%3?amber:cream);
        }
    }else if(stage==1){
        bool flash=t%278<6||((t+9)%278<4);
        sky(b,0,105,flash?ice:rgb(8,12,34),flash?blue:rgb(66,131,176));
        b.disc(e+17,42,19,dim(ice,25));b.disc(e+23,37,18,rgb(44,76,122));
        for(int i=0;i<27;i++){
            int x=(q.pick(355)+t/4)%355-53,y=q.pick(39)+13;
            b.box(x-26,y,53,3,dim(sun,9));b.box(x-16,y-2,24,2,slab);
        }
        if(flash)for(int j=11;j<80;j+=12){
            int x=74+(j/12%2)*12;
            b.line(x,j,160-x,j+12,ice);b.line(x+1,j,161-x,j+12,opal);
        }
        hills(b,53,24,dim(sun,10),view,72394);
        for(int i=-3;i<=3;i++){
            int x=e+i*39,y=q.pick(31)+36;
            b.box(x-10,y,21,80,ink);b.box(x,y,10,80,slab);
            for(int j=0;j<=16;j++)b.box(x-j,y-16+j,2*j+1,1,black);
            b.line(x,y-20,x,y,black);b.box(x-11,y,24,1,edge);
            for(int j=-1;j<2;j++)b.box(x+6*j-1,y+4,2,6,i%2?amber:edge);
        }
        for(int i=0;i<36;i++){int x=q.pick(240),y=(t*3+q.pick(104))%104;b.line(x,y,x-2,y+5,dim(sun,19));}
    }else if(stage==2||stage==5){
        bool dusk=stage==2;
        sky(b,0,88,dusk?rgb(39,13,59):rgb(18,9,38),dusk?rgb(255,107,52):rgb(151,86,67));
        int r=dusk?23:31;
        for(int i=0;i<43;i++)b.dot(q.pick(240),q.pick(60),dim(sun,q.pick(19)+6));
        for(int i=r+9;i>r;i-=3)b.disc(e,53,i,mix(sun,cherry,18+i-r));
        b.disc(e,53,r,dusk?cream:gold);
        if(dusk){
            for(int j=0;j<6;j++)b.box(e-24,58+j*4,51,1+j/2,mix(sun,scarlet,j*3));
            for(int j=0;j<9;j++){
                int x=(q.pick(240)+t/5)%272-15,y=25+q.pick(30);
                b.line(x-3,y,x,y+2,ink);b.line(x,y+2,x+4,y-1,ink);
            }
        }else{
            b.disc(e,53,r-2,ink);b.ring(e,53,r-4,slab);b.ring(e,53,r+4,gold);
            for(int i=0;i<12;i++){
                V a=polar(i*tau/12+t*.003f);V origin={float(e),53};
                b.seg(origin+a*34,origin+a*(i%3==0?47:38),cream);
            }
        }
        hills(b,49,32,dusk?rgb(133,44,61):rgb(94,60,84),view,10303);
        hills(b,64,32,dusk?rgb(75,26,50):rgb(56,34,63),view,127392);
        hills(b,78,18,slab,view,367012);
        for(int d:{-1,1})for(int n=0;n<3;n++){
            int x=e+d*(58+25*n),y=n==0?62:n==1?31:16;int w=7+n*5;
            b.box(x-w/2,y,w,106-y,ink);b.box(x-w/2,y,2,106-y,edge);
            if(dusk){
                b.box(x-w/2-3,y-4,w+6,5,black);b.box(x-w/2-2,y-2,w+5,1,edge);
                b.box(x+1,y+1,2,101-y,slab);b.box(x-3,y+1,1,101-y,slab);
                if(n==1){b.box(x-10,y,6,30,cherry);b.box(x-10,y+17,6,2,gold);}
            }else{
                for(int i=0;i<w/2;i++)b.box(x-i,y-w+2*i,1+2*i,2,ink);
                for(int j=0;j<4;j++)b.box(x-1,y+j*6,2,3,sun);
            }
        }
        if(!dusk)for(int j=0;j<20;j++){
            int x=q.pick(240),y=100-((t/3+q.pick(90))%90);
            b.box(x,y,3,4,slab);b.box(x,y+3,3,1,gold);
        }
    }else if(stage==3){
        sky(b,0,105,rgb(16,12,46),rgb(202,48,154));
        for(int i=0;i<42;i++)b.dot(q.pick(240),q.pick(60),lilac);
        b.disc(e+21,45,19,pink);
        for(int j=0;j<7;j++)b.box(e+2,42+3*j,40,1+j/3,dim(sun,16));
        for(int layer=0;layer<=1;layer++){
            for(int i=-1;i<13;i++){
                int x=i*(17+layer*6)+view*(layer+1)+q.pick(8);
                int y=31+q.pick(42)+layer*11,w=11+q.pick(14);
                b.box(x,y,w,104-y,layer?ink:rgb(59,29,77));b.box(x+3,y-7,1,9,slab);
                b.box(x,y,1,101-y,i%3?edge:dim(opal,16));
                for(int j=y+4;j<101;j+=5){
                    int r=q.pick(32);
                    for(int z=3;z<w-3;z+=4)if((r>>(z/4))&1)b.box(x+z,j,2,2,i%3?dim(sun,24):dim(opal,20));
                }
            }
        }
        for(int d:{-1,1}){
            int x=120+92*d;Ink c=d>0?pink:opal;
            b.box(x-12,9,24,90,black);b.rect(x-9,19,18,49,dim(c,21));b.rect(x-8,20,16,47,c);
            for(int i=0;i<3;i++){
                int y=25+14*i;b.line(x-4,y,x+4,y+4,c);b.line(x-4,y+8,x+4,y+4,c);b.box(x-2,y+3,1,7,c);
            }
            b.line(x,71,120,88,black);b.line(x,73,120,93,black);
        }
        for(int i=0;i<25;i++)b.box(q.pick(240),(t*4+q.pick(100))%101,1,4,dim(lilac,20));
    }else{
        sky(b,0,106,rgb(13,112,134),rgb(4,21,51));
        for(int i=0;i<21;i++){
            int x=q.pick(270);
            b.line(x,10,x-38,94,dim(sun,10+q.pick(7)));
        }
        for(int i=0;i<15;i++){
            int x=(q.pick(300)+t/4)%300-33,y=q.pick(47)+30;
            b.box(x,y,7,3,slab);b.box(x+1,y-1,4,1,slab);b.box(x-2,y-1,2,5,slab);b.dot(x+5,y,opal);
        }
        hills(b,74,20,ink,view,21923);
        for(int r=102;r>=91;r--)b.ring(e,77,r,r==102||r==91?edge:r%6?ink:slab);
        for(int d:{-1,1}){
            for(int n=0;n<3;n++){
                int x=e+(103+11*n)*d;b.box(x-5,0,11,101,ink);b.box(x,0,1,101,slab);
                for(int j=7;j<99;j+=19)b.box(x-2,j,5,2,edge);
            }
            int x=e+d*46;b.line(e+d*22,98,x,1,black);b.line(e+d*24,98,x+2,1,black);
        }
        for(int i=0;i<21;i++)b.ring(q.pick(226)+7,100-(q.pick(92)+t/2)%92,q.pick(3)+1,dim(mint,22));
    }
    b.box(0,98,W,8,ink);b.box(0,98,W,1,edge);
    for(int i=1;i<240;i+=18){b.box(i,101,10,2,slab);b.box(i,101,4,1,sun);}
    sky(b,106,29,edge,ink);
    for(int i=-6;i<=6;i++)b.line(120+20*i,106,120+38*i,133,ink);
    for(int y:{106,110,117,127}){b.box(0,y,240,1,slab);b.box(0,y+1,240,1,dim(sun,9));}
    for(int i=0;i<63;i++)b.box(q.pick(240),q.pick(18)+106,q.pick(6)+1,1,i%2?edge:slab);
}
} // namespace rift
