#pragma once
#include "Model.h"
namespace rl {
constexpr int hz=24000;
struct Sound {
 int index=0,mode=0;
 float rpm=0,load=0,speed=0,pressure=0,wind=0,air=0,pipe=0,trans=0,pops=0,master=0;
 float vent=0,skid=0;
 bool on=false,start=false,cut=false,horn=false,backfire=false,signal=false;
 static Sound capture(const Drive&d,const Options&o,Input u,bool flash,bool muted){
  Sound v;auto s=o.s;
  v.index=d.index;v.rpm=d.rpm;v.load=d.load;v.speed=d.speed;v.pressure=d.boost;
  v.on=d.ignition;v.start=d.crank!=0;v.cut=d.cut||d.shift;v.mode=s[VOICE];
  v.master=muted?0.f:s[VOLUME]*.1f;
  v.wind=s[WIND]*.2f;v.air=s[INDUCT]*.2f;v.pipe=s[EXHAUST]*.2f;
  v.trans=s[GEARNOISE]*.2f;v.pops=s[CRACKLE]*.2f;v.vent=d.blow/23.f;
  v.skid=unit((d.absLamp?.24f:0)+(u.hand?unit(d.speed*.06f):0)+(d.tc?.15f:d.slip));
  v.backfire=d.pop>0;v.horn=u.horn;v.signal=flash;
  return v;
 }
};
// One cycle spans two crank revolutions. Wavetables, pulse shaping and a short
// feedback pipe run on the audio task alone. No sample files or allocations.
struct Synth {
 float table[1024]={},ex[384]={},bank[16]={};
 uint32_t seed=194975;
 int idx=-1,cyl=0,wp=0,len=0;
 bool last=false,blip=false;
 float cyclePos=0,turb=0,whirr=0,crank=0,ha=0,hb=0,rpm=0,gain=0,load=0,comb=0,road=0;
 float hiss=0,spit=0,impulse=0,amp=0,cut=0,wind=0,air=0,dry=0,dc=0,y1=0,y2=0,whine=0;
 float rasp=0,sub=0,sharp=0,base=0,breath=0,drift=0,howl=0;
 void begin(){for(int i=0;i<1024;i++)table[i]=sinf(i*.00613592315f);}
 float sine(float phase)const{return table[int(phase*1024.f)&1023];}
 float noise(){
  seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
  return float(int32_t(seed))*(1.f/2147483648.f);
 }
 static float stepPhase(float &p,float rate){
  p+=rate;if(p>=1)p-=1;
  return p;
 }
 void select(int i){
  idx=i;auto&c=cars[i];cyl=c.cylinders();int key=c.id;
  bool cross=c.motor==V8||c.motor==V8T;
  bool flat=c.motor==B4||c.motor==B4T||c.motor==B6||c.motor==B6T;
  bool diesel=c.motor==D4;
  bool highrev=c.limit>=8000;
  base=(key*37%113)*.0027f;
  rasp=(diesel?.51f:cross?.38f:flat?.33f:cyl==3?.37f:.22f)+base*.36f;
  sub=(cross?.75f:flat?.55f:cyl==3?.45f:cyl>=10?.21f:.24f)+base;
  sharp=(highrev?.55f:c.turbo()?.22f:.34f)+base;
  breath=.09f+(key*29%79)*.0012f+(diesel?.14f:0);
  len=86+int(c.dl*1.14f)+(key*23%91);
  howl=235+(key*89%390)+(highrev?315:0);
  for(int j=0;j<cyl;j++){
   static const float lobes[]={1,.49f,1.12f,1.08f,.52f,1,.47f,.49f};
   bank[j]=(cross?lobes[j]:(j%2&&flat?.62f:1.f))*(.92f+((j*67+key*19)%23)*.008f);
  }
  memset(ex,0,sizeof(ex));wp=0;dc=comb=y1=y2=rpm=gain=0;
 }
 void render(Sound v,int16_t* out,int n){
  if(v.index!=idx)select(v.index);
  auto&c=cars[idx];float r=unit(v.rpm/c.limit);
  float roadSpeed=unit(v.speed/320),blower=v.pressure;
  float cab=v.mode==1?.40f:v.mode==2?1.12f:v.mode==4?.64f:.81f;
  float harmonics=sharp*(v.mode==3?1.52f:v.mode==5?.74f:1);
  float bass=sub*(v.mode==5?1.8f:v.mode==2?1.28f:1);
  float pipe=v.pipe*(v.mode==2?1.25f:.84f);
  float cutoff=clampf(.17f+sharp*.13f+cab*.45f*r+(v.mode==1?-.10f:.01f),.1f,.86f);
  float res=2.f*.947f*cosf(.0002617994f*(howl+v.load*118+v.mode*52));
  float airMix=v.air*(v.mode==4?1.8f:1);
  if(v.backfire&&!blip)spit=v.pops*(c.motor==D4?.18f:1);
  blip=v.backfire;
  if(v.signal!=last)impulse=.65f;
  last=v.signal;
  for(int j=0;j<n;++j){
   float rnd=noise();drift+=(rnd-drift)*.0015f;
   rpm+=(v.rpm-rpm)*.0032f;load+=(v.load-load)*.0038f;
   gain+=(v.master-gain)*.0042f;
   amp+=((v.on&&!v.start?1.f:0)-amp)*.0022f;
   cut+=((v.cut?.22f:1.f)-cut)*.014f;
   float t=stepPhase(cyclePos,rpm*(1.f/(120.f*hz))*(1+drift*(.08f+.76f*(1-r)*(1-r))));
   float fire=t*cyl;
   int k=int(fire);float p=fire-k;
   float envelope=bank[k%cyl];
   float wave=sine(fire)+harmonics*sine(fire*2.f+.065f)+rasp*sine(fire*3.f+.18f);
   float chest=bass*(sine(t*2+.05f)+.53f*sine(t*float((cyl+1)/2)+base))+.18f*sine(t);
   float burst=fmaxf(0,1-p*5);
   float motor=(wave*(.62f+.38f*envelope)+chest+burst*envelope*(.7f+breath*3*rnd)-.075f);
   float src=amp*cut*motor*(.15f+.18f*r+.30f*load);
   if(spit>.01f&&rnd>.996f)src+=spit*2.7f;
   src+=rnd*spit*.21f;spit*=.9991f;
   float tail=ex[wp];
   comb+=(tail-comb)*.49f;ex[wp]=src+.47f*comb;
   if(++wp==len)wp=0;
   float body=res*y1-.896809f*y2+(src-dry)*.38f;
   y2=y1;y1=body;dry=src;
   hiss+=(rnd-hiss)*.34f;road+=(rnd-road)*.048f;
   float turbo=sine(stepPhase(turb,(870+blower*1660+howl)*(.00004166667f)));
   float intake=(rnd-hiss)*(breath*load*r+v.vent*.32f)+blower*(.035f*turbo+.07f*hiss);
   float gear=sine(stepPhase(whirr,(v.speed*(5.2f+base*5)+rpm*.041f)/hz));
   float roll=v.wind*(road*1.1f+hiss*.18f)*roadSpeed+v.trans*gear*roadSpeed*.15f;
   roll+=v.skid*(hiss*.22f+.081f*sine(whirr*7));
   float starter=sine(stepPhase(crank,(165+howl*.063f)/hz));
   float key=v.start?(.21f*starter+.12f*rnd)*(.72f+.28f*sine(t*4)):0;
   float horn=sine(stepPhase(ha,399.f/hz))+sine(stepPhase(hb,502.f/hz));
   float signal=impulse*rnd+(v.horn?horn*.39f:0);impulse*=.985f;
   float mix=src*.64f+pipe*(.54f*comb+.50f*body+.39f*src)+airMix*intake+roll+key+signal;
   dc+=(mix-dc)*.003f;
   air+=(mix-dc-air)*cutoff;
   wind+=(air-wind)*(.25f+cab*.58f);
   float val=wind*1.48f;
   out[j]=int16_t(clampf(val/(1+.85f*fabsf(val))*gain,-.99f,.99f)*31600);
  }
 }
};
}
