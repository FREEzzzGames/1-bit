#pragma once
#include "Course.h"
namespace golf {
constexpr Ink night=rgb(9,20,29),shadow=rgb(14,32,34),white=rgb(255,255,255),
    lemon=rgb(243,245,80),pearl=rgb(253,246,218),aqua=rgb(72,234,222),scarlet=rgb(255,65,56);
struct Scene {Ink ground,grass,light,trim,flower;};
constexpr Scene scene[]={
    {rgb(20,88,60),rgb(76,176,77),rgb(109,207,82),rgb(255,211,130),lemon},
    {rgb(15,130,161),rgb(42,176,112),rgb(75,203,127),rgb(255,222,134),aqua},
    {rgb(183,87,46),rgb(154,177,73),rgb(188,202,99),rgb(255,202,119),lemon},
    {rgb(48,92,155),rgb(63,159,187),rgb(95,197,210),rgb(229,246,255),aqua},
    {rgb(73,72,81),rgb(85,163,86),rgb(125,194,88),rgb(249,202,148),rgb(255,163,193)},
    {rgb(28,16,56),rgb(56,44,114),rgb(72,54,141),rgb(245,72,187),aqua},
    {rgb(20,19,55),rgb(42,88,126),rgb(50,103,145),rgb(119,241,245),rgb(248,122,222)},
    {rgb(36,103,106),rgb(77,165,129),rgb(96,192,131),rgb(242,240,182),lemon},
    {rgb(56,30,39),rgb(103,64,76),rgb(130,79,79),rgb(255,135,49),rgb(255,202,58)}
};
inline unsigned fleck(int x,int y){
    uint32_t v=uint32_t(x)*73856093u ^ uint32_t(y)*19349663u;
    v^=v>>13;v*=0x5bd1e995u;return (v>>16)^v;
}
inline void gem(Screen& d,int x,int y,int r,Ink c){
    d.disc(x,y+1,r+1,night);d.disc(x,y,r,c);
    d.disc(x-1,y-1,r-1,mix(c,white,10));d.box(x-1,y-2,2,1,white);
}
inline void rhombus(Screen& d,int x,int y,int r,Ink c){
    for(int k=-r;k<=r;k++){int w=r-abs(k);d.box(x-w,y+k,2*w+1,1,c);}
}
inline void crown(Screen& d,int x,int y,int r,Ink a,Ink b,int seed){
    Ink deep=dim(a,14);
    d.disc(x+1,y+3,r+1,deep);
    for(int layer=0;layer<3;layer++){
        Ink c=layer==0?deep:layer==1?a:b;
        int offset=layer==2?-2:0;
        for(int i=0;i<6;i++){
            int u=x+offset+rounded(cosf(i*tau/6+seed)*(r*.56f));
            int v=y+offset+rounded(sinf(i*tau/6+seed)*(r*.53f));
            d.disc(u,v,larger(1,r*3/5+1-layer),c);
        }
        d.disc(x+offset,y+offset,r*2/3,c);
    }
    for(int i=0;i<7;i++){
        V q=polar(2.4f*i+seed,.72f*r);int u=x+rounded(q.x),v=y+rounded(q.y);
        d.box(u-1,v-1,2,1,i%3==0?mix(b,white,10):a);
    }
}
inline void spruce(Screen& d,int x,int y,int r,bool snow){
    d.disc(x+2,y+2,r,night);
    for(int i=0;i<3;i++){
        int cy=y+r-i*4;
        for(int v=0;v<=r;v++){
            int half=(r-v)*(8-i)/9;
            d.box(x-half,cy-v,half*2+1,1,v<2?shadow:rgb(24,105,98));
            d.box(x-half,cy-v,half,1,snow?rgb(140,193,222):rgb(53,150,94));
            if(snow&&v>=3)d.box(x-half+1,cy-v,half*2,1,v>4?white:rgb(201,232,248));
        }
    }
}
inline void dressing(Screen& d,int area,int x,int y,int r,int kind){
    if(area==Dunes){
        d.disc(x+2,y+2,r,dim(scene[area].ground,21));
        if(kind%2){
            d.box(x-2,y-r,5,2*r,shadow);d.box(x-1,y-r,3,2*r,rgb(33,134,85));
            d.box(x-1,y-r+1,1,2*r-2,mint);
            for(int j:{-1,1}){
                d.box(x+(j<0?-5:2),y+j,4,3,shadow);d.box(x+5*j-1,y+j-4,3,6,rgb(18,115,74));
                d.dot(x+5*j,y+j-4,lemon);
            }
        }else{
            d.disc(x,y,r,rgb(137,61,36));d.disc(x,y-2,r-2,rgb(217,118,54));
            d.box(x-r+2,y-4,r,2,rgb(250,163,79));
        }
    }else if(area==Pinball||area==Portals){
        rhombus(d,x,y,r,dim(scene[area].trim,11));
        rhombus(d,x,y,r-1,scene[area].ground);
        rhombus(d,x,y,2,dim(scene[area].flower,18));
    }else if(area==Alpine||area==Breeze)spruce(d,x,y,r,area==Alpine);
    else if(area==Volcano){
        crown(d,x,y,r,rgb(68,42,49),rgb(88,56,57),kind);
        if(kind%2){d.disc(x-2,y-2,2,scarlet);d.dot(x-3,y-3,amber);}
    }else if(area==Coast){
        d.disc(x+1,y+1,r,rgb(250,205,118));d.disc(x,y-1,r-2,rgb(255,237,157));
        for(int j=0;j<7;j++){
            V dir=polar(j*tau/7+.31f);V p={float(x),float(y-3)};
            d.tube(p,p+dir*r,1,rgb(8,95,85));d.seg(p,p+dir*(r-1),rgb(67,196,93));
        }
        d.disc(x,y-3,2,lemon);
    }else if(area==Windmills)crown(d,x,y,r,rgb(200,88,133),rgb(252,162,183),kind);
    else crown(d,x,y,r,kind%2?rgb(20,104,56):rgb(21,95,72),kind%2?rgb(66,154,66):rgb(32,141,96),kind);
}
inline void paintField(Screen& d,const Course& c){
    auto palette=scene[c.world];int zone=c.world;d.clear(night);
    for(int y=16;y<222;y++)for(int x=0;x<W;x++){
        V p={float(x),float(y)};
        float f=c.field(p);
        unsigned grain=fleck(x,y);int k=grain%19;
        Ink ink=palette.ground;
        if(f>=0){
            int bands=((x+y*2)/20)&1;
            ink=bands?palette.grass:mix(palette.grass,palette.light,23);
            if((p-c.cup).len2()<304)ink=mix(ink,palette.light,19);
            if(k==0||k==2)ink=mix(ink,white,2);
            if(k==1)ink=dim(ink,29);
            if(f<1.6f)ink=dim(ink,20);
            for(int j=0;j<c.features;j++){
                auto& it=c.item[j];
                if(it.kind!=Water&&it.kind!=Sand&&it.kind!=Frost&&it.kind!=Lava&&it.kind!=Flow)continue;
                V q=p-it.p;
                if(q.len2()>(it.r+1)*(it.r+1))continue;
                float depth=it.r-q.len()+.39f*sinf(q.x*.74f+q.y*.48f);
                if(depth<=0)continue;
                if(it.kind==Sand){
                    ink=depth<1.6f?rgb(189,134,64):k<4?rgb(239,185,93):rgb(255,217,136);
                    if(k==15&&depth>3)ink=pearl;
                }else if(it.kind==Water){
                    ink=depth<1.7f?aqua:depth<3.6f?rgb(34,175,206):rgb(21,120,186);
                    if((x+3*y)%23<3&&y%4==0)ink=ice;
                }else if(it.kind==Lava){
                    ink=depth<1?night:depth<2?lemon:k>5?rgb(248,71,21):rgb(255,138,33);
                }else if(it.kind==Frost)ink=((x+2*y)%26<4)?ice:rgb(150,225,249);
                else ink=mix(ink,night,11);
            }
        }else if(f>=-5){
            if(f>-.9f)ink=night;
            else if(f> -2.35f)ink=palette.trim;
            else if(f> -4.1f)ink=dim(palette.trim,((x+2*y)%13==0?12:20));
            else ink=night;
        }else if(f>=-7)ink=dim(palette.ground,17);
        else if(zone==Pinball||zone==Portals){
            if(x%13==0||y%13==0)ink=mix(ink,palette.trim,3);
            if(k==1&&grain%41==0)ink=palette.flower;
        }else if(zone==Volcano){
            int v=(x+3*y+ir(8+7*sinf(y*.14f)))%43;
            if(v<2)ink=rgb(204,58,27);else if(v<4)ink=rgb(124,48,31);
        }else{
            if((x/8+y/8)%2)ink=dim(ink,30);
            if(k<2)ink=mix(ink,palette.grass,5);
            if(zone==Coast&&y%7==0&&(x+3*y)%19<6)ink=rgb(68,198,220);
        }
        d.dot(x,y,ink);
    }
    Rng rng;rng.state=uint32_t(5873+c.index*87523);
    V canopy[68];int placed=0;
    for(int i=0;i<200&&placed<68;i++){
        int x=rng.pick(W),y=18+rng.pick(203),r=5+rng.pick(6);
        V spot={float(x),float(y)};
        if(c.field(spot)>-r-8)continue;
        bool room=true;for(int j=0;j<placed;j++)if((canopy[j]-spot).len2()<148){room=false;break;}
        if(!room)continue;
        canopy[placed++]=spot;dressing(d,zone,x,y,r,i);
    }
    for(int j=0;j<210;j++){
        int x=rng.pick(W),y=17+rng.pick(203);
        auto f=c.field({float(x),float(y)});if(f>-7)continue;
        if(zone==Coast||zone==Alpine){d.box(x,y,2,1,dim(ice,22));continue;}
        if(zone==Pinball||zone==Portals)d.dot(x,y,dim(ice,23));
        else if(j%8==0){d.box(x-1,y,3,1,pearl);d.box(x,y-1,1,3,pearl);d.dot(x,y,amber);}
        else{d.box(x,y,1,2,dim(palette.grass,21));d.dot(x+1,y,dim(palette.grass,26));}
    }
    for(int i=0;i<c.features;i++){
        auto& it=c.item[i];int x=ir(it.p.x),y=ir(it.p.y);
        if(it.kind==Rock){
            gem(d,x,y,ir(it.r),rgb(105,119,135));d.box(x+1,y+1,3,2,grid);
        }
    }
    int x=ir(c.tee.x),y=ir(c.tee.y);
    d.ring(x,y,6,dim(palette.grass,18));d.box(x-7,y+6,15,1,pearl);
}
inline void animated(Screen& d,const Course& c,uint32_t t){
    for(int i=0;i<c.features;i++){
        const auto& it=c.item[i];int x=ir(it.p.x),y=ir(it.p.y);
        switch(it.kind){
            case Gate:
                for(int r=4;r<=8;r++)d.ring(x,y,r,r==8?night:r==7?white:r==6?(i==0?aqua:pink):dim(i?pink:aqua,17));
                d.disc(x,y,4,night);
                for(int n=0;n<3;n++){
                    V p=it.p+polar(n*tau/3+t*.035f,6);
                    d.disc(ir(p.x),ir(p.y),1,i?pink:aqua);
                }
                break;
            case Bumper:{
                Ink tone=(i%2)?aqua:pink;
                d.disc(x,y,ir(it.r+2),night);d.ring(x,y,ir(it.r+1),dim(tone,13));d.ring(x,y,ir(it.r),white);d.ring(x,y,ir(it.r-1),tone);
                d.disc(x,y,ir(it.r-2),tone);d.disc(x,y,2,(t/30+i)%2?white:night);break;
            }
            case Flow:{
                V u=it.dir,nrm=toward(u);
                for(int n=-1;n<=1;n++){
                    V p=it.p+u*(n*6+2);
                    Ink ink=(int(t/15)%3==n+1)?lemon:pearl;
                    for(int sign:{1,-1})d.tube(p,p-u*4+nrm*(5*sign),1,ink);
                }break;
            }
            case Mill:{
                V arm=it.arm(t);
                for(int j=0;j<4;j++){
                    d.tube(it.p+V{1,1},it.p+arm+V{1,1},2,shadow);
                    d.tube(it.p,it.p+arm,1,pearl);
                    d.tube(it.p+arm*.68f,it.p+arm,1,scarlet);
                    arm=toward(arm);
                }
                gem(d,x,y,3,amber);break;
            }
            case Water:case Lava:{
                int u=int((t/7+i*13)%14)-7;
                d.box(x+u-1,y-2,3,1,it.kind==Water?ice:lemon);
                d.box(x-u-1,y+3,3,1,it.kind==Water?ice:lemon);break;
            }
            default:break;
        }
    }
}
inline void flag(Screen& d,V p,uint32_t t){
    int x=ir(p.x),y=ir(p.y);
    d.disc(x,y,5,pearl);d.disc(x,y,4,night);d.box(x-1,y+2,3,1,grid);
    d.line(x,y-1,x+9,y-7,rgb(35,91,67));
    d.box(x,y-19,2,18,shadow);d.box(x,y-18,1,17,white);
    for(int i=0;i<12;i++){
        int h=9-i*2/3;int offset=rounded(1.2f*sinf(t*.054f-i*.46f));
        d.box(x+1+i,y-19+i/3+offset,1,h+1,rgb(116,28,38));
        d.box(x+1+i,y-19+i/3+offset,1,h,i<4?rgb(255,92,59):scarlet);
    }
    d.dot(x,y-20,lemon);
}
} // namespace golf
