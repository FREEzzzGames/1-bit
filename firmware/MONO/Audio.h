#pragma once
#include "Card.h"
namespace mono {
// Per-voice streaming cache. A voice owns its trigger-time slice, even when
// the pad has since been edited. File handles are reused on retrigger.
struct Voice {
 Pad p;FILE*file=nullptr;
 static constexpr int Cache=1536;
 int16_t pcm[Cache+1]{};
 int32_t first=-1,last=-1;uint32_t offset=0,age=0,increment=65536;
 int64_t head=0;int id=-1,track=0,key=-1;
 int a=0,d=0,r=0,hold=-1,releaseLeft=-1;
 float velocity=0,sustain=1,gain=0,releaseGain=0;
 bool on=false;
 void reset(){on=false;key=-1;}
 void closeFile(){reset();if(file)fclose(file);file=nullptr;first=last=-1;}
 bool start(const Pad&source,int slot,int lane,int vel,int button,int duration){
  reset();
  if(!source.filled())return false;
  if(source.internal){if(file)closeFile();}
  else if(!file||strcmp(source.file,p.file)!=0){
   closeFile();file=openFile(source.file);uint32_t frames=0;
   if(!file||!wavInfo(file,offset,frames)||frames<source.hi){closeFile();return false;}
  }
  p=source;id=slot;track=lane;key=button;age=0;
  head=int64_t(p.reverse?p.hi-1:p.lo)<<16;
  increment=uint32_t(65536.f*exp2f(p.pitch/12.f)+.5f);
  a=p.attack*Hz/1000;d=p.decay*Hz/1000;r=p.release*Hz/1000;
  sustain=p.sustain/100.f;velocity=vel*(1.f/127)*p.gain*(1.f/256);
  hold=(p.gate||p.loop)?duration:-1;releaseLeft=-1;gain=0;on=true;
  return true;
 }
 void release(){
  if(!on||(!p.gate&&!p.loop)||releaseLeft>=0)return;
  if(!r){reset();return;}
  releaseLeft=r;releaseGain=gain;
 }
 bool fill(int n){
  int from=p.reverse?bound(n-Cache+1,0,n):n;
  int count=bound(int(p.frames)-from,1,Cache+1);
  if(!file||fseek(file,offset+from*2,SEEK_SET)){closeFile();return false;}
  size_t got=fread(pcm,2,count,file);
  if(got!=size_t(count)){closeFile();return false;}
  first=from;last=from+int(got);return true;
 }
 static int synth(int kind,uint32_t n){
  const int k=kind-1;float t=n*(1.f/Hz);
  uint32_t z=(n+7781u)*(k+49u);z^=z<<13;z^=z>>17;z^=z<<5;z*=0x5bd1e995u;
  float noise=int16_t(z>>16)*(1.f/32768);
  float e=1.f/(1.f+t*(k==3||k==5||k==13?56.f:k==4||k==15?8.f:15.f));
  float x=noise;
  if(k==0)x=sinf(6.283185f*(47.f*t+1.6f*(1.f-e)))+noise*e*e*.13f;
  else if(k==1||k==2)x=noise*.8f+.38f*sinf(t*1150)*e;
  else if(k==3||k==4||k==13||k==15)x=.68f*noise;
  else x=.77f*sinf(t*(k==5?3540.f:k>=12?3670.f+k*77:(k-4)*263.f)+3.f*(1-e))+.2f*noise*e;
  return int(x*24100*e*e);
 }
 inline int next(bool&ioFault){
  if(hold==0)release();
  if(hold>0)--hold;
  if(!on)return 0;
  bool repeating=p.loop&&releaseLeft<0;
  int lo=p.lo,hi=p.hi;
  if(repeating&&p.loopB>p.loopA&&p.loopA>=p.lo&&p.loopB<=p.hi){
   if(p.reverse)lo=p.loopA;else hi=p.loopB;
  }
  int n=int(head>>16);
  if(n<lo||n>=hi){
   if(!repeating){reset();return 0;}
   if(p.loopB>p.loopA&&p.loopA>=p.lo&&p.loopB<=p.hi){lo=p.loopA;hi=p.loopB;}
   int64_t span=int64_t(hi-lo)<<16,base=int64_t(lo)<<16;
   head=base+((head-base)%span+span)%span;n=int(head>>16);
  }
  int x;
  if(p.internal)x=synth(p.internal,n);
  else{
   if(n<first||n>=last||(n==last-1&&n+1<int(p.frames)&&!p.reverse)){
    if(!fill(n)){ioFault=true;return 0;}
   }
   int i=n-first;x=pcm[i];
   if(n+1<last&&n+1<hi)x+=((int(pcm[i+1])-x)*int((head&65535)>>1))>>15;
  }
  if(releaseLeft>=0){gain=releaseGain*releaseLeft/r;if(!--releaseLeft)reset();}
  else if(int(age)<a)gain=float(age)/a;
  else if(int(age)<a+d)gain=1-(1-sustain)*(int(age)-a)/d;
  else gain=sustain;
  ++age;head+=p.reverse?-int(increment):int(increment);
  int remain=p.reverse?n-lo:hi-1-n;
  float fade=!repeating&&remain<32?remain*(1.f/32):1.f;
  return int(x*velocity*gain*fade);
 }
};
struct Audio {
 Session s;Voice voice[Voices];
 bool ioFault=false,overload=false,clipping=false,running=false,armed=false,songMode=false,rendering=false;
 bool levels=false,repeat=false,heldSolo=false,tilting=false;
 int bank=0,selected=0,pat=0,bar=0,cursor=0,step=0,scene=0,cycle=0,livePat=0,soloLane=0;
 int phase=0,span=1,nextEvent=0,due[Tracks]{},click=0,tilt=100;
 int echoAt=0,sub=0,echoLen=5512;
 int16_t echo[8400]{}; // half-rate, tempo-synced feedback
 float lowpass=0,lp=1,send=0,drive=0,limit=31200,masterGain=1,echoInput=0;
 int bits=0;uint8_t live[5]{},held[16]{},vel[16]{},vu[16]{},flash[16]{};
 int holdPad[16]{},origin[16]{},originPat[16]{},lastVel=0;
 int8_t scope[120]{};int scopeAt=0,scopeClock=0,scopePeak=0,peak=0;
 uint32_t frames=0,freeClock=0,lastRepeat=0,totalSteps=0;float fraction=0;
 uint8_t levelNow[16]{};
 int cur()const{return bank*16+selected;}
 Pad& active(){return s.pads[cur()];}
 Pattern& current(){return s.pat[pat];}
 void closeAll(){for(auto&v:voice)v.closeFile();}
 void silence(){
  running=armed=songMode=false;phase=step=scene=cycle=click=0;livePat=pat;
  for(auto&v:voice)v.reset();
  memset(echo,0,sizeof echo);memset(held,0,sizeof held);memset(vu,0,sizeof vu);
  memset(scope,0,sizeof scope);memset(flash,0,sizeof flash);
  peak=lowpass=echoInput=0;masterGain=1;memcpy(live,s.fx,5);
 }
 int duration(int at)const{
  return int((Hz*30.f/s.bpm)*((at&1)?100-s.swing:s.swing)*.01f);
 }
 void fxParams(){
  const auto*f=running?live:s.fx;int cut=tilting?tilt:f[0];
  lp=cut==100?1.f:1.f-expf(-.009f*expf(cut*.058f));
  send=f[1]*.0065f;drive=f[3]*.04f;limit=32700.f*(.35f+.0065f*f[4]);
  bits=f[2]*12/100;
  echoLen=bound(Hz*15/s.bpm,1,8399);
  bool solo=false;
  for(auto&t:s.mixer)if(t.solo)solo=true;
  for(int i=0;i<16;i++){
   auto&t=s.mixer[i];bool audible=heldSolo?i==soloLane:(!solo||t.solo);
   levelNow[i]=(t.mute||!audible)?0:t.level;
  }
 }
 bool hit(int slot,int lane,int power,int button=-1,int durationSamples=-1,const Pad*preview=nullptr){
  const Pad&p=preview?*preview:s.pads[slot];
  if(!p.filled())return false;
  int target=-1,freeSlot=-1,oldest=0;
  for(int i=0;i<s.poly;i++){
   Voice&v=voice[i];
   if(v.on&&p.choke&&p.choke==v.p.choke)v.reset();
   if(v.id==slot&&v.p.file[0]&&strcmp(v.p.file,p.file)==0)target=i;
   if(v.on&&v.id==slot)target=i;
   if(!v.on&&(freeSlot<0||!v.file))freeSlot=i;
   if(v.age>voice[oldest].age)oldest=i;
  }
  if(target<0)target=freeSlot<0?oldest:freeSlot;
  if(!voice[target].start(p,slot,lane,power,button,durationSamples)){
   ioFault=true;return false;
  }
  flash[lane]=255;
  if(slot/16==bank)vel[slot%16]=power;
  lastVel=power;return true;
 }
 void keyUp(int b){
  if(!held[b])return;
  for(auto&v:voice)if(v.on&&v.key==b)v.release();
  if(armed&&running&&origin[b]>=0&&originPat[b]==livePat){
   int dist=wrap(step-origin[b],s.pat[livePat].bars*16);
   auto&n=s.pat[livePat].notes[origin[b]][holdPad[b]%16];
   if(n.pad==holdPad[b]&&dist>0&&dist<=s.pat[livePat].bars*16-1)n.gate=bound(dist+(phase>span/2),1,64);
  }
  held[b]=0;
 }
 void tap(int button,int slot,int power){
  if(!hit(slot,slot%16,power,button))return;
  held[button]=power;holdPad[button]=slot;origin[button]=-1;
  if(armed&&running){
   Pattern&p=s.pat[livePat];int grid=s.quant==3?4:s.quant==2?2:1;
   int t=step;
   if(s.quant)t=((step%grid)*span+phase>=span*grid/2?step/grid+1:step/grid)*grid%(p.bars*16);
   auto&n=p.notes[t][slot%16];
   n={uint8_t(slot),uint8_t(power),uint8_t(s.quant?0:bound(int(phase*256/span),0,255)),1};
   origin[button]=t;originPat[button]=livePat;
  }
 }
 void enterStep(){
  auto&p=s.pat[livePat];
  float len=(Hz*30.f/s.bpm)*((step&1)?100-s.swing:s.swing)*.01f+fraction;
  span=int(len);fraction=len-span;phase=0;nextEvent=span;
  if(!step)memcpy(live,s.fx,5);
  for(int i=0;i<5;i++)if(p.motion[step][i])live[i]=p.motion[step][i]-1;
  fxParams();
  if(s.metro&&!(step%4)&&!rendering)click=700;
  for(int j=0;j<Tracks;j++){
   auto&n=p.notes[step][j];due[j]=n.vel?span*n.shift/256:span;
   if(nextEvent>due[j])nextEvent=due[j];
  }
 }
 void triggerDue(){
  nextEvent=span;
  for(int j=0;j<Tracks;j++){
   if(due[j]<=phase){
    due[j]=span;auto&n=s.pat[livePat].notes[step][j];
    if(n.vel&&levelNow[j])hit(n.pad,j,n.vel,-1,n.gate*Hz*15/s.bpm);
   }
   if(due[j]<nextEvent)nextEvent=due[j];
  }
 }
 void play(bool arrange){
  silence();songMode=arrange&&s.songLen;livePat=songMode?s.song[0].pattern:pat;
  totalSteps=0;running=true;fraction=0;freeClock=0;lastRepeat=0;enterStep();
 }
 void advance(){
  totalSteps++;step++;
  if(step>=s.pat[livePat].bars*16){
   step=0;
   if(songMode){
    if(++cycle>=s.song[scene].reps){cycle=0;++scene;}
    if(scene>=s.songLen){running=false;scene=0;armed=false;return;}
    livePat=s.song[scene].pattern;
   }else if(rendering){running=false;return;}
   else livePat=pat;
  }
  enterStep();
 }
 int filter(int input){
  lowpass+=(input-lowpass)*lp;
  int x=int(lowpass);
  if(bits)x=(x>>bits)*(1<<bits);
  float y=x;
  if(drive>0)y=y*(1+drive)/(1+drive*fabsf(y)/30500.f);
  int idx=echoAt-echoLen;if(idx<0)idx+=8400;
  int old=echo[idx];
  if(sub){
   echo[echoAt]=int16_t(bound(int((echoInput+y)*.5f+old*.43f),-32768,32767));
   if(++echoAt==8400)echoAt=0;
  }else echoInput=y;
  sub^=1;
  y+=old*send;
  if(click>0){y+=(click%38<19?7:-7)*click;--click;}
  float mag=fabsf(y);
  if(mag*masterGain>limit){masterGain=limit/mag;clipping=true;}
  else masterGain+=(1-masterGain)*.0004f;
  return bound(int(y*masterGain),-32767,32767);
 }
 void monitor(int x){
  int a=peak16(x);if(a>peak)peak=a;
  if(abs(x)>abs(scopePeak))scopePeak=x;
  if(++scopeClock==24){scope[scopeAt]=int8_t(scopePeak>>8);scopeAt=(scopeAt+1)%120;scopeClock=scopePeak=0;}
 }
 void audio(int16_t*out,int count){
  fxParams();int interval=(Hz*15/s.bpm*2)>>s.rate;
  int high[16]{};
  for(int i=0;i<count;i++){
   if(running&&phase>=span)advance();
   if(running&&phase>=nextEvent)triggerDue();
   if(repeat&&!rendering&&freeClock-lastRepeat>=uint32_t(interval)){
    lastRepeat=freeClock;
    for(int j=0;j<16;j++)if(held[j])tap(j,holdPad[j],held[j]);
   }
   int x=0;
   for(int j=0;j<s.poly;j++){
    Voice&v=voice[j];if(!v.on)continue;
    int lane=v.track;int y=v.next(ioFault)*levelNow[lane]/100;
    x+=y;if(abs(y)>high[lane])high[lane]=abs(y);
   }
   out[i]=filter(x);monitor(out[i]);
   if(running)++phase;
   ++frames;++freeClock;
  }
  for(int j=0;j<16;j++){
   int a=peak16(high[j]);if(a>vu[j])vu[j]=a;
  }
 }
};
}

