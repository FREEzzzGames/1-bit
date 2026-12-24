#pragma once
#include "Game.h"
namespace rail {
struct Paint {
    Ink black,shade,wall,edge,lit,accent,alt,text,bad;
    Paint(int z,int palette){
        black=rgb(9,9,11);text=rgb(246,246,236);
        accent=zones[z].main;alt=zones[z].detail;bad=rgb(255,66,34);
        if(palette==Acid){
            if(z){alt=zones[z].main;accent=zones[0].main;}
            shade=mix(black,alt,3);wall=mix(black,alt,6);
            edge=mix(black,alt,11);lit=mix(black,alt,18);
        }else if(palette==Neon){
            static constexpr Ink glows[]={rgb(55,241,255),rgb(255,74,179),rgb(255,204,52),rgb(146,158,255)};
            static constexpr Ink second[]={rgb(255,66,163),rgb(71,255,237),rgb(26,242,241),rgb(254,102,211)};
            black=rgb(9,4,22);accent=glows[z];alt=second[z];
            shade=rgb(31,13,51);wall=mix(shade,alt,5);edge=mix(shade,accent,8);lit=mix(shade,accent,16);
        }else{
            black=0;shade=rgb(23,23,23);wall=rgb(52,52,52);edge=rgb(87,87,87);
            lit=rgb(162,162,162);accent=text=0xffff;alt=rgb(208,208,208);bad=0xffff;
        }
    }
};
inline void tag(Screen& b,int x,int y,const char* s,Ink fg,Ink bg,int z=1){
    int w=z*(6*b.length(s)-1);
    b.box(x-w/2-4,y-2,w+8,z*7+4,bg);b.center(y,s,fg,z,x);
}
inline void slant(Screen& b,int x,int y,int n,int w,Ink c){
    for(int i=0;i<n;++i) b.box(x+(n-i)/3,y+i,w,1,c);
}
struct View{
    Screen& b;const Game& g;Shot s;Paint p;
    int t,z,h,vp;
    float bank,lift,roll,shift;
    Segment current,next,far;
    View(Screen& screen,const Game& game,Shot shot):
        b(screen),g(game),s(shot),p(zoneFor(s.index),game.data.palette){
        t=g.timer;z=zoneFor(s.index);
        roll=s.tilt;h=48+ir(s.rise*3.f+s.duck*8.f+(g.patrol?g.desk.pitch*6:0));
        bank=roll*.075f;lift=70+24*s.rise-20*s.duck;shift=s.side*28;
        current=segment(g.data.seed,s.index);next=segment(g.data.seed,s.index+1);far=segment(g.data.seed,s.index+2);
        vp=120-int(roll*14)+int(current.bend*sinf(s.pos*.09817f)*10);
        if(s.pose==WIPEOUT){
            h+=int(sinf((WIPE_TICKS-g.live.wipe)*.115f)*19);
            bank+=.27f*sinf(g.live.wipe*.116f);vp+=(g.live.wipe%3-1)*3;
        }
    }
    void skyline(){
        b.clear(p.black);
        int sx=vp+38-int(roll*11),sy=h-12;
        for(int i=0;i<42;i++){
            int y=16+(i*17)%36;
            b.box(0,y,W,1,mix(p.black,p.edge,bound((y+6-h+32)*21/36,0,22)));
        }
        for(int i=0;i<33;i++){
            uint32_t u=hash32(i+2191);
            b.dot(int((u%240)+240-int(roll*6))%240,15+int(u>>12)%31,i%4?p.edge:p.text);
        }
        if(z==3){
            b.disc(sx,sy,19,p.alt);b.disc(sx-5,sy-3,18,p.shade);b.ring(sx,sy,21,p.lit);
            b.line(sx-30,sy+11,sx+29,sy-11,p.text);b.line(sx-30,sy+12,sx+29,sy-10,p.edge);
        }else{
            int rad=z==1?20:17;
            b.disc(sx,sy,rad,z==0?p.accent:p.alt);
            for(int j=0;j<7;j++)b.box(sx-rad-1,sy+j*3,rad*2+2,j<3?1:2,p.black);
            if(z==2){
                for(int j=0;j<4;j++)b.box(sx-24+(j*11+t/6)%18,sy+j*7-13,17,1,p.text);
            }
        }
        if(z==3)return;
        // Two moving skyline layers, foreground windows and roof antennas.
        for(int layer=0;layer<2;layer++){
            int w=layer?17:10;
            int slide=int((vp-120)*(.6f+layer*.8f))-int(roll*4);
            for(int i=-5;i<31;i++){
                uint32_t u=hash32(i+55+z*541+layer*31);
                int x=w*i+slide;
                if(x>W||x+w<0)continue;
                int top=h+4+layer*6-int(u%20)+int((x-120)*bank);
                if(abs(x-120)<35)top+=9;
                if(layer&&abs(x-120)>72)top-=int((u>>4)%16);
                Ink c=layer?p.black:p.wall;
                b.box(x,top,w-1,122-top,c);
                b.box(x,top,w-1,1,layer?p.edge:p.lit);
                b.box(x+w-4,top+1,3,111-top,layer?p.shade:p.edge);
                if(u&4){b.box(x+3,top-6,1,7,p.edge);b.dot(x+3,top-6,(t/27+i)%4?p.lit:p.alt);}
                if(layer&&z!=0&&u%3==0)b.box(x+2,top+4,2,12,p.alt);
                for(int j=0;j<6;j++){
                    int y=top+j*4+4;
                    if((u>>(j+9))&1)b.box(x+4,y,layer?5:3,1,j==2&&u%3?p.lit:p.edge);
                    if(layer&&((u>>j)&1))b.box(x+10,y,2,1,j==0?p.accent:p.wall);
                }
            }
        }
        if(z==0){
            int x=vp-62;
            b.box(x,25,3,30,p.shade);b.box(x-13,29,44,2,p.edge);
            b.line(x-12,28,x,21,p.lit);b.line(x,21,x+30,29,p.lit);
            b.line(x+25,31,x+25,40,p.edge);b.box(x+23,39,5,3,p.shade);
            b.dot(x,21,p.accent);
        }
        if(z==1)for(int j=0;j<24;j++){
            int x=int(hash32(j)%240),y=18+(t*3+j*31)%82;b.line(x,y,x-2,y+5,p.edge);
        }
    }
    void surroundings(){
        if(z==3){
            for(int i=0;i<16;i++){
                float a=i*tau/16+roll*.17f;V c{float(vp),float(h)};
                b.seg(c+polar(a,8),c+polar(a,155),i%4?p.wall:p.alt);
            }
            for(int j=12;j>=0;j--){
                float d=(j+1)*4.f-fmodf(s.pos,4.f);
                int r=ir(560/(4+d));b.ring(vp,h,r,j%2?p.lit:p.wall);
                if(j%3==0)b.ring(vp,h,r+1,p.accent);
            }
        }else{
            // The projections of the parapets are rasterised in distance order.
            for(int dir:{-1,1}){
                int prev=vp;
                for(int j=0;j<=74;j++){
                    int x=vp+dir*(9+j*2);
                    if(x<0||x>=240)break;
                    int y=h+5+j+int((x-vp)*bank);
                    int n=abs(x-prev);
                    int l=dir<0?x:prev;
                    b.box(l,y,n+1,129-y,p.shade);
                    b.box(l,y,n+1,1,p.edge);
                    if(z!=2)b.box(l,y+6,n+1,2,p.black);
                    if(j%7==3)b.box(l,y+2,2,3,p.lit);
                    prev=x;
                }
                for(int i=13;i>=1;i--){
                    float d=i*4.f-fmodf(s.pos,4.f);
                    float sc=5.f/(5.f+d);
                    int x=vp+dir*ir(178*sc),y=h+ir(85*sc)+int((x-vp)*bank);
                    int l=ir(51*sc),w=1+int(9*sc);
                    if(z==2){
                        b.line(vp+dir*9,h,x,y,p.edge);
                        b.box(x-w/2,y-l,w,l*2,p.wall);b.box(x-w/2,y-l,w,2,p.alt);
                        b.line(x,y-l,x-dir*ir(sc*15),y-l-ir(sc*10),p.accent);
                    }else{
                        b.box(x-w/2,y-l,w,l,p.black);b.box(x-w/2,y-l,w,2,p.lit);
                        b.box(x-w/2,y-l+3,w,2,p.accent);
                        if(z==1&&i%3==0)b.box(x,y-l*2,2,l,p.alt);
                    }
                }
            }
        }
    }
    struct Proj{int x,y;float sc;};
    Proj project(float d)const{
        float sc=5.8f/(5.8f+d);
        float curve=current.bend*sinf(.095f*d)*(1-sc)*13.f;
        int x=ir(vp+(120-vp-shift)*sc+curve);
        int y=ir(h+lift*sc+bank*(x-vp));
        return {x,y,sc};
    }
    void rail(){
        int last=0;
        for(int j=0;j<86;j++){
            float norm=(j+1)/lift;
            if(norm>1.45f)break;
            float d=5.8f*(1.f/norm-1.f);
            if(d>68)continue;
            float world=d+s.pos;
            const Segment& e=world>=SPAN*2?far:world>=SPAN?next:current;
            if(world>=SPAN)world-=SPAN;
            if(world>=SPAN)world-=SPAN;
            int x=project(d).x;
            int w=ir(42*norm)+1;
            int y=h+j+int(bank*(x-vp));
            int thickness=bound(y-last,1,2);last=y;
            if(y>=H)break;
            bool hole=e.kind==Gap&&e.on(world);
            bool boost=e.kind==Node&&e.on(world);
            bool warning=e.kind==Gap&&world>=e.start-1.6f&&world<e.start;
            int track=int((world+32.f)*8);
            int k=ir(3*norm)+1;
            if(hole){
                if(world<e.start+.42f||world>e.end-.39f)b.box(x-w,y,2*w,thickness,p.bad);
                continue;
            }
            b.box(x-w-3,y,2*w+7,thickness,p.black);
            b.box(x-w,y,2*w+1,thickness,boost?p.wall:track%32<2?p.edge:p.shade);
            b.box(x-w,y,k,thickness,warning?p.bad:p.accent);
            b.box(x+w-k+1,y,k,thickness,warning?p.bad:p.accent);
            b.box(x-w+k,y,1,thickness,p.text);b.box(x+w-k,y,1,thickness,p.text);
            for(int dir:{-1,1}){
                int l=x+dir*ir(28*norm);
                b.box(l,y,k/2+1,thickness,p.edge);
                if(track%16<6)b.box(l-dir*ir(5*norm),y,k,thickness,p.lit);
                if(boost){
                    int away=ir(norm*2.7f*(track%12));
                    b.box(x+away*dir,y,k+1,thickness,p.accent);
                }
                if(warning&&track%8<4)b.box(x+dir*w/2-k,y,w/2,thickness,p.bad);
            }
            if(!boost)b.box(x-k/2,y,k,thickness,track%16<9?p.accent:p.edge);
        }
    }
    void obstacle(const Segment& e,float d){
        if(d<-.45f||d>52)return;
        auto proj=project(d);int x=proj.x,y=proj.y;float sc=proj.sc;
        int w=ir(45*sc),height=ir(82*sc),k=1+ir(3*sc);
        int tx=x+ir(e.target*28*sc);
        if(e.kind==Gate){
            int ww=ir(17*sc)+2;
            for(int dir:{-1,1}){
                int l=tx+dir*ww;
                b.box(l-k-1,y-height,k*2+3,height,p.black);
                b.box(l-k,y-height,2*k+1,height,p.accent);
                b.box(l-k,y-height+k,2*k+1,2*k,p.black);
                b.box(l-k,y-3*k,2*k+1,k,p.black);
                b.line(l,y-height,tx,y-height-ww/2,p.accent);
                b.box(l-k-2,y-k,2*k+5,k,p.alt);
            }
            int u=y-ir(31*sc);
            b.line(tx-ww/2,u-ww/4,tx,u+ww/4,p.text);b.line(tx+ww/2,u-ww/4,tx,u+ww/4,p.text);
        }else if(e.kind==Bar){
            int cy=y-ir(42*sc),hh=ir(29*sc)+2;
            b.box(x-w-1,cy-hh-1,2*w+3,hh+3,p.black);
            b.box(x-w,cy-hh,2*w+1,hh,p.bad);
            for(int i=-w;i<w-k*2;i+=k*4){
                for(int j=0;j<hh;j++)if(i+j/2+k<w)b.box(x+i+j/2,cy-j-1,2*k,1,p.black);
            }
            b.box(x-w,cy,2*w+1,1,p.text);
            for(int dir:{-1,1}){
                b.box(x+dir*w-1,cy,3,y-cy,p.lit);
                b.line(x+dir*k*2,cy+3,x,cy+3+2*k,p.text);
            }
        }else if(e.kind==Relic){
            int cy=y-ir(36*sc)+int(sinf(t*.14f)*2);
            int a=2+ir(18*sc),u=1+ir(a*(.38f+.52f*fabsf(sinf(t*.075f))));
            b.ring(tx,cy,a+3,p.edge);
            for(int j=-a;j<=a;j++){
                int r=u*(a-abs(j))/a;
                b.box(tx-r,cy+j,r+1,1,p.text);b.box(tx,cy+j,r+1,1,p.accent);
            }
            b.box(tx-2,cy,5,1,p.black);b.box(tx,cy-2,1,5,p.black);
        }else{
            Ink c=e.kind==Gap?p.bad:p.accent;
            for(int dir:{-1,1}){
                int l=x+dir*w;
                b.box(l-k,y-6*k,k*2,6*k,c);
                b.line(l,y-6*k,l-dir*4*k,y-3*k,c);
                b.line(l-dir*4*k,y-3*k,l,y,c);
            }
        }
    }
    void motion(){
        if(s.pose!=GRIND_BOOST&&s.pose!=AIRBORNE&&s.pose!=WIPEOUT)return;
        for(int i=0;i<18;i++){
            unsigned u=hash32(i+921);
            int sign=i&1?1:-1;int l=24+int((t*4u+u)%94);
            int y=h-30+int((u>>4)%101);
            int x=120+sign*l;
            Ink c=s.pose==WIPEOUT?p.bad:s.pose==GRIND_BOOST?p.accent:p.lit;
            b.line(x,y,x+sign*(l/6),y+(y-h)/6,i%3?c:p.text);
        }
    }
    void board(){
        int x=120+int(s.tilt*6),y=105-ir(s.rise*6)+ir(s.duck*5);
        // Foreshortened nose with a cut-out centre and visible truck bolts.
        for(int i=0;i<28;i++){
            int w=bound(9+i*2,0,21)+i/3;
            int a=x-int(i*s.tilt*.28f);
            b.box(a-w-1,y+i,w*2+3,1,p.black);
            b.box(a-w,y+i,w*2+1,1,i<2?p.text:p.wall);
            if(i>=2)b.box(a-w+2,y+i,2*w-3,1,p.black);
            if(i>2&&i<14)b.box(a-1,y+i,3,1,s.pose==GRIND_BOOST?p.alt:p.accent);
            if(i>6)for(int d:{-1,1})b.box(a+d*(i/2+1),y+i,2,1,p.accent);
        }
        for(int dx:{-10,10})for(int dy:{7,12})b.box(x+dx,y+dy,2,2,p.lit);
    }
    void draw(){
        skyline();surroundings();rail();
        obstacle(far,far.start+2*SPAN-s.pos);
        obstacle(next,next.start+SPAN-s.pos);
        obstacle(current,current.start-s.pos);
        motion();board();
        if(g.glitch||(s.pose==WIPEOUT&&g.live.wipe>16)||(z==2&&t%194<3)){
            for(int j=0;j<4;j++){
                int y=22+int(hash32(t+j*57)%87);
                int dx=(t+j)%8+4;
                for(int x=239;x>=dx;x--)b.dot(x,y,b.pix[b.offset(x-dx,y)]);
                b.box((j*47+t)%220,y+1,11,1,j%2?p.alt:p.accent);
            }
        }
    }
};
inline void logo(Screen& b,int y,const Paint& p){
    // Each italic letter is cut from the device's pixel font.
    const char* text="RAIL//POV";
    int x=14;
    for(int i=0;text[i];i++){
        const auto* col=b.glyph(text[i]);
        int sx=text[i]=='/'?3:4;
        for(int j=0;j<7;j++)for(int k=0;k<5;k++)if(col[k]&(1<<j)){
            b.box(x+k*sx+6-j,y+j*3,sx+1,3,i==4||i==5?p.accent:p.text);
        }
        x+=sx*6-(sx==3?1:0);
    }
}
inline void statusBar(Screen& b,const Game& g,const View& v){
    auto& p=v.p;auto& s=v.s;auto& e=v.current;
    char txt[52];
    b.box(0,0,W,15,p.black);
    b.box(0,14,W,1,p.wall);
    for(int i=0;i<4;i++)b.box(3+5*i,3,3,8,i==v.z?p.accent:g.data.open&(1<<i)?p.lit:p.wall);
    b.text(27,4,zones[v.z].name,p.text);
    if(g.patrol)snprintf(txt,sizeof(txt),"IDLE / %02d",v.z+1);
    else if(g.tape.playing)snprintf(txt,sizeof(txt),"REPLAY // %02d",s.combo);
    else if(g.data.score>99999999)snprintf(txt,sizeof(txt),"%lluK",static_cast<unsigned long long>(g.data.score/1000));
    else snprintf(txt,sizeof(txt),"%07lu",static_cast<unsigned long>(g.data.score));
    b.text(237-6*b.length(txt),4,txt,p.accent);
    if(!g.patrol&&!g.tape.playing){
        float mult=(1.f+bound(int(s.combo/4),0,7))*(1.f+(s.pose==GRIND_BOOST?g.live.grind*3.f:0));
        snprintf(txt,sizeof(txt),"X%d.%d",int(mult),int(mult*10)%10);
        tag(b,133,4,txt,p.black,p.accent);
        if(s.combo){
            snprintf(txt,sizeof(txt),"%02d",s.combo);tag(b,219,22,txt,p.accent,p.black,2);
        }
    }
    b.box(0,122,W,13,p.black);b.box(0,122,W,1,p.wall);
    int l=ir(38*s.side);
    b.box(6,128,78,2,p.edge);b.box(42,126,6,6,p.lit);b.box(5,126,2,6,p.bad);b.box(83,126,2,6,p.bad);
    if((e.kind==Gate||e.kind==Relic)&&s.pos<e.start){
        int target=45+ir(e.target*38);
        b.box(target-8,127,17,4,p.accent);
    }
    b.box(42+l,124,6,10,p.black);b.box(43+l,125,4,8,fabsf(s.side)>.85f?p.bad:p.text);
    b.text(162,125,"HOT",p.lit);
    for(int j=0;j<10;j++)b.box(183+5*j,126,4,6,(s.heat*10>j)?(j>6?p.bad:p.accent):p.wall);
    if(g.patrol)snprintf(txt,sizeof(txt),"%02d/16",countBits(g.data.relics));
    else snprintf(txt,sizeof(txt),"%lum",static_cast<unsigned long>((uint64_t(s.index)*32+uint32_t(s.pos))%1000000));
    b.center(125,txt,p.text);
    if(g.tape.playing){
        b.box(0,120,W*(g.tape.total-g.tape.playing)/g.tape.total,2,p.accent);
        if(s.mark!=None)tag(b,120,21,labels[s.mark],p.black,p.accent);
    }else if(g.patrol){
        if(!g.locked&&g.idleTicks%570<240){
            b.box(0,24,240,31,p.black);logo(b,29,p);
            slant(b,5,27,6,2,p.accent);slant(b,229,45,6,2,p.accent);
        }
        if(!g.calibrating&&!g.sensorError){
            const char* key=ACTION_BUTTON==Button::Space?"SPACE / RIDE":ACTION_BUTTON==Button::G0?"G0 / RIDE":"ENTER / RIDE";
            if(!g.locked&&g.idleTicks%570<325)tag(b,120,93,key,p.black,p.accent);
            else if(g.idleTicks%570>=420){
                snprintf(txt,sizeof(txt),"BEST %d   P%02d   %llu PT",g.data.best,g.data.prestige,static_cast<unsigned long long>(g.data.score));
                tag(b,120,96,txt,p.text,p.black);
            }
        }
    }else{
        float d=e.start-s.pos;float eta=d/zones[v.z].speed;
        const char* hint="";
        Ink back=p.black,front=p.text;
        if(s.pose==WIPEOUT){tag(b,120,53,labels[g.message],p.black,p.bad,2);}
        else if(s.pose==AIRBORNE){
            hint=g.live.landWindow()?"TAP NOW":"AIR";
            if(g.live.landWindow()){back=p.accent;front=p.black;}
            int y=106;
            float remaining=g.live.remaining();
            b.box(89,y,62,3,p.black);b.box(90,y+1,ir(60*bound(remaining/g.live.flight,0.f,1.f)),1,p.accent);
        }else if(s.pose==GRIND_BOOST){
            hint=s.heat>.66f?"RELEASE":"BOOST";
            back=s.heat>.66f?p.bad:p.accent;front=p.black;
        }else if(!g.live.handled&&eta<1.46f){
            switch(e.kind){
              case Gate:case Relic:
                hint=fabsf(s.side-e.target)<.26f?(e.kind==Gate?"ON LINE":"COLLECT"):s.side<e.target?"RIGHT >":"< LEFT";break;
              case Gap:hint=eta<.49f?"TAP":"GAP";break;
              case Bar:hint=eta<.69f?"DUCK":"LOW BAR";break;
              case Node:hint=eta<.44f?"HOLD":"NODE";break;
            }
            if(eta<.49f){back=e.kind==Bar?p.bad:p.accent;front=p.black;}
        }
        if(*hint)tag(b,120,93,hint,front,back);
        if(s.mark!=None&&s.pose!=WIPEOUT){
            if(s.mark==Artifact)snprintf(txt,sizeof(txt),"ARTIFACT %02d/16",countBits(g.data.relics));
            else if(s.mark==Unlocked)snprintf(txt,sizeof(txt),"// %s",zones[v.z].name);
            else snprintf(txt,sizeof(txt),"%s",labels[s.mark]);
            tag(b,120,22,txt,p.black,p.accent);
        }
    }
    if(g.sensorError)tag(b,120,70,"IMU / C RETRY",p.black,p.bad);
    else if(g.calibrating){
        tag(b,120,69,"HOLD STILL",p.black,p.accent);
        b.box(86,80,68,4,p.black);b.box(87,81,g.cal*66/48,2,p.accent);
    }else if(g.resetHold){
        tag(b,120,69,"HOLD R / PRESTIGE",p.black,p.bad);
        b.box(86,80,68,4,p.black);b.box(87,81,g.resetHold*66/RESET_TICKS,2,p.bad);
    }else if(g.noticeTicks){
        if(!strcmp(g.notice,"VOLUME")){snprintf(txt,sizeof(txt),"VOL %d/7",g.data.volume);tag(b,120,69,txt,p.black,p.text);}
        else tag(b,120,69,g.notice,p.black,p.text);
    }
}
inline void render(Screen& b,const Game& g){
    Shot s=g.tape.playing?g.tape.frame():snapshot(g.patrol?g.demo:g.live,g.patrol?None:g.message);
    View v(b,g,s);v.draw();statusBar(b,g,v);
    if(g.data.invert)for(auto& x:b.pix)x^=0xffffu;
}
} // namespace rail
