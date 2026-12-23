#pragma once
#include "Match.h"
namespace trio {
inline void label(Screen& b,int x,int y,const char* s,Ink c){b.text(x-b.length(s)*6+1,y,s,c);}
inline void tile(Screen& b,int x,int y,int w,int h,Ink c,int r=2){
    b.box(x,y+r,w,h-2*r,c);
    for(int j=0;j<r;j++){int n=r-j;b.box(x+n,y+j,w-2*n,1,c);b.box(x+n,y+h-j-1,w-2*n,1,c);}
}
inline void strip(Screen& b,int x,int y,int w,int h,Ink c,int s=3){
    for(int j=0;j<h;j++)b.box(x+(h-j)*s/h,y+j,w,1,c);
}
inline Ink readable(Ink c){return (((c>>11)*3+((c>>5)&63)*3+(c&31))>=126)?ink:ice;}
inline void title(Screen& b,int x,int y,const char* s,Ink col,int z=2){
    while(*s){
        unsigned u=(uint8_t)*s++;if(u>=0xC0&&*s)u=((u&31)<<6)|((*s++)&63);
        auto font=b.glyph(u);
        for(int j=0;j<7*z;j++)for(int k=0;k<5;k++)if(font[k]&(1<<(j/z)))
            b.box(x+k*z+(7*z-j)/4,y+j,z,1,col);
        x+=z*6;
    }
}
inline void shield(Screen& b,int x,int y,int club,int z=1){
    const auto& c=clubs[club];
    for(int j=0;j<=16;j++){
        int half=j<=1?5+j: j<10?7:16-j;
        b.box(x-half*z,y+(j-8)*z,(2*half+1)*z,z,ink);
        if(half>1&&j>0)b.box(x-(half-1)*z,y+(j-8)*z,(2*half-1)*z,z,c.kit);
        if(half>2&&j>1)b.box(x-(half-2)*z,y+(j-8)*z,(2*half-3)*z,z,c.trim);
    }
    const char* glyphs[]={"К","Р","V","П","М","И","П","Я"};
    if(club==0){
        for(int i=0;i<5*z;i++){b.box(x-i/2,y-5*z+i,3*z,1,c.kit);b.box(x-2*z-i/2,y+i,3*z,1,c.kit);}
    }else b.text(x-2*z,y-4*z,glyphs[club],c.kit,z);
    b.box(x-4*z,y-7*z,9*z,1,ice);
}
constexpr Ink complexions[]={rgb(255,209,155),rgb(235,163,105),rgb(180,103,63),rgb(117,67,48)};
constexpr Ink hairs[]={rgb(44,32,31),rgb(101,58,43),rgb(26,21,36),rgb(244,187,78),rgb(192,91,47),rgb(51,27,24)};
inline void portrait(Screen& b,int x,int y,int id){
    auto& p=roster[id];Ink skin=complexions[p.skin],hair=hairs[p.hair],kit=clubs[id/5].kit;
    if(id%5==0)kit=gold;
    for(int j=0;j<11;j++){int w=7+low(9,j*2);b.box(x-w,y+9+j,2*w+1,1,kit);}
    b.box(x-4,y+6,9,7,dim(skin,23));b.box(x-6,y+11,3,2,ink);b.box(x+4,y+11,3,2,ink);
    b.box(x-4,y+13,9,2,ink);b.box(x+9,y+13,3,4,ice);
    tile(b,x-9,y-12,19,21,ink,4);b.box(x-10,y-3,21,5,dim(skin,23));
    tile(b,x-8,y-11,17,20,skin,4);b.box(x+5,y-7,3,12,dim(skin,24));
    for(int d:{-1,1}){
        b.box(x+4*d-2,y-4,5,1,ink);b.box(x+4*d-1,y-2,3,2,ice);
        b.box(x+4*d,y-2,2,2,ink);
    }
    b.box(x,y,2,3,dim(skin,24));
    if(p.no%3==1){b.box(x-7,y+3,2,3,hair);b.box(x+6,y+3,2,3,hair);b.box(x-5,y+6,11,3,hair);}
    b.box(x-2,y+5,5,1,ink);
    tile(b,x-9,y-14,19,8,hair,2);b.box(x-9,y-10,2,8,hair);b.box(x+8,y-10,2,8,hair);
    if(p.hair==3||p.hair==4){b.box(x-7,y-16,13,4,hair);b.box(x-8,y-8,6,4,hair);}
    if(p.hair==2)for(int j=0;j<4;j++)b.disc(x-7+j*5,y-13-(j%2)*2,3,hair);
    if(p.hair==5)b.disc(x+3,y-17,4,hair);
    b.box(x-5,y-13,8,2,mix(hair,ice,7));
}
inline void ballArt(Screen& b,int x,int y,int r,int a){
    b.disc(x,y,r+1,ink);b.disc(x,y,r,gray);b.disc(x-1,y-1,r-1,ice);
    if(r<=3){b.box(x-1+a%2,y-1,2,2,ink);b.dot(x-2,y-2,ice);b.dot(x+2,y,ink);return;}
    b.disc(x-1,y-1,r/3,ink);
    for(int j=0;j<5;j++){
        V dir=polar(a*.078f+tau*j/5);int u=ir(x+dir.x*(r-1)),v=ir(y+dir.y*(r-1));
        b.line(x,y,u,v,ink);b.disc(u,v,r/5,ink);
    }
    b.box(x-5,y-6,3,1,ice);
}
inline void arena(Screen& b,int k,int t){
    constexpr Ink ground[]={rgb(18,127,81),rgb(25,92,154),rgb(162,69,55)};
    constexpr Ink alt[]={rgb(20,141,88),rgb(36,101,166),rgb(177,79,59)};
    Ink g=ground[k],line=mix(g,ice,23),pad=dim(g,13);
    b.clear(ink);b.box(0,14,W,109,pad);
    for(int i=0;i<12;i++){
        int x=11+i*218/12,x1=11+(i+1)*218/12;
        b.box(x,23,x1-x,95,i%2?g:alt[k]);
    }
    for(int j=0;j<396;j++){
        int x=12+(j*71+j*j*5)%216,y=24+(j*43+j*j*7)%91;
        b.box(x,y,j%2+1,1,j%3?mix(g,alt[k],20):dim(g,29));
    }
    for(int j=0;j<120;j++){
        int x=2*j;Ink c=(j*31%19<5)?fog:j%3?sky:lavender;
        b.box(x,15+((j*7+t/16)%3)/2,1,2,dim(c,11+j%12));
        b.box(x,120+(j+2)%2,1,2,dim(c,13+j%11));
    }
    for(int j=0;j<12;j++){
        Ink c=j%3?ink:grape;
        b.box(j*20,18,19,3,c);b.box(j*20,118,19,2,c);
        if(j%3==2)b.box(j*20+5,19,11,1,lime);
    }
    b.rect(11,23,219,95,line);b.box(120,23,1,95,line);
    b.ring(120,70,19,line);b.disc(120,70,1,ice);
    for(int f:{0,1}){
        int x=f?229:11,d=1-2*f;
        b.rect(f?197:11,39,33,63,line);b.rect(f?216:11,48,14,45,line);
        b.disc(x+23*d,70,1,line);
        for(int j=-12;j<=12;j++){int w=ir(sqrtf(169.f-j*j));b.dot(x+(30+w)*d,70+j,line);}
        for(int yy:{23,117}){
            for(int j=0;j<5;j++)b.dot(x+j*d,yy+(yy==23?1:-1)*ir(sqrtf(16.f-j*j)),line);
        }
        int nx=f?230:2;
        b.box(nx,52,9,37,dim(ice,10));b.box(x,53,1,35,g);
        for(int u=0;u<9;u+=3)b.box(nx+u,52,1,36,dim(ice,20));
        for(int yy=52;yy<=88;yy+=3)b.box(nx,yy,9,1,dim(ice,18));
        for(int yy:{52,88}){b.box(nx,yy,9,1,ice);b.disc(x,yy,1,ice);}
    }
}
inline void player(Screen& b,int x,int y,int id,int act,Ink shirt,Ink trim,bool gk){
    const auto& p=roster[id];int d=(act&1)?-1:1;
    Ink skin=complexions[p.skin],hair=hairs[p.hair];
    b.box(x-4,y,10,2,rgb(10,55,49));b.box(x-2,y+2,6,1,rgb(12,65,56));
    if(act&32){b.box(x-6,y-3,12,4,ink);b.box(x-3,y-3,6,3,shirt);b.box(x+4,y-4,3,3,skin);return;}
    if(act&16){b.box(x-6,y-4,13,5,ink);b.box(x-5,y-4,10,3,shirt);b.box(x-2,y-8,5,5,skin);b.box(x-3,y-9,6,2,hair);return;}
    int wobble=(act&2)?((act&4)?1:-1):0,highY=y-10-(wobble==1?1:0);
    if(act&64)for(int i=0;i<3;i++)b.box(x-4*d-4-i,y-2-i*3,5,1,lemon);
    for(int j:{-1,1}){
        int dx=x+j*(2+wobble*((act&4)?1:-1)),dy=y-3+(j==d&&act&8?-2:j*wobble);
        b.box(dx-1,dy,3,4,ink);b.box(dx,dy,1,3,ice);b.box(dx+(d>0?0:-1),dy+3,2,1,orange);
        if(j==d&&(act&8))b.box(x+3*d-1,y-3,3,2,ice);
    }
    b.box(x-3,y-5,7,3,ink);b.box(x-2,y-5,5,2,trim);
    b.box(x-4,highY+1,9,y-4-highY,ink);
    b.box(x-3,highY+1,7,5,shirt);b.box(x-3,highY+5,7,1,dim(shirt,20));
    if((id/5)%2)b.box(x-2,highY+1,2,4,trim);
    else b.box(x-2,highY+2,5,1,trim);
    for(int j:{-1,1}){
        int h=highY+2+(gk?-1:wobble*j);
        b.box(x+4*j-1,h,3,4,ink);b.box(x+4*j-1,h,2,2,shirt);b.box(x+4*j-1,h+2,2,2,gk?ice:skin);
    }
    int headX=x+d;
    b.box(headX-3,highY-4,7,6,ink);b.box(headX-2,highY-5,5,7,ink);
    b.box(headX-2,highY-3,5,4,skin);b.box(headX-2,highY-4,5,2,hair);
    b.box(headX-2*d,highY-3,1,3,hair);b.dot(headX+d,highY-1,ink);
    if(p.hair==2||p.hair==4)b.box(headX-1,highY-5,3,2,hair);
}
inline void marker(Screen& b,int x,int y,Ink c){
    int q=y<35?y+7:y-21;
    for(int k=0;k<4;k++)b.box(x-3+k,q+k,7-2*k,1,c);
    b.box(x-5,y+3,11,1,c);b.box(x-3,y+4,7,1,c);
}
inline void scoreboard(Screen& b,const Match& m){
    b.box(0,0,W,14,ink);
    auto& a=clubs[m.club[0]];auto& o=clubs[m.club[1]];
    strip(b,-4,0,66,13,a.kit,5);strip(b,175,0,68,13,o.kit,5);
    b.text(5,3,a.tag,readable(a.kit));b.text(34,3,"ВЫ",readable(a.kit));b.text(51,3,">",readable(a.kit));
    b.text(186,3,"CPU",readable(o.kit));label(b,234,3,o.tag,readable(o.kit));
    b.number(75,3,m.stats[0].score,ice);b.number(165,3,m.stats[1].score,ice);
    b.box(89,1,62,11,navy);
    int s=(m.time+59)/60;char txt[38];snprintf(txt,sizeof(txt),"%dT  %02d:%02d",m.period+1,s/60,s%60);
    b.center(3,txt,s<=10?orange:lemon);
}
inline void board(Screen& b,const Match& m,int k,int t){
    arena(b,k,t);bool replay=m.phase==Goal&&m.replay&&m.timer>=46&&m.timer<46+m.stored*3;
    Pose pose=replay?m.playback():m.pose();
    int order[6]={};
    for(int i=0;i<6;i++){
        int j=i;while(j&&pose.y[order[j-1]]>pose.y[i]){order[j]=order[j-1];--j;}order[j]=i;
    }
    for(int i:order){
        int x=pose.x[i],y=pose.y[i];bool goalie=i%3==0;int team=m.club[side(i)];
        Ink kit=clubs[team].kit,trim=clubs[team].trim;
        if(goalie){trim=ice;kit=side(i)?rgb(21,27,52):rgb(243,45,138);}
        player(b,x,y,m.men[i].id,pose.action[i],kit,trim,goalie);
        if(i==pose.active)marker(b,x,y,lime);
    }
    int x=pose.x[6],y=pose.y[6];
    b.box(x-2,y+3,6,2,dim(ink,28));ballArt(b,x,y,3,t/5);
    if(m.phase==Live&&m.charge){
        b.box(bound(x-12,1,213),y+5,26,4,ink);
        b.meter(bound(x-12,1,213)+1,y+6,24,2,m.charge/36.f,m.charge<28?lemon:orange);
    }
    scoreboard(b,m);b.box(0,123,240,12,ink);
    const auto& a=m.men[pose.active];char s[62];
    snprintf(s,sizeof(s),"%02d %s",a.pro().no,a.pro().name);b.text(4,126,s,ice);
    b.meter(70,127,38,5,a.energy,a.energy<.28f?orange:lime);
    if(replay){b.box(84,15,73,12,ink);b.center(17,"ПОВТОР",lemon);label(b,236,126,"J ПРОПУСТИТЬ",sky);}
    else if(m.phase==Goal){
        strip(b,54,46,129,42,ink,7);b.center(52,m.scoredFor?"ГОЛ CPU":"ГОЛ!",m.scoredFor?orange:lime,2);
        b.center(72,m.scorer<0?"АВТОГОЛ":roster[m.scorer].name,ice);
        if(m.goalAssist>=0){snprintf(s,sizeof(s),"ПАС  %s",roster[m.goalAssist].name);label(b,235,126,s,sky);}
        else label(b,235,126,"J ПРОПУСТИТЬ",sky);
    }else if(m.phase==Ready){
        strip(b,59,38,119,14,ink);b.center(41,m.startTeam?"МЯЧ У СОПЕРНИКА":"ВАШ МЯЧ  >>>",lemon);
        label(b,236,126,"WASD БЕГ   E РЫВОК",fog);
    }else{
        const char* tip=m.ownerSide()==0?"J ПАС  K УДАР  L ХОД":"J СМЕНА  K ОТБОР";
        if(m.b.owner==0)tip="J ПАС  L НА ХОД";
        if(m.hitPost)tip="ШТАНГА!";
        else if(m.charge)tip="W / S  ВЫБОР УГЛА";
        label(b,236,126,tip,m.hitPost?orange:fog);
    }
}
} // namespace trio
