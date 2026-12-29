#pragma once
#include "Town.h"
namespace gen {
enum Page { HOME, PLAY, MAGIC, CHRONICLE, REALM, INFO, PEOPLE, MANUAL, CONFIG, CREATE, SKIP, RETURNING, SUMMARY };
constexpr int speeds[]={1,3,10,30,100};
struct Save {
 World world;
 uint32_t clockMs;
 uint8_t x,y,zoom,speed,paused;
 bool valid()const{
  return world.valid()&&x<N&&y<N&&zoom<3&&speed<5&&paused<=1&&clockMs<48000;
 }
};
struct Options {
 uint8_t brightness=3,sound=2,lightMode=0,tilt=0,cinema=0,slot=0;
 bool valid()const{return brightness<6&&sound<5&&lightMode<3&&tilt<4&&cinema<2&&slot<3;}
};
struct Game : TownArt {
 Save save{};
 World&w=save.world;
 Options opt;
 Page page=HOME,prevPage=PLAY;
 int menu=0,sel=0,power=-1,logPos=0,help=0,personNo=0,skip=1;
 int feedback=0,fx=0,fxKind=0,notice=0,focus=0;
 char toast[56]{};
 bool hidden=false,sdOK=false,imuOK=false,clockOK=false,loaded=false,changed=false;
 bool saveReq=false,loadReq=false,newReq=false,configReq=false,calibrate=false;
 bool archiveOK=true,backup=false,loadError=false;
 uint32_t simMs=0,anim=0,lastView=0;
 int before=0,yearsAway=0,remaining=0;
 uint32_t oldWars=0,oldCities=0,oldDisasters=0;
 void msg(const char*s,int frames=52){
  snprintf(toast,sizeof toast,"%s",s);feedback=frames;
 }
 void start(uint32_t key){
  w.init(key);archiveOK=true;save.x=w.city[0].x;save.y=w.city[0].y;save.zoom=0;save.paused=0;save.clockMs=3500;save.speed=0;
  loaded=true;loadError=false;backup=false;changed=true;saveReq=true;page=PLAY;
  resetCamera();msg("R ЗУМ G СИЛЫ K ПОМОЩЬ",112);
 }
 void resetCamera(){
  simMs=0;notice=0;power=-1;hidden=false;lastView=anim;menu=0;feedback=0;fx=0;sel=0;
  if(save.zoom==2&&nearby()<0)save.zoom=0;
 }
 void loadDone(){
  loaded=true;loadError=false;changed=false;resetCamera();page=HOME;
 }
 void prepareSkip(int years){
  yearsAway=clip(years,1,1000);remaining=yearsAway*4;
  oldWars=w.wars;oldCities=w.founded;oldDisasters=w.disasters;before=w.population();
  page=RETURNING;
 }
 void stepSkip(){
  for(int n=0;n<16&&remaining>0;n++){w.step();remaining--;}
  if(!remaining){
   if(save.zoom==2&&nearby()<0)save.zoom=0;
   page=SUMMARY;changed=true;saveReq=true;
  }
 }
 int nearby()const{return w.nearest(save.x,save.y,save.zoom==2?0:save.zoom==1?4:7);}
 int chosen()const{return w.nearest(save.x,save.y);}
 void focusOn(int i){
  if(i>=0&&i<NC&&w.city[i].pop){save.x=w.city[i].x;save.y=w.city[i].y;changed=true;}
 }
 void nextCity(int dir,bool capitals=false){
  int i=chosen();if(i<0)return;
  for(int j=0;j<NC;j++){
   i=(i+NC+dir)%NC;
   if(w.city[i].pop&&(!capitals||w.nation[w.city[i].k].capital==i)){focusOn(i);return;}
  }
 }
 void update(int ms){
  if(feedback>0)feedback--;
  if(fx>0)fx--;
  if(notice>0)notice--;
  if(page==RETURNING){stepSkip();return;}
  if(page==HOME||(page==PLAY&&!save.paused))anim+=ms;
  if(page!=PLAY||save.paused)return;
  if(opt.cinema&&power<0&&anim-lastView>14000){
   nextCity(1);lastView=anim;save.zoom=(save.zoom+1)%3;
  }
  save.clockMs=(save.clockMs+ms)%48000;
  simMs+=ms*speeds[save.speed];
  while(simMs>=4000){
   simMs-=4000;
   uint32_t old=w.totalNotes;
   w.step();changed=true;
   if(save.zoom==2&&nearby()<0){save.zoom=1;msg("ГОРОД ПОГИБ");}
   if(old!=w.totalNotes&&save.speed<=2){notice=46;focus=w.totalNotes;}
  }
 }
 void move(int dx,int dy){
  if(save.zoom==2){nextCity(dx?dx:dy);return;}
  save.x=clip(int(save.x)+dx,0,N-1);save.y=clip(int(save.y)+dy,0,N-1);changed=true;
 }
 void zoom(int d){
  if(d>0&&save.zoom==1){
   int i=chosen();if(i<0){msg("НЕТ ГОРОДОВ");return;}
   focusOn(i);
  }
  save.zoom=clip(save.zoom+d,0,2);changed=true;
 }
 void adjust(int dir){
  auto cycle=[&](uint8_t&v,int n){v=(v+dir+n)%n;};
  if(sel==0)cycle(opt.brightness,6);
  if(sel==1)cycle(opt.sound,5);
  if(sel==2)cycle(opt.lightMode,3);
  if(sel==3){
   if(!imuOK){msg("НЕТ IMU");return;}
   cycle(opt.tilt,4);calibrate=true;
  }
  if(sel==4)cycle(opt.cinema,2);
  configReq=true;
 }
 void act(){
  if(power<0){page=MAGIC;sel=0;return;}
  const char*err=w.invoke(power,save.x,save.y);
  if(err){msg(err);return;}
  fxKind=power;fx=24;msg(powers[power]);power=-1;changed=true;notice=0;
  if(save.zoom==2&&nearby()<0)save.zoom=1;
 }
 void openHome(){
  page=HOME;menu=0;power=-1;hidden=false;feedback=0;notice=0;if(loaded&&changed)saveReq=true;
 }
 void key(char c){
  if(page==RETURNING)return;
  if(c>='A'&&c<='Z')c+=32;
  bool back=c=='\b'||c=='`',ok=c=='\n'||c==' ';
  int v=c=='z'||c=='.'?1:c=='e'||c==';'?-1:0;
  int u=c=='d'||c=='/'?1:c=='a'||c==','?-1:0;
  lastView=anim;feedback=0;
  if(page==SUMMARY){if(ok||back)openHome();return;}
  if(page==HOME){
   if(v)menu=(menu+v+6)%6;
   if(menu==1&&(u||ok)){
    if(!sdOK){msg("НЕТ КАРТЫ SD");return;}
    if(loaded&&changed){saveReq=true;msg("СНАЧАЛА СОХРАНИТЬ");return;}
    opt.slot=(opt.slot+(u?u:1)+3)%3;loadReq=true;configReq=true;return;
   }
   if((back&&loaded)||(ok&&menu==0)){
    if(loaded){page=PLAY;notice=0;return;}
    if(loadError){page=CREATE;return;}
    newReq=true;return;
   }
   if(c=='?'||c=='h'){prevPage=HOME;page=MANUAL;help=0;return;}
   if(!ok)return;
   if(menu==2)page=CREATE;
   if(menu==3){if(!loaded)msg("СОЗДАЙ МИР");else page=SKIP;}
   if(menu==4){page=CONFIG;sel=0;}
   if(menu==5){page=MANUAL;prevPage=HOME;help=0;}
   return;
  }
  if(page==CREATE){if(c=='y')newReq=true;else if(back||c=='n')page=HOME;return;}
  if(page==CONFIG){
   if(v)sel=(sel+v+5)%5;
   if(u||ok)adjust(u?u:1);
   if(back)page=HOME;
   return;
  }
  if(page==SKIP){
   if(v||u)skip=clip(skip+u+10*v,1,100);
   if(c=='y')prepareSkip(skip*10);
   if(back)page=HOME;
   return;
  }
  if(page==MANUAL){
   if(v||u)help=(help+u+v+4)%4;
   if(back||ok||c=='?')page=prevPage;
   return;
  }
  if(page==MAGIC){
   if(v)sel=(sel+v+16)%16;
   if(u)sel=(sel+8)%16;
   if(back||c=='g'){page=PLAY;power=-1;}
   else if(ok){power=sel;page=PLAY;notice=0;hidden=false;}
   return;
  }
  if(page==CHRONICLE){
   logPos=clip(logPos+v+u*5,0,high(0,low(NH,int(w.totalNotes))-1));
   if(ok&&w.totalNotes){const auto&r=w.history(logPos);save.x=r.x;save.y=r.y;save.zoom=1;page=PLAY;}
   if(back||c=='h')page=PLAY;
   return;
  }
  if(page==REALM){
   if(v||u)nextCity(v+u,true);
   if(ok){if(chosen()>=0){focusOn(chosen());save.zoom=2;}page=PLAY;}
   if(back||c=='m')page=PLAY;
   return;
  }
  if(page==INFO||page==PEOPLE){
   if(back){page=page==INFO?PLAY:INFO;return;}
   if(page==INFO){
    if(u||v)nextCity(u+v);
    if(ok&&chosen()>=0){focusOn(chosen());page=PEOPLE;personNo=0;}
    if(c=='r'&&chosen()>=0){focusOn(chosen());save.zoom=2;page=PLAY;}
   }else{
    if(u||v)personNo=(personNo+u+v+4)%4;
    if(ok)page=INFO;
   }
   return;
  }
  if(back){
   if(power>=0){power=-1;return;}
   if(hidden){hidden=false;return;}
   openHome();return;
  }
  if(u||v){move(u,v);return;}
  if(c=='q'||c=='r'){zoom(c=='q'?-1:1);return;}
  if(c=='x'||c=='c')nextCity(c=='x'?1:-1);
  if(c==' '){act();return;}
  if(c=='\n'){page=INFO;return;}
  if(c=='g'){sel=power>=0?power:0;page=MAGIC;}
  if(c=='h'){page=CHRONICLE;logPos=0;}
  if(c=='m'){page=REALM;focusOn(chosen());}
  if(c=='?'||c=='k'){prevPage=PLAY;page=MANUAL;help=0;}
  if(c=='p'){save.paused=!save.paused;changed=true;}
  if(c>='1'&&c<='5'){save.speed=c-'1';save.paused=0;changed=true;}
  if(c=='s')saveReq=true;
  if(c=='\t'||c=='b')hidden=!hidden;
  if(c=='n'){opt.lightMode=(opt.lightMode+1)%3;configReq=true;msg(opt.lightMode==0?"ЦИКЛ":opt.lightMode==1?"ДЕНЬ":"НОЧЬ");}
  if(c=='v'){opt.cinema^=1;configReq=true;msg(opt.cinema?"ТУР ВКЛ":"ТУР ВЫКЛ");}
  if(c=='i'){if(imuOK){calibrate=true;opt.tilt=opt.tilt?0:1;configReq=true;msg(opt.tilt?"НАКЛОН ВКЛ":"НАКЛОН ВЫКЛ");}else msg("НЕТ IMU");}
 }
 void header(const char*title,const char*sub){
  box(0,0,W,H,ink);box(0,0,W,22,pane);span(0,21,W,rule);
  text(5,7,title,white);right(130,7,sub,mint);
 }
 void footer(const char*s){
  box(0,222,W,18,pane);span(0,222,W,rule);mid(228,s,pale);
 }
 void item(int y,const char*name,bool on,const char*value=nullptr){
  if(on){box(4,y-5,127,17,mint);box(4,y-5,3,17,white);}
  text(10,y,name,on?ink:white);
  if(value)right(126,y,value,on?ink:gold);
 }
 void home(){
  // Live panorama with a dark menu below the skyline.
  if(loaded&&chosen()>=0)town(w,chosen());
  else {
   sky(88,false,372);
   for(int a=0;a<8;a++)hill(a*22,104,28+(a*39)%24,true);
   box(0,89,W,32,0x459450);
   for(int j=0;j<22;j++)pine(j*7,98+j%4,9+j%8,j%2);
   fort(68,99,3,red);mill(23,105);
   cottage(115,106,23,1,0xfc5726,true);
  }
  box(0,0,W,14,ink);text(5,4,"FREEZZZ",mint);
  label(-2,4,sdOK?white:red,sdOK?"SD  %d/3":"RAM %d/3",opt.slot+1);
  for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++)text(9+a,23+b,"GENESIS",ink,3,2);
  text(9,23,"GENESIS",white,3,2);
  box(0,104,135,136,ink);span(0,104,W,gold);
  if(loaded)label(-1,111,gold,"ГОД %d    %d ГОРОД.",w.year(),w.count());
  else mid(111,loadError?"СБОЙ ЧТЕНИЯ":sdOK?"ПУСТОЙ СЛОТ":"БЕЗ СОХРАНЕНИЙ",sdOK&&!loadError?mint:red);
  const char* rows[]={loaded?"ПРОДОЛЖИТЬ":"НАЧАТЬ","МИР","НОВЫЙ МИР","ПРОПУСТИТЬ ВРЕМЯ","НАСТРОЙКИ","УПРАВЛЕНИЕ"};
  for(int i=0;i<6;i++)item(130+i*19,rows[i],menu==i,i==1?opt.slot==0?"< 1 >":opt.slot==1?"< 2 >":"< 3 >":nullptr);
 }
 void hud(){
  int i=nearby();
  box(0,0,W,16,ink);span(0,15,W,rule);
  if(i>=0)box(4,4,3,7,flag[w.city[i].k]);
  label(10,4,white,"%s",i>=0?towns[i]:tileNames[w.at(save.x,save.y)]);
  label(-2,4,gold,"ГОД %d",w.year());
  box(0,218,W,22,ink);span(0,218,W,rule);
  if(power>=0){mid(222,powers[power],power<METEOR?mint:red);mid(232,"SPACE ПРИМ. DEL ОТМ.",pale);}
  else if(notice&&w.totalNotes&&uint32_t(focus)==w.totalNotes){
   auto&r=w.history(0);mid(222,events[r.type],gold);label(-1,232,white,"%s / %s",r.who(),r.detail());
  }else{
   text(4,222,seasons[w.season()],mint);
   if(save.paused)right(131,222,"ПАУЗА",red);
   else label(-2,222,pale,"X%d",speeds[save.speed]);
   if(i>=0){
    auto&c=w.city[i];label(4,232,white,"%d",c.pop);
    right(131,232,c.duration?powers[c.hazard]:w.enemy(c.k)>=0?"ВОЙНА":ages[w.nation[c.k].era],c.duration||w.enemy(c.k)>=0?red:gold);
   }else label(4,232,pale,"X%03d Y%03d",save.x,save.y);
   if(!sdOK||!archiveOK)text(62,222,"!SD",red);
   else if(opt.cinema)text(62,222,"ТУР",blue);
  }
 }
 void effect(){
  if(!fx)return;
  if(fxKind==METEOR&&fx>12){
   int u=67+(fx-12)*4,v=120-(fx-12)*10;
   line(u,v,u+15,v-38,flame);disc(u,v,6,flame);disc(u,v,4,lamp);return;
  }
  for(int a=0;a<50;a++){
   int x=noise(a,1,2)%109-54,y=noise(a,2,3)%145-72;
   int t=24-fx;box(67+x*t/25,120+y*t/25,2,2,fxKind<METEOR?mint:a%2?lamp:flame);
  }
 }
 void play(){
  int i=nearby();
  if(save.zoom==2&&i>=0)town(w,i);else atlas(w,save.x,save.y,save.zoom?5:2,!hidden||power>=0,power);
  effect();
  if(!hidden||power>=0)hud();
 }
 void magic(){
  header("СИЛЫ БОГА",sel<8?"ЖИЗНЬ":"ХАОС");
  for(int i=0;i<8;i++){
   int a=i+(sel/8)*8;
   item(38+i*20,powers[a],sel==a);
  }
  mid(198,"A D   СМЕНИТЬ ГРУППУ",gold);
  mid(210,"E Z   ВЫБРАТЬ",pale);footer("ENTER  К ПРИЦЕЛУ");
 }
 void chronicle(){
  header("ЛЕТОПИСЬ","H НАЗАД");
  int count=low(NH,int(w.totalNotes)),start=logPos/5*5;
  for(int j=0;j<5&&start+j<count;j++){
   auto&r=w.history(start+j);int y=28+38*j;
   bool on=start+j==logPos;
   box(4,y,127,36,on?rule:pane);box(4,y,2,36,r.a<NK?flag[r.a]:gold);
   label(10,y+3,on?mint:pale,"%d / %s",r.year,r.who());
   text(10,y+14,events[r.type],white);text(10,y+25,r.detail(),gold);
   if(on)text(121,y+25,">",mint);
  }
  footer("E Z ЛИСТАТЬ  ENTER >");
 }
 void political(){
  header("ДЕРЖАВЫ","M НАЗАД");int i=chosen();
  if(i<0){mid(97,"НЕТ ДЕРЖАВ",pale);footer("G  СОЗДАЙ ГОРОД");return;}
  auto&c=w.city[i];int k=c.k;
  borders(w,k,c.x,c.y);
  label(4,161,flag[k],"%s  %d ГОР.",countries[k],w.ncity[k]);label(-2,161,white,"%d",w.population(k));
  label(4,174,white,"ПРАВИТЕЛЬ %s",names[w.nation[k].ruler]);
  label(4,187,pale,"СОЮЗ  %s",w.ally(k)<0?"-":countries[w.ally(k)]);
  label(4,200,red,"ВОЙНА %s",w.enemy(k)<0?"-":countries[w.enemy(k)]);
  footer("A D СТРАНА  ENTER >");
 }
 void stats(){
  int i=chosen();
  if(i<0){header("ТИШИНА","");mid(104,"МИР ОПУСТЕЛ",white);footer("DEL  НАЗАД");return;}
  auto&c=w.city[i];auto&s=w.nation[c.k];
  if(page==PEOPLE){
   auto&p=c.people[personNo];
   header("СЕМЬИ",towns[i]);
   citizen(26,68,flag[(c.k+p.job+personNo)%NK],time/4,4);
   text(48,31,names[p.name],white,2);
   label(48,50,pale,"ВОЗРАСТ %d",p.age);
   text(48,63,p.age<14?"РЕБЁНОК":jobs[p.job],gold);
   span(5,81,125,rule);
   label(6,90,white,"ПОКОЛЕНИЕ %d",p.generation);
   label(6,103,pale,"РОДИТЕЛЬ %s",p.parent==255?"-":names[p.parent]);
   const char*key[]={"ЗДОРОВЬЕ","ГОЛОД","ИНТЕЛЛЕКТ","АГРЕССИЯ"};
   int values[]={p.hp,p.hunger,p.mind,p.rage};
   for(int a=0;a<4;a++){
    text(6,124+a*19,key[a],pale);
    meter(66,125+a*19,61,values[a],100,a%2?red:mint);
   }
   label(-1,205,gold,"<  СЕМЬЯ %d / 4  >",personNo+1);
   footer("A D СМЕНА  DEL НАЗАД");
   return;
  }
  header(towns[i],countries[c.k]);
  label(5,31,pale,"ОСНОВАН В %d",c.founded);
  label(5,45,white,"ЖИТЕЛИ   %d",c.pop);
  label(5,59,pale,"ЕДА %d  ЛЕС %d",c.food,c.wood);
  label(5,73,pale,"РУДА %d  ДОМА %d",c.ore,c.homes);
  text(5,88,"СЧАСТЬЕ",white);meter(57,89,72,c.mood,100,mint);
  span(5,104,125,rule);
  label(5,114,gold,"%s",ages[s.era]);label(5,128,pale,"КАЗНА %d",s.treasury);
  const char*faiths[]={"ЗЕМЛЯ","ГАРМОНИЯ","ЗНАНИЯ","ДОБЛЕСТЬ"};
  label(5,141,pale,"КУЛЬТ %s",faiths[s.faith]);
  text(5,155,"НАУКА",white);meter(57,156,72,s.launched?1:s.science,s.launched?1:w.threshold(c.k)*high(1,(w.ncity[c.k]+1)/2),blue);
  if(s.launched)text(5,170,"ПОКОРИЛИ КОСМОС",mint);
  else label(5,170,blue,"МИР %d ЧЕЛ.",w.population());
  mid(194,"A D ГОРОД   R ВОЙТИ",mint);
  mid(207,"ENTER  ЖИТЕЛИ",gold);footer("DEL  НАЗАД");
 }
 void options(){
  header("НАСТРОЙКИ","DEL");
  const char*lights[]={"ЦИКЛ","ДЕНЬ","НОЧЬ"};
  const char*tilts[]={"ВЫКЛ","XY","-XY","YX"};
  char b[8],s[8];snprintf(b,sizeof b,"%d",opt.brightness+1);snprintf(s,sizeof s,"%d",opt.sound);
  item(43,"ЯРКОСТЬ",sel==0,b);item(70,"ЗВУК",sel==1,s);
  item(97,"СВЕТ",sel==2,lights[opt.lightMode]);
  item(124,"НАКЛОН",sel==3,imuOK?tilts[opt.tilt]:"НЕТ");
  item(151,"АВТОТУР",sel==4,opt.cinema?"ВКЛ":"ВЫКЛ");
  mid(179,clockOK?"ВРЕМЯ NTP":"ВРЕМЯ ВРУЧНУЮ",clockOK?mint:pale);
  mid(199,!sdOK?"НЕТ SD":!archiveOK?"СБОЙ ЛЕТОПИСИ":backup?"КОПИЯ ВОССТАНОВЛЕНА":"SD ГОТОВА",sdOK&&archiveOK?mint:red);
  footer("E Z ВЫБОР A D ПРАВКА");
 }
 void manual(){
  header("УПРАВЛЕНИЕ","");label(-2,7,mint,"%d/4",help+1);
  static const char* const rows[4][10]={
   {"A D E Z  КАМЕРА","Q R  МАСШТАБ","C X  ДРУГОЙ ГОРОД","ENTER  О ГОРОДЕ","ENTER X2  СЕМЬИ","M  ДЕРЖАВЫ","H  ЛЕТОПИСЬ","G  СИЛЫ БОГА","S  СОХРАНИТЬ","DEL  В МЕНЮ"},
   {"1-5  СКОРОСТЬ","P  ПАУЗА","N  ДЕНЬ / НОЧЬ","I  НАКЛОН И НОЛЬ","V  АВТОТУР","B / TAB  СКРЫТЬ","K  ЭТА ПАМЯТКА","G0  КАК DEL","ГОД = 4 СЕЗОНА","В МЕНЮ МИР СПИТ"},
   {"G  ВЫБОР СИЛЫ","A D  ЖИЗНЬ / ХАОС","E Z  ЛИСТАТЬ","ENTER  ВЗЯТЬ СИЛУ","НАВЕДИ ПРИЦЕЛ","SPACE  ПРИМЕНИТЬ","DEL  ОТМЕНИТЬ","НАЧНИ С ДОЖДЯ","ЗНАНИЯ ДАЮТ ЭПОХУ","ОЗЕРО ТОПИТ ГОРОД"},
   {"НА SD ТРИ МИРА","СЛОТ В МЕНЮ A D","ИГРА ПИШЕТ НА SD","КАЖДЫЕ 60 СЕК.","ПЕРЕД ВЫКЛ. ЖМИ S","БЕЗ NTP ВЫБЕРИ","ПРОПУСТИТЬ ВРЕМЯ","1 ЧАС = 10 ЛЕТ","ДО 1000 ЛЕТ","ЗА ОДИН РАЗ"}
  };
  for(int j=0;j<10;j++)text(6,34+j*18,rows[help][j],j%2?white:pale);
  footer("A D  СТР.  DEL НАЗАД");
 }
 void dialog(){
  if(page==SUMMARY){
   header("ЗА ЭТО ВРЕМЯ","");label(-1,44,gold,"+%d ЛЕТ",yearsAway);
   label(6,76,white,"ЖИТЕЛИ %+d",w.population()-before);
   label(6,99,pale,"НОВЫХ ГОРОДОВ %u",w.founded-oldCities);
   label(6,122,pale,"ВОЙН %u",w.wars-oldWars);
   label(6,145,pale,"КАТАСТРОФ %u",w.disasters-oldDisasters);
   label(6,168,mint,"СЕЙЧАС ГОД %d",w.year());footer("ENTER  ДАЛЬШЕ");return;
  }
  if(page==RETURNING){
   header("ХОД ВРЕМЕНИ","");mid(94,"СМЕНА ПОКОЛЕНИЙ",mint);
   meter(10,116,115,yearsAway*4-remaining,yearsAway*4,blue);label(-1,138,white,"ГОД %d",w.year());return;
  }
  if(page==CREATE){
   header("НОВЫЙ МИР","");label(-1,54,gold,"СЛОТ %d",opt.slot+1);
   mid(87,loaded||loadError?"ЗАМЕНИТЬ ЭТОТ МИР?":"СОЗДАТЬ МИР?",red);
   mid(106,"ДРУГИЕ СЛОТЫ ЦЕЛЫ",pale);mid(158,"Y  ПОДТВЕРДИТЬ",mint);
   footer("DEL  ОТМЕНА");return;
  }
  header("ПРОПУСК","");mid(48,"СКОЛЬКО ЧАСОВ?",white);
  label(-1,83,gold,"< %d >",skip);label(-1,108,mint,"+ %d ЛЕТ",skip*10);
  mid(136,"A D  1 ЧАС",pale);mid(151,"E Z  10 ЧАСОВ",pale);
  mid(186,"Y  ЗАПУСТИТЬ",mint);footer("DEL  ОТМЕНА");
 }
 void draw(){
  time=int((anim/50)%12000000);season=w.season();
  int m=save.clockMs/100;
  dark=opt.lightMode==1?0:opt.lightMode==2?256:clip(low(m-245,480-m)*4,0,256);
  if(page==HOME){dark=0;season=1;}
  night=dark>=142;
  switch(page){
   case HOME:home();break;
   case PLAY:play();break;
   case MAGIC:magic();break;
   case CHRONICLE:chronicle();break;
   case REALM:political();break;
   case INFO:case PEOPLE:stats();break;
   case CONFIG:options();break;
   case MANUAL:manual();break;
   default:dialog();break;
  }
  if(feedback>0){
   int y=page==HOME?78:197;box(1,y,133,17,ink);frame(1,y,133,17,gold);mid(y+5,toast,gold);
  }
 }
};
} // namespace gen
