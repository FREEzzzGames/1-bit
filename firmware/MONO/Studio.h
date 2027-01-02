#pragma once
#include "Audio.h"
namespace mono {
struct Studio : Audio {
 Page page=Pads;
 Folder folder;Writer writer;
 int loaded=0,files=0,field=0,zoom=0,slices=8,slot=1,sceneSel=0,recGain=3,threshold=0;
 int8_t wave[240]{};
 uint32_t viewA=0,viewB=0;
 bool sd=false,ready=false,hasProject=false,resample=false,mic=false,waiting=false,wantMic=false;
 bool toSong=false,sourceBounce=false,cut=false,underrun=false,imu=false,spkError=false;
 uint32_t aim=0,now=0,until=0,tapTime=0,confirmUntil=0,frameMs=0;
 int confirm=0,tiltValue=0;
 char notice[42]{},recent[64]{};
 Pattern clipboard,undoPattern;
 Pad undoPads[16]{},copiedPad{};
 int undoKind=0,undoIndex=0,clipType=0;
 bool dirty=false;
 void msg(const char*line,uint32_t ms=1550){copy(notice,line);until=now+ms;}
 bool ask(int code,const char*prompt){
  if(confirm==code&&int32_t(confirmUntil-now)>0){confirm=0;until=now;return true;}
  confirm=code;confirmUntil=now+3000;msg(prompt,3000);return false;
 }
 void snapshot(int what){
  undoKind=what;dirty=true;
  if(what==1){undoIndex=pat;undoPattern=current();}
  else{undoIndex=bank;memcpy(undoPads,s.pads+bank*16,sizeof undoPads);}
 }
 void undo(){
  if(!undoKind){msg("NOTHING TO UNDO");return;}
  if(undoKind==1){silence();pat=undoIndex;current()=undoPattern;bar=0;}
  else{bank=undoIndex;memcpy(s.pads+bank*16,undoPads,sizeof undoPads);if(page==Sample)peaks();}
  undoKind=0;msg("UNDONE");
 }
 void start(bool card){
  sd=card;
  if(sd){makeDirs();loaded=kit(s,files);}
  else for(int i=0;i<16;++i)builtin(s.pads[i],i);
  silence();ready=true;
  if(!loaded)msg(sd?"BUILT-IN KIT   /   7 IMPORT WAV":"NO SD   /   INTERNAL DRUMS",3000);
 }
 void peaks(){
  auto&p=active();viewA=0;viewB=p.frames;
  if(zoom&&p.frames){
   int length=bound(int(p.frames>>zoom),1,int(p.frames));
   int center=field==1?p.hi:p.lo;
   viewA=bound(center-length/2,0,int(p.frames)-length);viewB=viewA+length;
  }
  if(p.internal){
   for(int i=0;i<120;i++){
    uint32_t a=viewA+uint64_t(viewB-viewA)*i/120;
    uint32_t b=viewA+uint64_t(viewB-viewA)*(i+1)/120;
    int high=0,low=0;
    for(uint32_t n=a;n<b;n+=2){int x=Voice::synth(p.internal,n);if(x>high)high=x;if(x<low)low=x;}
    wave[i*2]=bound(low>>8,-128,127);wave[i*2+1]=bound(high>>8,-128,127);
   }
  }else waveform(p,wave,viewA,viewB);
 }
 void openPage(Page p){
  if(page==Browse&&p!=Browse)folder.closeDir();
  page=p;field=0;confirm=0;until=now;
  if(p==Sample){zoom=0;peaks();}
  if(p==Browse&&sd)folder.load();
  if(p==Project){hasProject=sd&&occupied(slot);}
  if(p==Song)sceneSel=bound(sceneSel,0,s.songLen);
  if(p==Seq)bar=bound(bar,0,current().bars-1);
 }
 void changeBank(int b){
  bank=wrap(b,8);levels=false;if(page==Sample){zoom=0;peaks();}
 }
 void loadSelection(bool preview){
  if(!sd){msg("NO SD CARD");return;}
  char file[96];if(!folder.pick(file))return;
  Pad picked;if(!readPad(picked,file)){msg("USE PCM 16 / MONO / 44.1 KHZ");return;}
  if(preview){hit(128,selected,s.velocity,-1,-1,&picked);return;}
  snapshot(2);active()=picked;openPage(Sample);hit(cur(),selected,s.velocity);msg("WAV ASSIGNED");
 }
 void doSave(){
  if(!sd){msg("INSERT SD AND RESTART");return;}
  silence();closeAll();
  if(occupied(slot)){
   int q=slot;
   do{q=q%99+1;}while(q!=slot&&occupied(q));
   if(q==slot){msg("ALL 99 SLOTS OCCUPIED");return;}
   slot=q;
  }
  hasProject=saveProject(s,slot);
  if(hasProject){
   char b[36];snprintf(b,sizeof b,"SAVED  /  MONO%02d.MNO",slot);msg(b);dirty=false;
  }else msg("SAVE FAILED / CHECK SD",2500);
 }
 void restore(bool fresh){
  silence();closeAll();
  if(fresh){
   s.~Session();new(&s)Session();start(sd);
  }else if(!sd||!loadProject(s,slot)){msg("LOAD FAILED / PROJECT KEPT");return;}
  pat=bar=cursor=selected=bank=sceneSel=undoKind=0;repeat=levels=dirty=false;
  silence();openPage(Pads);msg(fresh?"NEW SESSION":"PROJECT LOADED");
 }
 uint32_t exportLength(bool song)const{
  uint32_t bars=s.pat[pat].bars;
  if(song){
   bars=0;for(int i=0;i<s.songLen;i++)bars+=s.pat[s.song[i].pattern].bars*s.song[i].reps;
  }
  return (uint64_t(Hz)*240*bars+s.bpm/2)/s.bpm;
 }
 void bounce(bool assign,bool song){
  if(!sd){msg("SD REQUIRED FOR WAV");return;}
  if(song&&!s.songLen){msg("ADD A PATTERN TO SONG");return;}
  silence();closeAll();folder.closeDir();
  toSong=song;resample=assign;ioFault=false;aim=exportLength(song);
  if(!writer.begin(false,song)){msg("EXPORT OPEN FAILED");return;}
  rendering=true;play(song);
 }
 void finishWrite(bool keep){
  bool recorded=mic,load=recorded||resample;
  bool saved=writer.finish(keep);mic=waiting=rendering=wantMic=false;silence();
  if(!saved){
   msg(keep?"WAV WRITE FAILED / CHECK SD":"CANCELLED",2000);return;
  }
  copy(recent,writer.rel);
  if(load){
   Pad q;
   if(readPad(q,recent)){
    snapshot(2);active()=q;openPage(Sample);msg(recorded?"REC SAVED / PAD ASSIGNED":"RESAMPLED TO PAD",2300);return;
   }
  }
  if(page==Browse)folder.load();
  char b[42];snprintf(b,sizeof b,"SAVED  %.30s",recent);msg(b,3400);
 }
 void offline(int16_t*out){
  if(!rendering)return;
  int n=bound(int(aim-writer.frames),0,Block);audio(out,n);
  if(ioFault){finishWrite(false);msg("WAV READ ERROR / EXPORT STOPPED");ioFault=false;return;}
  if(!writer.append(out,n)||writer.frames>=aim)finishWrite(true);
 }
 void recordRequest(){
  if(sourceBounce){bounce(true,false);return;}
  if(!sd){msg("MIC NEEDS A MICROSD");return;}
  silence();closeAll();
  if(!writer.begin(true)){msg("RECORD OPEN FAILED");return;}
  wantMic=mic=true;waiting=threshold>0;resample=false;
 }
 void capture(int16_t*pcm,int n){
  int value=0;float gain=powf(10.f,recGain*3/20.f);
  for(int i=0;i<n;++i){
   int x=bound(int(pcm[i]*gain),-32768,32767);pcm[i]=int16_t(x);monitor(x);
   if(abs(x)>value)value=abs(x);
  }
  if(waiting&&value<threshold*328)return;
  waiting=false;
  if(!writer.append(pcm,n)||writer.frames>=uint32_t(Hz)*600u)wantMic=false;
 }
 void setValue(int dir,bool fine){
  if(page==Sample){
   auto&p=active();if(!p.filled())return;
   if(undoKind!=2||undoIndex!=bank)snapshot(2);
   int scale=dir*(fine?1:10);
   int distance=fine?dir:dir*bound(int(viewB-viewA)/120,1,10000000);
   switch(field){
    case 0:p.lo=bound(int(p.lo)+distance,0,p.hi-1);break;
    case 1:p.hi=bound(int(p.hi)+distance,p.lo+1,p.frames);break;
    case 2:p.pitch=bound(p.pitch+dir,-24,24);break;
    case 3:p.reverse^=1;break;
    case 4:p.gate^=1;break;
    case 5:p.loop^=1;break;
    case 6:p.attack=bound(p.attack+scale,0,5000);break;
    case 7:p.decay=bound(p.decay+scale,0,5000);break;
    case 8:p.sustain=bound(p.sustain+dir*(fine?1:5),0,100);break;
    case 9:p.release=bound(p.release+scale,0,5000);break;
    case 10:slices=bound(slices* (dir>0?2:1)/(dir>0?1:2),2,16);break;
    case 11:zoom=bound(zoom+dir,0,7);peaks();break;
    case 12:p.gain=bound(p.gain+dir*(fine?1:8),0,512);break;
   }
   if(zoom&&((field==0&&(p.lo<viewA||p.lo>=viewB))||(field==1&&(p.hi>viewB||p.hi<=viewA))))peaks();
  }else if(page==Seq){
   Pattern&p=current();
   if(field==0){if(!running){pat=wrap(pat+dir,Patterns);bar=0;}else msg("STOP TO CHANGE PATTERN");}
   if(field==1){if(!running){snapshot(1);p.bars=bound(p.bars+dir,1,4);bar=bound(bar,0,p.bars-1);}else msg("STOP TO CHANGE BARS");}
   if(field==2){auto&n=p.notes[bar*16+cursor][selected];if(n.vel){snapshot(1);n.vel=bound(n.vel+dir*(fine?1:5),1,127);}else s.velocity=bound(s.velocity+dir,1,127);}
   if(field==3){auto&n=p.notes[bar*16+cursor][selected];if(n.vel){snapshot(1);n.gate=bound(n.gate+dir,1,64);}}
   if(field==4)s.swing=bound(s.swing+dir,50,75);
   if(field==5)s.bpm=bound(s.bpm+dir,40,240);
  }else if(page==Mix){
   auto&t=s.mixer[selected];t.level=bound(t.level+dir*(fine?1:5),0,120);
  }else if(page==Fx){
   int n=bound((running?live[field]:s.fx[field])+dir*(fine?1:3),0,100);
   live[field]=n;
   if(running&&armed)s.pat[livePat].motion[step][field]=n+1;else s.fx[field]=n;
  }else if(page==Song){
   if(running)return;
   if(sceneSel<s.songLen){
    auto&r=s.song[sceneSel];
    if(field)r.reps=bound(r.reps+dir,1,16);else r.pattern=wrap(r.pattern+dir,Patterns);
   }else pat=wrap(pat+dir,Patterns);
  }else if(page==Record){
   if(field==0)recGain=bound(recGain+dir,0,8);
   if(field==1)threshold=bound(threshold+dir,0,80);
   if(field==2)sourceBounce=!sourceBounce;
  }else if(page==Project){slot=wrap(slot-1+dir,99)+1;hasProject=sd&&occupied(slot);}
  else if(page==Browse){for(int i=0;i<6;i++)folder.move(dir);}
  else if(page==Setup){
   switch(field){
    case 0:s.bpm=bound(s.bpm+dir*(fine?5:1),40,240);break;
    case 1:s.swing=bound(s.swing+dir,50,75);break;
    case 2:s.quant=wrap(s.quant+dir,4);break;
    case 3:s.velocity=bound(s.velocity+dir*(fine?1:5),1,127);break;
    case 4:s.rate=wrap(s.rate+dir,3);break;
    case 5:s.volume=bound(s.volume+dir*(fine?1:5),0,255);break;
    case 6:s.light=bound(s.light+dir*5,20,255);break;
    case 7:s.theme=wrap(s.theme+dir,4);break;
    case 8:s.metro^=1;break;
    case 9:s.poly=bound(s.poly+dir,1,Voices);for(int i=s.poly;i<Voices;i++)voice[i].closeFile();break;
   }
  }else s.bpm=bound(s.bpm+dir,40,240);
 }
 void editStep(int col){
  int t=bar*16+col;snapshot(1);auto&n=current().notes[t][selected];
  if(n.vel)n=Note{};else n={uint8_t(cur()),s.velocity,0,1};cursor=col;
 }
 void sequenceCopy(int key){
  if(page==Song){
   if(running||!s.songLen||sceneSel>=s.songLen)return;
   if(key=='x'){copiedScene=s.song[sceneSel];clipType=3;msg("SCENE COPIED");}
   else if(key=='c'&&clipType==3)s.song[sceneSel]=copiedScene;
   else if(key=='v'&&s.songLen<Scenes){
    for(int i=s.songLen;i>sceneSel;i--)s.song[i]=s.song[i-1];
    ++s.songLen;++sceneSel;
   }
  }else if(page==Seq){
   if(key=='x'){clipboard=current();clipType=1;msg("PATTERN COPIED");}
   if(key=='c'&&clipType==1&&!running){snapshot(1);current()=clipboard;bar=0;msg("PATTERN PASTED");}
   if(key=='v'&&!running){
    if(current().bars>=4){msg("4 BAR LIMIT");return;}
    snapshot(1);auto&p=current();int target=p.bars++;
    memcpy(p.notes+target*16,p.notes+bar*16,sizeof p.notes[0]*16);
    memcpy(p.motion+target*16,p.motion+bar*16,sizeof p.motion[0]*16);
    bar=target;msg("BAR DUPLICATED");
   }
  }else {
   if(key=='x'){copiedPad=active();clipType=2;msg("PAD COPIED");}
   if(key=='c'&&clipType==2){snapshot(2);active()=copiedPad;if(page==Sample)peaks();msg("PAD PASTED");}
   if(key=='v'){snapshot(2);Pad source=active();selected=wrap(selected+1,16);active()=source;msg("PAD DUPLICATED");}
  }
 }
 Scene copiedScene{};
 void chop(){
  Pad src=active();if(!src.filled()||src.hi-src.lo<uint32_t(slices)){msg("SLICE TOO SHORT");return;}
  if(!ask(10,"ENTER AGAIN / REPLACE BANK PADS"))return;
  snapshot(2);uint32_t n=src.hi-src.lo;
  for(int i=0;i<slices;i++){
   Pad&p=s.pads[bank*16+i];p=src;
   p.lo=src.lo+uint64_t(n)*i/slices;p.hi=src.lo+uint64_t(n)*(i+1)/slices;
   p.loopA=p.loopB=p.loop=p.gate=0;snprintf(p.label,sizeof p.label,"S%02d",i+1);
  }
  selected=0;openPage(Pads);msg("SLICED  /  Z UNDO");
 }
 void action(int mods){
  switch(page){
   case Pads:hit(cur(),selected,s.velocity,-1,Hz/2);break;
   case Sample:
    if(field==10)chop();
    else if(field>=3&&field<=5)setValue(1,false);
    else hit(cur(),selected,s.velocity,-1,Hz);
    break;
   case Seq:editStep(cursor);break;
   case Mix:s.mixer[selected].solo^=1;break;
   case Fx:
    if(mods&Shift){snapshot(1);for(auto&stepRow:current().motion)stepRow[field]=0;msg("AUTOMATION CLEARED");}
    else {int defaults[]={100,0,0,0,96};live[field]=s.fx[field]=defaults[field];}
    break;
   case Song:
    if(!running&&s.songLen<Scenes){
     int i=bound(sceneSel+1,0,s.songLen);
     for(int j=s.songLen;j>i;j--)s.song[j]=s.song[j-1];
     s.song[i]={uint8_t(pat),1};s.songLen++;sceneSel=i;
    }break;
   case Browse:loadSelection(mods&Shift);break;
   case Record:recordRequest();break;
   case Project:
    if(field==0)doSave();
    if(field==1&&ask(2,"ENTER AGAIN / LOAD SLOT"))restore(false);
    if(field==2&&ask(3,"ENTER AGAIN / NEW SESSION"))restore(true);
    if(field==3)bounce(false,false);
    if(field==4)bounce(false,true);
    break;
   case Setup:setValue(1,false);break;
  }
 }

 void move(int dir,bool vertical){
  switch(page){
   case Pads:selected=wrap(selected+dir*(vertical?8:1),16);break;
   case Seq:
    if(vertical)selected=wrap(selected+dir,16);
    else cursor=wrap(cursor+dir,16);
    break;
   case Mix:selected=wrap(selected+dir*(vertical?8:1),16);break;
   case Browse:if(vertical)folder.move(dir);else if(dir<0)folder.up();else loadSelection(true);break;
   case Song:
    if(vertical)sceneSel=bound(sceneSel+dir,0,bound(s.songLen,0,15));else field^=1;
    break;
   case Fx:field=wrap(field+dir,5);break;
   case Sample:field=wrap(field+dir,13);if(zoom)peaks();break;
   case Record:field=wrap(field+dir,3);break;
   case Project:field=wrap(field+dir,5);break;
   case Setup:field=wrap(field+dir,10);break;
  }
 }
 void key(const Input&i){
  now=i.now;int k=i.key,m=i.mods;
  if(!k){
   if(mic||rendering)return;
   tilting=m&Opt;heldSolo=m&Solo;repeat=m&Repeat;
   if(tilting){
    tilt=bound(i.tilt,0,100);
    if(armed&&running)s.pat[livePat].motion[step][0]=tilt+1;
   }
   return;
  }
  if(k<0){if(-k<=16)keyUp(-k-1);return;}
  if(rendering){if((k==' '&&(m&Fn))||k==KBack||k=='\x60')finishWrite(false);return;}
  if(mic){if(k==KReturn||k==KBack||k==' '||k=='\x60')wantMic=false;return;}
  if(k!=KReturn&&k!='b')confirm=0;
  if(k==' '&&(m&Fn)){silence();closeAll();msg("ALL VOICES OFF");return;}
  if(k>='0'&&k<='9'){
   if((m&Fn)&&k>='1'&&k<='8'){changeBank(k-'1');return;}
   openPage(Page(k=='0'?9:k-'1'));return;
  }
  if((m&Ctrl)&&k=='s'){doSave();return;}
  if((m&Ctrl)&&k=='z'){undo();return;}
  if(k==' '){
   if(running)silence();
   else if(page==Song&&!s.songLen)msg("ENTER TO ADD A SCENE");
   else play(page==Song);
   return;
  }
  if(k==KTab){
   if(!running)play(false);
   if(songMode){msg("RECORD IN PATTERN MODE");return;}
   if(!armed)snapshot(1);
   armed=!armed;msg(armed?"OVERDUB / TAB TO END":"OVERDUB OFF");
   return;
  }
  if(k=='['||k==']'){
   int dir=k=='['?-1:1;
   if(page==Seq&&!(m&Fn))bar=wrap(bar+dir,current().bars);
   else changeBank(bank+dir);
   return;
  }
  if(k==KBack||k=='\x60'){
   if(page==Browse&&folder.path[0])folder.up();
   else if(k==KBack&&page==Song&&!running&&sceneSel<s.songLen){
    for(int j=sceneSel;j+1<s.songLen;j++)s.song[j]=s.song[j+1];
    --s.songLen;sceneSel=bound(sceneSel,0,s.songLen);
   }else if(k==KBack&&page==Seq&&m&Shift){
    snapshot(1);for(auto&stepRow:current().notes)stepRow[selected]=Note{};msg("LANE CLEARED / Z UNDO");
   }else openPage(Pads);
   return;
  }
  if(k=='-'||k=='='){setValue(k=='-'?-1:1,m&Shift);return;}
  if(k==';'||k=='.'||k==','||k=='/'){
   if(page==Seq&&(m&Shift)){field=wrap(field+(k==';'||k==','?-1:1),6);return;}
   move((k==';'||k==',')?-1:1,k==';'||k=='.');return;
  }
  if(k==KReturn){action(m);return;}
  if(k=='q'){
   uint32_t dt=now-tapTime;
   if(tapTime&&dt>=250&&dt<=1500)s.bpm=uint8_t(60000/dt);
   tapTime=now;msg("TAP TEMPO",450);return;
  }
  if(k=='\\'){s.metro^=1;msg(s.metro?"METRONOME ON":"METRONOME OFF");return;}
  if(k=='l'){
   snapshot(2);active().loop^=1;
   if(active().loop)active().gate=1;
   msg(active().loop?"LOOP ON / HOLD PAD":"LOOP OFF");return;
  }
  if(k=='n'){levels=!levels;msg(levels?"16 LEVELS / VELOCITY":"NORMAL PADS");return;}
  if(k=='b'){
   if(ask(4,(m&Shift)?"B AGAIN / RESAMPLE TO PAD":"B AGAIN / EXPORT WAV"))bounce(m&Shift,page==Song);
   return;
  }
  if(k=='z'){undo();return;}
  if(k=='x'||k=='c'||k=='v'){sequenceCopy(k);return;}
  if(k=='m'&&page==Mix){s.mixer[selected].mute^=1;return;}
  if(k>127)return;
  auto letter=strchr(Keys,k);
  if(!letter)return;
  int b=int(letter-Keys);
  if(m&Mute){s.mixer[b].mute^=1;return;}
  if(m&Solo){soloLane=b;heldSolo=true;return;}
  if((m&Shift)||page==Mix||page==Browse||page==Record){
   selected=b;soloLane=b;
   if(page==Sample){zoom=0;peaks();}
   return;
  }
  if(page==Seq&&!armed){editStep(b);return;}
  if(!levels)selected=b;
  int power=levels?bound((b+1)*8,1,127):(m&Alt)?s.velocity/2+1:s.velocity;
  int slot=cur();lastRepeat=freeClock;
  if(!active().filled()){msg("EMPTY  /  7 TO LOAD WAV");return;}
  tap(b,slot,power);
  if(page==Sample){if(!levels)zoom=0;peaks();}
 }
 void info(View&v){
  auto&p=active();auto&patData=current();char*str=v.value;
  auto number=[&](int n,const char*unit=""){snprintf(str,sizeof v.value,"%d%s",n,unit);};
  if(page==Sample){
   v.begin=p.lo;v.end=p.hi;v.frames=p.frames;v.viewA=viewA;v.viewB=viewB;
   v.looping=p.loop;v.gate=p.gate;v.reverse=p.reverse;memcpy(v.wave,wave,sizeof wave);
   switch(field){
    case 0:number(p.lo);break;case 1:number(p.hi);break;
    case 2:number(p.pitch," ST");break;
    case 3:case 4:case 5:copy(v.value,(field==3?p.reverse:field==4?p.gate:p.loop)?"ON":"OFF");break;
    case 6:number(p.attack," MS");break;case 7:number(p.decay," MS");break;
    case 8:number(p.sustain,"%");break;case 9:number(p.release," MS");break;
    case 10:number(slices," PADS");break;case 11:number(1<<zoom,"X");break;
    case 12:number(p.gain*100/256,"%");break;
   }
  }else if(page==Seq){
   auto&n=patData.notes[bar*16+cursor][selected];
   if(field==0)number(pat+1);
   if(field==1)number(patData.bars);
   if(field==2)number(n.vel?n.vel:s.velocity);
   if(field==3)number(n.vel?n.gate:0);
   if(field==4)number(s.swing,"%");
   if(field==5)number(s.bpm);
  }else if(page==Browse){
   copy(v.path,folder.path);v.nlist=folder.size;v.row=folder.index-folder.top;v.index=folder.index;
   memcpy(v.list,folder.item,sizeof folder.item);
  }else if(page==Record){
   v.gain=recGain*3;v.threshold=threshold;v.cut=sourceBounce;
  }else if(page==Project){v.slot=slot;v.exists=hasProject;copy(v.filename,recent);}
  else if(page==Setup){
   const char*q[]={"FREE","1/16","1/8","1/4"};
   auto num=[&](int a,int n,const char*unit=""){snprintf(v.option[a],sizeof v.option[a],"%d%s",n,unit);};
   num(0,s.bpm);num(1,s.swing,"%");copy(v.option[2],q[s.quant]);num(3,s.velocity);
   copy(v.option[4],q[2-s.rate<1?1:2-s.rate]);if(s.rate==2)copy(v.option[4],"1/32");
   num(5,s.volume*100/255,"%");num(6,s.light*100/255,"%");copy(v.option[7],paletteName[s.theme]);
   copy(v.option[8],s.metro?"ON":"OFF");num(9,s.poly);
  }
 }
 void view(View&v,uint32_t ms){
  now=ms;
  if(ioFault&&!rendering){msg("WAV READ FAILED / CHECK SD");ioFault=false;}
  if(int32_t(now-confirmUntil)>=0)confirm=0;
  v.page=page;v.bank=bank;v.pad=selected;v.pat=pat;v.bar=bar;v.bars=current().bars;
  v.track=selected;v.step=step%16;v.playBar=step/16;v.activePat=livePat;
  v.cursor=cursor;v.field=field;v.bpm=s.bpm;v.theme=s.theme;v.vol=s.volume;v.light=s.light;
  v.ready=ready;v.sd=sd;v.files=files;v.loaded=loaded;v.running=running;v.armed=armed;v.repeat=repeat;v.levels=levels;
  v.metro=s.metro;v.solo=heldSolo;v.scene=scene;v.rep=cycle;v.scenePos=sceneSel;v.songLen=s.songLen;v.songMode=songMode;
  v.mic=mic;v.waiting=waiting;v.bouncing=rendering;v.recorded=writer.frames;v.renderSong=toSong;
  v.confirm=confirm;v.imu=tilting;v.clip=clipping;clipping=false;v.underrun=underrun||spkError;
  v.master=peak;peak=bound(peak-20,0,255);v.pos=0;v.frames=0;v.autoSteps=0;
  if(int32_t(until-now)>0)copy(v.notice,notice);else v.notice[0]=0;
  if(spkError&&!v.notice[0])copy(v.notice,"AUDIO OFF / CHECK CODEC");
  memcpy(v.song,s.song,sizeof s.song);
  memcpy(v.fx,running?live:s.fx,5);if(tilting)v.fx[0]=tilt;
  for(int j=0;j<5;j++)v.motion[j]=current().motion[step%64][j];
  for(int j=0;j<120;j++)v.scope[j]=scope[(scopeAt+j)%120];
  for(int j=0;j<16;j++){
   Pad&p=s.pads[bank*16+j];copy(v.names[j],p.label);
   v.on[j]=p.filled();v.env[j]=0;v.grid[j]=0;
   v.meter[j]=vu[j];v.hit[j]=flash[j];vu[j]=bound(vu[j]-18,0,255);flash[j]=bound(flash[j]-36,0,255);
   v.level[j]=s.mixer[j].level;v.flags[j]=s.mixer[j].mute|(s.mixer[j].solo<<1);
   if(heldSolo&&j==soloLane)v.flags[j]|=2;
   for(int k=0;k<16;k++)if(current().notes[bar*16+k][j].vel)v.grid[j]|=1u<<k;
   for(auto a:current().motion[bar*16+j])if(a)v.autoSteps|=1u<<j;
  }
  for(auto&ch:voice)if(ch.on&&ch.id>=0&&ch.id<128&&ch.id/16==bank){
   int64_t head=ch.head>>16;
   v.env[ch.id%16]=bound(int((head-ch.p.lo)*255/(ch.p.hi-ch.p.lo)),0,255);
   if(ch.id==cur())v.pos=bound(head,0,ch.p.frames);
  }
  if(page==Song)for(int j=0;j<Patterns;j++){
   v.lengths[j]=s.pat[j].bars;v.patternBeats[j]=0;
   for(int k=0;k<16;k++)for(auto&note:s.pat[j].notes[k])if(note.vel){v.patternBeats[j]|=1u<<k;break;}
  }
  info(v);if(rendering)v.frames=aim;
 }
};
}

