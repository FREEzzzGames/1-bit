#pragma once
#include "Base.h"

namespace bx {
// The simulation always runs in fixed steps, independent of the display or replay.
struct Controls{int advance=0,circle=0,punch=0;bool duck=false,block=false,dodge=false;};
struct Bot{
 int think=0,pressure=0,guard=0,dodge=0,seen=0,target=0,side=0,pause=0;
 int plan=0,aim=0,step=0,follow=0,last=0;
};
enum Event{NO_EVENT,GUARDED,COUNTER,CHAIN,BROKEN,SLIPPED,SHORT,TIRED,CLIP,BODY_HIT};
struct Engine{
 Save data;
 Man a[2];
 Bot bot;
 Page page=HOME,prev=HOME;
 Mode mode=CAREER;
 int menu=0,choice=0,hero=0,rival=0,level=1,matchRounds=3,roundSeconds=45,round=1;
 int sound=0,clock=0,age=0,stop=0,shake=0,hint=0,hintTime=0,hintSide=0;
 int fx=0,left=0,body=0,force=0,fallen=0,up=0,expected=0,getUp=0,judge[2][3]={};
 int winner=0,finish=0,sideView=0,score[2]={},actual=0,award=0,manualPage=0;
 int retire=0,saveIn=0;
 U seed=1,time=0;
 bool dirty=false,saveError=false;
 static constexpr int HISTORY=90;
 Frame tape[HISTORY]={};
 int head=0,used=0;
 int random(int n){return int(roll(seed)%U(n));}
 void noise(int n){sound=big(sound,n);}
 void save(int t=0){dirty=true;saveIn=t;}
 void change(Page next){page=next;age=0;}
 void begin(U s){seed=s?s:1;hero=data.hero;level=data.difficulty;change(HOME);menu=0;sideView=data.cam;}
 void tell(int msg,int i,int n=15){hint=msg;hintSide=i;hintTime=n;}
 float distance()const{return (a[1].pos-a[0].pos).len();}
 int targetStage()const{return data.stage<8?int(data.stage):int((data.defenses*3+5)%8);}
 void setCareer(){mode=CAREER;hero=data.hero;rival=targetStage();level=data.difficulty;choice=0;change(CAMP);}
 void record(Frame& pic)const{
  for(int i=0;i<2;++i)pic.f[i].set(a[i]);
  pic.time=time;pic.fx=fx;pic.left=left;pic.body=body;pic.force=force;
 }
 void film(){record(tape[head]);head=(head+1)%HISTORY;used=small(HISTORY,used+1);}
 const Frame& replay()const{return tape[(head+HISTORY-used+small(used-1,age/2))%HISTORY];}
 void resetPos(bool r){
  bot=Bot{};bot.think=random(8)+6;
  for(int i=0;i<2;i++){
   auto &p=a[i];p.clear();p.low=p.down=p.shock=p.open=p.tired=p.parry=p.retreat=0;
   p.shield=100;p.inv=r?0:14;
   p.pos={i?71.f:-71.f,0,0};
   if(r){p.round={};p.drops=0;p.tempo=0;}
  }
  stop=fx=shake=hintTime=0;
 }
 void bell(){
  resetPos(true);clock=mode==TRAIN?0:roundSeconds*LOGIC_HZ;change(INTRO);
 }
 void start(){
  level=data.difficulty;sideView=data.cam;
  matchRounds=mode==QUICK?int(1+data.rounds*2):3;
  roundSeconds=mode==QUICK?int(30+data.seconds*15):45;
  a[0].setup(hero,mode==CAREER?data.train:nullptr);
  a[1].setup(rival+4,nullptr);
  if(mode==CAREER&&data.stage==8){
   int extra=small(3,1+int(data.defenses/2));a[1].speed+=extra;a[1].power+=extra;a[1].chin+=extra;
  }
  for(int i=0;i<2;i++){score[i]=0;for(int j=0;j<3;j++)judge[i][j]=0;}
  head=used=award=finish=actual=0;winner=-1;round=1;bell();
 }
 void live(){change(FIGHT);noise(BELL);}
 void done(int side,int why){
  winner=side;finish=why;noise(BELL);change(RESULT);
  if(mode!=CAREER)return;
  if(side==0){
   data.win++;if(why)data.ko++;
   if(data.stage<8){data.stage++;if(data.stage<8){data.stars++;award=1;}else award=2;}
   else {data.defenses++;award=3;}
  }else if(side==1)data.lost++;
  else data.tie++;
  save();
 }
 void scoreCards(){
  // Distinct judges value effective damage, clean hits and power/counters respectively.
  for(int j=0;j<3;j++){
   int v[2],points[2]={10,10};
   for(int i=0;i<2;i++){
    auto &s=a[i].round;
    v[i]=j==0?s.damage*3+s.hits:j==1?s.hits*6+s.counters*3+s.body:s.damage+s.heavy*4+s.counters*6;
   }
   int dx=a[0].round.downs-a[1].round.downs;
   int edge=dx?dx:v[0]-v[1];
   if(edge)points[edge>0?1:0]-=1+small(mag(dx),2);
   for(int i=0;i<2;i++)judge[i][j]+=points[i];
  }
 }
 void endRound(){
  scoreCards();noise(BELL);score[0]=score[1]=0;
  for(int j=0;j<3;j++)if(judge[0][j]!=judge[1][j])score[judge[0][j]<judge[1][j]]++;
  if(round>=matchRounds){done(score[0]==score[1]?-1:score[0]>score[1]?0:1,0);return;}
  choice=0;change(CORNER);
 }
 void nextRound(){
  int pick=choice;round++;bell();
  for(int i=0;i<2;i++){
   auto &p=a[i];int care=i?(p.life<55?0:p.cap<800?1:2):pick;
   p.life=small(100,p.life+9+p.chin/2+(care==0?17:0));
   p.cap=small(1000,p.cap+40+(care==1?160:0));
   p.energy=small(p.cap,p.energy+350+(care==1?600:0));p.tempo=care==2?1:0;
  }
 }
 Controls ai(float dist){
  auto &b=bot;auto &cpu=a[1];auto &you=a[0];auto &spec=cpu.card();Controls c;
  const int type=spec.ai,skill=mode==TRAIN?0:level*2+rival/2+int(mode==CAREER&&data.stage==8);
  dec(b.guard);dec(b.pause);dec(b.dodge);dec(b.think);dec(b.follow);
  if(you.move&&you.age<=2&&!b.seen){
   b.seen=1;b.last=you.low;
   b.target=small(10,b.target+(you.low?1:-1));b.target=big(-10,b.target);
   if(dist<139&&random(100)<14+6*skill+(type==2?18:0)){
    b.step=big(2,7+random(4)-skill/2);
    b.aim=random(100)<55+skill*4?you.low:b.target>0;
   }
  }
  if(!you.move)b.seen=0;
  if(b.step>0&&!--b.step&&!cpu.move&&!cpu.stagger){
   if(!b.aim&&(type==2||type==4)&&random(10)<5)b.dodge=2;
   else b.guard=6+random(6);
   b.plan=0;
  }
  if(!b.think){
   b.think=big(5,13+random(7)-skill);
   b.side=random(5)==0?(random(2)?1:-1):0;
   int ideal=(type==1?89:type==3?122:type==2?110:106)+spec.reach;
   b.pressure=dist>ideal+4?1:dist<ideal-7?-1:0;
   if(cpu.energy<205){b.pressure=-1;b.guard=random(5);b.plan=0;}
   else if(!cpu.move&&!cpu.stagger&&!b.pause&&!b.guard&&!b.dodge&&dist<134+spec.reach){
    bool punish=you.open>0||you.stagger>0||you.energy<145;
    if(punish||random(100)<(mode==TRAIN?28:51+skill*5+(type==1?15:0))){
     int val=random(100);
     b.plan=dist>110+spec.reach?(val<65?JAB:CROSS):dist>98+spec.reach?(val<32?JAB:val<65?CROSS:HOOK):
      val<17?JAB:val<40?CROSS:val<72?HOOK:UPPER;
     if(you.duck>=3&&dist<100+spec.reach&&random(10)<6)b.plan=UPPER;
     b.aim=random(100)<(you.guard&&!you.duck?62:you.duck?12:25+skill*2);
     if(b.plan==UPPER&&you.duck)b.aim=0;
     b.pause=big(7,(mode==TRAIN?43:27)+random(14)-skill*2);
     b.pressure=0;
     b.follow=mode!=TRAIN&&random(100)<17+skill*7?attacks[b.plan].wind+5:0;
    }
   }else if(!cpu.move&&dist<112&&random(10)<2){b.guard=7;b.aim=b.target>0;}
  }
  if(b.follow==1&&cpu.move&&cpu.energy>330&&!b.guard){b.plan=cpu.move==JAB?CROSS:dist<106?HOOK:JAB;b.aim=!b.aim;}
  if(cpu.stagger){b.plan=b.follow=0;b.pressure=-1;}
  if(dist>141&&cpu.energy>190)b.pressure=1;
  c.advance=b.pressure;c.circle=b.side;c.block=b.guard;c.dodge=b.dodge==2;
  c.punch=b.plan;c.duck=b.aim&&(c.punch||c.block);
  b.plan=0;
  return c;
 }
 void inputMan(Man& p,const Controls &c,int i){
  dec(p.parry);dec(p.tired);dec(p.inv);dec(p.link);dec(p.hit);dec(p.stagger);dec(p.open);dec(p.slip);
  if(p.ttl&&!--p.ttl)p.queue=0;
  if(!p.link)p.combo=0;
  if(c.punch)p.order(c.punch,c.duck);
  if(p.move){
   p.age++;
   if(p.age>p.wind+p.recover)p.endMove();
   else if(p.age>p.wind+2&&p.queue&&p.link&&p.queue!=p.move&&p.combo<4)p.endMove();
  }
  p.guard=0;
  if(!p.move&&!p.stagger&&!p.slip){
   if(c.dodge&&p.energy>=115){
    p.slip=13;p.energy-=115;p.tired=10;
   }else if(p.queue){
    int q=p.queue;auto &m=attacks[q];
    if(p.energy>=m.cost*8){
     p.move=q;p.low=p.queuedLow;p.age=0;p.counter=p.open=0;
     p.wind=big(3,m.wind+(7-p.speed)/3+(p.energy<235?2:0)-(p.link?1:0)-p.tempo+(i?big(0,2-level):0));
     p.recover=big(5,m.back+(p.energy<215?4:0)+(7-p.speed)/2);
     p.energy=big(0,p.energy-m.cost*10);p.tired=9;p.round.thrown++;p.all.thrown++;
     if(q!=JAB)p.cap=big(620,p.cap-2);
    }else if(!i)tell(TIRED,i,19);
    p.queue=p.ttl=0;
   }else if(c.block)p.guard=1;
  }
  p.cover=limit(p.cover+(p.guard?2:-2),0,4);
  bool crouch=(p.move?p.low!=0:c.duck)&&!p.stagger;
  p.duck=limit(p.duck+(crouch?1:-1),0,4);
  if(!p.move&&!p.stagger&&!p.slip&&!p.tired){
   p.energy=small(p.cap,p.energy+(p.guard?4:7+p.gas/2));
   if(!p.guard)p.shield=small(100,p.shield+2);
  }
  if(p.shock&&!p.hit&&!(time%2))p.shock--;
 }
 void walk(Man& p,Controls c,V f){
  float v=(1.68f+.108f*p.speed)*(p.guard?.50f:1.f)*(p.duck?.73f:1.f);
  V d={};
  if(!p.stagger&&!p.move&&!p.slip){
   d=(f*float(c.advance)+f.side()*(c.circle*.86f))*v;
   if(c.advance&&c.circle)d=d*.73f;
  }else if(p.move&&p.age>=p.wind-3&&p.age<p.wind)d=f*(p.move<=CROSS?1.32f:.60f);
  p.pos=p.pos+d;
  bool active=d.dot(d)>.5f;
  if(active)p.foot=(p.foot+1)%32;
  p.walk=limit(p.walk+(active?1:-1),0,4);
 }
 void clampRing(){
  for(int k=0;k<2;k++){
   for(auto &p:a){p.pos.x=limit(p.pos.x,-221.f,221.f);p.pos.y=limit(p.pos.y,-221.f,221.f);}
   V d=a[1].pos-a[0].pos;float dist=d.len();
   if(dist<83||dist>234){
    V step=d.norm()*((limit(dist,83.f,234.f)-dist)*.5f);
    a[0].pos=a[0].pos-step;a[1].pos=a[1].pos+step;
   }
  }
 }
 void knock(int i){
  fallen=i;auto &p=a[i];p.drops++;p.down=1;
  a[1-i].round.downs++;a[1-i].all.downs++;
  up=expected=0;getUp=p.drops>=3?999:small(17,5+3*p.drops+(10-p.chin)/2);
  if(i)getUp=(p.drops>=3||p.life< -13||(p.drops==2&&random(100)<54-p.chin*3))?999:4+random(3)+p.drops;
  p.clear();a[1-i].clear();p.down=1;change(COUNT);stop=0;shake=7;noise(FALL);
 }
 void impact(int i,float dist){
  Man &p=a[i],&q=a[1-i];int m=p.move;auto &blow=attacks[m];
  bool ducked=q.duck>=3&&!p.low&&m!=UPPER&&!q.guard;
  bool evaded=q.slip>=4&&q.slip<=12&&m!=UPPER&&(!p.low||m==JAB);
  bool miss=dist>blow.range+p.card().reach-(p.low?2:0);
  if(miss||q.inv||ducked||evaded){
   p.open=14;p.link=p.combo=0;noise(WHOOSH);
   if(!miss&&!q.inv){tell(SLIPPED,1-i);q.parry=15;}
   else if(!i&&miss)tell(SHORT,i,12);
   return;
  }
  fx=6;body=p.low;left=1-i;force=m;
  p.link=small(20,p.recover+6);
  if(q.guard&&((q.duck>=2)==bool(p.low))){
   q.shield-=blow.damage*2+4;q.energy=big(0,q.energy-4*blow.cost);
   q.all.blocks++;q.round.blocks++;p.open=7;p.combo=0;
   if(q.shield>0&&q.energy>18){
    force=0;fx=4;noise(PARRY);tell(GUARDED,1-i,10);q.parry=8;stop=1;return;
   }
   q.guard=q.cover=0;q.shield=24;q.stagger=16;tell(BROKEN,1-i,20);
  }
  bool counter=q.open||q.move||p.parry;
  int points=(blow.damage*(91+p.power*4-q.chin*2)+(counter?blow.damage*30:0)+50)/100;
  if(q.duck>=2&&m==UPPER&&!p.low)points+=4;
  if(p.low){
   q.energy=big(0,q.energy-10*points);q.cap=big(550,q.cap-3*points);
   points=big(2,points*3/4);
  }
  if(i){points=mode==TRAIN?2:big(2,points*(8+2*level)/10);}
  p.combo=small(4,p.combo+1);p.counter=counter;p.parry=0;
  if(!q.stagger||hint!=BROKEN)tell(counter?COUNTER:p.combo>1?CHAIN:p.low?BODY_HIT:CLIP,i,13);
  for(int k=0;k<2;k++){auto &s=k?p.round:p.all;s.hits++;s.damage+=points;s.counters+=counter;s.body+=p.low;s.heavy+=m>=HOOK;}
  q.life-=points;q.shock+=points+(m>=HOOK?6:1);q.tired=9;
  q.hit=m>=HOOK?9:6;
  q.pos=q.pos+(q.pos-p.pos).norm()*float(m==JAB?2:m==CROSS?5:7);
  bool stopAttack=!q.move||q.age<q.wind-2||m>=HOOK||counter;
  if(stopAttack){
   q.stagger=big(q.stagger,m==JAB?3:m==CROSS?6:9);q.endMove();q.queue=q.link=0;
  }
  q.guard=q.slip=q.open=0;
  noise(m>=HOOK||counter?CRACK:SMACK);
  shake=m>=HOOK?5:2;stop=m>=HOOK?3:1;
  if(mode==TRAIN){
   if(q.life<=0){q.life=100;q.cap=q.energy=1000;}
  }else if(q.life<=0||q.shock>=92+q.chin*3)knock(1-i);
 }
 void fight(Input k){
  if(stop){stop--;for(int n=0;n<4;n++)if(k.tap("jkli"[n]))a[0].order(n+1,k.down('z'));return;}
  dec(fx);dec(shake);dec(hintTime);
  Controls c[2];auto &u=c[0];
  u.advance=k.down('d')-k.down('a');u.circle=k.down('w')-k.down('s');
  u.block=k.down(32);u.duck=k.down('z');u.dodge=k.tap('e');
  for(int n=0;n<4;n++)if(k.tap("jkli"[n]))u.punch=n+1;
  c[1]=ai(distance());V f=(a[1].pos-a[0].pos).norm();
  for(int i=0;i<2;i++){inputMan(a[i],c[i],i);walk(a[i],c[i],i?f*-1.f:f);}
  clampRing();
  int first=(time&1u);float dist=distance();
  for(int t=0;t<2&&page==FIGHT;t++){
   int i=t^first;
   if(a[i].move&&a[i].age==a[i].wind)impact(i,dist);
  }
  clampRing();film();
  if(mode==TRAIN){clock=small(5999*LOGIC_HZ,clock+1);return;}
  if(page==FIGHT&&--clock<=0)endRound();
 }
 int count()const{return big(0,(age-17)/LOGIC_HZ);}
 void onMat(Input k){
  dec(fx);dec(shake);dec(hintTime);
  auto &p=a[fallen];p.down=small(30,age+1);
  if(age<28)film();
  if(age<17)return;
  if(!fallen&&p.drops<3&&k.tap(expected?'d':'a')){expected^=1;up++;noise(CLICK);}
  if((age-17)%LOGIC_HZ==0)noise(PARRY);
  if(p.drops>=3&&age>47){done(1-fallen,2);return;}
  if(count()>=10){done(1-fallen,1);return;}
  if(count()>=3&&(fallen?count()>=getUp:up>=getUp))change(RISE);
 }
 void rise(){
  a[fallen].down=big(0,30-age);
  if(age<32)return;
  auto &p=a[fallen];p.life=small(85,big(p.life,0)+45+2*p.chin-11*p.drops);
  p.cap=big(550,p.cap-65);p.energy=small(p.cap,p.energy+280);
  resetPos(false);change(FIGHT);
 }
};
} // bx
