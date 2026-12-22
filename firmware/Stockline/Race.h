#pragma once
#include "Track.h"

namespace stock {
constexpr float carWide=2.62f,carLong=5.62f;
struct Car {
    int pilot=0,team=0,lap=-1;
    float s=0,d=0,v=0,side=0,steer=0,gas=0,brake=0;
    float top=0,torque=0,grip=0,stopping=0,response=0,care=0;
    float slipstream=0,skid=0,wear=0,wrong=0;
    float line=0,pace=0,want=0,wheel=0,push=0,slow=0;
    int pass=0,cool=0,shift=0,gear=1,wall=0;
    uint32_t lineTime=0,last=0,best=0,finish=0;
    float rpm()const{
        constexpr float ratio[5]={278,188,140,109,88};
        return bound(950+gas*350+v*ratio[gear-1]-(shift*65),950.f,9150.f);
    }
    void assign(int id,int make,int level,int pos,float width,Rng& rng){
        *this=Car{};pilot=id;team=make;
        const Make& t=teams[team];const Driver& p=roster[pilot];
        top=67.2f+t.speed*1.98f;
        torque=8.28f+t.power*.492f;
        grip=12.1f+t.grip*.55f+p.feel*.12f;
        stopping=10.f+t.brake*.64f+p.nerve*.36f;
        response=2.55f+p.control*.225f;
        care=.0057f-.00028f*p.feel;
        s=-7.f-(pos/2)*8.55f-(pos%2)*.82f;
        d=width*(pos%2?.28f:-.28f);
        v=34;gear=2;
        line=d;
        constexpr float base[]={.771f,.865f,.927f,.979f};
        pace=base[level]+.024f*(p.tier-1)+rng.noise()*.008f;
    }
    float contact()const{return grip*(1-.155f*wear);}
};
struct Advice {float speed,curve;};
struct Race {
    Track track;
    Car cars[drivers];
    int order[drivers]={};
    Mode mode=Season;
    int count=0,target=0,level=1,lights=0,finishers=0;
    int thud=0,lapFlash=0,progress=0,rank=0;
    bool done=false;
    uint32_t ticks=0;
    Rng rng;
    Advice tip{};
    void start(Mode m,const Settings& set,int id,uint32_t seed){
        track.build(id);mode=m;rng.state=seed?seed:71;
        count=m==Duel?2:m==Practice?1:drivers;
        target=m==Season?tracks[id].laps:m==Practice?0:set.laps;
        level=m==Season?set.cup.level:set.level;
        int pilot=m==Season?set.cup.pilot:set.pilot,team=m==Season?set.cup.team:set.team;
        int place=count==drivers?4+level*4:0;
        ticks=0;finishers=0;done=false;lights=150;
        thud=lapFlash=progress=0;
        int list[drivers];int n=0;
        for(int p=0;p<drivers;++p)if(p!=pilot)list[n++]=p;
        for(int i=n-1;i>0;--i){int u=rng.pick(i+1),tmp=list[i];list[i]=list[u];list[u]=tmp;}
        cars[0].assign(pilot,team,level,place,track.half,rng);
        if(m==Practice)cars[0].d=0;
        if(m==Duel){
            cars[1].assign(set.rival,set.other,level,1,track.half,rng);
            cars[1].s=cars[0].s;
        }else for(int i=1;i<count;++i){
            int p=list[i-1];
            cars[i].assign(p,teamOf(p,pilot,team),level,i<=place?i-1:i,track.half,rng);
        }
        for(int i=0;i<count;++i)order[i]=i;
        sortGrid();tip=advice(cars[0]);
    }
    bool ahead(int a,int b)const{
        if(cars[a].finish&&cars[b].finish)return cars[a].finish<cars[b].finish;
        if(cars[a].finish||cars[b].finish)return cars[a].finish!=0;
        return cars[a].s>cars[b].s;
    }
    void sortGrid(){
        for(int i=1;i<count;++i){
            int id=order[i],j=i;
            while(j>0&&ahead(id,order[j-1])){order[j]=order[j-1];--j;}
            order[j]=id;
        }
        for(int i=0;i<count;++i)if(order[i]==0)rank=i+1;
    }
    // Backward braking envelope. Compare v^2 to the curvature limit plus
    // 2*a*distance over the next 300 metres. Braking reserves grip to turn.
    Advice advice(const Car& c)const{
        float s=track.local(c.s),ix=s*track.inv;
        float goal=c.top*c.top,curve=0;
        float stop=c.stopping*track.surface*1.39f,force=c.contact()*track.surface;
        int start=int(ix);
        float dist=(start-ix)*track.spacing;
        for(int i=start;dist<304;++i,dist+=track.spacing){
            float k=track.at(i).k,ak=fabsf(k);
            if(ak<.00075f)continue;
            float lane=1-c.d*k*bound(1-dist/135,0.f,1.f);
            float cap=(force+track.gain(k))*lane/ak+stop*fmaxf(0,dist-6);
            if(cap<goal){goal=cap;curve=k;}
        }
        return {sqrtf(goal),curve};
    }
    float gap(int i,int j)const{
        float d=cars[j].s-cars[i].s;
        if(d>track.length||d< -track.length)d=fmodf(d,track.length);
        return track.delta(d);
    }
    // Replan every six ticks, staggered across the grid. Opponents prefer
    // a late apex, hold their passing side and leave space for a car alongside.
    void decide(int i){
        Car& c=cars[i];
        auto& p=roster[c.pilot];
        float half=track.half-2.2f;
        float speed=c.v,offset=c.d;
        auto hint=advice(c);
        float now=track.get(c.s+7).k,near=track.get(c.s+speed*.43f+8).k;
        float next=track.get(c.s+speed*1.42f+30).k;
        float bend=bound(near*155,-1.f,1.f);
        float lane=half*(.56f*bend-.39f*bound(next*145,-1.f,1.f)*(1-fabsf(bend)));
        lane+=(c.pilot%5-2)*.53f;
        bool twisty=track.id==Forest||track.id==Port||track.id==Valley;
        float maxV=hint.speed*(c.pace+(twisty?.052f-.01f*level:0.f));
        int front=-1;float minGap=40,spaceL=half+offset,spaceR=half-offset;
        float repel=0;
        for(int j=0;j<count;++j)if(i!=j&&!cars[j].finish){
            float ds=gap(i,j);
            if(ds< -12||ds>40)continue;
            float dd=cars[j].d-offset;
            if(ds>0&&ds<minGap&&fabsf(dd)<carWide+.81f){minGap=ds;front=j;}
            if(ds<13&&ds> -10&&fabsf(dd)>1.1f){
                if(dd>0)spaceR=fminf(spaceR,dd-carWide-.44f);
                else spaceL=fminf(spaceL,-dd-carWide-.44f);
                if(fabsf(dd)<3.9f&&fabsf(ds)<7.0f)repel-=copysignf((3.9f-fabsf(dd))*1.6f,dd);
            }
        }
        if(c.cool>0)--c.cool;
        if(front>=0){
            auto& lead=cars[front];
            float close=speed-lead.v;
            float clearance=minGap-carLong;
            if(clearance<8+.77f*fmaxf(0,close)&&!c.cool){
                float side=(spaceR-spaceL)+rng.noise()*3;
                c.pass=side>0?1:-1;c.cool=9+p.nerve;
                if((c.pass>0?spaceR:spaceL)<1.9f)c.pass=0;
            }
            if(c.pass&&c.cool)lane=lead.d+c.pass*(carWide+1.42f);
            else if(clearance>11&&speed<lead.v+2)lane=lead.d;
            if(clearance<1.6f+.54f*fmaxf(0,close))maxV=fminf(maxV,fmaxf(10,lead.v-2.3f));
        }else if(c.cool)lane=c.line;
        if(!c.cool)c.pass=0;
        float lo=offset-fmaxf(0,spaceL),hi=offset+fmaxf(0,spaceR);
        lane=bound(lane+repel,lo,hi);
        if(c.wrong>0){c.wrong-=.1f;maxV*=.89f;lane*=.42f;}
        else if(rng.pick(1000)<(4-level)*(4-p.tier))c.wrong=.65f;
        c.line=bound(lane,-half,half);
        float drift=now*speed*speed;
        float anticip=bound(drift*.006f,-.2f,.2f);
        c.wheel=bound((c.line-c.d)*.28f-c.side*.118f+anticip,-1.f,1.f);
        c.want=maxV;
        c.push=bound((maxV-speed)*.48f+.39f,0.f,1.f);
        c.slow=bound((speed-maxV)*.47f,0.f,1.f);
    }
    void draft(){
        for(int i=0;i<count;i++){
            Car& c=cars[i];float f=0;
            if(c.finish)continue;
            for(int j=0;j<count;++j)if(i!=j&&!cars[j].finish){
                float dx=fabsf(cars[j].d-c.d);
                if(dx>3.1f)continue;
                float ds=gap(i,j);
                if(ds>4.6f&&ds<47)f=fmaxf(f,(1-dx/3.1f)*(1-(ds-5)/42));
            }
            c.slipstream=bound(f,0.f,1.f)*bound(c.v/38,0.f,1.f);
        }
    }
    void drive(Car& c,float steer,float gas,float brake,bool assisted){
        if(c.wall)--c.wall;
        if(c.shift)--c.shift;
        c.gas=slide(c.gas,brake>0?0:gas,step*6);
        c.brake=slide(c.brake,brake,step*10);
        c.steer=slide(c.steer,steer,c.response*step*(steer*c.steer<0?2.45f:steer==0?1.8f:1.f));
        if(c.wall>10)c.gas=0;
        float k=track.get(c.s).k,metric=bound(1-c.d*k,.55f,1.52f);
        float speed=c.v;
        float absD=fabsf(c.d),edge=bound((absD-track.half+2.55f)/1.65f,0.f,1.f);
        float contact=c.contact()*track.surface*(1-.275f*edge);
        // Friction circle. Braking consumes some of the tyre force. A banked
        // bend supplies extra lateral acceleration even with the throttle shut.
        float lateral=contact*(1-.25f*c.brake*c.brake)+track.gain(k);
        float demand=speed*speed*k/metric;
        float load=fabsf(demand)/lateral;
        float authority=bound(speed*.325f,0.f,12.5f);
        float targetSide=c.steer*authority*(1-.18f*c.wear);
        float selfAlign=assisted?1.f:.64f;
        float bias=demand*bound(1-selfAlign,0.f,1.f);
        float restoring=bound((targetSide-c.side)*3.95f,-lateral*1.44f,lateral*1.44f);
        // Release side load promptly when countersteering with a digital key.
        float catchForce=c.side*(targetSide-c.side)<0?.58f:0;
        float limit=lateral*(1+catchForce*bound(1-load,0.f,1.f));
        float excess=bound(demand+restoring-bias,-limit,limit)-demand;
        c.side=bound(c.side+excess*step,-17.f,17.f)*.993f;
        c.side=bound(c.side,-speed*.68f,speed*.68f);
        c.d+=c.side*step;
        c.skid=bound((load-1)*.92f+edge*.4f+fabsf(c.steer)*.21f,0.f,1.f);
        c.wear=bound(c.wear+step*c.care*(.14f+1.5f*c.skid+.42f*c.brake)*bound(speed/40,0.f,1.f),0.f,1.f);
        float drag=speed*speed/(c.top*c.top);
        float power=c.gas*c.torque*(c.shift?.34f:1.f)*(1-.32f*speed/c.top);
        float resist=.88f+(c.torque*.68f-.88f)*drag*(1-.40f*c.slipstream);
        float scrub=fminf(77,42*fmaxf(0,load-1))+fmaxf(0,fabsf(c.side)-8)*1.8f+.023f*c.side*c.side+edge*8.6f;
        float decel=c.brake*c.stopping*track.surface*(1-.12f*c.wear);
        c.v=bound(c.v+step*(power-resist-decel-scrub),0.f,c.top*1.083f);
        if(c.rpm()>8440&&c.gear<5&&!c.shift){++c.gear;c.shift=7;}
        if(c.rpm()<4980&&c.gear>1&&!c.shift){--c.gear;c.shift=5;}
        float along=sqrtf(fmaxf(0,c.v*c.v-c.side*c.side));
        c.s+=step*along/metric;
    }
    void rail(int i){
        Car& c=cars[i];float wall=track.half-carWide*.5f;
        if(fabsf(c.d)<=wall)return;
        float sign=c.d<0?-1.f:1.f;
        if(!c.wall){
            float crash=fabsf(c.side);
            c.v=fmaxf(0,c.v*(.926f-.016f*crash));
            c.wear=fminf(1,c.wear+.008f);
            c.wall=33;
            if(!i)thud=13;
        }
        c.d=sign*(wall-.04f);
        c.side=-sign*fmaxf(.68f,.36f*fabsf(c.side));
        c.v=fmaxf(0,c.v-.18f);
    }
    void bump(int i,int j){
        Car& a=cars[i];Car& b=cars[j];
        float dx=b.d-a.d;
        if(fabsf(dx)>=carWide)return;
        float ds=gap(i,j);
        if(fabsf(ds)>=carLong)return;
        float hit;
        if(fabsf(dx)>.55f&&carWide-fabsf(dx)<(carLong-fabsf(ds))*.86f){
            float side=dx>0?1.f:-1.f;
            float split=(carWide-fabsf(dx)+.01f)*.5f;
            a.d-=side*split;b.d+=side*split;
            hit=fmaxf(0,(a.side-b.side)*side);
            a.side-=side*hit*.63f;b.side+=side*hit*.63f;
            a.v*=.9987f;b.v*=.9987f;
        }else{
            float dir=ds>0?1.f:-1.f;
            float split=(carLong-fabsf(ds)+.01f)*.5f;
            a.s-=dir*split;b.s+=dir*split;
            hit=fmaxf(0,(a.v-b.v)*dir);
            a.v=bound(a.v-dir*hit*.70f,0.f,a.top*1.09f);
            b.v=bound(b.v+dir*hit*.53f,0.f,b.top*1.09f);
        }
        if(i==0&&hit>1.3f&&thud<3)thud=13;
    }
    void move(Input in,bool assist,bool robot=false){
        ++ticks;
        if(thud)--thud;
        if(lapFlash)--lapFlash;
        if(!(ticks%3))draft();
        for(int i=0;i<count;++i){
            Car& c=cars[i];
            if(c.finish)continue;
            if(i==0&&!robot)drive(c,in.dx(),in.on(Up),in.on(Down),assist);
            else{
                if(ticks==1||(ticks+i)%6==0)decide(i);
                drive(c,c.wheel,c.push,c.slow,true);
            }
        }
        for(int i=0;i<count;++i)if(!cars[i].finish){
            for(int j=i+1;j<count;++j)if(!cars[j].finish)bump(i,j);
            rail(i);
        }
        for(int i=0;i<count;++i){
            Car& c=cars[i];if(c.finish)continue;
            float line=track.length*(c.lap+1);
            if(c.s>=line){
                uint32_t ms=uint32_t(uint64_t(ticks)*1000/60);
                uint32_t over=uint32_t(bound((c.s-line)*1000/fmaxf(1,c.v),0.f,16.f));
                ms-=over;
                ++c.lap;
                if(c.lap){
                    c.last=ms-c.lineTime;
                    if(!c.best||c.last<c.best)c.best=c.last;
                    if(!i)lapFlash=111;
                }
                c.lineTime=ms;
                if(target&&c.lap>=target){c.finish=ms;++finishers;}
            }
        }
        if(ticks%4==0||finishers)sortGrid();
        if(ticks%4==0)tip=advice(cars[0]);
        if(cars[0].finish){
            ++progress;
            if(finishers==count||progress>3600){sortGrid();done=true;}
        }
    }
    void tick(Input in,bool assist,bool robot=false){
        if(lights){--lights;return;}
        if(done)return;
        int runs=cars[0].finish?64:1;
        for(int j=0;j<runs&&!done;++j)move(in,assist,robot);
    }
    void score(Cup& cup)const{
        if(!done||mode!=Season||cup.done!=track.id)return;
        cup.places[cup.done++]=rank;
        for(int i=0;i<drivers;i++)cup.points[cars[order[i]].pilot]+=award[i];
        ++cup.wins[cars[order[0]].pilot];
    }
};
} // namespace stock
