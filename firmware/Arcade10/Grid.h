#pragma once
#include "World.h"
namespace arcade {
struct Snake {
    static constexpr int cols=13,rows=20,cells=cols*rows;
    uint16_t chain[cells]={};
    bool wall[cells]={};
    int len=4,dir=0,next[2]={},queued=0,fruit=0,foods=0,timer=0;
    bool bonus=false;
    int near(int n,int d)const{
        int x=n%cols+axisX[d],y=n/cols+axisY[d];
        return x<0||x>=cols||y<0||y>=rows?-1:y*cols+x;
    }
    bool freeAt(int n,int stop)const{
        if(n<0||n>=cells||wall[n])return false;
        for(int i=0;i<stop;i++)if(chain[i]==n)return false;
        return true;
    }
    void plant(World& w){
        int n=w.rng.pick(cells);while(!freeAt(n,len))n=(n+1)%cells;
        fruit=n;bonus=foods%4==3;
    }
    void revive(World& w){
        len=4;dir=queued=0;timer=25;
        for(int i=0;i<len;i++)chain[i]=cols*11+6-i;
        if(!freeAt(fruit,len))plant(w);
    }
    void start(World& w){
        static constexpr Snake fresh{};*this=fresh;
        for(int j=0;j<low(6,w.level);++j){
            int x=2+w.rng.pick(8),y=j%2?14+w.rng.pick(4):2+w.rng.pick(6);
            for(int i=0;i<3;i++)wall[y*cols+x+i]=true;
        }
        revive(w);plant(w);
    }
    void step(World& w,Input in){
        int d=arrow(in,true);
        if(d<0&&!queued)d=arrow(in,false);
        int last=queued?next[queued-1]:dir;
        if(d>=0&&queued<2&&last%2!=d%2)next[queued++]=d;
        timer-=in.on(Fire)?2:1;
        if(timer>0)return;
        if(queued){dir=next[0];next[0]=next[1];--queued;}
        int n=near(chain[0],dir);
        bool eat=n==fruit;
        if(!freeAt(n,len-int(!eat))){w.crash(7+10*(chain[0]%cols),24+10*(chain[0]/cols));return;}
        if(eat)++len;
        for(int i=len-1;i>0;--i)chain[i]=chain[i-1];
        chain[0]=n;
        if(eat){
            int x=7+10*(n%cols),y=24+10*(n/cols);
            w.add(bonus?170:65,x,y);w.explode(x,y,bonus?gold:coral);w.sound(Chime,bonus?1150:800);
            if(++foods>=8){w.pass(180);return;}
            plant(w);
        }
        timer=high(5,14-2*w.skill-w.tier()/2-foods/3);
    }
    Input pilot(const World&)const{
        int list[cells],first[cells];bool seen[cells]={};
        int head=0,end=1;list[0]=chain[0];first[0]=-1;seen[list[0]]=true;
        int choice=dir;
        while(head<end){
            int n=list[head++];
            if(n==fruit){choice=first[n];break;}
            for(int d=0;d<4;d++){
                int k=near(n,d);if(!freeAt(k,len)||seen[k])continue;
                list[end++]=k;seen[k]=true;first[k]=n==chain[0]?d:first[n];
            }
        }
        return pilotInput(dirKey(choice));
    }
    void draw(Screen& b,const World& w)const{
        b.clear(rgb(7,22,25));b.rect(1,18,132,202,rgb(49,106,82));
        for(int k=0;k<cells;k++){
            int x=2+k%cols*10,y=19+k/cols*10;
            if((k+k/cols*2)%2)b.box(x,y,10,10,rgb(11,31,34));
            if(wall[k]){tile(b,x,y,10,10,steel);b.box(x+1,y+1,8,2,dull);b.dot(x+7,y+6,gray);}
        }
        for(int k=len-1;k>=0;k--){
            int x=7+10*(chain[k]%cols),y=24+10*(chain[k]/cols);
            Ink c=k?mix(leaf,rgb(10,151,108),k*29/len):lemon;
            if(k){
                int dx=(chain[k-1]%cols-chain[k]%cols),dy=chain[k-1]/cols-chain[k]/cols;
                b.box(x+5*dx-3,y+5*dy-3,7,7,c);
            }
            tile(b,x-4,y-4,9,9,dim(c,17));tile(b,x-4,y-4,9,7,c);
            if(k){b.box(x-2,y-3,4,1,mix(c,ice,14));continue;}
            for(int s:{-1,1}){
                int ex=x+axisX[dir]*2+axisY[dir]*2*s,ey=y+axisY[dir]*2+axisX[dir]*2*s;
                b.disc(ex,ey,1,black);b.dot(ex,ey-1,ice);
            }
        }
        int x=7+10*(fruit%cols),y=24+10*(fruit/cols);
        if(bonus){b.ring(x,y,5+w.t/10%2,gold);jewel(b,x,y,lemon);}
        else{
            b.disc(x,y+1,4,red);b.box(x-2,y-1,2,2,ice);
            b.line(x,y-2,x+1,y-4,leaf);b.box(x+1,y-4,3,2,leaf);
        }
        b.meter(3,220,129,2,foods/8.f,leaf);
    }
};
struct Circuit {
    static constexpr int cols=15,rows=23,cells=cols*rows;
    uint8_t map[cells]={};
    int pos=0,dir=-1,queued=-1,bot[4]={},origin[4]={},robots=0,remaining=0,charge=1,freeze=0;
    int timer=0,clock=0,steps=0;
    int next(int n,int d)const{return d<0?n:n+axisX[d]+cols*axisY[d];}
    int route(int from,int to,bool player=false)const{
        uint16_t list[cells];int8_t first[cells];memset(first,-1,sizeof(first));
        int head=0,tail=1;list[0]=from;first[from]=4;
        while(head<tail){
            int n=list[head++];
            if(n!=from&&(player?map[n]>=2:n==to))return first[n];
            for(int j=0;j<4;j++){
                int d=(j+(from&3))%4,q=next(n,d);
                if(!map[q]||first[q]>=0)continue;
                if(player&&!freeze) {
                    bool stop=false;
                    for(int i=0;i<robots;i++)stop|=q==bot[i];
                    if(stop)continue;
                }
                list[tail++]=q;first[q]=n==from?d:first[n];
            }
        }
        return -1;
    }
    void revive(World& w){
        pos=cols*21+7;dir=queued=-1;timer=0;clock=18;
        for(int j=0;j<robots;j++)bot[j]=origin[j];
        charge=high(1,charge);freeze=0;w.shield=110;
    }
    void start(World& w){
        static constexpr Circuit fresh{};*this=fresh;
        int stack[80],n=1;stack[0]=16;map[16]=2;
        while(n){
            int p=stack[n-1],choice[4],m=0;
            for(int d=0;d<4;d++){
                int x=p%cols+2*axisX[d],y=p/cols+2*axisY[d];
                if(x>0&&x<cols-1&&y>0&&y<rows-1&&!map[y*cols+x])choice[m++]=d;
            }
            if(!m){--n;continue;}
            int d=choice[w.rng.pick(m)],a=next(p,d),b=next(a,d);
            map[a]=map[b]=2;stack[n++]=b;
        }
        for(int i=0;i<cells;i++){
            int x=i%cols,y=i/cols;
            if(!x||!y||x>=cols-1||y>=rows-1||map[i]||(x%2==y%2))continue;
            if(w.rng.pick(100)<38)map[i]=2;
        }
        for(int i:{16,28,21*cols+1,21*cols+13,11*cols+7})map[i]=3;
        origin[0]=16;origin[1]=28;origin[2]=9*cols+1;origin[3]=9*cols+13;
        robots=low(4,2+w.tier()/2);
        revive(w);map[pos]=1;
        for(auto c:map)remaining+=c>=2;
    }
    bool touched(World& w){
        if(!freeze&&!w.shield)for(int j=0;j<robots;j++)if(bot[j]==pos){
            w.crash(4+9*(pos%cols),21+9*(pos/cols));return true;
        }
        return false;
    }
    void step(World& w,Input in){
        if(freeze)--freeze;
        int d=arrow(in,true);if(d<0)d=arrow(in,false);
        if(d>=0)queued=d;
        if(in.hit(Fire)&&charge&&!freeze){--charge;freeze=180;w.sound(Chime,1220);w.explode(4+9*(pos%cols),21+9*(pos/cols),aqua,18);}
        if(--timer<=0){
            if(queued>=0&&map[next(pos,queued)]){dir=queued;queued=-1;}
            if(dir>=0&&map[next(pos,dir)]){
                pos=next(pos,dir);timer=7;++steps;
                if(map[pos]>=2){
                    bool core=map[pos]==3;map[pos]=1;--remaining;
                    w.add(core?65:10);
                    if(core){charge=low(charge+1,3);w.sound(Chime,922);}
                    else w.sound(Pip,steps%2?795:645);
                    if(!remaining){w.pass(300);return;}
                }
            }else timer=1;
        }
        if(touched(w))return;
        if(!freeze&&--clock<=0){
            for(int i=0;i<robots;i++){
                int d2=route(bot[i],pos);
                if(i&&w.rng.pick(4)==0){
                    for(int k=0;k<5;k++){int a=w.rng.pick(4);if(map[next(bot[i],a)]){d2=a;break;}}
                }
                int where=next(bot[i],d2);bool occupied=false;
                for(int k=0;k<robots;k++)if(k!=i&&bot[k]==where)occupied=true;
                if(!occupied)bot[i]=where;
            }
            clock=high(7,14-2*w.skill-w.tier()/2);
        }
        touched(w);
    }
    Input pilot(const World& w)const{
        int d=route(pos,0,true);bool danger=false;
        for(int i=0;i<robots;i++)danger|=abs(bot[i]%cols-pos%cols)+abs(bot[i]/cols-pos/cols)<4;
        return pilotInput(dirKey(d),danger&&!w.shield&&charge&&!freeze?uint32_t(Fire):0u);
    }
    void draw(Screen& b,const World& w)const{
        b.clear(black);
        Ink line=colors[(w.level+3)%9];
        for(int i=0;i<cells;i++){
            int x=4+9*(i%cols),y=21+9*(i/cols);
            if(!map[i]){
                b.box(x-4,y-4,9,9,dim(line,8));
                if(i>=cols&&map[i-cols])b.box(x-4,y-4,9,1,line);
                if(i+cols<cells&&map[i+cols])b.box(x-4,y+4,9,1,dim(line,21));
                if(i%cols&&map[i-1])b.box(x-4,y-4,1,9,line);
                if(i%cols<cols-1&&map[i+1])b.box(x+4,y-4,1,9,dim(line,21));
                b.box(x-1,y-1,2,2,dim(line,13));
            }else if(map[i]==2)b.box(x,y,2,2,lemon);
            else if(map[i]==3){jewel(b,x,y,aqua,3);if(w.t%40<20)b.ring(x,y,4,aqua);}
        }
        for(int i=0;i<robots;i++){
            int x=4+9*(bot[i]%cols),y=21+9*(bot[i]/cols);
            Ink c=freeze?aqua:i%2?coral:pink;
            b.disc(x,y,4,c);b.box(x-3,y-1,7,3,black);b.dot(x,y,ice);
            for(int s:{-1,1})b.box(x-1+s*4,y-3+w.t/8%3,2,5,c);
        }
        int x=4+9*(pos%cols),y=21+9*(pos/cols);
        if(w.flash())b.ring(x,y,6,ice);
        tile(b,x-4,y-4,9,9,gold);b.box(x-3,y-2,7,4,black);b.box(x-2,y-1,4,2,aqua);b.dot(x+2,y-3,ice);
        if(freeze)b.meter(8,219,119,2,freeze/180.f,aqua);
    }
};
} // namespace arcade
