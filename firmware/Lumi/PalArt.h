#pragma once
#include <initializer_list>
#include "Scenery.h"
namespace lumi {
struct Studio:Canvas {
    struct Coat {Ink light,base,shade,rim,inner;};
    static Coat coat(int i){
        const Coat skins[]={
            {rgb(219,253,255),rgb(119,216,250),rgb(100,136,218),rgb(61,62,136),rgb(255,154,192)},
            {rgb(226,255,202),rgb(122,232,174),rgb(59,168,158),rgb(34,80,113),rgb(255,202,99)},
            {rgb(255,231,207),rgb(255,164,168),rgb(202,108,159),rgb(104,61,134),rgb(179,149,255)}};
        return skins[i];
    }
    void ear(int x,int y,int side,int n,Coat c,bool flat){
        static constexpr char ears[3][13][13]={
            {"        ### ","       #WW# ","      #WBB# ","    ##WBBB# ","   #WBBIIS# ","  #WBBIIIS# "," #WBBIIIS#  ","#WBBIIIRS#  ","#WBBIIRS#   ","#BBBSS##    ","#BBS##      ","#SS#        "," ##         "},
            {"  ####      "," #WWBB##    "," #WBBBBB#   "," #BBBBIIB#  ","  #BBIIIS#  ","  #BIIIIS#  ","  #BIIIS#   "," #BBIISS#   "," #BBSSS#    "," #BSS##     "," #SS#       ","  ##        ","            "},
            {"    #####   ","  ##WWWWB#  "," #WWBBBBBB# ","#WBBIIIIIB# ","#BBIIIIIIS# ","#BBIIIIIRS# ","#BBIIIISS#  ","#BBBSSSS#   ","#BBBB###    "," #SS#       ","  ##        ","            "}};
        for(int i=0;i<13;++i)for(int j=0;j<12;++j){
            char v=ears[n][i][j];if(!v||v==' ')continue;
            int u=x+side*(flat?(12-i)*2+4:j*2),w=y+(flat?j*2+10:i*2);
            if(side<0)--u;
            Ink col=v=='#'?navy:v=='B'?c.base:v=='S'?c.shade:v=='W'?c.light:v=='I'?c.inner:c.rim;
            box(u,w,2,2,col);
        }
    }
    // Doubled pixel rows preserve the stepped silhouette as the fur and expression move.
    void fur(int x,int y,const int* widths,int height,Coat c,bool head){
        for(int i=0;i<height;i++){
            int w=widths[i];box(x-2*w-2,y+2*i-2,4*w+6,6,navy);
        }
        for(int i=0;i<height;i++){
            int w=widths[i];
            for(int j=-w;j<=w;++j){
                int edge=w-abs(j);
                Ink p=c.base;
                if(edge==0||i>height-4)p=c.shade;
                if((edge==0&&i>height/2)||i==height-1)p=c.rim;
                if(i<2||(j<0&&edge==1&&i<height/2))p=c.light;
                if(i==2&&j<-3)p=c.light;
                if(head){
                    if(i>=height-8&&i<height-1&&abs(j)<=w-2){
                        int limit=(height-i==8?4:height-i==7?8:11);
                        if(abs(j)<=limit)p=(i==height-2)?mix(c.light,c.shade,6):c.light;
                    }
                    if(i==height-10&&edge==1)p=c.light;
                }else if(i>2&&i<height-1&&abs(j)<w-3)p=c.light;
                box(x+j*2,y+2*i,2,2,p);
            }
        }
    }
    void eye(int x,int y,int side,int dx,int dy,Ink color,int state){
        if(state==1||state==2){
            int d=state==1?1:-1;
            box(x-5,y,2,3,navy);box(x+3,y,2,3,navy);
            box(x-4,y+d*2,8,2,navy);
            if(state==1)box(x-2,y+3,4,1,navy);
            return;
        }
        round(x-5,y-6,10,14,navy);
        box(x-3,y-7,6,1,navy);
        box(x-3,y+3,6,4,color);
        box(x-2,y+6,4,1,ice);
        round(x-4+dx,y-5+dy,8,9,rgb(9,12,38));
        box(x-3+dx,y-5+dy,4,4,ice);box(x+1+dx,y-1+dy,2,2,ice);
        if(state==3){
            for(int j=0;j<3;j++)box(x+(j-2)*side*2-1,y-9+j,4,2,navy);
            box(x+side*2,y+7,2,4,sky);dot(x+side*2,y+11,ice);
        }
    }
    void foodArt(int x,int y,int what,int t){
        if(what==0){
            for(int i=0;i<3;i++){
                int xx=x+(i==0?-5:i==1?5:0),yy=y+(i==2?4:-3);
                disc(xx,yy,7,navy);disc(xx,yy,5,rose);disc(xx-1,yy-1,4,rgb(251,77,122));box(xx-3,yy-3,2,2,ice);
            }
            line(x,y-8,x+4,y-15,pear);oval(x-3,y-11,4,2,pear);
        }else if(what==1){
            for(int i=0;i<3;++i)for(int j=0;j<6;j++)dot(x-6+6*i+int(2*sinf(.6f*j+t*.1f)),y-6-j,snow);
            oval(x,y+3,12,8,navy);oval(x,y+2,11,7,sky);
            oval(x,y,13,5,snow);oval(x,y,10,3,honey);box(x+2,y-2,4,2,pear);
        }else{
            round(x-11,y-6,22,17,ink);box(x-9,y,18,8,honey);
            box(x-9,y+3,18,2,rose);round(x-10,y-5,20,6,snow);disc(x,y-9,4,rose);dot(x-1,y-11,ice);
        }
    }
    void crown(int x,int y,int gear,uint32_t t){
        if(gear==1){
            x-=13;y+=1;
            for(int s:{-1,1}){
                disc(x+s*7,y,7,ink);disc(x+s*7,y,5,rose);
                box(x+s*7-1,y-3,3,2,snow);
                line(x+s*2,y+2,x+s*5,y+9,rose);
            }
            diamond(x,y,5,ink);diamond(x,y,3,honey);
        }else if(gear==2){
            int a=int(3*sinf(t*.08f));x+=2;
            line(x,y+1,x+a,y-12,ink);line(x+1,y+1,x+a+1,y-12,pear);
            oval(x+a-5,y-11,6,4,ink);oval(x+a-5,y-11,5,3,pear);
            oval(x+a+5,y-14,6,4,ink);oval(x+a+5,y-14,5,3,pear);dot(x+a+4,y-15,ice);
        }else if(gear==3){
            for(int i=0;i<=24;i++){
                int xx=x-26+i*52/24,yy=y+13-ir(18*sinf(i*tau/48));
                disc(xx,yy,3,navy);disc(xx,yy,1,lilac);
            }
            for(int s:{-1,1}){
                int xx=x+s*27;round(xx-6,y+12,13,22,navy);round(xx-4,y+14,9,18,lilac);
                box(xx-2,y+18,5,10,ink);box(xx,y+19,1,8,sky);
            }
        }else if(gear==4){
            for(int j=-12;j<=12;j++){
                int h=6+abs(abs(j)-6);
                box(x+j,y-h,1,h+3,navy);box(x+j,y-h+2,1,h-2,honey);
            }
            box(x-11,y-2,23,2,rgb(251,144,74));diamond(x,y-4,3,rose);
            for(int j=-1;j<2;j++)sparkle(x+j*12,y-11,snow,2);
        }
    }
    void pal(const Game& g,int gear,int ground=158){
        const Pal& p=g.pet();int slot=g.save.active;Coat c=coat(slot);
        int t=int(g.tickCount%60000);float f=t/60.f;
        bool sleep=p.sleeping;
        bool happy=g.mood==Squish||g.mood==Song||g.mood==Awake||g.mood==Levelup;
        bool eating=g.mood==Chew;
        bool ill=p.health<42||p.joy<25||p.food<18||p.energy<12;
        bool adult=p.stage>=3,teen=p.stage>=2;
        int rise=(!sleep&&happy)?ir(9*fabsf(sinf(f*9))):0;
        int x=65+int(4*g.look)+int(2*sinf(f*1.6f));
        int feet=ground-rise;
        int body=feet-(sleep?13:teen?26:21);
        int bob=int(2*sinf(f*(sleep?1.7f:3.2f)));
        int h=body-(sleep?18:teen?28:31)+bob;
        if(eating)h+=int(3*sinf(f*14));
        int cx=x+int(3*g.look);
        int eyeY=h+20;
        oval(67,ground+1,28,4,dim(navy,24));
        // A luminous, jointed tail. Adult visitors gain a distinct silhouette.
        for(int k=0;k<2;k++){
            for(int i=0;i<=23;i++){
                float u=i/23.f;
                int xx=x+10+ir(31*sinf(u*1.87f));
                int yy=feet-3-int(22*u*u+7*u*sinf(f*3+u));
                int r=3+int(4*u);
                if(k==0)disc(xx,yy,r+2,navy);
                else disc(xx,yy,r,i>19?c.light:i>15?c.base:c.shade);
                if(k==1&&i==23)sparkle(xx,yy,adult?honey:ice,4);
            }
        }
        if(adult){
            for(int s:{-1,1}){
                int wy=body+9+int(3*sinf(f*5));
                if(p.kind==1){
                    for(int i=0;i<3;i++){
                        V a={float(x+s*17),float(wy+6)},b={float(x+s*(40-i*4)),float(wy-18+i*11)};
                        tube(a,b,5,navy);tube(a,b,3,i==1?c.base:snow);seg(a,b,c.light);
                    }
                }else if(p.kind==0){
                    for(int i=0;i<4;i++){
                        int xx=x+s*(27+i*5),yy=wy-8+i*7;
                        diamond(xx,yy,6-i,c.rim);diamond(xx,yy,4-i,honey);dot(xx,yy,ice);
                    }
                }else{
                    for(int i=0;i<4;i++){
                        V a={float(x+s*17),float(wy+4)},b={float(x+s*(34-i*2)),float(wy-14+i*9)};
                        tube(a,b,5,navy);tube(a,b,3,i%2?pear:c.inner);
                    }
                }
            }
        }
        for(int s:{-1,1}){
            int xx=x+s*11;oval(xx,feet-2,9,6,navy);oval(xx,feet-3,7,4,c.shade);
            box(xx-4,feet-5,8,3,c.light);
        }
        static const int torso[]={4,6,7,8,9,10,10,10,10,10,9,8,7,5};
        static const int small[]={4,6,7,8,9,10,10,9,8,7,5};
        fur(x,body-3,teen?torso:small,teen?14:11,c,false);
        if(gear==5){
            round(x-19,body+3,39,9,navy);round(x-17,body+4,35,6,red);
            box(x+7,body+8,7,12,red);box(x+7,body+16,7,2,honey);
        }else{diamond(x,body+12,6,c.rim);diamond(x,body+12,4,honey);sparkle(x,body+12,ice,2);}
        for(int s:{-1,1}){
            int wobble=sin(f*3+s)>0?1:-1;
            ear(cx+s*10,h-14+wobble-(teen?3:0),s,slot,c,sleep||ill);
        }
        if(teen){
            for(int s:{-1,1}){
                int u=cx+s*22;
                diamond(u,h-7,6,ink);diamond(u,h-7,4,honey);box(u-1,h-9,2,3,snow);
            }
        }
        static const int face[]={5,8,10,11,12,12,13,13,13,14,14,14,14,13,13,12,11,9,7};
        fur(cx,h,face,19,c,true);
        // Forehead blaze and cheeks.
        diamond(cx,h+7,5,c.shade);diamond(cx,h+6,4,c.light);diamond(cx,h+6,2,snow);
        int blink=(t%204<7||t%467<6);
        for(int s:{-1,1}){
            int xx=cx+s*13;int state=sleep||blink?1:happy||g.mood==Bath?2:ill?3:0;
            eye(xx,eyeY,s,int(g.look*1.65f),int(g.lookY*1.5f),slot==1?pear:slot==0?sky:honey,state);
            box(cx+s*20-4,eyeY+6,9,3,rose);
            box(cx+s*20-2,eyeY+6,1,2,snow);box(cx+s*20+1,eyeY+6,1,2,snow);
        }
        int my=eyeY+6;
        if(sleep||ill){
            box(cx-3,my+1,7,2,ink);if(!sleep){box(cx-4,my+3,2,2,ink);box(cx+3,my+3,2,2,ink);}
        }else if(happy||(eating&&sinf(f*15)>0)){
            round(cx-5,my-1,11,8,ink);round(cx-3,my+3,7,3,rose);
        }else{
            box(cx-5,my-1,2,3,ink);box(cx-4,my+1,4,2,ink);box(cx-1,my-1,3,3,ink);
            box(cx+1,my+1,4,2,ink);box(cx+4,my-1,2,3,ink);
        }
        if(gear==5&&!sleep){
            round(x-16,h+38,33,6,navy);round(x-15,h+38,31,4,red);
            box(x+7,h+38,6,10,red);box(x+7,h+45,6,2,honey);
            diamond(x+8,h+39,3,honey);
        }
        crown(cx,h,gear,g.tickCount);
        for(int s:{-1,1}){
            int u=x+s*(eating?12:19),v=body+12-(happy?11:0)-(eating?5:0);
            if(s==1&&happy)v+=int(4*sinf(f*12));
            oval(u,v,6,7,navy);oval(u,v,4,5,c.base);box(u-2,v-4,4,2,c.light);
        }
        if(p.clean<32){
            for(int i=0;i<4;i++){
                int u=cx+(i%2?34:-34)+int(5*cosf(f*6+i)),v=h+9+i*6+int(4*sinf(f*6+i));
                box(u-2,v,5,3,ink);dot(u-2,v-1,snow);dot(u+2,v-1,snow);
            }
        }
        if(sleep){
            oval(x,feet+2,27,6,c.rim);box(x-20,feet,40,4,c.shade);
            for(int i=0;i<3;i++)text(x+24+i*8,h+3-i*10+int(2*sinf(f*3+i)),"Z",snow);
        }else if(eating){
            foodArt(cx,body+7+int(4*cosf(f*14)),g.foodType,t);
        }else if(g.mood==Bath){
            round(x-30,feet-8,61,15,ink);round(x-28,feet-7,57,12,sky);
            for(int i=0;i<13;i++){
                int u=x-28+i*5,v=feet-9-int(3*sinf(f*4+i));
                disc(u,v,4,snow);
                int by=feet-9-(t/2+13*i)%44;ring(u,by,3+i%3,sky);dot(u-2,by-1,ice);
            }
        }else if(g.mood==Heal){
            icon(5,cx+33,h+2,2,pear);sparkle(cx-35,h+14,snow);
        }else if(happy){
            for(int i=0;i<4;i++){
                int u=cx+(i%2?-1:1)*(30+i*3),v=h+10-((t+i*23)/2)%26;
                if(g.mood==Song){box(u,v-7,1,9,ice);box(u,v-7,4,2,ice);disc(u-2,v,2,ice);}
                else if(g.mood==Levelup)sparkle(u,v,honey,5);
                else heart(u,v,rose);
            }
        }
    }
    void miniPal(int x,int y,int slot,bool blink=false){
        auto c=coat(slot);
        for(int sign:{-1,1}){
            diamond(x+sign*7,y-8,5,navy);diamond(x+sign*7,y-8,3,c.base);
        }
        round(x-11,y-8,23,19,navy);round(x-9,y-7,19,15,c.base);
        box(x-6,y+2,13,5,c.light);box(x-7,y+8,5,2,c.shade);box(x+3,y+8,5,2,c.shade);
        for(int s:{-1,1}){
            box(x+s*5-1,y-3,3,blink?1:5,ink);if(!blink)dot(x+s*5-1,y-3,ice);
            box(x+s*7-1,y+2,3,1,rose);
        }
        box(x-1,y+3,3,1,ink);sparkle(x,y-5,ice,1);
    }
};
} // namespace lumi
