#pragma once
#include "Arena.h"
namespace bx {
static constexpr const char *fighterStats[]={"СИЛА","СКОРОСТЬ","ВЫНОСЛ.","СТОЙКОСТЬ"};
static constexpr const char *difficulty[]={"НОВИЧОК","ПРОФИ","МАСТЕР"};
static constexpr const char *arenaName[]={"ПФОРЦХАЙМ","ГАМБУРГ","ТОКИО","ЛАС-ВЕГАС"};
static constexpr const char *cameras[]={"СБОКУ","С ПЛЕЧА","ОБЗОР"};
struct Game: Engine,Arena{
 void tick(Input k){
  ++time;++age;dec(saveIn);
  bool ok=k.tap(10),back=k.tap(8),pause=back||k.tap('p');
  int dir=int(k.tap('d'))-int(k.tap('a')),vert=int(k.tap('s'))-int(k.tap('w'));
  int step=dir?dir:vert;
  if((step||ok||back)&&page!=FIGHT&&page!=COUNT)noise(CLICK);
  if((page==FIGHT||page==PAUSE||page==INTRO)&&k.tap('f')){
   sideView=(sideView+1)%3;data.cam=sideView;save(60);noise(CLICK);
  }
  if(page==FIGHT||page==INTRO||page==COUNT||page==RISE||page==CORNER){
   if(pause){prev=page;actual=age-1;retire=0;change(PAUSE);return;}
  }
  switch(page){
   case HOME:
    menu=(menu+step+5)%5;
    if(k.tap('h')){manualPage=0;change(MANUAL);}
    else if(ok||k.tap(32)){
     choice=0;
     if(menu==3){manualPage=0;change(MANUAL);}
     else if(menu==4)change(SETTINGS);
     else if(menu==0&&data.ongoing)setCareer();
     else{mode=Mode(menu);hero=data.hero;rival=0;change(SELECT);}
    }break;
   case SELECT:
    if(back){change(HOME);break;}
    if(mode!=CAREER&&vert)choice=1-choice;
    if(choice)rival=(rival+dir+8)%8;else hero=(hero+dir+4)%4;
    if(ok){
     if(mode==CAREER){data.hero=hero;data.ongoing=1;save();setCareer();}
     else start();
    }break;
   case CAMP:
    if(back){change(HOME);break;}
    if(data.stars){
     choice=(choice+step+4)%4;
     if((ok||k.tap(32))&&data.train[choice]<4){
      data.stars--;data.train[choice]++;save();noise(PARRY);choice=0;
     }
    }else if(ok)start();
    break;
   case INTRO:if(ok||age>=85)live();break;
   case FIGHT:fight(k);break;
   case COUNT:onMat(k);break;
   case RISE:rise();break;
   case PAUSE:
    if(pause||ok){page=prev;age=actual;retire=0;}
    else if(k.tap('q')){
     if(retire){if(mode==TRAIN)done(-1,0);else done(1,3);retire=0;}
     else retire=1;
    }else if(k.tap('h')){manualPage=2;change(MANUAL);}
    break;
   case CORNER:
    choice=(choice+step+3)%3;
    if(ok)nextRound();
    break;
   case REPLAY:
    if(back||ok||age>=used*2)change(RESULT);
    break;
   case RESULT:
    if(k.tap('r')&&used>4)change(REPLAY);
    else if(back)change(HOME);
    else if(ok&&age>6){if(mode==CAREER)setCareer();else start();}
    break;
   case MANUAL:
    if(back||ok||k.tap('h'))change(manualPage>=2?PAUSE:HOME);
    else if(step)manualPage^=1;
    break;
   case SETTINGS:
    choice=(choice+vert+6)%6;
    if(back||ok){change(HOME);break;}
    if(dir){
     U* options[]={&data.difficulty,&data.cam,&data.volume,&data.light,&data.seconds,&data.rounds};
     auto &v=*options[choice];int n=choice==2||choice==3?5:3;
     v=U((int(v)+dir+n)%n);sideView=data.cam;save(15);
    }
    break;
  }
 }
 void ribbon(int x,int y,C color){for(int j=0;j<3;j++)band(x+j*5,y,3,7,color,2);}
 void foot(const char*s,const char*t){
  bar(0,120,W,15,ink);bar(0,119,W,1,mid);
  text(5,124,s,grey);rightText(235,124,t,gold);
 }
 void header(const char*s,const char*sub){
  bar(0,0,W,H,ink);
  for(int j=0;j<110;j++)band(201-j/3,j,20,1,hex(0x10192a));
  ribbon(5,6,gold);text(25,6,s,snow);rightText(235,6,sub,gold);bar(0,17,W,1,mid);
 }
 void label(int x,int y,int w,const char*s,bool active){
  if(active)band(x,y,w,13,gold,3);
  text(x+7,y+3,s,active?ink:snow);
 }
 void title(){
  const char* logo="COUNTER";
  for(int j=0;j<25;j++){
   int dy=j*9/25;
   for(int i=0;i<7;i++){
    int x0=7+i*17+(25-j)/4;
    for(int u=0;u<15;u++){
     int x=u*7/15;bool b=false;
     bool corner=(dy==0||dy==8)&&(x==0||x==6);
     switch(logo[i]){
      case 'C':b=(x<2||dy<2||dy>6||((dy<3||dy>5)&&x>=5))&&!corner;break;
      case 'O':b=(x<2||x>=5||dy<2||dy>6)&&!corner;break;
      case 'U':b=(x<2||x>=5||dy>6)&&!(corner&&dy==8);break;
      case 'N':b=x<2||x>=5||mag(x*2-dy-2)<=2;break;
      case 'T':b=dy<2||(u>=5&&u<10);break;
      case 'E':b=x<2||dy<2||dy>6||((dy==3||dy==4)&&x<6);break;
      case 'R':b=x<2||((dy<2||dy==4)&&x<6)||(dy<5&&dy>0&&x>4)||(dy>=5&&mag(x-dy+2)<2);break;
     }
     if(b)pixel(x0+u,20+j,j>21?hex(0xc9d2db):snow);
    }
   }
  }
 }
 void portrait(int id,int idx,int x,int y,float scale,float angle){
  Pose p={};p.id=id;
  view({0,0,154},Y*cs(angle)+X*sn(angle),scale,236,x,y,.016f);
  clearZ();boxer(p,idx,X,104,time,true);
 }
 void home(){
  bar(0,0,W,H,ink);
  for(int y=0;y<H;y++){
   int x=144-y/3;
   bar(x,y,W-x,1,tint(hex(0x89111d),red,small(29,8+y/6)));
   bar(x-4,y,2,1,red);
   if(y%3==0)bar(x+45,y,29,1,hex(0xce3026));
  }
  for(int i=0;i<3;i++)band(146+24*i,12,16,101,hex(0xe53a24),3);
  portrait(data.hero,0,193,58,2.77f,-.41f+sn((time%1200)*.023f)*.10f);
  for(int y=0;y<H;y++)bar(0,y,138-y/3,1,ink);
  ribbon(10,7,gold);text(30,7,"FREEZZZ  / BOXING",gold);
  title();
  const char* names[]={data.ongoing?"ПРОДОЛЖИТЬ":"КАРЬЕРА","БЫСТРЫЙ БОЙ","СПАРРИНГ","УПРАВЛЕНИЕ","НАСТРОЙКИ"};
  for(int j=0;j<5;j++)label(7,50+13*j,87,names[j],menu==j);
  foot("W S  ВЫБОР","ENTER  ОТКРЫТЬ");
 }
 void select(){
  bool player=choice==0;
  int id=player?hero:rival+4;auto &r=roster[id];
  bar(0,0,W,H,ink);
  for(int y=18;y<119;y++)bar(148-y/4,y,145,1,tint(ink,player?red:blue,12+y/8));
  portrait(id,player?0:1,198,62,1.93f,-.36f);
  bar(0,0,W,17,ink);ribbon(5,6,gold);text(25,6,mode==CAREER?"КАРЬЕРА":mode==QUICK?"БЫСТРЫЙ БОЙ":"СПАРРИНГ",snow);
  rightText(235,6,player?"ТВОЙ БОКСЁР":"СОПЕРНИК",gold);
  text(6,23,"<",gold,2);midText(68,23,r.name,snow,2,5);rightText(131,23,">",gold,2);
  text(8,43,r.style,player?red:blue);
  int value[]={r.power,r.speed,r.gas,r.chin};
  for(int i=0;i<4;i++){
   text(8,56+12*i,fighterStats[i],grey);
   for(int j=0;j<10;j++)bar(68+j*5,56+12*i,4,7,j<value[i]?gold:mid);
  }
  bar(0,105,W,14,mid);
  if(mode==CAREER)midText(120,108,r.tip,snow);
  else{text(7,108,roster[hero].name,player?gold:snow);midText(120,108,"W S   СМЕНИТЬ",grey);rightText(233,108,roster[rival+4].name,player?snow:gold);}
  foot("A D  ВЫБОР",mode==CAREER?"ENTER  ПОДПИСАТЬ":"ENTER  В БОЙ");
 }
 void gym(){
  auto &p=roster[data.hero];auto &r=roster[rival+4];
  header(data.stage==8?"ЗАЩИТА ПОЯСА":"ПУТЬ К ПОЯСУ",arenaName[rival/2]);
  text(7,23,p.name,snow);text(76,23,"В",grey);num(85,23,data.win,gold);
  text(113,23,"П",grey);num(122,23,data.lost,gold);text(151,23,"Н",grey);num(160,23,data.tie,gold);
  text(188,23,"KO",grey);num(204,23,data.ko,gold);
  for(int i=0;i<8;i++)band(6+28*i,35,25,4,i<int(data.stage)?gold:i==int(data.stage)?red:mid);
  if(data.stars){
   text(7,45,"ТРЕНИРОВКА",gold);text(148,45,"ОЧКИ",grey);num(193,45,data.stars,snow);
   for(int j=0;j<4;j++){
    label(6,56+j*15,100,fighterStats[j],choice==j);
    for(int i=0;i<4;i++)band(125+i*22,59+j*15,18,8,i<int(data.train[j])?blue:mid);
    if(data.train[j]>=4)text(215,59+j*15,"MAX",gold);
   }
   foot("W S  НАВЫК","ENTER  УЛУЧШИТЬ");return;
  }
  band(135,45,103,71,mid,4);
  portrait(rival+4,1,196,81,1.46f,-.45f);
  bar(0,103,W,16,ink);text(7,107,r.tip,snow);
  text(7,47,data.stage==8?"ПРЕТЕНДЕНТ":data.stage==7?"БОЙ ЗА ПОЯС":"СОПЕРНИК",grey);
  text(7,60,r.name,snow,2,4);text(7,81,r.style,blue);
  if(data.stage==8){text(7,94,"ЗАЩИТ",grey);num(44,94,data.defenses,gold);}
  else{text(7,94,"БОЙ",grey);num(31,94,rival+1,gold);text(41,94,"/ 8",grey);}
  foot("DEL  МЕНЮ","ENTER  В БОЙ");
 }
 void settings(){
  header("НАСТРОЙКИ","A D  ИЗМЕНИТЬ");
  const char* item[]={"СЛОЖНОСТЬ","КАМЕРА","ЗВУК","ЯРКОСТЬ","СЕКУНД В РАУНДЕ","РАУНДОВ"};
  for(int i=0;i<6;i++)label(5,20+i*14,112,item[i],choice==i);
  rightText(230,23,difficulty[data.difficulty],snow);rightText(230,37,cameras[data.cam],snow);
  for(int i=0;i<5;i++){
   band(155+i*15,51,13,7,i<int(data.volume)?gold:mid);
   band(155+i*15,65,13,7,i<=int(data.light)?gold:mid);
  }
  num(230,79,30+15*data.seconds,snow,1,2);num(230,93,1+2*data.rounds,snow,1,2);
  midText(120,108,"ВРЕМЯ И РАУНДЫ ДЛЯ БЫСТРОГО БОЯ",grey);foot("W S  ВЫБОР","ENTER  НАЗАД");
 }
 void manual(){
  bool second=manualPage&1;
  header("УПРАВЛЕНИЕ",second?"02 / 02":"01 / 02");
  const char *key1[]={"A / D","W / S","J / K","L / I","Z + УДАР","SPACE","Z + SPACE","E"};
  const char *act1[]={"НАЗАД / ВПЕРЁД","ПО КРУГУ","ДЖЕБ / КРОСС","ХУК / АППЕРКОТ","БИТЬ В КОРПУС","ЗАЩИТА ГОЛОВЫ","ЗАЩИТА КОРПУСА","УКЛОН"};
  const char *key2[]={"Z","J K L","КОНТРА","A D A D","F","P / DEL","R","ЖЁЛТАЯ"};
  const char *act2[]={"НЫРОК ПОД ПРЯМОЙ","СЕРИЯ ВБЛИЗИ","БЕЙ ПОСЛЕ УКЛОНА","ВСТАТЬ ПОСЛЕ ПАДЕНИЯ","СМЕНИТЬ КАМЕРУ","ПАУЗА","ПОВТОР ПОСЛЕ БОЯ","ПОЛОСА ЗАПАСА СИЛ"};
  for(int i=0;i<8;i++){
   if(i%2==0)bar(0,20+i*12,W,11,hex(0x141d2e));
   text(8,22+i*12,second?key2[i]:key1[i],gold);text(80,22+i*12,second?act2[i]:act1[i],snow);
  }
  foot("A D  ЛИСТАТЬ","DEL  НАЗАД");
 }
 void hud(){
  bar(0,0,W,19,ink);
  for(int j=0;j<2;j++){
   int x=j?144:4;auto &p=a[j];
   C c=j?blue:red;
   if(!j){text(4,1,p.card().name,snow);num(95,1,p.life,c,1,2);}
   else{rightText(236,1,p.card().name,snow);num(145,1,p.life,c);}
   int hp=limit(p.life,0,100)*92/100;
   bar(x,10,92,5,mid);bar(x+(j?92-hp:0),10,hp,5,p.hit?snow:c);
   bar(x,16,92,2,mid);int energy=p.energy*92/1000;
   bar(x+(j?92-energy:0),16,energy,2,p.energy<170?red:gold);
   for(int i=1;i<4;i++)bar(x+i*23,10,1,5,ink);
   for(int i=0;i<p.drops;i++)band(x+58+i*6,2,4,5,gold);
  }
  int secs=(clock+29)/LOGIC_HZ;
  midText(120,1,mode==TRAIN?"GYM":"R    ",gold);
  if(mode!=TRAIN){num(116,1,round,snow);text(123,1,"/",grey);num(131,1,matchRounds,grey);}
  num(114,10,secs/60,snow,1,2);text(116,10,":",gold);num(123,10,secs%60,secs<10?red:snow,1,0,2);
  if(page==FIGHT){
   if(hintTime){
    static constexpr const char* events[]={"","БЛОК","КОНТРА","СЕРИЯ","ПРОБОЙ","УКЛОН","ДАЛЕКО","ВЫДОХСЯ","УДАР","КОРПУС"};
    if(hint!=CLIP){
     int x=hintSide?196:43;
     band(x-33,118,64,13,ink);
     midText(x-(hint==CHAIN?4:0),121,events[hint],hintSide?blue:gold);
     if(hint==CHAIN)num(x+18,121,a[hintSide].combo,snow);
    }
   }
   if(mode==TRAIN){
    band(86,118,68,13,ink);int r=int(distance());
    midText(121,121,r>131?"ШАГ ВПЕРЁД":r>109?"J  K":r>98?"J  K  L":"L  I",gold);
   }
   for(int i=0;i<2;i++){
    auto &p=a[i];
    if(p.guard){int x=i?200:8;bar(x,21,32,3,ink);bar(x+1,22,p.shield*30/100,1,snow);}
   }
  }
 }
 void ready(){
  shade(0,0,W,H,ink,8);band(56,48,121,32,ink);
  if(mode==TRAIN)midText(120,56,"СПАРРИНГ",gold,2,5);
  else{text(69,57,"РАУНД",snow,2,5);num(151,57,round,gold,2,1);}
  band(73,83,91,13,gold);midText(120,86,arenaName[rival/2],ink);
  foot("F  КАМЕРА","ENTER  ГОНГ");
 }
 void downCount(){
  band(95,25,48,31,ink,5);
  if(page==RISE)midText(120,36,"ВСТАЛ",gold);
  else if(a[fallen].drops>=3)midText(120,36,"TKO",red);
  else if(count())num(120,30,count(),gold,3,1);
  else midText(120,36,"НОКДАУН",snow);
  if(!fallen&&page==COUNT&&a[0].drops<3){
   bar(0,115,W,20,ink);text(6,122,"ВСТАТЬ",snow);
   text(50,121,"A",expected?grey:gold);text(66,121,"D",expected?gold:grey);
   bar(82,121,152,8,mid);bar(82,121,small(152,up*152/getUp),8,gold);
  }
 }
 void between(){
  header("В УГЛУ","ПЕРЕРЫВ");
  auto &p=a[0].round;auto &q=a[1].round;
  text(8,24,"УДАРЫ В ЦЕЛЬ",grey);num(151,24,p.hits,red,1,2);num(194,24,q.hits,blue,1,2);
  text(8,36,"НОКДАУНЫ",grey);num(151,36,p.downs,red,1,2);num(194,36,q.downs,blue,1,2);
  text(8,48,"ГОЛОСА СУДЕЙ",grey);num(151,48,score[0],red,1,2);num(194,48,score[1],blue,1,2);
  bar(0,59,W,14,mid);
  midText(120,63,p.hits*3<p.thrown?"ТРЕНЕР  /  СОКРАТИ ДИСТАНЦИЮ":q.heavy>=4?"ТРЕНЕР  /  ЛОВИ ХУКИ В БЛОК":p.body<2?"ТРЕНЕР  /  БЕЙ В КОРПУС":"ТРЕНЕР  /  ДЕРЖИ ТЕМП",snow);
  const char* acts[]={"ЛЁД","ВОДА","ЛАПЫ"};
  const char* tips[]={"+17 ЗДОРОВЬЯ","ВЕРНУТЬ СИЛЫ","БЫСТРЕЕ ЗАМАХ"};
  for(int j=0;j<3;j++){label(7,76+j*14,94,acts[j],choice==j);text(121,79+j*14,tips[j],j==choice?gold:grey);}
  foot("W S  ВЫБОР","ENTER  РАУНД");
 }
 void paused(){
  shade(0,0,W,H,ink,17);band(40,23,152,88,ink,10);
  midText(120,31,"ПАУЗА",gold,2,4);midText(120,53,"ENTER   ПРОДОЛЖИТЬ",snow);
  midText(120,66,"H   УПРАВЛЕНИЕ",snow);
  midText(120,79,"F   СМЕНИТЬ КАМЕРУ",snow);
  midText(120,93,retire?"ЕЩЁ РАЗ Q ДЛЯ ВЫХОДА":mode==TRAIN?"Q   ЗАКОНЧИТЬ":"Q   СДАТЬСЯ",red);
 }
 void result(){
  bool gymMode=mode==TRAIN;
  const char* ways[]={"ПО ОЧКАМ","НОКАУТ","ТЕХНИЧЕСКИЙ НОКАУТ","СДАЧА"};
  header(gymMode?"СПАРРИНГ":winner<0?"НИЧЬЯ":winner?"ПОРАЖЕНИЕ":award==2?"ПОЯС ЗАВОЁВАН":"ПОБЕДА",gymMode?"ИТОГИ":ways[finish]);
  bar(0,20,W,11,mid);text(6,22,a[0].card().name,red);rightText(234,22,a[1].card().name,blue);
  midText(120,22,"ПРОТИВ",snow);
  const char* row[]={"УДАРОВ","ПОПАДАНИЙ","В КОРПУС","КОНТРАТАК","НОКДАУНОВ"};
  for(int j=0;j<5;j++){
   midText(120,35+11*j,row[j],grey);
   for(int n=0;n<2;n++){
    auto &s=a[n].all;int v[]={s.thrown,s.hits,s.body,s.counters,s.downs};
    num(n?207:33,35+11*j,v[j],snow,1,1);
   }
  }
  if(!finish&&!gymMode){
   for(int n=0;n<3;n++){
    int x=41+79*n;num(x-6,92,judge[0][n],red,1,2);text(x-3,92,"-",grey);num(x+6,92,judge[1][n],blue);
   }
  }else midText(120,92,award==1?"+1 ОЧКО ТРЕНИРОВКИ":award==2?"ТЫ ЧЕМПИОН":award==3?"ПОЯС ЗАЩИЩЁН":gymMode?"СВОБОДНАЯ ТРЕНИРОВКА":"БОЙ ОСТАНОВЛЕН",gold);
  if(used>4)midText(120,106,"R  ЗАМЕДЛЕННЫЙ ПОВТОР",gold);
  foot("DEL  МЕНЮ",mode==CAREER?"ENTER  В ЛАГЕРЬ":"ENTER  РЕВАНШ");
 }
 void draw(){
  switch(page){
   case HOME:home();break;
   case SELECT:select();break;
   case CAMP:gym();break;
   case SETTINGS:settings();break;
   case MANUAL:manual();break;
   case CORNER:between();break;
   case RESULT:result();break;
   case REPLAY:
    scene(*this);bar(0,0,W,12,ink);bar(0,H-11,W,11,ink);ribbon(5,2,red);text(25,2,"ПОВТОР  /  X0.5",snow);
    rightText(235,2,"ENTER  ВЫХОД",gold);bar(0,H-2,age*W/big(1,2*used),2,gold);break;
   default:
    scene(*this);hud();
    if(page==INTRO)ready();
    if(page==COUNT||page==RISE)downCount();
    if(page==PAUSE)paused();
    break;
  }
  if(saveError&&(page==HOME||page==CAMP)){bar(0,119,W,16,red);midText(120,124,"НЕ УДАЛОСЬ СОХРАНИТЬ",snow);}
 }
};
} // bx
