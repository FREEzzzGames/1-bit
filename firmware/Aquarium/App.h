#pragma once
#include "Render.h"
namespace aq {
enum Screen : uint8_t { WATCH, MENU, FISH_BOOK, ITEMS, STOCK, MOVE, SELECT, SETTINGS, HELP, CONFIRM };
struct App: Life, Canvas {
 Screen screen=WATCH,backTo=WATCH,prior=WATCH;
 int row=0,sel=0,option=0,which=0,index=0,sizing=1,help=0;
 int edit=-1,removeKind=0,infoMs=0,feedMarker=0,bannerMs=0;
 uint32_t clockMs=0,lastAction=0;
 uint32_t changedAt=0,lastCommit=0;
 bool dirty=false,manual=false,forceFrame=true,ioError=false;
 int dest=-1,cpu=240;
 char message[64]{};
 Decoration cursor{};
 void note(const char*s,int ms=1400){
  snprintf(message,sizeof message,"%s",s);bannerMs=ms;forceFrame=true;
 }
 void mark(){dirty=true;changedAt=clockMs;}
 void begin(){
  start();initLight();
 }
 int level()const{
  uint32_t delayAfter=state.idle==1?60000u:300000u;
  int idleLevel=state.idle&&clockMs-lastAction>=delayAfter?1:0;
  return high(state.mode,idleLevel);
 }
 int fps()const{return level()==0?30:level()==1?12:5;}
 int limit()const{return level()==0?240:level()==1?160:80;}
 int brightness()const{
  constexpr int steps[]={26,52,84,135,182,242};
  return low(steps[state.brightness],level()==0?255:level()==1?67:29);
 }
 bool due()const{
  return manual||(dirty&&clockMs-changedAt>=2000)||clockMs-lastCommit>=(dest==0?60000u:1800000u);
 }
 void saved(int where){
  bool requested=manual;dest=where;manual=false;dirty=false;lastCommit=clockMs;
  ioError=where<0;
  if(ioError)note("ОШИБКА СОХРАНЕНИЯ",4300);
  else if(requested)note(where?"СОХРАНЕНО ВО FLASH":"СОХРАНЕНО НА SD");
 }
 void update(int ms){
  clockMs+=ms;
  int n=tank().consumed;
  advance(ms);
  if(uint32_t(n)!=tank().consumed)mark();
  infoMs=high(0,infoMs-ms);feedMarker=high(0,feedMarker-ms);bannerMs=high(0,bannerMs-ms);
 }
 void watch(){screen=WATCH;edit=-1;forceFrame=true;}
 void switchTank(int n){
  if(n==state.slot)return;
  state.slot=n;resume();mark();infoMs=0;feedMarker=0;note(habitats[n]);watch();
 }
 void config(int dir){
  auto cycle=[&](uint8_t&v,int n){v=(v+dir+n)%n;};
  if(option==0)cycle(state.mode,3);
  if(option==1)cycle(state.brightness,6);
  if(option==2)cycle(state.idle,3);
  if(option==3)cycle(tank().light,4);
  if(option==4)state.air^=1;
  if(option==5)state.details^=1;
  if(option==6)tank().flakes^=1;
  mark();
 }
 void catalog(bool fish){
  screen=fish?FISH_BOOK:ITEMS;sizing=1;
 }
 void chooseProp(){
  if(!tank().decor){note("СНАЧАЛА ДОБАВЬ ДЕКОР");return;}
  edit=-1;index=0;screen=SELECT;
 }
 void stock(){
  if(!tank().number){note("ДОБАВЬ РЫБОК  F");return;}
  screen=STOCK;index=0;
 }
 void ask(int kind){removeKind=kind;prior=screen;screen=CONFIRM;}
 void confirm(){
  if(removeKind==0){removeFish(index);note("РЫБКА УБРАНА");}
  if(removeKind==1){removeProp(index);note("ДЕКОР УБРАН");}
  if(removeKind==2){tank().init(state.slot);resume();note("МИР ВОССТАНОВЛЕН");}
  mark();watch();
 }
 void fixPosition(){
  int half=cursor.kind<16?ornament(cursor.kind,cursor.size).w/2:cursor.kind==19?12:11;
  cursor.x=clip(cursor.x,half,134-half);
  cursor.y=clip(cursor.y,199,235);
 }
 void enterMove(int i){
  edit=i;screen=MOVE;
  if(i>=0)cursor=tank().prop[i];
  else cursor={uint8_t(which),67,220,uint8_t(sizing),0};
  fixPosition();
 }
 void place(){
  auto&t=tank();
  if(edit>=0)t.prop[edit]=cursor;
  else if(t.decor<MAX_D)t.prop[t.decor++]=cursor;
  else {note("ЛИМИТ ДЕКОРА");return;}
  watch();mark();
 }
 void addFish(){
  auto&t=tank();
  if(t.number>=MAX_FISH){note("ЛИМИТ 14 РЫБОК");return;}
  int y=sel==11?206:35+pick(108);
  t.add(sel,sizing,67,y,pick(2));spawn(t.number-1);ripple(67,y);
  mark();watch();note(species[sel]);
 }
 void drop(){
  auto*err=feed();
  if(err)note(err);else{feedMarker=650;mark();}
 }
 void key(char c){
  if(c>='A'&&c<='Z')c+=32;
  lastAction=clockMs;forceFrame=true;bannerMs=0;
  bool back=c=='\b'||c=='`',ok=c=='\n'||c==' ';
  int u=c=='a'||c==','?-1:c=='d'||c=='/'?1:0;
  int v=c=='e'||c==';'?-1:c=='z'||c=='.'?1:0;
  int scale=c=='q'?-1:c=='r'?1:0;
  if(screen==CONFIRM){
   if(c=='y')confirm();else if(back||c=='n')screen=prior;
   return;
  }
  if(screen==MOVE){
   if(back){if(edit<0)screen=ITEMS;else screen=SELECT;edit=-1;return;}
   if(u)cursor.x=int(cursor.x)+u*2;
   if(v)cursor.y=int(cursor.y)+v*2;
   if(scale)cursor.size=clip(int(cursor.size)+scale,0,2);
   if(c=='x')cursor.flip^=1;
   fixPosition();
   if(ok)place();
   return;
  }
  if(back&&screen!=WATCH){
   if(screen==MENU)watch();else screen=backTo;
   return;
  }
  if(screen==SETTINGS){
   if(v)option=(option+v+7)%7;
   if(u||ok)config(u?u:1);
   return;
  }
  if(screen==STOCK||screen==SELECT){
   int n=screen==STOCK?tank().number:tank().decor;
   if(u||v)index=(index+u+v+n)%n;
   if(c=='u'){ask(screen==STOCK?0:1);return;}
   if(screen==STOCK){
    if(scale){auto&f=tank().fish[index];f.size=clip(int(f.size)+scale,0,2);body[index].layer=f.size;mark();}
    if(ok)watch();
   }else if(ok)enterMove(index);
   return;
  }
  if(screen==HELP){
   help=(help+u+v+3)%3;
   if(ok||c=='k')watch();
   return;
  }
  if(screen==FISH_BOOK||screen==ITEMS){
   bool isFish=screen==FISH_BOOK;
   int &a=isFish?sel:which,n=isFish?TYPES:OBJECTS;
   a=(a+u+v*4+n)%n;
   if(scale)sizing=clip(sizing+scale,0,2);
   if(ok){
    if(isFish)addFish();
    else if(tank().decor<MAX_D)enterMove(-1);
    else note("ЛИМИТ 18 ПРЕДМЕТОВ");
   }
   return;
  }
  if(screen==MENU){
   if(back){watch();return;}
   if(v)row=(row+v+9)%9;
   if(u&&row==0){switchTank((state.slot+u+3)%3);return;}
   if(!ok)return;
   backTo=MENU;
   switch(row){
    case 0:switchTank((state.slot+1)%3);break;
    case 1:watch();drop();break;
    case 2:catalog(true);break;
    case 3:stock();break;
    case 4:catalog(false);break;
    case 5:chooseProp();break;
    case 6:screen=SETTINGS;break;
    case 7:screen=HELP;help=0;break;
    case 8:ask(2);break;
   }
   return;
  }
  backTo=WATCH;
  if(u){feedX=clip(feedX+u*5,10,124);feedMarker=1650;}
  if(c==' '){drop();return;}
  if(c=='\n'||back){screen=MENU;return;}
  if(c>='1'&&c<='3'){switchTank(c-'1');return;}
  if(c=='f')catalog(true);
  if(c=='g')catalog(false);
  if(c=='c')chooseProp();
  if(c=='h')stock();
  if(c=='k'||c=='?'){screen=HELP;help=0;}
  if(c=='o')screen=SETTINGS;
  if(c=='s')manual=true;
  if(c=='i'||c=='\t')infoMs=infoMs?0:5000;
  if(c=='p'){state.mode=(state.mode+1)%3;mark();note(energy[state.mode]);}
  if(c=='l'){tank().light=(tank().light+1)%4;mark();note(lights[tank().light]);}
  if(c=='b'){state.air^=1;mark();note(state.air?"ПУЗЫРЬКИ ВКЛ":"ПУЗЫРЬКИ ВЫКЛ");}
  if(c=='t'){tank().flakes^=1;mark();note(tank().flakes?"ГРАНУЛЫ":"ХЛОПЬЯ");}
  if(v){state.brightness=clip(int(state.brightness)-v,0,5);mark();infoMs=1800;}
 }
 void header(const char*title,const char*rhs){
  box(0,0,W,22,ink);span(0,21,W,0x458995);
  text(5,7,title,white);right(130,7,rhs,mint);
 }
 void footer(const char*s){
  box(0,222,W,18,ink);mid(228,s,pale);
 }
 void item(int y,bool on,const char*name,const char*value=nullptr){
  if(on){box(4,y-5,127,17,mint);box(4,y-5,2,17,white);}
  text(9,y,name,on?ink:white);
  if(value)right(126,y,value,on?ink:gold);
 }
 void menu(){
  wash(0,0,135,240,ink,205);header("AQUA","FREEZZZ");
  mid(29,habitats[state.slot],mint);
  const char*rows[]={"АКВАРИУМ","ПОКОРМИТЬ","ДОБАВИТЬ РЫБКУ","МОИ РЫБКИ","ДОБАВИТЬ ДЕКОР","МОЙ ДЕКОР","НАСТРОЙКИ","УПРАВЛЕНИЕ","СБРОС АКВАРИУМА"};
  const char*hot[]={"< 1 >","SP","F","H","G","C","O","K",""};
  hot[0]=state.slot==0?"< 1 >":state.slot==1?"< 2 >":"< 3 >";
  for(int j=0;j<9;j++)item(48+j*20,row==j,rows[j],hot[j]);
  footer("E Z ВЫБОР  DEL НАЗАД");
 }
 void settings(){
  wash(0,0,W,H,ink,210);header("НАСТРОЙКИ","O");
  char br[8];snprintf(br,sizeof br,"%d / 6",state.brightness+1);
  item(37,option==0,"ПИТАНИЕ",energy[state.mode]);
  item(59,option==1,"ЯРКОСТЬ",br);
  item(81,option==2,"АВТОЭКО",state.idle==0?"ВЫКЛ":state.idle==1?"1 МИН":"5 МИН");
  item(103,option==3,"СВЕТ",lights[tank().light]);
  item(125,option==4,"ПУЗЫРЬКИ",state.air?"ВКЛ":"ВЫКЛ");
  item(147,option==5,"БЛИКИ",state.details?"ВКЛ":"ВЫКЛ");
  item(169,option==6,"КОРМ",tank().flakes?"ГРАНУЛЫ":"ХЛОПЬЯ");
  label(-1,192,mint,"%d MHZ / ДО %d FPS",cpu,fps());
  label(-1,205,ioError?red:pale,"ПАМЯТЬ  %s",dest==0?"SD":dest==1?"FLASH":"-");
  footer("E Z ВЫБОР  A D СМЕНА");
 }
 void icon(int kind,int size,int x,int y,bool fish){
  if(fish){paint(specimen(kind,size,(clockMs/100)%12),x,y,false);return;}
  if(kind<16){paint(ornament(kind,size),x,y,false);return;}
  Decoration d{uint8_t(kind),uint8_t(x),uint8_t(y+(kind==19?3:(size+2)*10)),uint8_t(size),0};
  objectAt(d,int(clockMs/25),false,true);
 }
 void book(){
  bool fish=screen==FISH_BOOK;
  int a=fish?sel:which,n=fish?TYPES:OBJECTS;
  wash(0,0,W,H,ink,199);
  header(fish?"ВИДЫ РЫБ":"ДЕКОР","");
  label(-2,7,mint,"%02d / %02d",a+1,n);
  int y=80;icon(a,sizing,67,y,fish);
  text(6,76,"<",mint);text(124,76,">",mint);
  box(0,133,W,89,ink);
  mid(141,fish?species[a]:objects[a],white);
  label(-1,157,gold,"Q  %s  R",sizes[sizing]);
  if(fish)mid(174,a==11?"ДОННАЯ":schools(a)?"СТАЙНАЯ":a>=6&&a<=8?"МОРСКАЯ":"ПРЕСНОВОДНАЯ",mint);
  else mid(174,a==19?"ПУЗЫРЬКИ":a>=16?"ЖИВЫЕ ЛИСТЬЯ":"НА ДНО",mint);
  for(int i=0;i<n;i++)span((135-6*n)/2+6*i,191,4,i==a?mint:rule);
  mid(204,"A D ЛИСТАТЬ  E Z +4",pale);footer(fish?"ENTER  ПОСЕЛИТЬ":"ENTER  РАЗМЕСТИТЬ");
 }
 void stockInfo(){
  const auto&t=tank();auto&f=t.fish[index];
  header("МОИ РЫБКИ","");label(-2,7,mint,"%d / %d",index+1,t.number);
  int top=body[index].y>121?23:155;
  wash(0,top,W,67,ink,230);mid(top+5,species[f.kind],white);
  label(5,top+18,pale,"СЫТОСТЬ  %d%%",f.full);meter(5,top+29,125,f.full,100,mint);
  label(5,top+40,gold,"СЪЕДЕНО %d",f.bites);label(5,top+54,pale,"Q R  %s",sizes[f.size]);
  footer("A D ВЫБОР  U УБРАТЬ");
 }
 void tools(){
  if(screen==SELECT){
   auto p=tank().prop[index];
   header("МОЙ ДЕКОР","");label(-2,7,mint,"%02d/%02d",index+1,tank().decor);
   wash(0,22,W,50,ink,209);mid(28,objects[p.kind],white);mid(43,"A D ВЫБОР  U УБРАТЬ",pale);
   mid(57,"ENTER  ПЕРЕМЕСТИТЬ",mint);
   int h=p.kind<16?ornament(p.kind,p.size).h:p.kind==19?7:(p.size+2)*22;
   int w=p.kind<16?ornament(p.kind,p.size).w:38;
   corners(p.x,p.y-h/2,w,h);
  }else{
   header(objects[cursor.kind],"");
   wash(0,22,W,42,ink,203);mid(28,"A D E Z  ДВИГАТЬ",white);
   mid(41,"Q R МАСШТАБ X ОТРАЗ.",pale);mid(53,"ENTER OK  DEL ОТМЕНА",mint);
  }
 }
 void instructions(){
  static const char*rows[3][10]={
   {"ENTER   МЕНЮ","SPACE   КОРМИТЬ","A D     ТОЧКА КОРМА","T       ТИП КОРМА","1 2 3   АКВАРИУМ","F       ДОБАВИТЬ РЫБУ","H       МОИ РЫБКИ","G       ДЕКОР","C       МОЙ ДЕКОР","DEL     НАЗАД"},
   {"P       ЭКО / МАКС.","L       ОСВЕЩЕНИЕ","E Z     ЯРКОСТЬ","O       НАСТРОЙКИ","B       ПУЗЫРЬКИ","I       СВОДКА","S       ЗАПИСЬ","K       ПОДСКАЗКИ","ПРИ ПРОСТОЕ АВТОЭКО","СБРОС ТОЛЬКО ЧЕРЕЗ Y"},
   {"ДЕКОР НА ДНЕ","A D E Z   ДВИГАТЬ","Q R       МАСШТАБ","X         ОТРАЗИТЬ","ENTER     ПОСТАВИТЬ","DEL       ОТМЕНИТЬ","C / H     ВЫБОР","U         УБРАТЬ","ЗАПИСЬ АВТОМАТИЧЕСКИ","ВЫКЛЮЧАЕШЬ? ЖМИ S"}
  };
  wash(0,0,W,H,ink,221);header("КЛАВИШИ","");label(-2,7,mint,"%d/3",help+1);
  for(int i=0;i<10;i++)text(5,34+18*i,rows[help][i],i%2?pale:white);
  footer("A D  СТР.  DEL НАЗАД");
 }
 void panel(){
  auto&t=tank();
  if(feedMarker){
   int x=feedX;for(int a=0;a<5;a++)span(x-4+a,5+a,9-2*a,gold);
  }
  if(infoMs){
   header("AQUA",energy[level()]);
   wash(0,180,W,60,ink,223);mid(187,habitats[state.slot],white);
   label(-1,201,mint,"РЫБ %d    ДЕКОР %d",t.number,t.decor);
   label(-1,216,white,"СЪЕДЕНО %u",unsigned(t.consumed));
   label(-1,229,pale,"СВЕТ %s / %s",lights[t.light],dest==0?"SD":dest==1?"FLASH":"-");
  }
  if(ioError){box(115,0,20,13,ink);text(116,3,"!S",red);}
 }
 void draw(){
  forceFrame=false;
  scene(*this,clockMs,level(),screen==MOVE?edit:-1,screen==MOVE?&cursor:nullptr,screen==STOCK?index:-1);
  switch(screen){
   case WATCH:panel();break;
   case MENU:menu();break;
   case SETTINGS:settings();break;
   case HELP:instructions();break;
   case STOCK:stockInfo();break;
   case SELECT:case MOVE:tools();break;
   case ITEMS:case FISH_BOOK:book();break;
   case CONFIRM:
    wash(0,68,W,106,ink,235);
    mid(81,removeKind==0?"УБРАТЬ РЫБКУ?":removeKind==1?"УБРАТЬ ПРЕДМЕТ?":"СБРОСИТЬ МИР?",red);
    mid(103,removeKind==0?species[tank().fish[index].kind]:removeKind==1?objects[tank().prop[index].kind]:habitats[state.slot],white);
    mid(134,"Y  ПОДТВЕРДИТЬ",mint);mid(152,"DEL  ОТМЕНИТЬ",pale);break;
  }
  if(bannerMs){
   wash(0,9,135,21,ink,235);mid(16,message,ioError?red:white);
  }
 }
};
} // namespace aq
