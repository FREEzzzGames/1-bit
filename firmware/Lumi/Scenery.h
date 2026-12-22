#pragma once
#include "Game.h"

namespace lumi {
struct Canvas:Screen {
    static uint32_t hash(uint32_t n){
        n=(n^61u)^(n>>16);n+=n<<3;n^=n>>4;n*=0x27d4eb2du;return n^(n>>15);
    }
    void sparkle(int x,int y,Ink c,int r=3){
        box(x-r,y,r*2+1,1,c);box(x,y-r,1,2*r+1,c);
        if(r>=3)diamond(x,y,2,c);
        dot(x,y,ice);
    }
    void star(int x,int y,Ink c,int r=5){
        for(int i=-r;i<=r;i++){
            int h=r-abs(i);if(abs(i)>r/2)h=h/2;
            if(i<0)box(x-h,y+i,2*h+1,1,c);
            else if(i<r*3/4)box(x-h-1,y+i,2*h+3,1,c);
            else{dot(x-r/2,y+i,c);dot(x+r/2,y+i,c);}
        }
        box(x-r,y-1,r*2+1,2,c);
        box(x-1,y-2,2,2,ice);
    }
    void heart(int x,int y,Ink c,int z=1){
        const int rows[]={54,127,127,127,62,28,8};
        for(int r=0;r<7;r++)for(int k=0;k<7;++k)if((rows[r]>>k)&1)
            box(x+(k-3)*z,y+(r-3)*z,z,z,c);
        box(x-z*2,y-2*z,z,z,ice);
    }
    void coin(int x,int y){diamond(x,y,5,rgb(213,105,47));diamond(x,y-1,4,honey);box(x-1,y-3,2,4,ice);}
    void coinCount(int x,int y,int count,Ink c=snow){
        char txt[12];snprintf(txt,sizeof(txt),"%d",count);coin(x,y+4);text(x+8,y,txt,c);
    }
    void label(int y,const char* s,Ink c=honey){
        int w=length(s)*6+13;int x=67-w/2;
        round(x-1,y-1,w+2,17,navy);round(x,y,w,15,ink);
        center(y+4,s,c);
    }
    void bar(int x,int y,int w,int h,int value,Ink c){
        round(x,y,w,h,rgb(47,45,79));int fill=bound((w-2)*value/100,0,w-2);
        if(fill){box(x+1,y+1,fill,h-2,c);box(x+1,y+1,fill,1,mix(c,ice,12));}
    }
    void icon(int i,int x,int y,int z,Ink c){
        // 9 by 9 hand-drawn silhouettes, shared between toolbar and meters.
        static const uint16_t bits[][9]={
            {0x060,0x030,0x0ee,0x1ff,0x1ff,0x1ff,0x0fe,0x0ee,0x044},
            {0x000,0x0c6,0x1ef,0x1ff,0x1ff,0x0fe,0x07c,0x038,0x010},
            {0x000,0x0ee,0x1ff,0x1fb,0x151,0x1fb,0x1c7,0x183,0x000},
            {0x010,0x010,0x038,0x07c,0x0fe,0x0f6,0x0e6,0x0fe,0x07c},
            {0x038,0x01c,0x00e,0x007,0x007,0x007,0x10e,0x0fe,0x07c},
            {0x038,0x038,0x038,0x1ff,0x1ff,0x1ff,0x038,0x038,0x038},
            {0x010,0x111,0x1bb,0x1ff,0x1ff,0x0fe,0x0fe,0x000,0x0fe},
            {0x0ff,0x081,0x0bd,0x081,0x09d,0x081,0x0ff,0x081,0x0ff},
            {0x020,0x030,0x038,0x01c,0x0fe,0x038,0x01c,0x00c,0x004}};
        for(int r=0;r<9;++r)for(int j=0;j<9;++j)if(bits[i][r]&(1<<j)){
            Ink col=r>=6?dim(c,26):c;
            if(i==0&&r<2)col=pear;
            box(x+(j-4)*z,y+(r-4)*z,z,z,col);
        }
        if(i==0||i==1)box(x-2*z,y-z,z,z,ice);
        if(i==5)box(x-z,y-z,3*z,3*z,ice);
    }
    void skybox(int top,int bottom,int room,uint32_t time,uint32_t age,bool sleep){
        const Ink zenith[]={rgb(25,21,68),rgb(7,44,61),rgb(45,28,80)};
        const Ink horizon[]={rgb(179,113,196),rgb(93,200,176),rgb(255,147,111)};
        const Ink rim[]={rgb(255,160,156),rgb(236,232,159),rgb(255,209,127)};
        float phi=(age%1440)*tau/1440.f;
        int day=sleep?0:ir(12*(1-cosf(phi)));
        int span=bottom-top;
        Ink hi=mix(zenith[room],rgb(78,168,242),day),lo=mix(horizon[room],rgb(176,227,244),day/2);
        if(sleep){hi=rgb(12,13,44);lo=rgb(70,67,137);}
        for(int y=0;y<span;++y){
            int k=y*46/span;
            Ink c=k<=32?mix(hi,lo,k):mix(lo,sleep?lilac:rim[room],k-32);
            box(0,y+top,W,1,c);
        }
        for(int i=0;i<54;++i){
            auto a=hash(317+i);int x=a%135,y=top+3+(a>>9)%(span-6);
            int glow=(time/5+i*19)%48;glow=glow>24?48-glow:glow;
            Ink c=mix(hi,ice,bound(9+glow-day,1,31));
            if(i%11==0)sparkle(x,y,c,glow>17?2:1);else dot(x,y,c);
        }
        int mx=room==2?30:108,my=top+span/3;
        Ink sun=day>12?honey:rgb(255,238,201);
        for(int dy=-18;dy<=18;++dy)for(int dx=-18;dx<=18;++dx){
            int d2=dy*dy+dx*dx;
            if(d2>324||d2<100)continue;
            int k=offset(mx+dx,my+dy);
            pix[k]=mix(pix[k],sun,(324-d2)/16);
        }
        disc(mx,my,10,sun);
        if(day<13&&room!=2){
            disc(mx-4,my-4,9,mix(hi,lo,11));
            sparkle(mx-4,my-3,ice,2);
        }else for(int i=2;i<10;i+=3)box(mx-11,my+i,23,1,mix(hi,lo,12));
        for(int j=0;j<7;++j){
            int x=int((time/(j%2?7:13)+j*47)%192)-27,y=top+span*2/5+(j*13)%(span/4);
            Ink c=mix(hi,lo,16+j);
            box(x-12,y,27,2,c);box(x-7,y-2,14,2,c);box(x+16,y,6,1,c);
        }
    }
    void pine(int x,int y,int height,Ink c,Ink c2){
        box(x-1,y-height+6,3,height-6,c);
        for(int i=0;i<4;i++){
            int r=height*(4+i*2)/38;
            int by=y-height+i*height/6;
            for(int j=0;j<=height/3;j+=2){
                int dx=j*r*3/height;
                box(x-dx,by+j,2*dx+1,2,c);
                if(j%4==0)box(x-dx,by+j,dx/2+1,1,c2);
            }
        }
    }
    void garden(int room,uint32_t time,uint32_t age,bool asleep,float shift,int top=49){
        skybox(top,151,room,time,age,asleep);
        Ink farH[]={rgb(94,71,159),rgb(35,120,125),rgb(145,76,131)};
        Ink hill[]={rgb(52,47,114),rgb(21,83,99),rgb(91,49,111)};
        Ink grass[]={rgb(69,151,158),rgb(118,189,111),rgb(202,109,124)};
        Ink front[]={rgb(22,28,66),rgb(12,46,57),rgb(52,27,68)};
        Ink near=asleep?rgb(21,25,57):front[room];
        Ink c=asleep?rgb(53,50,100):farH[room],mid=asleep?rgb(34,37,77):hill[room];
        for(int layer=0;layer<2;layer++){
            for(int i=-2;i<16;++i){
                int x=i*10+int(shift*(layer+1));
                auto h=[&](int n){return 111+layer*11-int(hash(n+31*layer+24+room*23)%17);};
                int a=h(i),b=h(i+1);
                for(int j=0;j<10;j++){
                    int y=a+(b-a)*j/10;box(x+j,y,1,139-y,layer?mid:c);
                }
            }
        }
        if(room==2){
            for(int i=0;i<14;i++){
                auto a=hash(i+55);int x=i*11-6,y=78+a%48;
                box(x,y,10,140-y,mid);box(x,y,2,140-y,c);box(x+2,y-4,5,4,mid);
                if(i%3==0){box(x+4,y-12,1,9,mid);dot(x+4,y-12,rose);}
                for(int u=0;u<2;++u)for(int v=y+4;v<132;v+=5)
                    box(x+3+u*4,v,2,2,hash(i*57+u+v)%5?c:honey);
            }
        }else if(room==1){
            for(int i=0;i<10;i++)pine(i*15,137,19+hash(i+3)%35,mid,c);
        }else{
            for(int j=129;j<151;j++)box(0,j,W,1,mix(mid,c,(j-129)*8/7));
            for(int i=0;i<39;i++){
                int x=int((hash(i+18)%150+time/19)%150)-10;
                int y=130+hash(i)%18;
                box(x,y,hash(i+6)%12+1,1,mix(c,ice,i%3==0?11:3));
            }
        }
        for(int k=0;k<2;k++){
            int s=k?-1:1,base=k?134:0;
            pine(base+s*2,149,k?45:62,near,mid);pine(base+s*16,153,k?36:29,near,mid);
            for(int i=0;i<5;i++){
                int x=base+s*(i*7),y=149+int(hash(i*7+k)%5);
                disc(x,y,10,near);ring(x,y,9,mid);
            }
        }
        Ink lawn=asleep?dim(grass[room],15):grass[room];
        box(0,151,W,25,near);box(0,151,W,3,dim(lawn,23));
        for(int i=0;i<71;++i){
            auto a=hash(i+6);int x=a%135,y=151+(a>>18)%23;
            box(x,y,2+a%6,1,dim(lawn,10+i%10));
            if(i%2==0){
                int h=1+a%6;box(x,151-h,1,h+1,lawn);
                line(x,151,x+2,148,lawn);
            }
        }
        oval(67,158,46,6,dim(lawn,21));oval(67,158,39,4,dim(lawn,15));
        for(int k=0;k<2;k++)for(int j=0;j<4;j++){
            int x=k?130-j*7:5+j*7,y=162+hash(k*13+j)%11;
            line(x,y,x-3,y-6,lawn);line(x,y,x+2,y-4,lawn);
            if(j%2==0){
                disc(x-3,y-6,2,k?honey:rose);dot(x-3,y-6,ice);
            }
        }
        for(int i=0;i<13;i++){
            int x=ir(68+56*sinf(time*.008f+i*8.44f)),y=ir(117+29*cosf(i*19.12f+time*.014f));
            dot(x,y,honey);if((time/5+i)%8==0)sparkle(x,y,honey,2);
        }
    }
    void egg(int slot,int taps,int hatch,uint32_t t){
        int x=67+int(2*sinf(t*.054f)),y=121+int(3*cosf(t*.06f));
        if(hatch)x+=int(4*sinf(hatch*2.f));
        Ink c=accent[slot],edge=dim(c,16);
        oval(67,156,32,5,navy);
        for(int k=0;k<3;++k)ring(x,y,34+k*3,mix(navy,c,5+k*3));
        for(int i=-16;i<=15;i++){
            int w=ir(13*sqrtf(1-i*i/256.f)*(1+.013f*i));
            int py=y+2*i;
            box(x-2*w-2,py-2,w*4+6,6,navy);
        }
        for(int i=-16;i<=15;i++){
            int w=ir(13*sqrtf(1-i*i/256.f)*(1+.013f*i));
            for(int j=-w;j<=w;++j){
                int l=bound(16-i-abs(j+4),1,30);
                Ink p=mix(c,snow,l);
                if(i>10||j>w-2||j==-w)p=mix(edge,c,10);
                if(i<-2&&i>-10&&j>=-w+2&&j<=-w+3)p=ice;
                if(i>=2&&i<=6&&abs((j+14)%7-3)==i-2)p=ice;
                if(i==9&&j%4==0)p=snow;
                box(x+j*2,y+i*2,2,2,p);
            }
        }
        diamond(x,y-5,10,edge);diamond(x,y-5,8,navy);sparkle(x,y-5,honey,6);
        for(int k=0;k<taps;k++){
            int u=x+(k==0?-17:k==1?13:-6),v=y+(k==2?6:-24);
            for(int a=0;a<5;a++){
                int next=u+(a%2?6:-4);line(u,v,next,v+4,ink);line(u+1,v,next+1,v+4,ink);u=next;v+=4;
            }
        }
        for(int i=0;i<9;i++){
            float a=t*.025f+i*tau/9;float r=39+(hatch?(51-hatch)*.6f:0);
            sparkle(ir(x+cosf(a)*r),ir(y+sinf(a)*r*.83f),i%2?honey:ice,i%2?1:3);
        }
        if(hatch>0&&hatch<17){
            diamond(x,y,(17-hatch)*3,ice);sparkle(x,y,c,18-hatch);
        }
    }
};
} // namespace lumi
