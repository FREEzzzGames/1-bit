#pragma once
#include "Actors.h"
#include "Arenas.h"
namespace rift {
inline void label(Screen& b,int x,int y,const char* s,Ink col,int z=1){
    b.center(y+1,s,black,z,x+1);b.center(y,s,col,z,x);
}
inline void strip(Screen& b,int x,int y,const char* s,Ink col,int z=1){
    int w=(b.length(s)*6-1)*z/2;
    b.box(x-w-6,y-2,2*w+12,7*z+4,ink);b.box(x-w-6,y-2,2,7*z+4,col);
    b.box(x+w+4,y-2,2,7*z+4,col);b.center(y,s,col,z,x);
}
inline void orb(Screen& b,const Orb& q,const Character& c,int t){
    int x=ir(q.x),y=floorY-ir(q.height),d=q.speed>0?1:-1;
    Ink a=c.color,g=c.light;
    if(q.mode==Faultline){
        for(int i=0;i<5;i++){
            int h=3+mod(17*i+t,18),l=x-i*5*d;
            for(int j=0;j<h;j++)b.box(l-j/5,117-h+j,1+j/3,1,j<4?ice:j<11?g:a);
        }
    }else{
        int r=q.mode==Blast?8:6;
        for(int j=-4;j<=4;j++)b.line(x,y+j,x-d*(12+mod(t+j*7,14)),y+j*2,j%2?a:g);
        b.disc(x,y,r+1,a);b.disc(x,y,r-2,g);b.disc(x,y,r-4,ice);
        b.ring(x,y,r+mod(t/2,4),g);
    }
}
inline void burst(Screen& b,int x,int y,int t,int id){
    auto& c=cast[id];Ink a=c.color,g=c.light;
    V pivot={float(x),float(y)};
    if(t<36){
        for(int i=0;i<8;i++){
            V n=polar(i*tau/8+t*.12f);
            b.seg(pivot+n*(59-t),pivot+n*(39-t),i%2?a:g);
        }
        b.ring(x,y,48-t,g);b.ring(x,y,51-t,a);return;
    }
    int z=t-36,w=low(35,high(0,66-z));if(w==0)return;
    switch(id){
      case 0:
        for(int i=0;i<5;i++){int r=(z*3+i*8)%44;b.ring(x,y,r,i%2?g:a);b.ring(x,y,r+1,a);}
        b.disc(x,y,w/3,g);break;
      case 1:
      case 10:
        for(int i=-3;i<=3;i++){
            int lx=x;
            for(int j=0;j<116;j+=9){
                int nx=x+i*w/4+mod(j*23+z*13+i*5,13)-6;
                b.line(lx,j,nx,j+9,i%2?g:a);b.line(lx+1,j,nx+1,j+9,id==1?ice:g);lx=nx;
            }
        }break;
      case 2:
      case 8:
        for(int i=-3;i<=3;i++){
            int xx=x+i*6,h=low(74-abs(i)*10,low(z*6,w*3));
            for(int j=0;j<h;j++){
                int dx=id==8?i*(h-j)/11:ir(3*sinf((j+z)*.27f));
                b.box(xx+dx-j/12,117-h+j,1+j/6,1,j<7?ice:j<19?g:a);
            }
        }break;
      case 3:
      case 11:
        b.disc(x,y,w+3,g);b.disc(x,y,w+1,a);b.disc(x+(id==3?6:0),y,w,black);
        for(int i=0;i<13;i++){
            V n=polar(i*tau/13+t*.1f);
            b.seg(pivot+n*(w+4),pivot+n*(w+8+(i%3)*3),i%3?g:ice);
        }break;
      case 4:
      case 6:
        for(int i=0;i<16;i++){
            int j=116-(i*6+z*2)%90;int r=(117-j)*w/100;
            b.line(x-r,j,x+r,j-3,i%3?a:g);b.ring(x+ir(r*sinf(i+z*.22f)),j,2,g);
        }break;
      case 5:
      case 7:
        for(int i=0;i<22;i++){
            V p=polar(i*tau/22+z*.06f);
            b.seg(pivot+p*(w*.3f),pivot+p*(w+mod(i*13+t,18)),i%2?g:a);
        }
        b.disc(x,y,w/2+1,a);b.disc(x,y,w/2,ice);break;
      case 9:
        for(int i=-3;i<=3;i++){
            int k=mod(13*i+z*3,40)-20;
            b.line(x-w,y+k-w,x+w,y+k+w,i%2?g:ice);b.line(x-w,y+k+w,x+w,y+k-w,a);
        }break;
    }
    if(z<7||abs(z-22)<4)b.disc(x,y,16+z%8,ice);
}
inline void fighterBar(Screen& b,const Combat& m,int i,int t){
    auto& f=m.f[i];int dir=i?-1:1,base=i?218:22;
    auto band=[&](int x,int y,int w,int h,Ink c){
        b.box(i?base+1-x-w:base+x,y,w,h,c);
    };
    Ink hp=f.hp>25?rgb(242,42,37):((t/7)%2?red:cherry);
    int w=f.hp*82/100,trail=f.tail*82/100;
    band(-1,2,84,9,steel);band(0,3,82,7,rgb(49,11,26));
    band(82-trail,3,trail,7,gold);band(82-w,3,w,7,dim(hp,21));band(82-w,3,w,5,hp);
    band(82-w,3,w,1,mix(hp,cream,17));
    for(int j=1;j<4;j++)band(j*21,8,1,2,black);
    int len=b.length(f.who().name);
    b.text(i?219-len*6:22,12,f.who().name,ice);
    for(int j=0;j<m.goal&&m.mode!=Training;j++){
        int x=base+dir*(78-j*9);b.ring(x,15,3,j<m.wins[i]?amber:steel);
        if(j<m.wins[i])b.disc(x,15,2,gold);
    }
    b.rect(i?221:1,1,18,19,dim(f.who().light,16));face(b,i?229:10,10,f.id,dir);
    int ex=i?239:1;
    auto bar=[&](int x,int y,int size,int h,int v,Ink color){
        int l=size*v/100;
        b.box(i?ex-x-size:ex+x,y,size,h,grid);b.box(i?ex-x-l:ex+x,y,l,h,color);
    };
    bar(1,124,48,2,f.wind,jade);bar(51,124,48,2,f.block,opal);
    Ink power=f.energy==100?((t/6)%2?gold:ice):f.who().light;
    bar(1,128,98,5,f.energy,dim(power,17));bar(1,128,98,3,f.energy,power);
    for(int j=1;j<5;j++)b.box(ex+dir*20*j,128,1,5,black);
    if(f.energy==100&&m.phase==Active)strip(b,i?212:27,110,i||m.mode!=Versus?"N MAX":"X MAX",gold);
    if(f.hitCount>=2&&f.comboWait&&m.phase==Active){
        char txt[40];snprintf(txt,sizeof(txt),"X%d  %d%%",f.hitCount,f.damage);
        strip(b,i?205:35,27,txt,amber);
    }
}
inline void battle(Screen& b,const Combat& m,int t,bool shaking){
    auto& a=m.f[0];auto& r=m.f[1];auto phase=m.phase;
    int j=shaking&&m.shake?mod(t*7,5)-2:0;
    int k=shaking&&m.shake?mod(t*11,3)-1:0;
    int cam=int(120-(a.x+r.x)*.5f)/12+j;
    if(phase==Finale||m.superFlash){
        sky(b,0,135,black,dim(m.f[high(m.victor,0)].who().color,11));
        for(int i=1;i<34;i++){int x=(t*4+i*131)%286-23;b.line(x,24+i*3,x-16,24+i*3,i%3?coal:dim(lilac,10));}
    }else arena(b,m.stage,t,cam);
    for(int i=0;i<2;i++){
        int x=ir(m.f[i].x)+j;
        b.box(x-20,116,40,4,ink);b.box(x-14,115,28,6,ink);
    }
    auto fighter=[&](int i){
        auto& f=m.f[i];
        bool lose=m.victor==1-i,win=m.victor==i;
        if(lose&&((phase==Finale&&m.age>=58)||(phase==After&&m.sealed)))return;
        if(f.move==Warp&&f.age>4&&f.age<12)return;
        int x=ir(f.x)+j,y=floorY-ir(f.y)+k;
        if(phase==Finale&&lose)y-=low(18,m.age/2);
        if(f.prone()||(lose&&phase==After))x=bound(x,29,210);
        else y=high(y,f.move==Arc?90:83);
        int action=lose?(phase==After?3:1):win&&phase!=Stagger?2:0;
        Actor{b,x,y,f.dir}.draw(f,phase==Active?f.poseTime:t,action,i&&a.id==r.id);
    };
    int front=(a.move!=Idle||r.stun||m.victor==0)?0:1;
    fighter(1-front);fighter(front);
    for(int i=0;i<2;i++)if(m.shot[i].live())orb(b,m.shot[i],m.f[i].who(),t);
    if(phase==Finale)burst(b,ir(m.f[1-m.victor].x),76,m.age,m.f[m.victor].id);
    for(auto& q:m.trail)if(q.age){
        int x=ir(q.x),y=ir(q.y);b.line(x,y,x-ir(q.vx),y-ir(q.vy),q.age>5?q.c:dim(q.c,16));b.dot(x,y,ice);
    }
    b.box(0,0,W,21,ink);b.box(0,20,W,1,dim(sunlight[m.stage],13));
    b.box(0,122,W,13,black);
    fighterBar(b,m,0,t);fighterBar(b,m,1,t);
    if(m.mode==Training)b.center(6,"LAB",opal);
    else b.number(120,4,(m.clock+59)/60,m.clock<=600?red:gold,2,2);
    b.center(125,m.mode==Training?"C BOT":"H / P",gray);
    if(phase==Intro){
        char txt[32];snprintf(txt,sizeof(txt),"РАУНД %d",m.round);
        strip(b,120,41,m.age<61?txt:"В БОЙ!",m.age<61?ice:gold,2);
        if(m.age<61)strip(b,120,64,arenaName[m.stage],cream);
    }else if(phase==Stagger){
        bool cpu=m.victor&&m.mode!=Versus;
        strip(b,120,33,cpu?"НОКАУТ":m.mode==Versus&&!m.victor?"X  ДОБИВАНИЕ":"N  ДОБИВАНИЕ",gold,2);
        b.meter(77,51,86,2,(204-m.age)/194.f,red);
    }else if(phase==Finale){
        strip(b,120,27,m.f[m.victor].who().finalName,gold,2);
    }else if(phase==After){
        label(b,120,30,m.f[m.victor].who().name,gold,2);
        strip(b,120,48,m.f[m.victor].hp==100?"БЕЗ УРОНА":"ПОБЕДА",ice);
    }else if(m.mode==Training){
        const char* labels[]={"МАНЕКЕН","ЗАЩИТА","БОТ"};
        strip(b,120,25,labels[m.drill],opal);
        if(a.comboWait) {char st[24];snprintf(st,sizeof(st),"УРОН %d",a.damage);strip(b,120,36,st,gold);}
    }else if(m.sudden)strip(b,120,23,"ДО УДАРА",gold);
}
} // namespace rift
