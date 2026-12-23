#pragma once
#include "World.h"
namespace arcade {
struct Mosaic {
    static constexpr int cols=9,rows=18;
    struct Shape {int n;int8_t x[5],y[5];};
    static constexpr Shape piece[]={
      {3,{-1,0,1},{0,0,0}}, {3,{0,0,1},{-1,0,0}}, {4,{-1,0,0,1},{0,0,-1,0}},
      {4,{-1,0,1,1},{0,0,0,-1}}, {4,{-1,0,0,1},{-1,-1,0,0}}, {4,{0,1,0,1},{0,0,1,1}},
      {5,{-1,0,0,1,1},{-1,-1,0,-1,0}}, {5,{-1,0,1,-1,1},{0,0,0,-1,-1}},
      {2,{0,1},{0,0}}, {5,{-2,-1,0,1,2},{0,0,0,0}}};
    uint8_t board[rows][cols]={};
    int shape=0,next=0,rot=0,x=4,y=1,lines=0,drops=0,fall=0,lock=0,hold=0,held=0;
    int aiX=0,aiRot=0,blink=0,streak=0;
    uint32_t clearing=0;
    static int dx(int k,int i,int a){
        auto& p=piece[k];
        return a==0?p.x[i]:a==1?-p.y[i]:a==2?-p.x[i]:p.y[i];
    }
    static int dy(int k,int i,int a){return dx(k,i,(a+3)%4);}
    bool fits(int cx,int cy,int a)const{
        for(int i=0;i<piece[shape].n;++i){
            int xx=cx+dx(shape,i,a),yy=cy+dy(shape,i,a);
            if(xx<0||xx>=cols||yy<0||yy>=rows||board[yy][xx])return false;
        }
        return true;
    }
    int landing(int cx,int cy,int a)const{while(fits(cx,cy+1,a))++cy;return cy;}
    void plan(){
        int best=-1000000;aiX=x;aiRot=0;
        for(int a=0;a<4;a++)for(int col=0;col<cols;col++){
            if(!fits(col,2,a))continue;
            int dest=landing(col,2,a),grade=0;
            uint8_t copy[rows][cols];memcpy(copy,board,sizeof(board));
            for(int j=0;j<piece[shape].n;j++)copy[dest+dy(shape,j,a)][col+dx(shape,j,a)]=1;
            for(auto& row:copy){
                int filled=0;for(auto val:row)filled+=(val!=0);
                if(filled==cols){grade+=59;memset(row,0,cols);}
            }
            int prev=0;
            for(int k=0;k<cols;k++){
                int height=0;
                for(int j=0;j<rows;j++){
                    if(!height&&copy[j][k])height=rows-j;
                    if(height&&!copy[j][k])grade-=16;
                }
                grade-=height*4;if(k)grade-=abs(height-prev)*2;prev=height;
            }
            if(grade>best){best=grade;aiX=col;aiRot=a;}
        }
    }
    void spawn(World& w){
        shape=next;next=w.rng.pick(10);x=4;y=1;rot=fall=hold=held=lock=0;
        if(!fits(x,y,0)){w.crash(54,39);return;}
        if(w.demo)plan();
    }
    void revive(World& w){start(w);}
    void start(World& w){
        static constexpr Mosaic fresh{};*this=fresh;w.lives=1;
        next=w.rng.pick(6);spawn(w);
    }
    void compress(World& w){
        int to=rows-1,earned=0;
        for(int j=rows-1;j>=0;--j){
            if(clearing&(1u<<j)){++earned;continue;}
            if(j!=to)memcpy(board[to],board[j],cols);
            --to;
        }
        while(to>=0)memset(board[to--],0,cols);
        clearing=0;blink=0;
        lines+=earned;w.add(100*earned*earned+25*streak,49,115);++streak;
        w.level=1+lines/6;w.sound(Chime,690+100*earned);spawn(w);
    }
    void settle(World& w){
        for(int i=0;i<piece[shape].n;i++)board[y+dy(shape,i,rot)][x+dx(shape,i,rot)]=shape+1;
        ++drops;w.add(15);w.sound(Drum,220);
        for(int j=0;j<rows;j++){
            bool full=true;for(auto c:board[j])if(!c)full=false;
            if(full)clearing|=1u<<j;
        }
        if(clearing)blink=16;
        else{streak=0;spawn(w);}
    }
    void step(World& w,Input in){
        if(blink){if(--blink==0)compress(w);return;}
        int h=in.dx();
        if(h!=held||in.hit(Left|Right)){hold=0;held=h;}
        if(h&&(!hold||(hold>=11&&(hold-11)%4==0))&&fits(x+h,y,rot))x+=h;
        if(hold<5000)++hold;else hold=12;
        if(in.hit(Up)){
            int a=(rot+1)%4;
            for(int ox:{0,-1,1,-2,2}){
                if(fits(x+ox,y,a)){rot=a;x+=ox;w.sound(Pip,850);break;}
                if(y<=1&&fits(x+ox,y+1,a)){rot=a;x+=ox;++y;w.sound(Pip,850);break;}
            }
        }
        if(in.hit(Fire)){
            int d=landing(x,y,rot);w.add(d-y);y=d;settle(w);return;
        }
        int interval=high(5,48-9*w.skill-3*w.tier());
        if(++fall>=(in.on(Down)?3:interval)){
            fall=0;if(fits(x,y+1,rot))++y;
        }
        if(!fits(x,y+1,rot)){if(++lock>=19)settle(w);}else lock=0;
    }
    Input pilot(const World& w)const{
        if(blink||w.age%7)return {};
        if(rot!=aiRot)return pilotInput(0,Up);
        if(aiX!=x)return pilotInput(0,dirKey(aiX>x?0:2));
        return pilotInput(0,Fire);
    }
    static void block(Screen& b,int x,int y,int k,int size){
        Ink c=colors[k%9];
        b.box(x,y,size,size,dim(c,11));b.box(x,y,size-1,size-2,c);
        b.box(x+1,y+1,size-3,1,mix(c,ice,20));
        if(size>=9){b.box(x+2,y+3,size-5,size-6,dim(c,22));b.dot(x+1,y+2,ice);}
    }
    void draw(Screen& b,const World& w)const{
        b.clear(black);b.rect(1,19,102,201,steel);
        for(int j=0;j<rows;j++)for(int i=0;i<cols;i++){
            int xx=3+11*i,yy=21+11*j;
            b.box(xx,yy,10,10,navy);
            if(board[j][i])block(b,xx,yy,board[j][i]-1,11);
            if((clearing&(1u<<j))&&blink%6<3)b.box(xx,yy,11,11,ice);
        }
        if(!clearing&&w.event==Running){
            int ghost=landing(x,y,rot);
            for(int i=0;i<piece[shape].n;i++){
                int xx=3+11*(x+dx(shape,i,rot)),yy=21+11*(y+dy(shape,i,rot));
                b.rect(xx,yy+11*(ghost-y),10,10,dim(colors[shape%9],20));
                block(b,xx,yy,shape,11);
            }
        }
        b.center(31,"ДАЛЕЕ",fog,1,119);
        for(int j=0;j<piece[next].n;++j)block(b,116+6*piece[next].x[j],55+6*piece[next].y[j],next,6);
        b.center(91,"РЯДЫ",fog,1,119);b.number(119,103,lines,lemon);
        b.center(142,"ТЕМП",fog,1,119);
        for(int i=0;i<10;i++)b.box(111,196-i*4,16,3,i<w.level?colors[i%9]:steel);
    }
};
} // namespace arcade
