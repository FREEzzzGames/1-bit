#pragma once
#include "Pixel.h"
namespace mono {
struct Visual:Pixel {
 const View*v=nullptr;
 int battery=0;
 Ink accent=0;
 Ink padColor(int i)const{return i<8?color(i):wheel(220-(i-8)*28);}
 void header(){
  fade(0,0,240,16,rgb(0x211c39),black);wordmark(4,4,1);
  box(43,3,1,9,grid);fmt(50,4,paper,"%03d",v->bpm);label(71,4,"BPM",smoke);
  Ink state=v->mic||v->armed?heat:v->running?color(4):soft;
  if(v->running&&!v->armed){for(int i=0;i<5;i++)box(100+i,3+i,1,9-2*i,state);}
  else bevel(99,4,7,7,state);
  label(111,4,v->mic||v->armed?"REC":v->running?"PLAY":"STOP",state);
  fmt(144,4,color(3),"P%02d",v->activePat+1);
  for(int j=0;j<11;j++)box(169+j*3,4,2,7,v->master*11>j*255?wheel(126-j*12):grid);
  if(v->underrun)label(204,4,"!",heat);
  if(v->clip)box(201,4,2,7,heat);
  frame(214,4,19,8,soft);box(233,6,2,4,soft);
  if(battery>=0)box(216,6,bound(battery*15/100,0,15),4,battery<20?heat:color(4));
  for(int x=0;x<240;x++)dot(x,15,blend(black,wheel(x),85));
 }
 void title(const char*name,const char*detail=nullptr){
  icon(5,20,v->page,accent);label(17,21,name,paper,1,24,true);
  if(detail)right(234,21,detail,accent);
 }
 void footer(const char*hint){
  if(v->notice[0]){
   Ink bg=v->confirm?gold:accent;box(0,120,240,15,bg);center(120,124,v->notice,black,39);
  }else{
   box(0,120,240,15,panel);box(0,120,3,15,accent);label(7,124,hint,soft,1,38);
  }
 }
 void scope(int x,int y,int w,int h,Ink bg,bool rainbow=true){
  box(x,y,w,h,bg);
  for(int i=0;i<w;i+=8)for(int j=2;j<h;j+=5)dot(x+i,y+j,grid);
  int mid=y+h/2,last=mid;
  for(int i=0;i<w;i++){
   Ink c=rainbow?wheel(i*210/w+time/70):heat;
   int t=bound(mid-v->scope[i*120/w]*h/210,y+1,y+h-2);
   box(x+i,bound(t<mid?t:mid,y,y+h-1),1,abs(t-mid)+1,blend(bg,c,85));
   if(i)line(x+i-1,last,x+i,t,c);
   last=t;
  }
 }
 void pads(){
  static constexpr char row[]="WERTYUIOASDFGHJK";
  char b[22];snprintf(b,sizeof b,"%c%02d  %.8s",'A'+v->bank,v->pad+1,v->on[v->pad]?v->names[v->pad]:"EMPTY");
  title(v->levels?"16 LEVELS":v->loaded?bankName[v->bank]:"PADS",b);
  for(int j=0;j<16;j++){
   int x=4+(j%8)*29,y=33+32*(j/8);
   bool sel=v->pad==j,mute=v->flags[j]&1,filled=v->on[j]||v->levels;
   Ink col=padColor(j);
   if(mute||!filled)col=grid;
   int strength=v->hit[j];
   Ink high=blend(col,paper,strength*2/3);
   Ink bottom=blend(black,col,filled?125:50);
   bevel(x,y+2,27,29,blend(black,col,90));
   fade(x+1,y+1,25,26,high,bottom);
   frame(x,y,27,28,blend(col,paper,66));
   box(x+2,y+1,23,1,blend(high,paper,85));
   box(x+1,y+16,25,11,blend(black,col,strength>160?110:52));
   char letter[]={row[j],0};
   label(x+3,y+5,letter,mute||!filled?smoke:black,1,1,true);
   if(v->levels)fmt(x+9,y+5,black,"%03d",bound((j+1)*8,1,127));
   else if(v->flags[j])label(x+16,y+5,mute?"M":"S",mute?heat:black);
   else{
    for(int k=0;k<4;k++){
     int h=2+k*2;box(x+14+3*k,y+12-h,2,h,v->meter[j]*4>255*k?paper:blend(black,col,110));
    }
   }
   if(v->levels)center(x+13,y+18,"VEL",paper);
   else center(x+13,y+18,filled?v->names[j]:"--",mute?smoke:paper,4);
   if(v->env[j])box(x+1,y+26,1+v->env[j]*24/255,1,paper);
   if(sel){frame(x-1,y-1,29,31,paper);box(x+8,y-1,11,2,paper);}
   if(strength>180)frame(x+1,y+1,25,26,paper);
  }
  int x=4;
  for(int k=0;k<16;k++){
   bool on=false;for(int l=0;l<16;l++)if(v->grid[l]&(1<<k)){on=true;break;}
   box(x+k*7,101,6,6,v->running&&v->step==k?paper:on?wheel(10*k):k%4==0?smoke:grid);
  }
  fmt(4,111,soft,"%s  %s  %s",v->sd?"SD":"ROM",v->repeat?"RPT":"1/16",v->metro?"CLICK":"");
  scope(121,98,115,20,panel);
  footer(v->levels?"N NORMAL    ALT SOFT    SPACE PLAY":"[ ] BANK   AA SELECT   TAB OVERDUB");
 }
 int wx(uint32_t pos)const{
  if(pos<=v->viewA||v->viewB<=v->viewA)return 5;
  if(pos>=v->viewB)return 234;
  return 5+uint64_t(pos-v->viewA)*229/(v->viewB-v->viewA);
 }
 void sample(){
  char b[48];snprintf(b,sizeof b,"%c%02d  %.8s",'A'+v->bank,v->pad+1,v->names[v->pad]);title("SAMPLE",b);
  int x1=wx(v->begin),x2=wx(v->end);
  fade(4,33,232,51,panel,black);
  box(x1,33,x2-x1,51,rgb(0x101c32));
  for(int i=0;i<=16;i++){int x=5+i*229/16;box(x,33,1,i%4==0?6:3,smoke);for(int y=42;y<=83;y+=5)dot(x,y,grid);}
  box(5,58,230,1,grid);
  for(int x=5;x<=234;x++){
   int i=(x-5)*120/230;
   int a=58-v->wave[i*2+1]*24/128,bottom=58-v->wave[i*2]*24/128;
   Ink c=x<x1||x>x2?smoke:wheel((x-5)*198/230+19);
   box(x,a,1,bottom-a+1,blend(black,c,190));dot(x,a,c);dot(x,bottom,c);
   if(x%2==0)box(x,(a+58)/2,1,(bottom-a)/2+1,c);
  }
  if(v->field==10&&v->frames){
   int slices=bound(atoi(v->value),2,16);
   for(int j=1;j<slices;j++)box(x1+(x2-x1)*j/slices,33,1,51,paper);
  }
  box(x1,33,1,51,color(3));box(x1,33,6,4,color(3));box(x2,33,1,51,heat);box(x2-5,33,6,4,heat);
  if(v->pos)box(wx(v->pos),33,2,51,paper);
  fmt(5,88,color(3),"%lu MS",(unsigned long)(uint64_t(v->begin)*1000/Hz));
  fmt(84,88,soft,"%s %s %s",v->reverse?"REV":"FWD",v->looping?"LOOP":"",v->gate?"G":"");
  snprintf(b,sizeof b,"%lu MS",(unsigned long)(uint64_t(v->end)*1000/Hz));right(234,88,b,heat);
  bevel(4,100,232,17,panel);bevel(4,100,93,17,accent);
  fmt(9,105,black,"%02d %s",v->field+1,editName[v->field]);right(228,105,v->value,paper);
  footer(v->frames?(v->field==10?"ENTER SLICE   - + COUNT    Z UNDO":"< > EDIT    - + VALUE   AA FINE"):"7 LOAD WAV   /   8 RECORD");
 }
 void seq(){
  const char*param[]={"PAT","BARS","VEL","GATE","SWNG","BPM"};char b[48];
  snprintf(b,sizeof b,"%s %s  BAR %d/%d",param[v->field],v->value,v->bar+1,v->bars);title("SEQUENCE",b);
  int start=bound(v->track-3,0,9);
  for(int i=0;i<16;i++){
   int x=44+i*12;
   if(i%4==0)fmt(x,33,soft,"%02d",i+1);
   if(v->autoSteps&(1<<i))box(x,40,9,1,heat);
   if(v->running&&i==v->step&&v->bar==v->playBar&&v->pat==v->activePat)box(x-1,41,12,78,blend(black,paper,75));
  }
  for(int j=0;j<7;j++){
   int t=j+start,y=43+j*11;Ink c=padColor(t);
   bool sel=t==v->track;
   if(sel)bevel(3,y-1,37,11,c);
   label(5,y+1,v->on[t]?v->names[t]:"--",sel?black:c,1,5);
   if(v->flags[t]&1)box(37,y+1,2,7,heat);
   for(int i=0;i<16;i++){
    int x=44+i*12;bool on=v->grid[t]&(1<<i);
    Ink bg=on?c:(i/4)%2?grid:rgb(0x1b2440);
    if(sel&&!on)bg=blend(bg,c,52);
    bevel(x,y,10,9,bg);
    if(on){box(x+1,y,8,1,blend(c,paper,166));box(x+1,y+7,8,2,blend(black,c,136));}
    if(v->running&&i==v->step&&v->bar==v->playBar&&v->pat==v->activePat)box(x,y+7,10,2,paper);
    if(sel&&i==v->cursor)frame(x-1,y-1,12,11,paper);
   }
  }
  footer("PAD STEP   AA+ARROW PARAM   V BAR");
 }
 void mix(){
  title("MIXER",v->pad<8?"01 - 08":"09 - 16");
  for(int i=0;i<8;i++){
   int t=(v->pad/8)*8+i;bool sel=t==v->pad;
   int x=5+i*29;
   Ink c=padColor(t);
   if(sel)bevel(x-1,32,27,86,blend(black,c,65));
   center(x+12,34,v->names[t],sel?paper:c,4);
   box(x+2,45,14,57,panel);box(x+19,46,2,55,grid);
   for(int k=0;k<14;k++){
    bool lit=v->meter[t]*14>k*255&&!(v->flags[t]&1);
    Ink col=wheel(142-10*k);
    box(x+3,98-k*4,12,3,lit?col:blend(panel,col,40));
   }
   int y=99-v->level[t]*52/120;bevel(x+16,y-2,8,5,c);box(x+17,y,6,1,paper);
   if(v->flags[t])center(x+12,106,v->flags[t]&1?"MUTE":"SOLO",v->flags[t]&1?heat:color(3));
   else fmt(x+4,106,sel?paper:soft,"%03d",v->level[t]);
  }
  footer("PAD SELECT   - + GAIN   M   ENT SOLO");
 }
 void fx(){
  title("MASTER FX",v->imu?"TILT / LP":v->armed?"AUTO WRITE":"OPT / TILT");
  scope(4,33,232,19,panel);
  for(int j=0;j<5;j++){
   int y=55+13*j;Ink c=color(j+3);bool sel=v->field==j;
   if(sel)bevel(4,y,232,12,blend(black,c,52));
   if(v->motion[j])box(5,y+2,2,8,heat);
   label(10,y+2,fxName[j],sel?paper:c);
   int n=v->fx[j],bw=124*n/100;box(53,y+2,124,8,grid);
   for(int k=0;k<bw;k++)box(53+k,y+2,1,8,blend(c,color(j+4),k*2));
   for(int k=1;k<10;k++)box(53+k*124/10,y+2,1,8,black);
   if(sel)box(53+bound(bw-1,0,123),y+1,2,10,paper);
   char b[14];
   if(j==2)snprintf(b,sizeof b,"%d BIT",16-12*n/100);
   else if(!j&&n==100)copy(b,"OPEN");
   else snprintf(b,sizeof b,"%d%%",n);
   right(230,y+2,b,sel?paper:c);
  }
  footer("< > FX   - + DEPTH   TAB AUTOMATION");
 }

 void song(){
  char b[22];snprintf(b,sizeof b,"ADD P%02d    %02d/16",v->pat+1,v->songLen);
  title("SONG",b);
  int top=bound(v->scenePos-2,0,11);
  for(int j=0;j<5;j++){
   int i=top+j,y=33+17*j;
   if(i>v->songLen)break;
   bool sel=i==v->scenePos;
   if(i==v->songLen){bevel(4,y,232,15,panel);label(11,y+4,"+  ENTER TO INSERT PATTERN",sel?accent:soft);break;}
   int p=v->song[i].pattern;Ink c=color(p);
   bevel(4,y,232,15,sel?blend(panel,c,90):panel);
   bevel(4,y,24,15,c);fmt(10,y+4,black,"%02d",i+1);
   fmt(34,y+4,paper,"P%02d",p+1);
   for(int k=0;k<16;k++)box(59+6*k,y+4,5,7,(v->patternBeats[p]&(1<<k))?c:grid);
   fmt(162,y+4,soft,"%d BAR",v->lengths[p]);
   fmt(209,y+4,paper,"X%02d",v->song[i].reps);
   if(sel)box(v->field?208:33,y+12,20,2,paper);
   if(v->running&&v->songMode&&i==v->scene)frame(3,y-1,234,17,paper);
  }
  footer("ENTER ADD    < > FIELD   - + EDIT");
 }
 void browse(){
  char b[24];snprintf(b,sizeof b,"TO %c%02d  %d WAV",'A'+v->bank,v->pad+1,int(v->files));title("BROWSE",b);
  label(5,33,*v->path?v->path+bound(int(strlen(v->path))-37,0,95):"/ FREEZZZSAMPLER",smoke,1,38);
  if(!v->sd||!v->nlist)center(120,72,!v->sd?"NO MICROSD":"EMPTY / BACK TO PARENT",heat);
  for(int i=0;i<v->nlist;i++){
   auto&e=v->list[i];int y=43+i*13;bool sel=i==v->row;
   Ink col=sel?black:e.dir?color(5):paper;
   bevel(4,y,232,12,sel?accent:panel);
   if(e.dir){box(8,y+3,4,2,col);box(8,y+4,9,6,col);}
   else icon(9,y+1,1,col);
   int n=strlen(e.name),off=0;
   if(sel&&n>30)off=bound(int((time/290)%(n-30+10))-4,0,n-30);
   label(23,y+2,e.name+off,col,1,30);
   right(230,y+2,e.dir?">":"WAV",sel?black:e.dir?smoke:color(4));
  }
  footer("ENT LOAD   AA+ENT PREVIEW   DEL UP");
 }
 void record(){
  title(v->cut?"RESAMPLE":"MIC INPUT",v->mic?(v->waiting?"WAIT":"LIVE"):"44.1K / 16");
  uint32_t cs=v->mic?v->recorded/441:0;char b[24];
  snprintf(b,sizeof b,"%02lu:%02lu.%02lu",(unsigned long)(cs/6000),(unsigned long)((cs/100)%60),(unsigned long)(cs%100));
  label(6,35,b,paper,3,8,true);
  fmt(175,37,accent,"PAD %c%02d",'A'+v->bank,v->pad+1);
  label(175,48,v->sd?"SD READY":"NO CARD",v->sd?color(4):heat);
  scope(4,60,232,26,panel,false);
  for(int i=0;i<38;i++)box(6+i*6,89,5,5,i*255<v->master*38?wheel(130-i*3):grid);
  for(int j=0;j<3;j++){
   int x=4+j*78;bool sel=v->field==j;
   bevel(x,99,76,18,sel?accent:panel);Ink c=sel?black:paper;
   if(!j)fmt(x+6,104,c,"GAIN +%dDB",v->gain);
   if(j==1)fmt(x+6,104,c,"TRIG %d%%",v->threshold);
   if(j==2)center(x+38,104,v->cut?"PATTERN":"MIC",c);
  }
  footer("ENT START / STOP   < > FIELD   - +");
 }
 void project(){
  title("PROJECT",v->exists?"OCCUPIED":"FREE SLOT");
  bevel(4,33,81,84,panel);
  for(int y=35;y<115;y+=4)box(7,y,75,1,blend(black,accent,(y-33)*2));
  char b[12];snprintf(b,sizeof b,"%02d",int(v->slot));label(15,49,b,paper,5,2,true);
  bevel(9,94,71,16,accent);center(44,98,"- SLOT +",black);
  const char*items[]={"SAVE NEW COPY","LOAD SLOT","NEW SESSION","EXPORT PATTERN","EXPORT SONG"};
  for(int j=0;j<5;j++){
   int y=33+j*17;bool sel=j==v->field;
   bevel(90,y,146,15,sel?accent:panel);
   icon(96,y+3,j==4?5:j==3?1:8,sel?black:color(7-j));
   label(111,y+4,items[j],sel?black:paper);
  }
  footer(v->filename[0]?v->filename:"ENTER OK   /   NEVER OVERWRITE");
 }
 void setupPage(){
  title("SETTINGS","MONO / 01");
  int start=v->field<5?0:5;
  for(int j=0;j<5;j++){
   int i=j+start,y=33+17*j;bool sel=i==v->field;
   Ink c=color(j+2);bevel(4,y,232,15,sel?c:panel);
   fmt(10,y+4,sel?black:c,"%02d",i+1);label(34,y+4,setting[i],sel?black:paper);
   if(i==7)for(int k=0;k<8;k++)box(113+k*7,y+3,6,9,color(k));
   right(228,y+4,v->option[i],sel?black:c);
  }
  footer("ARROWS SELECT   - + EDIT   9 SAVE");
 }
 void draw(const View&data,uint32_t ms,int charge=100){
  v=&data;time=ms;battery=charge;
  if(!v->ready){intro(ms);return;}
  palette(v->theme);constexpr uint8_t theme[]={4,5,3,2,7,6,5,0,1,4};accent=color(theme[v->page]);
  box(0,0,240,135,black);header();
  switch(v->page){
   case Pads:pads();break;case Sample:sample();break;case Seq:seq();break;case Mix:mix();break;
   case Fx:fx();break;case Song:song();break;case Browse:browse();break;case Record:record();break;
   case Project:project();break;case Setup:setupPage();break;
  }
  if(v->bouncing){
   bevel(9,35,222,70,black);frame(10,36,220,68,accent);
   center(120,45,v->renderSong?"EXPORT SONG":"RENDER PATTERN",paper);
   int width=v->frames?int(uint64_t(v->recorded)*200/v->frames):0;
   for(int i=0;i<50;i++)box(20+4*i,59,3,12,width>=4*i?wheel(4*i):panel);
   fmt(95,79,accent,"%3d%% WAV",width/2);center(120,92,"DEL TO CANCEL",smoke);
  }
 }
};
}

