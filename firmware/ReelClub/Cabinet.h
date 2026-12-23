#pragma once
#include "Arcade.h"
#include "Sprites.h"
#include "Export.h"
namespace reel {
constexpr Ink night=rgb(5,6,16),steel=rgb(30,34,56),dull=rgb(79,92,122),fog=rgb(168,185,211);
inline void label(Screen& b,int x,int y,const char* s,Ink c){b.text(x-b.length(s)*6+1,y,s,c);}
inline void tile(Screen& b,int x,int y,int w,int h,Ink c,int bevel=3){
    b.box(x,y+bevel,w,h-2*bevel,c);
    for(int i=0;i<bevel;i++){
        int a=bevel-i;b.box(x+a,y+i,w-2*a,1,c);b.box(x+a,y+h-i-1,w-2*a,1,c);
    }
}
inline void glint(Screen& b,int x,int y,int r,Ink c){
    b.box(x-r,y,2*r+1,1,c);b.box(x,y-r,1,2*r+1,c);b.dot(x,y,ice);
}
inline void header(Screen& b,const char* text,Ink a,int num=0,int limit=0){
    b.box(0,0,W,17,panel);b.box(0,0,3,17,a);b.text(6,5,text,ice);
    if(limit){char v[24];snprintf(v,sizeof(v),"%d/%d",num,limit);label(b,130,5,v,a);}
}
inline void footer(Screen& b,const char* s,Ink c=fog){
    b.box(0,223,W,17,panel);b.center(228,s,c);
}
inline void totalLabel(Screen& b,const char* name,int y,uint64_t points,Ink a,int x=67){
    char v[32];snprintf(v,sizeof(v),"%llu",ULong(points));
    if(name)b.center(y,name,fog,1,x);
    int h=name?y+12:y;b.center(h,v,a,b.length(v)>10?1:2,x);
}
inline void badges(Screen& b,int t,int y,Ink c){
    for(int j=0;j<20;j++){
        int x=10+j*6;
        b.disc(x,y,1,wrap(j-t/5,4)?dim(c,16):ice);
    }
}
inline void glitter(Screen& b,int t,Ink a,int y,int h){
    Rng rng{434097};
    for(int i=0;i<66;i++){
        int x=rng.pick(135),z=y+rng.pick(h);
        int k=abs(wrap(t/2+rng.pick(64),64)-32);
        if(k>28&&i%3==2)glint(b,x,z,1,a);
        else b.dot(x,z,dim(a,k));
    }
}
inline void picker(Screen& b,const Arcade& g){
    int i=g.id,t=g.frame;
    const auto& m=games[i];Ink a=m.accent;
    char v[48];
    b.box(0,0,W,18,panel);
    b.text(5,5,"FREEzzz",a);label(b,129,5,"REEL CLUB",ice);
    for(int z=0;z<10;z++)b.box(4+13*z,19,10,2,z==i?a:steel);
    for(int j=0;j<126;j++)b.box(0,24+j,W,1,mix(night,m.night,low(32,high(0,33-abs(61-j)/2))));
    int cy=87;
    for(int k=0;k<18;k++){
        float f=t*.0018f+tau*k/18;
        V o={67.f,float(cy)};
        b.seg(o+polar(f,32),o+polar(f,49),dim(a,7));
        b.seg(o+polar(f+.024f,33),o+polar(f+.024f,43),dim(a,9));
    }
    b.ring(67,cy,34,dim(a,13));b.ring(67,cy,36,dim(a,8));
    if(g.settings.get(Glitter))glitter(b,t,mix(a,ice,9),28,101);
    snprintf(v,sizeof(v),"%02d   %s",i+1,i<3?"КЛАССИКА":"ВИДЕО");
    tile(b,20,28,95,13,m.night);
    b.center(31,v,ice);
    for(int z:{-1,1}){
        int x=67+z*57;
        b.line(x-z*4,cy-5,x,cy,a);b.line(x,cy,x-z*4,cy+5,a);
        b.line(x-z*5,cy-5,x-z,cy,ice);b.line(x-z,cy,x-z*5,cy+5,ice);
    }
    constexpr int center[]={6,6,6,7,5,3,0,5,4,5};
    constexpr int left[]={0,0,4,0,1,2,6,0,0,3};
    constexpr int right[]={4,4,2,3,2,6,7,1,1,6};
    int lift=ir(2+2*sinf(t*.06f));
    atlas.art[left[i]].draw(b,34,cy+10+lift,30,0,H,27);
    atlas.art[right[i]].draw(b,100,cy+10+4-lift,30,0,H,27);
    atlas.art[center[i]].draw(b,67,cy-6-lift,61);
    glint(b,45,57+lift,2,ice);glint(b,85,101-lift,2,lemon);
    b.center(128,m.name,night,2);b.center(126,m.name,ice,2);
    b.center(148,m.mode,a);
    b.center(161,m.blurb,fog);
    tile(b,10,177,115,21,dim(a,13));tile(b,10,175,115,21,a);
    b.center(182,"SPACE  ИГРАТЬ",night);
    snprintf(v,sizeof(v),"БАЛАНС %llu",ULong(g.settings.bank));b.center(206,v,ice);
    footer(b,"9/0 ЛИСТАТЬ  G КЛАВИШИ");
}
inline void sparks(Screen& b,int t,Ink a){
    Rng rng{279312};
    for(int i=0;i<38;i++){
        float f=(t-rng.pick(12))*.023f;
        float dx=(rng.pick(120)-60)*2;
        float h=50+rng.pick(105);
        if(f<=0||f>1.17f)continue;
        int x=ir(67+f*dx),y=ir(128-3.4f*f*h+362*f*f);
        if(y>=42&&y<174)b.box(x,y,2,3,i%3==0?ice:i%3==1?gold:a);
    }
}
inline void wheelView(Screen& b,const Field& f,int phase,bool moving,Ink a){
    int x=67,y=107;
    float p=moving?sat(phase/132.f):1.f;
    float angle=-(f.extra+.5f)*tau/8-tau/4+tau*3*(1-p)*(1-p);
    b.disc(x,y,58,dim(gold,15));b.disc(x,y,56,lemon);
    // Classify every pixel in the wheel's rotating coordinate system.
    // Rays leave gaps near the outer edge even when their ends touch.
    int co=int(cosf(angle)*4096),si=int(sinf(angle)*4096);
    for(int dy=-53;dy<=53;dy++)for(int dx=-53;dx<=53;dx++){
        int r2=dx*dx+dy*dy;
        if(r2>53*53||r2<19*19)continue;
        int u=dx*co+dy*si,v=dy*co-dx*si;
        int k=v>=0?(u>=0?(u>=v?0:1):(-u<=v?2:3)):(u<0?(u<=v?4:5):(-v>=u?6:7));
        b.dot(x+dx,y+dy,k==7?gold:k%2?wine:navy);
    }
    for(int k=0;k<8;k++){
        float f0=angle+tau*k/8,mid=f0+tau/16;
        b.line(x,y,ir(x+53*cosf(f0)),ir(y+53*sinf(f0)),dim(lemon,24));
        b.disc(ir(x+55*cosf(mid)),ir(y+55*sinf(mid)),1,night);
        b.number(ir(x+38*cosf(mid)),ir(y-3+38*sinf(mid)),wheels[k]/10,k==7?night:ice);
    }
    b.disc(x,y,19,night);b.ring(x,y,18,a);
    if(moving)b.center(y-3,"БОНУС",a);
    else {char v[12];snprintf(v,sizeof(v),"X%d",wheels[f.extra]/10);b.center(y-3,v,ice);}
    for(int i=0;i<9;i++)b.box(x-8+i,46+i,17-2*i,1,ice);
}
inline void reels(Screen& b,const Arcade& g){
    const auto& m=g.cabinet();
    const auto& f=g.field();
    bool moving=g.motion==Rolling;
    bool settled=g.motion==Showing||g.motion==Finished;
    Ink a=m.accent;
    if(f.kind==SpinWheel){wheelView(b,f,g.phase,moving,a);return;}
    int cw=125/m.w,ch=low(39,118/m.h);
    int w=m.w*cw,h=m.h*ch,l=(135-w)/2,top=107-h/2,sz=low(cw-3,ch-3);
    tile(b,l-4,top-5,w+8,h+10,dim(a,12),5);tile(b,l-2,top-3,w+4,h+6,m.night,4);
    if(h<102){badges(b,g.frame,top-9,a);badges(b,-g.frame,top+h+8,a);}
    for(int x=0;x<m.w;x++){
        int xx=l+x*cw,mid=xx+cw/2;
        bool scroll=moving&&g.phase<g.glide(x);
        bool drum=scroll&&(f.kind==Base||f.kind==SpinFree||f.kind==Respin);
        int locked=0;
        for(int y=0;y<m.h;y++){
            int p=cell(x,y),yy=top+y*ch,cy=yy+ch/2;
            uint32_t mask=cellBit(p);
            bool shine=settled&&(f.mask&mask);
            bool mark=f.kind==Respin&&scroll?(g.previous().glow&mask)!=0:(f.glow&mask)&&(!scroll||f.kind==Fall);
            if(f.kind==Respin&&(g.previous().glow&mask))locked|=1<<y;
            bool line=g.id==0&&y==1;
            Ink bg=(shine||mark)?dim(shine?gold:a,10):mix(night,m.night,(line?14:7));
            tile(b,xx,yy,cw-1,ch-1,bg,2);
            if(shine||mark||line){
                Ink c=shine?(g.phase%38<22?gold:cream):mark?a:dim(a,18);
                b.rect(xx,yy,cw-1,ch-1,c);
                if(shine){b.box(xx+1,yy+1,3,1,ice);b.box(xx+1,yy+2,1,2,ice);}
            }
            if(drum&&!(locked&(1<<y)))continue;
            int dest=cy;
            if(scroll&&f.kind==Fall){
                int falling=0;
                int empty=0;for(int v=0;v<m.h;v++)empty+=bool(g.previous().mask&cellBit(cell(x,v)));
                int old=m.h-1,at=m.h-1;
                while(old>=0){if(!(g.previous().mask&cellBit(cell(x,old)))){if(at==y)break;--at;}--old;}
                falling=old<0?empty:y-old;
                dest-=ir(falling*ch*(1-smooth(float(g.phase)/g.glide(x))));
            }
            int size=sz;
            if(scroll&&f.kind==Expand&&f.prizeCode==x){
                size=high(1,ir(sz*smooth(g.phase/33.f)));
                dest=107+int((dest-107)*smooth(g.phase/33.f));
            }
            if(shine&&g.phase%28<9&&sz>22)size=sz-2;
            int tone=settled&&f.mask&&!shine&&!mark?19:32;
            atlas.art[f.icon[p]].draw(b,mid,dest,size,top,top+h,tone);
            if(g.id==6&&f.icon[p]==6&&f.value[p]){
                b.number(mid,cy-3,f.value[p],navy);
                if(moving&&f.kind==Collect){
                    float t=smooth(g.phase/52.f);
                    int d=digit(int(f.where(7,m))),tx=l+(d/5)*cw+cw/2,ty=top+(d%5)*ch+ch/2;
                    b.disc(ir(mid+(tx-mid)*t),ir(cy+(ty-cy)*t),3,lemon);
                }
            }
        }
        if(drum){
            float q=1-sat(float(g.phase)/g.glide(x));
            float offset=q*q*(m.h+6+x);
            int base=int(offset);int py=ir((offset-base)*ch);
            for(int j=-1;j<=m.h;j++){
                int k=j+base;
                int idx=k>=0&&k<m.h?f.icon[cell(x,k)]:int(unsigned(k+23)*151u+unsigned(x*47+g.id*53+g.pos*19))%m.n;
                if(offset>m.h+6+x-m.h&&k>=6+x+m.h&&k<6+x+2*m.h)idx=g.previous().icon[cell(x,k-m.h-6-x)];
                int center=top+j*ch+ch/2-py;
                if(!locked)atlas.art[idx].draw(b,mid,center,sz,top,top+h,27);
                else for(int y=0;y<m.h;y++)if(!(locked&(1<<y)))atlas.art[idx].draw(b,mid,center,sz,top+y*ch,top+(y+1)*ch,27);
            }
            for(int j=0;j<4;j++){
                b.box(xx,top+j,cw-1,1,dim(m.night,6+j*4));
                b.box(xx,top+h-1-j,cw-1,1,dim(m.night,6+j*4));
            }
        }
    }
    if(!g.id){
        for(int i=0;i<5;i++){b.box(0,107-4+i,6-i,9-2*i,a);b.box(129+i,107-4+i,6-i,9-2*i,a);}
    }
    if(settled&&f.lines&&g.phase%92<38){
        int j=(g.phase/7)%5;
        for(int k=0;k<5&&!(f.lines&(1<<j));k++)j=(j+1)%5;
        for(int x=1;x<m.w;x++){
            int y0=paths[j][x-1],y1=paths[j][x];
            if(!(f.mask&cellBit(cell(x,y1))))break;
            b.line(l+(x-1)*cw+cw/2,top+y0*ch+ch/2,l+x*cw+cw/2,top+y1*ch+ch/2,cream);
        }
    }
    if(settled&&f.kind==Expand&&f.extra){
        int x=l+f.prizeCode*cw+cw/2;
        tile(b,x-9,101,19,13,gold);b.center(104,f.extra==2?"X2":"X3",night,1,x);
    }
}

inline void face(Screen& b,const Arcade& g){
    const Machine& m=g.cabinet();Ink a=m.accent;
    const auto& f=g.field();
    bool result=g.motion==Finished;
    char v[60];
    b.box(0,0,W,17,m.night);
    snprintf(v,sizeof(v),"%02d",g.id+1);b.text(4,5,v,a);
    label(b,130,5,m.mode,ice);
    b.center(20,m.name,dim(a,10),2);b.center(19,m.name,a,2);
    b.text(5,36,"ОЧКИ",fog);
    snprintf(v,sizeof(v),"%llu",ULong(g.bank()));label(b,129,36,v,ice);
    reels(b,g);
    if(result&&g.settings.get(Glitter)&&g.round.units>=20&&g.phase<65)sparks(b,g.phase,a);
    Ink tone=fog;
    if(g.motion==Still){snprintf(v,sizeof(v),"%s",m.blurb);tone=a;}
    else if(result){
        int diff=g.round.total-g.round.fee;
        if(!g.round.units){snprintf(v,sizeof(v),"НЕТ ВЫПЛАТЫ   %d",diff);tone=peach;}
        else if(!diff){strcpy(v,"ВОЗВРАТ СТАВКИ");tone=fog;}
        else{
            snprintf(v,sizeof(v),"%s%+d   X%d.%d",g.round.units>=500?"МЕГА ":g.round.units>=100?"СУПЕР ":"",diff,g.round.units/10,g.round.units%10);
            tone=diff>0?mint:peach;
        }
    }else{
        tone=gold;
        switch(f.kind){
          case SpinWheel:strcpy(v,"ПРИЗОВОЕ КОЛЕСО");break;
          case SpinFree:snprintf(v,sizeof(v),"БОНУС-ХОД %d/%d",g.pos,g.round.freeCount);break;
          case Fall:
            if(g.id==5)snprintf(v,sizeof(v),"КАСКАД %d   X%d",g.pos,f.extra);
            else snprintf(v,sizeof(v),"КАСКАД %d   ЗАРЯД",g.pos);
            break;
          case Expand:snprintf(v,sizeof(v),"ДУЭЛЬ   X%d",f.extra);break;
          case Collect:strcpy(v,"СБОР ЖЕМЧУГА");break;
          case Respin:{
              bool rolling=g.motion==Rolling;
              snprintf(v,sizeof(v),"ПЕЧАТИ %d/12  ХОДЫ %d",popCount(rolling?g.previous().glow:f.glow),
                        rolling?(g.pos==1?3:g.previous().extra):f.extra);break;
          }
          case Base:
            if(g.motion==Rolling)strcpy(v,"КРУТИМ...");
            else if(g.id==5||g.id==7)strcpy(v,"КАСКАД");
            else strcpy(v,"БОНУС!");
            break;
        }
    }
    b.center(174,v,tone);
    tile(b,3,186,62,33,steel);
    b.center(190,"СТАВКА",fog,1,34);
    b.number(34,201,g.fee(),ice,2);
    b.text(6,204,"<",a);b.text(56,204,">",a);
    tile(b,68,186,64,33,m.night);
    b.center(190,"ВЫПЛАТА",ice,1,100);
    int val=g.shown*(g.motion==Still?0:g.round.fee/10);
    snprintf(v,sizeof(v),"%d",val);
    b.center(b.length(v)<6?201:204,v,val?gold:fog,b.length(v)<6?2:1,100);
    footer(b,g.busy()?"SPACE  УСКОРИТЬ":g.age/220%2?"T СТАТ.  H ПРАВИЛА":"SPACE ПУСК   Q ВЫХОД",g.busy()?a:ice);
}
} // namespace reel
