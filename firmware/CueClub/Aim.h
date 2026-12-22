#pragma once
#include "Match.h"
namespace cue {
struct Ray {
    float distance=1.e5f;
    int object=-1,hole=-1;
    V pos,normal;
    void disk(V origin,V dir,V centre,float rad,int id,int pocket=-1){
        V to=centre-origin;float k=to.dot(dir);
        if(k<=0)return;
        float disc=rad*rad-to.len2()+k*k;if(disc<0)return;
        float d=fmaxf(0,k-sqrtf(disc));
        if(d>distance)return;
        distance=d;object=id;hole=pocket;normal=(origin+dir*d-centre).unit();
    }
    void trace(const World& w,V origin,V dir,int ignore,int ignore2=-1){
        object=hole=-1;
        if(w.mode==Circle){
            float along=origin.dot(dir);
            distance=-along+sqrtf(fmaxf(0,along*along+ringR*ringR-origin.len2()));
            normal=(origin+dir*distance).unit()*(-1);
        }else{
            float x=dir.x>=0?1.f:-1.f,y=dir.y>=0?1.f:-1.f;
            float a=fabsf(dir.x)>.0001f?(x*edgeX-origin.x)/dir.x:1.e5f;
            float b=fabsf(dir.y)>.0001f?(y*edgeY-origin.y)/dir.y:1.e5f;
            distance=fmaxf(0,fminf(a,b));normal=a<b?V{-x,0}:V{0,-y};
        }
        for(int i=0;i<w.n;i++)if(i!=ignore&&i!=ignore2&&w.active(i))
            disk(origin,dir,w.ball[i].p,2*w.r,i);
        for(int i=0;i<w.pockets;i++)disk(origin,dir,w.hole[i],w.mouth,-1,i);
        for(int i=0;i<w.posts;i++)disk(origin,dir,w.post[i].p,w.post[i].r+w.r,-1);
        pos=origin+dir*distance;
    }
    V bounce(V dir)const{return dir-normal*(2*dir.dot(normal));}
};
inline V mirror(V p,int wall){
    if(wall<2)p.x=(wall?2:-2)*edgeX-p.x;else p.y=(wall==3?2:-2)*edgeY-p.y;
    return p;
}
struct Plan {
    float angle=-quarter,power=.61f,quality=-1.e6f;
    int target=-1,hole=-1;
};
struct Planner {
    Plan options[16];int size=0;
    void add(Plan item){
        if(!isfinite(item.angle+item.power+item.quality))return;
        int pos=size;
        while(pos>0&&item.quality>options[pos-1].quality){
            if(pos<16)options[pos]=options[pos-1];
            --pos;
        }
        if(pos<16){options[pos]=item;size=smaller(size+1,16);}
    }
    static bool path(const World& w,V a,V b,int self,int other=-1){
        V dir=b-a;float len=dir.len2();
        if(len<.01f)return false;
        for(int i=0;i<w.n;i++)if(i!=self&&i!=other&&w.active(i)){
            V shift=w.ball[i].p-a;
            float t=bound(shift.dot(dir)/len,0.f,1.f);
            if((shift-dir*t).len2()<w.r*w.r*4.008f)return false;
        }
        for(int i=0;i<w.posts;i++){
            V shift=w.post[i].p-a;
            float t=bound(shift.dot(dir)/len,0.f,1.f);
            if((shift-dir*t).len()<w.post[i].r+w.r+.18f)return false;
        }
        return true;
    }
    static bool bankPath(const World& w,V start,V stop,int face,int moving,V& impact){
        V dest=mirror(stop,face),v=dest-start;
        float d=face<2?v.x:v.y;
        if(fabsf(d)<.01f)return false;
        float edge=(face%2?1.f:-1.f)*(face<2?edgeX:edgeY);
        float t=(edge-(face<2?start.x:start.y))/d;
        if(t<=.025f||t>=.974f)return false;
        impact=start+v*t;
        if(!w.bounded(inside(impact,102.8f)*.999f))return false;
        for(int j=0;j<w.pockets;j++)if((impact-w.hole[j]).len()<w.mouth+.2f)return false;
        return path(w,start,impact,moving)&&path(w,impact,stop,moving);
    }
    void build(const Match& m,int selected=-1){
        size=0;const World& w=m.w;V a=w.striker().p;
        if(m.mode==Bumper){
            V b=w.hole[m.side];
            if(path(w,a,b,w.cueId))add({bearing(b-a),.51f,100,-1,m.side});
            for(int j=0;j<4;j++){
                V impact;
                if(bankPath(w,a,b,j,w.cueId,impact))add({bearing(impact-a),.68f,80,-1,m.side});
            }
            float sign=m.side?-1:1;
            for(int j:{-1,1}){
                V g={34.f*j,-36*sign};
                float merit=path(w,a,g,w.cueId)?24.f:-6.f;
                add({bearing(g-a),.28f,merit,-1,m.side});
            }
            return;
        }
        if(m.open&&w.snooker()&&selected<0){
            // Skim the exposed left edge of the reds, avoiding blue and pink.
            for(int j=0;j<=60;++j){
                float angle=-quarter-(j-20)*.004f;
                Ray line;line.trace(w,a,polar(angle),w.cueId);
                if(line.object>=7){add({angle,.74f,1000,line.object,-1});break;}
            }
        }
        if(m.open&&!w.splitCue()&&!w.snooker()&&selected<0){
            add({bearing(w.ball[1].p-a),1,1000,1,-1});
        }
        for(int i=0;i<w.n;i++)if(m.legal(i)&&(selected<0||selected==i)){
            V p=w.ball[i].p,u=p-a;float dist=u.len();
            Ray ray;ray.trace(w,a,u.unit(),w.cueId);
            bool sees=ray.object==i;
            add({bearing(u),.52f,(sees?0.f:-200.f)-dist*.12f,i,-1});
            if(!sees&&w.mode!=Circle){
                for(int face=0;face<4;face++){
                    V j;
                    if(bankPath(w,a,p,face,w.cueId,j))add({bearing(j-a),.69f,-53-(j-a).len()*.18f,i,-1});
                }
            }
            if(w.carom()||m.mode==English){
                for(int k=0;k<w.n;k++)if(k!=i&&m.legal(k)){
                    V d=w.ball[k].p-p;
                    for(int sign:{-1,1}){
                        V aim=p+toward(d.unit())*(sign*w.r*1.98f);
                        V nrm=(p-aim).unit(),dir=(aim-a).unit();
                        if(nrm.dot(dir)<.16f||dir.dot(d)<.05f)continue;
                        if(path(w,a,aim,w.cueId,i))add({bearing(dir),.62f,44,i,-1});
                    }
                }
            }
            for(int h=0;h<w.pockets;h++)if(m.goodPocket(i,h)){
                V dest=w.hole[h];
                for(int wall=m.mode==Banks?0:-1;wall<(m.mode==Banks?4:0);++wall){
                    V towards=dest;
                    if(wall>=0){
                        if(!bankPath(w,p,dest,wall,i,towards))continue;
                    }else if(!path(w,p,dest,i,w.cueId))continue;
                    V line=(towards-p).unit(),ghost=p-line*(2*w.r),dir=(ghost-a).unit();
                    float cut=dir.dot(line);
                    if(!w.bounded(ghost)||cut<.29f||!path(w,a,ghost,w.cueId,i))continue;
                    float len=(towards-p).len()+(wall<0?0:(dest-towards).len());
                    float power=bound((dist+len*1.26f/cut)*.00193f+.224f,.28f,.94f);
                    float merit=62+cut*61-(dist+len)*.19f;
                    if(w.snooker()&&m.phase==1)merit+=m.value(i)*3;
                    add({bearing(dir),power,merit,i,h});
                }
            }
        }
        if(!size)add({bearing(V{}-a),.56f,-150,-1,-1});
    }
};

// Evaluate difficult caroms, escapes and bumper shots with the very same
// collisions as real play. The caller budgets work across display frames.
struct RobotBrain {
    Match trial;
    Plan chosen;
    int pass=0,cost=0;
    bool testing=false;
    float best=-1.e6f;
    void start(const Match& m,const Planner& plans,int skill){
        chosen=plans.options[0];pass=0;best=-1.e6f;
        cost=(m.w.splitCue()||m.mode==Bumper)?(14+skill*14):4+skill*3;
        if(m.open&&!m.w.splitCue()&&m.mode!=Bumper&&!m.w.snooker())cost=1;
        testing=false;
    }
    void beginTrial(const Match& m,const Planner& plans,Session& s){
        trial=m;
        int k=pass<plans.size?pass:s.rng.pick(plans.size);
        Plan p=plans.options[k];
        if(pass>=plans.size||((m.w.carom()||m.mode==Bumper)&&pass>2)){
            float offset=s.rng.noise();
            if(m.mode==Bumper)p.angle+=offset*.88f;
            else if(p.target>=0){
                V line=m.w.ball[p.target].p-m.w.striker().p;
                p.angle=bearing(line)+offset*asinf(fminf(.98f,1.98f*m.w.r/fmaxf(line.len(),.2f)));
            }
            p.power=.62f+.34f*s.rng.noise();
        }
        trialPlan=p;trial.fire(p.angle,p.power);testing=true;
    }
    Plan trialPlan;
    void finishTrial(const Match& m){
        trial.judge();int us=m.side,them=1-us;
        float quality=trial.foul?-200.f:0.f;
        if(trial.finished())quality=trial.winner==us?10000:trial.winner==2?0:-10000;
        else{
            if(m.mode==ThreeBall)quality+=100*trial.w.log.potted;
            else quality+=(trial.score[us]-m.score[us]+trial.lastPoints)*40-(trial.score[them]-m.score[them])*74;
            if(m.mode==Bumper&&trial.w.active(m.w.cueId))
                quality-=(trial.w.ball[m.w.cueId].p-m.w.hole[us]).len()*.3f;
            if(m.w.carom())quality+=trial.w.log.first>=0?8:0;
            if(m.mode==ThreeRail||m.mode==OneRail)quality+=smaller(trial.w.log.rails,3);
            quality+=bound(trialPlan.quality,-120.f,170.f)*.038f;
        }
        if(quality>best){best=quality;chosen=trialPlan;}
        testing=false;++pass;
    }
    void work(const Match& m,const Planner& plans,Session& s){
        int budget=m.w.n>12?31:m.w.n>6?68:168;
        while(pass<cost&&budget-->0){
            if(!testing)beginTrial(m,plans,s);
            if(trial.w.tick())finishTrial(m);
        }
    }
};
} // namespace cue
