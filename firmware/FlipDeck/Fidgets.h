#pragma once
#include "Common.h"

namespace flip {
struct Pops {
    int col=2,row=3,level=1,left=35,star=0,cool=0,repeat=0,ring=0;
    uint8_t popped[35]{};
    bool held=false;
    V pos(int i)const{return {19.f+24*(i%5),46.f+24*(i/5)};}
    void tick(Session& s,const Input& in){
        if(!left){
            if(--cool<=0){
                ++level;left=35;memset(popped,0,sizeof(popped));star=s.rng.pick(35);held=false;
            }
            return;
        }
        for(auto& k:popped)if(k>1)--k;
        if(ring>0)--ring;
        if(cool>0)--cool;
        float dx=in.dx(),dy=in.dy();
        bool moving=fabsf(dx)>.32f||fabsf(dy)>.32f;
        if(!moving)repeat=0;
        else if(in.hit(Left|Right|Up|Down)||--repeat<=0){
            if(fabsf(dx)>fabsf(dy))col=bound(col+(dx>0?1:-1),0,4);
            else row=bound(row+(dy>0?1:-1),0,6);
            repeat=18-int(fmaxf(fabsf(dx),fabsf(dy))*6);
        }
        if(in.shake&&!cool){star=s.rng.pick(35);while(popped[star])star=(star+1)%35;cool=24;}
        int i=row*5+col;
        if(!popped[i]&&in.on(Fire|OK)){
            bool bonus=i==star;popped[i]=18;--left;ring=17;
            s.gain(bonus?35:10,pos(i),bonus?gold:s.a,bonus?1110:290+row*58+col*13,bonus?16:6);
            if(!left){s.gain(140,{67,120},s.b,1420,24);cool=78;}
            else if(bonus){do{star=s.rng.pick(35);}while(popped[star]);}
        }
    }
    void draw(Screen& d,const Session& s)const{
        for(int i=0;i<35;i++){
            V p=pos(i);int x=ir(p.x),y=ir(p.y);Ink c=(i==star?gold:mix(d.a,d.b,(i/5)*5));
            d.disc(x,y+1,11,dim(c,7));d.ring(x,y,10,dim(c,15));
            if(!popped[i]){
                d.disc(x,y,9,dim(c,15));d.disc(x,y-2,7,c);
                d.line(x-5,y-4,x-2,y-7,ice);d.box(x-2,y-7,3,1,ice);
                if(i==star)d.diamond(x,y-1,4,dark);
            }else{
                d.disc(x,y,8,dark);d.line(x-3,y+7,x+3,y+7,dim(c,18));
                if(popped[i]>1)d.ring(x,y,18-popped[i]+1,dim(c,popped[i]));
            }
        }
        int cx=19+col*24,cy=46+row*24;
        for(int a=-1;a<=1;a+=2)for(int b=-1;b<=1;b+=2){
            d.line(cx+a*11,cy+b*6,cx+a*11,cy+b*11,ice);
            d.line(cx+a*6,cy+b*11,cx+a*11,cy+b*11,ice);
        }
        d.text(9,209,"СЛОЙ",gray);d.number(44,209,level,ice);
        d.meter(57,210,69,5,1-left/35.f,d.a);s.sparks(d);
        if(!left)banner(d,109,"ОТЛИЧНО!",d.b);
        footer(d,"НАКЛОН + ПРОБЕЛ",d.b);
    }
};
struct Spin {
    float angle=0,rate=0,turns=0,wind=0;
    int side=0,combo=0,timer=0,limit=0,peak=0;
    void tick(Session& s,const Input& in){
        if(limit>0)--limit;
        if(timer>0&&!--timer)combo=0;
        int tap=in.hit(Left)?1:in.hit(Right)?2:0;
        if(tap){
            bool good=tap!=side;
            combo=good?bound(combo+1,1,12):0;timer=87;side=tap;
            rate+=good?7.f+combo*.64f:1.6f;
            V p={tap==1?14.f:120.f,118};
            s.burst(p,good?s.b:s.a);s.event(345+combo*53,32,good?s.b:s.a);
        }
        if(in.shake&&!limit){rate+=15;limit=66;s.event(650,55,s.b);}
        wind+=(in.wind-wind)*.1f;
        rate+=step*(bound((fabsf(in.twist)-39.f)*.21f,0.f,86.f)+wind*104);
        rate=bound(rate*(in.on(Fire|OK)?.935f:.9964f)-.005f,0.f,120.f);
        angle+=rate*step;
        if(angle>=tau){
            angle-=tau;turns+=1;
            s.score=bound(s.score+1+combo,0,9999999);
            if((int(turns)%10)==0)s.event(560+ir(rate)*5,26,s.a);
        }
        peak=bound(ir(rate*60/tau),peak,1200);
    }
    void draw(Screen& d,const Session& s)const{
        d.stars();V ctr{67,113};int rpm=ir(rate*60/tau);
        d.number(52,30,rpm,ice,2,4);d.text(86,37,"RPM",d.b);
        for(int i=0;i<44;++i){
            float phi=2.14f+5.1f*i/43;bool hot=i*120.f<rate*44;
            d.seg(ctr+polar(phi,55),ctr+polar(phi,i%5?58:61),hot?mix(d.b,d.a,i*32/44):grid);
        }
        d.ring(67,113,51,dim(d.b,8));
        for(int i=0;i<3;i++){
            float phase=angle+i*tau/3;Ink c=i?d.a:d.b;
            for(int j=5;j>=1;--j){
                V v=ctr+polar(phase-j*rate*.0028f,33);
                d.ring(ir(v.x),ir(v.y),16,dim(c,16-j*3));
            }
            V v=ctr+polar(phase,33);int x=ir(v.x),y=ir(v.y);
            d.tube(ctr,v,10,dim(c,14));d.tube(ctr,v,8,c);
            d.disc(x,y,16,dim(c,24));d.ring(x,y,16,ice);d.disc(x,y,11,dark);
            d.ring(x,y,9,c);d.ring(x,y,6,dim(c,13));d.dot(x,y,ice);
        }
        d.disc(67,113,15,dark);d.neon(67,113,13,d.b);
        d.ring(67,113,8,gray);d.diamond(67,113,5,ice);
        d.text(13,182,"A",side==1?gray:d.b,2);d.text(112,182,"D",side==2?gray:d.b,2);
        d.center(179,"МАКС",gray);d.number(67,191,peak,d.a);
        if(s.mic){d.text(8,208,"MIC",red);d.meter(34,209,92,5,wind,mint);}
        else{d.text(8,208,"СЕРИЯ",gray);d.meter(44,209,82,5,combo/12.f,d.b);}
        s.sparks(d);footer(d,s.mic?"V ВЫКЛ  ПРОБЕЛ СТОП":"V МИКР.  ПРОБЕЛ СТОП",d.b);
    }
};

struct Maze {
    static constexpr int cols=6,rows=10,n=60,cell=19;
    uint8_t walls[n]{};
    int jewels[3]={},level=0,found=0,clock=0,win=0;
    V p{},v{};
    static V at(int i){return {20.f+cell*(i%cols),36.f+cell*(i/cols)};}
    void build(Rng& rng){
        ++level;found=clock=win=0;p=at(0);v={};memset(walls,15,sizeof(walls));
        // Iterative depth-first traversal makes a connected perfect maze.
        int stack[n]={},top=0;bool used[n]={true};
        while(top>=0){
            int i=stack[top],valid[4],count=0;
            const int near[]={i-cols,i+1,i+cols,i-1};
            const bool ok[]={i>=cols,i%cols<cols-1,i<n-cols,i%cols>0};
            for(int j=0;j<4;++j)if(ok[j]&&!used[near[j]])valid[count++]=j;
            if(!count){--top;continue;}
            int d=valid[rng.pick(count)],k=near[d];
            walls[i]&=~(1<<d);walls[k]&=~(1<<((d+2)%4));
            stack[++top]=k;used[k]=true;
        }
        for(int j=0;j<3;++j)jewels[j]=rng.pick(16)+j*18+3;
    }
    void coll(V a,V b){
        V u=b-a,q=a+u*bound((p-a).dot(u)/u.len2(),0.f,1.f);
        V d=p-q;
        if(d.len2()<4.6f*4.6f){
            V norm=d.unit();p=q+norm*4.61f;
            float vn=v.dot(norm);if(vn<0)v=v-norm*(vn*1.25f);
        }
    }
    void tick(Session& s,const Input& in){
        if(win>0){if(--win==0)build(s.rng);return;}
        ++clock;float drag=in.on(Fire|OK)?.80f:.965f;
        v=(v+V{in.dx(),in.dy()}*(step*483))*drag;
        p=p+v*step;
        for(int i=0;i<n;++i){
            V c=at(i);if(fabsf(c.x-p.x)>16||fabsf(c.y-p.y)>16)continue;
            V a=c-V{9.5f,9.5f},b=c+V{9.5f,9.5f};
            if(walls[i]&1)coll(a,{b.x,a.y});
            if(walls[i]&8)coll(a,{a.x,b.y});
            if((i%cols)==cols-1)coll({b.x,a.y},b);
            if(i>=n-cols)coll({a.x,b.y},b);
        }
        for(auto& j:jewels)if(j>=0&&(at(j)-p).len2()<52){
            s.gain(100,p,gold,750+found*165);++found;j=-1;
        }
        if(found==3&&(at(n-1)-p).len2()<50){
            s.gain(300+bound(900-clock/12,0,900),p,s.b,1490,24);win=100;
        }
    }
    void draw(Screen& d,const Session& s)const{
        d.box(10,26,116,192,panel);
        for(int i=0;i<n;++i){
            V c=at(i);int x=int(c.x)-10,y=int(c.y)-10;
            Ink w=mix(d.a,d.b,(i/cols)*3);
            if(walls[i]&1)d.box(x,y,21,2,w);
            if(walls[i]&8)d.box(x,y,2,21,w);
            d.dot(x+10,y+10,grid);
        }
        d.box(124,26,2,192,d.b);d.box(10,216,116,2,d.b);
        for(int j:jewels)if(j>=0){
            V q=at(j);d.diamond(ir(q.x),ir(q.y),5,gold);d.diamond(ir(q.x),ir(q.y),2,ice);
        }
        V goal=at(n-1);
        d.rect(ir(goal.x)-6,ir(goal.y)-6,13,13,found==3?mint:red);
        d.center(ir(goal.y)-3,found==3?">":"X",found==3?mint:red,1,ir(goal.x));
        d.neon(ir(p.x),ir(p.y),4,d.b);d.jewel(ir(p.x),ir(p.y),3,ice);s.sparks(d);
        if(win)banner(d,110,"ВЫХОД НАЙДЕН",mint);
        footer(d,found==3?"ВЫХОД ВНИЗУ СПРАВА":"НАКЛОН  ПРОБЕЛ ТОРМОЗ",d.a);
    }
};

// Granular automaton. Each grain moves at most once in a sweep, in any gravity direction.
struct Glass {
    static constexpr int cols=61,rows=89,gate=43,target=320;
    static constexpr uint8_t solid=31;
    uint8_t sand[rows][cols]{};
    int level=0,count=0,cup=30,win=0,stir=0;
    bool closed=true;
    void fill(Rng& rng){
        ++level;count=win=stir=0;closed=true;memset(sand,0,sizeof(sand));
        cup=level==1?30:(level%2==0?13:47);
        for(int y=0;y<rows;y++){
            for(int x=0;x<cols;x++){
                int dx=x>30?x-30:30-x;
                if(y==0||y==rows-1||x==0||x==cols-1||
                  (dx>4&&((dx+y==48)||(dx+y==49)||(y-dx==38)||(y-dx==39))))
                    sand[y][x]=solid;
                else if(y>=4&&y<17&&x>=8&&x<53)sand[y][x]=1+(y/3+rng.pick(3))%7;
            }
        }
    }
    bool slide(int x,int y,int dx,int dy){
        int u=x+dx,v=y+dy;
        if(sand[v][u]||(closed&&v==gate&&u>=26&&u<=34))return false;
        if(dx&&dy&&sand[y][u]==solid&&sand[v][x]==solid)return false;
        sand[v][u]=sand[y][x]|128;sand[y][x]=0;return true;
    }
    void tick(Session& s,const Input& in){
        if(win>0){if(--win==0)fill(s.rng);return;}
        if(in.hit(Fire|OK)){
            closed=!closed;s.event(closed?320:600,38,s.b);
        }
        if(in.shake||in.hit(Flip)){stir=28;s.event(180,45,s.a);}
        if(s.ticks&1)return;
        float gx=in.dx(),gy=in.dy()+.44f;
        if(stir>0){--stir;gx=s.rng.noise();gy=-.84f;}
        int dx=gx>0?1:-1,dy=gy>0?1:-1;
        bool horiz=fabsf(gx)>fabsf(gy);
        float tilt=horiz?fabsf(gy)/(fabsf(gx)+.001f):fabsf(gx)/(fabsf(gy)+.001f);
        int sx=horiz?dx:0,sy=horiz?0:dy;
        int dir=s.rng.pick(2)?1:-1;
        int start=count;
        for(int k=1;k<rows-1;k++){
            int y=dy>0?rows-1-k:k;
            for(int i=1;i<cols-1;i++){
                int x=dir>0?i:cols-1-i;
                uint8_t c=sand[y][x];if(!c||c>=solid)continue;
                if(y>=rows-4&&x>=cup-9&&x<=cup+9){
                    sand[y][x]=0;++count;if(count%4==0)++s.score;continue;
                }
                if(s.rng.pick(100)<int(tilt*100)&&slide(x,y,dx,dy))continue;
                if(slide(x,y,sx,sy))continue;
                int slip=tilt>.29f?(horiz?dy:dx):(s.rng.pick(2)?1:-1);
                int ux=horiz?0:slip,uy=horiz?slip:0;
                if(slide(x,y,sx+ux,sy+uy))continue;
                if(tilt>.33f&&slide(x,y,ux,uy))continue;
                if(tilt<.42f)slide(x,y,sx-ux,sy-uy);
            }
        }
        for(auto& row:sand)for(auto& cell:row)cell&=127;
        if(count>=target){s.gain(240,{float(7+cup*2),199},s.b,1110,26);win=84;}
        else if(count/24>start/24)s.event(480+count,25,s.b);
    }
    void draw(Screen& d,const Session& s)const{
        Ink tones[8]={};
        for(int i=1;i<=7;++i)tones[i]=mix(d.a,d.b,(i-1)*5);
        for(int y=0;y<rows;++y)for(int x=0;x<cols;++x){
            int c=sand[y][x];
            if(c)d.box(7+2*x,25+2*y,2,2,c==solid?dim(ice,15):tones[c]);
        }
        if(closed)d.box(59,25+gate*2,18,3,red);
        else{d.box(55,25+gate*2,4,3,mint);d.box(77,25+gate*2,4,3,mint);}
        int cx=8+cup*2;
        d.box(cx-19,197,38,5,d.b);d.box(cx-16,197,32,1,ice);
        d.center(108,closed?"X":">",ice,1,21);
        d.text(8,210,closed?"ЗАКР":"ОТКР",closed?red:mint);d.meter(39,211,89,5,count/float(target),d.b);
        s.sparks(d);
        if(win)banner(d,102,"СОБРАНО!",d.a);
        footer(d,"ПРОБЕЛ ЗАТВОР  F ВВЕРХ",d.a);
    }
};
struct Echo {
    uint8_t sequence[64]{};
    int size=1,idx=0,lit=-1,time=54,phase=0,hearts=3,last=-1,stage=0;
    // 0 prepare, 1 tone, 2 gap, 3 player, 4 round won, 5 miss
    static V pad(int i){return {float(37+60*(i%2)),float(84+63*(i/2))};}
    static Ink color(int i){const Ink c[]={red,cyan,gold,mint};return c[i];}
    void play(Session& s,int i){
        const int notes[]={330,415,494,660};
        lit=i;s.event(notes[i],155,color(i));s.flash=21;s.burst(pad(i),color(i),7);
    }
    void tick(Session& s,const Input& in){
        if(time>0)--time;
        if(phase==3){
            if(!time)lit=-1;
            int k=-1;const uint32_t dirs[]={Left,Right,Up,Down};
            for(int i=0;i<4;i++)if(in.hit((Key1<<i)|dirs[i])){k=i;break;}
            if(k<0)return;
            if(k!=sequence[idx]){
                last=sequence[idx];phase=5;time=90;lit=k;--hearts;
                s.event(110,200,red);s.burst(pad(k),red);return;
            }
            play(s,k);s.score=bound(s.score+15*(stage+1),0,9999999);time=18;
            if(++idx==size){phase=4;time=72;s.burst(pad(k),gold,23);}
            return;
        }
        if(time>0){if(phase==4&&time<51)lit=-1;return;}
        if(!hearts){s.finished=true;return;}
        switch(phase){
            case 4:
                ++stage;
                if(size>=64){size=1;sequence[0]=s.rng.pick(4);}
                else sequence[size++]=s.rng.pick(4);
                phase=0;time=29;break;
            case 5:phase=0;time=42;lit=-1;break;
            case 0:
            case 2:
                if(phase==0)idx=0;
                play(s,sequence[idx]);phase=1;time=bound(46-stage,25,46);break;
            case 1:
                lit=-1;
                if(++idx==size){phase=3;idx=0;time=0;}
                else{phase=2;time=17;}
                break;
        }
    }
    void draw(Screen& d,const Session& s)const{
        d.stars();d.center(32,phase==3?"ТВОЙ ХОД":phase==4?"ВЕРНО!":phase==5?"ОШИБКА":"ЗАПОМНИ",phase==5?red:ice,2);
        for(int i=0;i<4;i++){
            int x=ir(pad(i).x),y=ir(pad(i).y);Ink c=color(i);
            bool on=i==lit;d.disc(x,y,25,dim(c,on?19:5));d.neon(x,y,23,c);
            d.disc(x,y,19,on?ice:dim(c,8));d.number(x,y-7,i+1,on?dark:c,2);
            if(on)d.ring(x,y,27,ice);
        }
        for(int i=0;i<3;i++)d.diamond(16+i*13,193,4,i<hearts?red:grid);
        d.text(60,190,"РАУНД",gray);d.number(110,190,stage+1,d.b);
        d.meter(9,207,117,4,phase==4?1.f:idx/float(size),d.b);s.sparks(d);
        if(phase==5){char tmp[32];snprintf(tmp,sizeof(tmp),"НУЖНО %d",last+1);banner(d,108,tmp,gold);}
        footer(d,"1 2 3 4   ИЛИ  A D E Z",d.a);
    }
};
} // namespace flip
