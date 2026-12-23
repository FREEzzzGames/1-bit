#pragma once
#include "World.h"
namespace arcade {
struct Bastion {
    static constexpr int cols=11,rows=17,cells=187,core=16*cols+5;
    struct Unit{
        int pos=0,from=0,dir=3,wait=0,period=1,cool=0,hp=0;
        float px()const{return 7+12*(pos%cols)+12.f*(from%cols-pos%cols)*wait/period;}
        float py()const{return 24+12*(pos/cols)+12.f*(from/cols-pos/cols)*wait/period;}
    };
    struct Shot{float x=0,y=0;int d=0;bool live=false,enemy=false;};
    Unit hero,enemy[4];Shot shots[15];
    uint8_t map[cells]={};
    int queued=-1,spawned=0,kills=0,goal=0,reinforce=0;
    int adj(int p,int d)const{
        int x=p%cols+axisX[d],y=p/cols+axisY[d];
        return x<0||x>=cols||y<0||y>=rows?-1:y*cols+x;
    }
    void resetBase(){
        map[core]=3;
        for(int i:{core-1,core+1,core-11,core-12,core-10})map[i]=1;
    }
    void revive(World& w){
        resetBase();queued=-1;
        int a=13*cols+5;hero={a,a,3,0,1,0,1};w.shield=125;
        for(auto& q:shots)q.live=false;
        for(auto& e:enemy)if(e.hp&&e.pos/cols>=11){
            e.hp=0;--spawned;
        }
        reinforce=45;
    }
    bool open(int p)const{
        if(p<0||map[p]||p==hero.pos||(hero.wait&&p==hero.from))return false;
        for(auto& e:enemy)if(e.hp&&(p==e.pos||(e.wait&&p==e.from)))return false;
        return true;
    }
    void deploy(World& w){
        if(spawned>=goal)return;
        for(auto& e:enemy)if(!e.hp){
            int k=w.rng.pick(3);
            for(int i=0;i<3;i++){
                int p=1+4*((i+k)%3);if(!open(p))continue;
                e={p,p,1,0,1,30+w.rng.pick(40),1+int(spawned%4==3)};
                ++spawned;return;
            }
        }
    }
    void start(World& w){
        static constexpr Bastion fresh{};*this=fresh;goal=6+low(6,w.level);
        for(int j=2;j<=14;j+=3)for(int i=0;i<11;i++){
            int side=low(i,10-i);
            if(side==1||i==5)continue;
            if(w.rng.pick(6))map[j*11+i]=w.rng.pick(5)==0?2:1;
            if(side==3&&j<13)map[(j+1)*11+i]=1;
        }
        map[4*11+5]=map[10*11+5]=1;
        revive(w);w.shield=70;deploy(w);deploy(w);deploy(w);
    }
    void fire(Unit& a,World& w,bool foe){
        if(a.cool)return;
        for(auto& q:shots)if(!q.live){
            q={a.px()+axisX[a.dir]*5,a.py()+axisY[a.dir]*5,a.dir,true,foe};
            a.cool=foe?int((80+w.rng.pick(54))/w.pace()):18;
            if(!foe)w.sound(Drum,230,5);
            return;
        }
    }
    void move(Unit& e,int d,int n){
        if(e.wait||d<0)return;
        e.dir=d;int p=adj(e.pos,d);if(!open(p))return;
        e.from=e.pos;e.pos=p;e.period=e.wait=n;
    }
    void step(World& w,Input in){
        if(--reinforce<=0){deploy(w);reinforce=70;}
        if(in.hit(Left|Right|Up|Down))queued=arrow(in,true);
        if(hero.cool)--hero.cool;
        if(hero.wait)--hero.wait;
        if(!hero.wait){
            move(hero,queued<0?arrow(in,false):queued,8);
            queued=-1;
        }
        if(in.on(Fire))fire(hero,w,false);
        for(auto& e:enemy)if(e.hp){
            if(e.cool)--e.cool;
            if(e.wait){--e.wait;continue;}
            int dx=hero.pos%cols-e.pos%cols,dy=hero.pos/cols-e.pos/cols;
            if(!e.cool&&(dx==0||dy==0)){
                e.dir=!dx?(dy>0?1:3):(dx>0?0:2);fire(e,w,true);
            }
            int target=e.pos/cols>=13?core:(w.rng.pick(3)?core:hero.pos);
            int k=target%cols-e.pos%cols;
            int way=!k||w.rng.pick(3)==0?(target>e.pos?1:3):k>0?0:2;
            if(w.rng.pick(6)==0)way=w.rng.pick(4);
            int p=adj(e.pos,way);
            if(p>=0&&map[p]&&map[p]!=2&&!e.cool){e.dir=way;fire(e,w,true);}
            for(int i=0;i<4;i++){int j=(way+i)%4;if(open(adj(e.pos,j))){move(e,j,high(16,int(36/w.pace())));break;}}
            if(e.dir==1&&w.rng.pick(3)==0)fire(e,w,true);
        }
        for(auto& q:shots)if(q.live){
            float v=q.enemy?1.05f*w.pace():2.45f;
            q.x+=axisX[q.d]*v;q.y+=axisY[q.d]*v;
            if(q.x<1||q.y<18||q.x>=133||q.y>=222){q.live=false;continue;}
            int p=(int(q.x)-1)/12+(int(q.y)-18)/12*cols;
            if(map[p]){
                q.live=false;w.explode(ir(q.x),ir(q.y),tangerine,5);
                if(map[p]==1){map[p]=0;if(!q.enemy)w.add(5);}
                else if(p==core&&q.enemy){w.crash(67,216);return;}
                continue;
            }
            if(q.enemy){
                if(fabsf(q.x-hero.px())<5.4f&&fabsf(q.y-hero.py())<5.4f){
                    q.live=false;if(!w.shield){w.crash(ir(hero.px()),ir(hero.py()));return;}
                }
            }else{
                for(auto& e:enemy)if(e.hp&&fabsf(q.x-e.px())<5.8f&&fabsf(q.y-e.py())<5.8f){
                    q.live=false;
                    if(--e.hp==0){
                        w.explode(ir(e.px()),ir(e.py()),gold,17);w.sound(Drum,130,7);
                        w.add(180,ir(q.x),ir(q.y));
                        if(++kills>=goal){w.pass(300);return;}
                    }else w.sound(Pip,400);
                    break;
                }
            }
        }
    }
    Input pilot(const World& w)const{
        int d=3;float best=400;
        for(auto& e:enemy)if(e.hp){
            float cost=fabsf(e.px()-hero.px())+.18f*fabsf(e.py()-hero.py());
            if(cost<best){
                best=cost;int j=towards(e.px()-hero.px(),6);
                d=j?j>0?0:2:e.py()<hero.py()?3:1;
            }
        }
        return pilotInput(Fire|(w.age%30<10||hero.dir!=d?dirKey(d):0u));
    }
    void tank(Screen& b,const Unit& a,Ink c)const{
        int x=ir(a.px()),y=ir(a.py()),dx=axisX[a.dir],dy=axisY[a.dir];
        for(int side:{-1,1})for(int j=-5;j<=5;j++){
            b.box(x+dx*j+dy*side*4-1,y+dy*j+dx*side*4-1,3,3,(j+a.wait)%3?dim(c,11):gray);
        }
        tile(b,x-3,y-4,7,9,c,1);b.disc(x,y,3,dim(c,19));b.disc(x,y,2,c);
        b.line(x,y,x+dx*7,y+dy*7,ice);b.line(x+dy,y+dx,x+dy+dx*7,y+dx+dy*7,c);
        b.dot(x-1,y-1,lemon);
    }
    void draw(Screen& b,const World& w)const{
        b.clear(rgb(18,23,29));
        for(int k=0;k<cells;k++){
            int x=1+(k%11)*12,y=18+(k/11)*12;
            if(map[k]==1){
                b.box(x,y,12,12,rgb(72,41,38));
                for(int j=0;j<3;j++)for(int i=0;i<12;i++){
                    if((i+3*j)%6&&((i+3*j)%6<5||j%2))b.box(x+i,y+4*j,1,3,rgb(206,99,51));
                    if((i+3*j)%6)b.dot(x+i,y+4*j,rgb(242,146,69));
                }
            }else if(map[k]==2){
                tile(b,x,y,12,12,gray,1);b.rect(x+2,y+2,8,8,steel);b.dot(x+1,y+1,ice);
            }else if(map[k]==3){
                b.box(x,y,12,12,blue);jewel(b,x+6,y+6,w.t/15%2?aqua:ice,5);
            }else{b.dot(x+3,y+3,steel);b.dot(x+8,y+7,steel);}
        }
        for(auto& e:enemy)if(e.hp)tank(b,e,e.hp==2?pink:coral);
        if(w.shield)b.ring(ir(hero.px()),ir(hero.py()),7,aqua);
        tank(b,hero,leaf);
        for(auto& q:shots)if(q.live){
            int x=ir(q.x),y=ir(q.y);b.disc(x,y,2,q.enemy?red:gold);b.box(x-1,y-1,2,2,ice);
        }
    }
};
} // namespace arcade
