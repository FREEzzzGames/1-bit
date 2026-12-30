#pragma once
#include "Audio.h"
#include "Tune.h"
namespace rl {
enum Page { DRIVE, GARAGE, OPTIONS, GUIDE, STATS };
constexpr const char* labels[COUNT]={"ПАНЕЛЬ","АКЦЕНТ","ФОН","ЦИФРЫ","СТРЕЛКА","ОГНИ","ДАННЫЕ","СКОРОСТЬ","ЯРКОСТЬ",
 "ЗВУК","ВЫХЛОП","ВПУСК","КОРОБКА","ХЛОПКИ","ДОРОГА","ГРОМКОСТЬ","КПП","ТРАССА","УКЛОН","TC И ABS","ПЕДАЛЬ"};
constexpr const char* palettes[]={"АВТО","РУБИН","ЯНТАРЬ","ЛАЙМ","САПФИР","ЛЕД","ФУКСИЯ","СНЕГ","МЯТА","СИРЕНЬ","ПЕСОК","ОРАНЖ","НЕОН"};
constexpr const char* voices[]={"БАЗА","САЛОН","ТРУБА","СПОРТ","ВПУСК","БАС"};
constexpr const char* skins[]={"НОЧЬ","ДЕНЬ","СУМЕРКИ"};
constexpr const char* numbers[]={"АВТО","СЕГМЕНТ","БЛОК","ПИКСЕЛЬ","КУРСИВ"};
constexpr const char* pens[]={"АВТО","БЕЛАЯ","АЛАЯ","ЖЕЛТАЯ","ЛАЗУРЬ"};
constexpr const char* strips[]={"ВЫКЛ","СМЕНА","ОБОРОТЫ"};
constexpr const char* panels[]={"МОТОР","ЗАЕЗД","ТЕПЛО","ПУТЬ","ТЯГА"};
constexpr const char* roads[]={"СУХО","ДОЖДЬ","СНЕГ","ЛЕД"};
constexpr const char* pedals[]={"ПЛАВНО","НОРМА","СПОРТ"};
constexpr const char* gearboxName[]={"АВТО","РУЧНАЯ"};
inline const char* axis(const Car&c){return c.axles==4?"AWD":c.axles==1?"FWD":"RWD";}
inline int displaySpeed(float v,const Options&o){return nearint(v*(o.s[UNITS]?.621371f:1));}
struct Control {
 Options o;
 Drive d;
 Input input;
 Page page=DRIVE;
 int pick=0,opt=0,guide=0,indicator=0,toast=0,sweep=0,saveIn=0;
 uint32_t clock=0;
 char notice[60]={};
 bool mute=false,lampOn=false,saveError=false,audioError=false;
 void note(const char*t,int ticks=130){snprintf(notice,sizeof notice,"%s",t);toast=ticks;}
 void dirty(){saveIn=175;}
 bool lit()const{return indicator&&clock%74<37;}
 int illumination()const{return (o.s[LIGHT]+1)*(lampOn?12:24);}
 void choose(int i,bool fresh=true){
  o.select(i);d.reset(o.car,tune[o.car]);pick=o.car;page=DRIVE;
  sweep=85;indicator=0;toast=0;input={};if(fresh)dirty();
 }
 void begin(){choose(o.car,false);note("G ГАРАЖ   K КЛАВИШИ",310);}
 int face()const{return o.s[FACE]?o.s[FACE]-1:d.spec().id;}
 void value(int j,char*out,int n)const{
  int b=o.s[j];const char*str=nullptr;
  switch(j){
   case FACE:if(!b)str="РОДНАЯ";else{snprintf(out,n,"#%02d",b);return;}break;
   case TONE:str=palettes[b];break;
   case THEME:str=skins[b];break;
   case NUMERALS:str=numbers[b];break;
   case POINTER:str=pens[b];break;
   case LEDS:str=strips[b];break;
   case INFO:str=panels[b];break;
   case UNITS:str=b?"MPH":"КМ/Ч";break;
   case VOICE:str=voices[b];break;
   case LIGHT:snprintf(out,n,"%d%%",10*(b+1));return;
   case VOLUME:snprintf(out,n,"%d%%",10*b);return;
   case ROAD:str=roads[b];break;
   case BOX:str=gearboxName[b];break;
   case ASSIST:str=b?"ВКЛ":"ВЫКЛ";break;
   case GAS:str=pedals[b];break;
   case HILL:snprintf(out,n,"%+d%%",2*b-8);return;
   default:snprintf(out,n,"%d%%",20*b);return;
  }
  snprintf(out,n,"%s",str);
 }
 void tweak(int j,int dx,bool feedback){
  if(j==FACE&&o.s[FACE]==0&&feedback)o.s[FACE]=d.spec().id+1;
  o.adjust(j,dx);dirty();
  if(j==VOLUME)mute=false;
  if(feedback){
   char val[30];value(j,val,sizeof val);
   snprintf(notice,sizeof notice,"%s  %s",labels[j],val);toast=120;
  }
 }
 void key(char k){
  if(k>='A'&&k<='Z')k+=32;
  if(k=='\b'||k=='\x60'){page=DRIVE;toast=0;return;}
  if(k=='g'){pick=o.car;page=page==GARAGE?DRIVE:GARAGE;toast=0;return;}
  if(k=='o'){page=page==OPTIONS?DRIVE:OPTIONS;toast=0;return;}
  if(k=='k'){page=page==GUIDE?DRIVE:GUIDE;toast=0;return;}
  if(k=='t'){page=page==STATS?DRIVE:STATS;toast=0;return;}
  if(k=='u'){mute=!mute;note(mute?"ЗВУК ВЫКЛ":"ЗВУК ВКЛ");return;}
  if(k=='+'||k=='='||k=='-'){tweak(VOLUME,k=='-'?-1:1,true);return;}
  int dx=k=='a'||k==','?-1:k=='d'||k=='/'?1:0;
  int dy=k=='e'||k==';'?-1:k=='z'||k=='.'?1:0;
  if(page==GARAGE){
   if(dx)pick=cycle(pick+dx,countCars);
   if(dy){
    int prev=pick;
    do pick=cycle(pick+dy,countCars);while(!strcmp(cars[pick].brand,cars[prev].brand)&&pick!=prev);
    if(dy<0)while(pick>0&&!strcmp(cars[pick-1].brand,cars[pick].brand))--pick;
   }
   if(k=='f'){o.fav[pick]^=1;dirty();}
   if(k=='j')for(int i=1;i<=countCars;i++)if(o.fav[(pick+i)%countCars]){pick=(pick+i)%countCars;break;}
   if(k>='1'&&k<='9')pick=(k-'1')*8;
   if(k=='\n'||k==' ')choose(pick);
   return;
  }
  if(page==OPTIONS){
   if(dy)opt=cycle(opt+dy,COUNT);
   if(dx)tweak(opt,dx,opt<INFO);else toast=0;
   if(k=='\t'||k==' ')opt=opt<VOICE?VOICE:opt<BOX?BOX:0;
   if(k=='0'){Options def;o.s[opt]=def.s[opt];tweak(opt,0,false);}
   if(k=='\n')page=DRIVE;
   return;
  }
  if(page==GUIDE){guide=cycle(guide+dx+dy,3);if(k=='\n')page=DRIVE;return;}
  if(k=='\n'){if(page==STATS)page=DRIVE;else{page=GARAGE;pick=o.car;}return;}
  switch(k){
   case ' ':if(d.speed<1){d.start();sweep=d.ignition?85:0;note(d.ignition?"СТАРТЕР":"МОТОР ВЫКЛ");}else note("СНАЧАЛА ТОРМОЗ");break;
   case '0':choose(o.car);note("НОВЫЙ СТАРТ");break;
   case 'm':tweak(BOX,1,true);d.hold=0;break;
   case 'a':case 'd':case 'n':case 'r':{
    int g=k=='n'?0:k=='r'?-1:k=='d'?high(1,d.gear+1):high(0,d.gear-1);
    if(d.gear!=g&&!d.change(g))note("ПЕРЕДАЧА ЗАКРЫТА",65);
    break;
   }
   case 'q':case 'w':case 'y':{int dir=k=='q'?1:k=='w'?2:3;indicator=indicator==dir?0:dir;break;}
   case 'l':lampOn=!lampOn;break;
   case 'i':tweak(INFO,1,true);break;
   case 'v':tweak(VOICE,1,true);break;
   case 'b':tweak(FACE,1,true);break;
   case 'p':tweak(TONE,1,true);break;
   case '1':case '2':case '3':case '4':case '5':o.s[INFO]=k-'1';dirty();break;
  }
 }
 bool paused()const{return page==GARAGE||page==GUIDE||page==OPTIONS;}
 Sound sound()const{return Sound::capture(d,o,input,lit(),mute||page==GARAGE||page==GUIDE);}
 void tick(Input u){
  ++clock;
  if(saveIn>1)--saveIn;
  if(toast>0)--toast;
  if(sweep>0)--sweep;
  if(paused()){input={};return;}
  input=u;
  if(u.gas||u.half||u.brake||d.speed>1)sweep=0;
  if(u.half)u.gas=true;
  int t=d.lap.zero,q=d.lap.quarter;d.tick(o,u);
  auto& lap=d.lap;int i=o.car;
  bool eligible=o.s[HILL]==4&&o.s[ROAD]==0;
  bool score=false;
  if(lap.zero&&!t&&lap.zero<60000&&eligible&&(!o.best[i]||lap.zero<o.best[i])){o.best[i]=lap.zero;score=true;}
  if(lap.quarter&&!q&&lap.quarter<60000&&eligible&&(!o.quarter[i]||lap.quarter<o.quarter[i])){o.quarter[i]=lap.quarter;score=true;}
  if(lap.peak>o.top[i]){o.top[i]=lap.peak;score=true;}
  if(score)dirty();
  if(!t&&lap.zero&&lap.zero<60000){
   snprintf(notice,sizeof notice,"0-100   %d.%02d S",lap.zero/100,lap.zero%100);toast=145;
  }
  if(!q&&lap.quarter){
   snprintf(notice,sizeof notice,"402 M   %d.%02d S",lap.quarter/100,lap.quarter%100);toast=145;
  }
 }
};
}
