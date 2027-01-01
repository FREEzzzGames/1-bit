#pragma once
#include "Canvas.h"
namespace ks {
enum Page{HOME,PLAN,BATTLE,SHOP,SERVICE,PAUSE,MANUAL,RESULT,LOSS,VICTORY,ASK,EXITRUN};
enum Note{EMPTY,MONEY,FULL,NOSELL,NOARM,NOTARGET,FIXED,SOLD,BOUGHT,POWERUP,READY,COOLDOWN,NOREPAIR,CHARGE,NOAUTO};
constexpr const char* messages[]={"","НЕ ХВАТАЕТ МЕТАЛЛА","МАКСИМУМ","ЕЩЁ РАЗ X ДЛЯ ПРОДАЖИ","НУЖНО ХОТЯ БЫ ОДНО ОРУДИЕ","НЕТ ЦЕЛИ ДЛЯ УДАРА","КОРПУС ВОССТАНОВЛЕН","МОДУЛЬ ПРОДАН","МОДУЛЬ УСТАНОВЛЕН","УРОВЕНЬ ПОВЫШЕН","ИМПУЛЬС ГОТОВ","ИМПУЛЬС ЗАРЯЖАЕТСЯ","В ХАРДКОРЕ РЕМОНТА НЕТ","ОРБИТАЛЬНАЯ ПУШКА ЗАРЯЖАЕТСЯ","ОШИБКА СОХРАНЕНИЯ"};
constexpr const char* help[][8]={
 {"СТАРТ","ПЯТЬ ГНЁЗД. ЛАЗЕР УЖЕ УСТАНОВЛЕН.","A D   ПЕРЕЙТИ К ГНЕЗДУ","SPACE ВЫБРАТЬ ИЛИ УЛУЧШИТЬ МОДУЛЬ","A D   ЛИСТАТЬ    E Z   РЯД","ENTER КУПИТЬ ИЛИ ЗАПУСТИТЬ ВОЛНУ","C     РЕМОНТ 20 HP ЗА 45 МЕТАЛЛА","X X   ПРОДАТЬ ЗА 75% ЦЕНЫ"},
 {"БОЙ","БАШНИ СТРЕЛЯЮТ САМИ.","Q R   ВЫБОР ОБЩЕЙ ЦЕЛИ","ENTER СБРОС ОБЩЕЙ ЦЕЛИ","F     ОТБРОСИТЬ МУСОР И СБИТЬ ЛУЧ","E Z   ФОРСАЖ / БАЛАНС / ХОЛОД","V     ОРБИТАЛЬНЫЙ УДАР ЗА 65","1 2 3 СКОРОСТЬ    TAB ПАУЗА"},
 {"ТАКТИКА","ЖЁЛТАЯ ШКАЛА ПОКАЗЫВАЕТ НАГРЕВ.","ПЕРЕГРЕВ ОСТАНОВИТ СТРЕЛЬБУ.","КРАСНАЯ СЕТЬ ЗАМЕДЛЯЕТ ПЕРЕЗАРЯДКУ.","ЛОВУШКА СОБИРАЕТ ЦЕЛИ ДЛЯ ПЛАЗМЫ.","КРИО ОСЛАБЛЯЕТ БРОНЮ ДЛЯ ПУЛЕМЁТА.","УРОВЕНЬ 3 ОТКРЫВАЕТ ДВЕ ВЕТКИ.","НАВЕДИ Q R НА БОССА ДЛЯ ФОКУСА."},
 {"СИСТЕМА","M     ЗВУК     B     ЯРКОСТЬ","H     СПРАВКА  DEL   НАЗАД","ВЫХОД В МЕНЮ ИЗ ПАУЗЫ ЧЕРЕЗ X.","ВОЗВРАТ К НАЧАЛУ ТЕКУЩЕЙ ВОЛНЫ.","ХАРДКОР БЕЗ ПОВТОРОВ И РЕМОНТА.","ПЕСОЧНИЦА   Q R ВОЛНА    J БОСС","В ПЕСОЧНИЦЕ ПРОГРЕСС НЕ ПИШЕТСЯ."}
};
constexpr const char* details[]={"ИСПАРЯЕТ ЛЁГКИЕ ЦЕЛИ","СЛАБО ПРОТИВ БРОНИ","ПЛОЩАДНОЙ УРОН","БОНУС ПРОТИВ БРОНИ","ПЕРЕХВАТ ПО ВСЕМУ ПОЛЮ","ЦЕПЬ ДО ПЯТИ ЦЕЛЕЙ","ХОЛОД НА 2.7 СЕКУНДЫ","СТЯЖКА И ЗАМЕДЛЕНИЕ","БОНУС ЗА СБОР ОБЛОМКОВ","ВОССТАНАВЛИВАЕТ ЗАРЯДЫ","СОСЕДИ СТРЕЛЯЮТ БЫСТРЕЕ","УСИЛИВАЕТ ВСЕ ОРУДИЯ"};
struct App:Canvas{
 World g;Save data;
 Page page=HOME,prev=PLAN,back=HOME;
 int nav=0,modePick=0,sel=1,pick=1,path=1,speed=1,pageNo=0;
 int uiTime=0,note=0,notice=0,route=0,saveIn=0;
 bool dirty=false,saveError=false;
 uint32_t seed=2345;
 void hint(int what,int time=36){note=what;notice=time;}
 void gotoPage(Page p){page=p;notice=0;note=0;}
 void writeSoon(int delay=2){dirty=true;saveIn=delay;}
 void checkpoint(bool nextWave){
  if(g.mode==SANDBOX)return;
  data.run=static_cast<Progress&>(g);data.run.wave+=nextWave;
  data.validRun=true;writeSoon();
 }
 void restore(){
  static_cast<Progress&>(g)=data.run;
  g.reset();g.focus=0;speed=1;sel=1;gotoPage(PLAN);
 }
 void begin(){nav=data.validRun?0:1;modePick=data.validRun?data.run.mode:0;gotoPage(HOME);}
 void newRun(){
  g.fresh(modePick,seed^uint32_t(uiTime*17));sel=1;pick=1;speed=1;
  checkpoint(false);gotoPage(PLAN);
 }
 void endWave(int result){
  if(g.mode!=SANDBOX){
   int m=g.mode;data.high[m]=hi(data.high[m],g.points);data.best[m]=hi(data.best[m],g.wave-(result<0));
   writeSoon();
  }
  if(result<0){
   if(g.mode==HARDCORE)data.validRun=false;
   gotoPage(LOSS);return;
  }
  if(g.wave==50&&(g.mode==CAMPAIGN||g.mode==HARDCORE)){
   data.validRun=false;gotoPage(VICTORY);
  }else{checkpoint(true);gotoPage(RESULT);}
 }
 void nextPlan(){
  if(g.mode==SANDBOX&&g.wave==50)g.wave=1;
  else g.wave=lo(999,g.wave+1);
  g.reset();gotoPage(PLAN);
 }
 void openShop(){prev=page;path=1;gotoPage(g.t[sel].type<0?SHOP:SERVICE);}
 void chooseHome(){
  if(nav==0&&data.validRun)restore();
  else if(nav==1){if(data.validRun&&modePick!=SANDBOX)gotoPage(ASK);else newRun();}
  else{pageNo=0;back=HOME;gotoPage(MANUAL);}
 }
 void key(int c){
  if(c>='A'&&c<='Z')c+=32;
  if(c==13)c=10;
  bool ok=c==10,go=c==' ',esc=c==8||c==27,tab=c==9||c=='p';
  int dx=(c=='d'||c=='/')-(c=='a'||c==',');
  int dy=(c=='z'||c=='.'||c=='s')-(c=='e'||c==';'||c=='w');
  g.sound(CLICK);
  if(c=='m'){data.volume=(data.volume+1)%5;writeSoon(25);return;}
  if(c=='b'){data.bright=(data.bright+1)%5;writeSoon(25);return;}
  if(c=='h'&&page!=MANUAL){
   back=page;pageNo=0;gotoPage(MANUAL);return;
  }
  switch(page){
   case HOME:
    if(dy){nav+=dy;if(nav>2)nav=data.validRun?0:1;if(nav<(data.validRun?0:1))nav=2;}
    if(dx){nav=1;modePick=(modePick+dx+4)%4;}
    if(ok||go)chooseHome();
    break;
   case ASK:
    if(ok)newRun();else if(esc||tab||go)begin();break;
   case EXITRUN:
    if(ok)begin();else if(esc||tab||go)gotoPage(PAUSE);break;
   case MANUAL:
    if(esc||tab||go||c=='h')gotoPage(back);
    else if(ok&&pageNo==3)gotoPage(back);
    else pageNo=(pageNo+dx+dy+(ok?1:0)+4)%4;
    break;
   case RESULT:
    if(ok||go)nextPlan();
    else if(esc)begin();
    break;
   case VICTORY: if(ok||go||esc)begin();break;
   case LOSS:
    if((ok||go)&&g.mode!=HARDCORE&&data.validRun)restore();
    else if(esc||ok||go)begin();
    break;
   case PAUSE:
    if(c=='x')gotoPage(EXITRUN);
    else if(tab||ok||esc||go)gotoPage(BATTLE);
    break;
   case SHOP:
    if(esc||tab){gotoPage(prev);break;}
    if(dx||dy){pick=(pick+dx+dy*4+12)%12;notice=0;}
    if(ok||go){if(g.build(sel,pick)){gotoPage(prev);hint(BOUGHT);g.sound(GET);}
     else hint(MONEY);}
    break;
   case SERVICE:
    if(esc||tab){gotoPage(prev);break;}
    if(dx||dy){path=3-path;notice=0;}
    if(c=='x'){
     if(note==NOSELL&&notice){int n=0;for(int u=0;u<5;u++)if(u!=sel&&g.t[u].type>=0&&g.t[u].type<TRACTOR)++n; if(prev==BATTLE&&!n){hint(NOARM);break;}g.sell(sel);bool empty=true;for(auto &u:g.t)if(u.type>=0)empty=false;if(empty&&g.cash<65)g.cash=65;gotoPage(prev);hint(SOLD);}
     else hint(NOSELL,60);
    }else if(ok||go){
     if(g.t[sel].level>=5)hint(FULL);
     else if(g.upgrade(sel,path)){gotoPage(prev);hint(POWERUP);g.sound(GET);}
     else hint(MONEY);
    }break;
   case PLAN:case BATTLE:
    if(dx){sel=(sel+dx+5)%5;notice=0;}
    if(go){openShop();break;}
    if(c=='x'&&g.t[sel].type>=0){openShop();hint(NOSELL,60);break;}
    if(c>='1'&&c<='3')speed=c-'0';
    if(dy){g.focus=(g.focus-dy+3)%3;route=40;}
    if(page==PLAN){
     if(esc||tab){checkpoint(false);begin();break;}
     if(g.mode==SANDBOX){
      if(c=='q'||c=='r')g.wave=(g.wave+(c=='q'?48:50))%50+1;
      if(c=='j')g.wave=g.wave==50?10:(g.wave/10+1)*10;
     }
     if(c=='c'){
      if(g.mode==HARDCORE)hint(NOREPAIR);
      else if(g.hp==100)hint(FULL);
      else if(!g.funds(45))hint(MONEY);
      else{g.hp=lo(100,g.hp+20);hint(FIXED);}
     }
     if(ok){
      bool has=false;for(auto&a:g.t)has|=(a.type>=0&&a.type<TRACTOR);
      if(!has){hint(NOARM);break;}
      checkpoint(false);g.launch();gotoPage(BATTLE);route=0;
     }
    }else{
     if(tab||esc){gotoPage(PAUSE);break;}
     if(c=='q'||c=='r')g.mark(c=='q'?-1:1);
     if(ok)g.lock=0;
     if(c=='v'){
      int code=g.orbitalStrike();
      if(code)hint(code==1?CHARGE:code==2?NOTARGET:MONEY,26);
     }
     if(c=='f'){if(g.pulse)hint(COOLDOWN,17);else g.shock();}
    }break;
  }
 }
 void tick(){
  uiTime=(uiTime+1)%6000000;
  if(saveIn)--saveIn;
  if(route)--route;
  if(notice)--notice;
  if(page==BATTLE)for(int q=0;q<speed;q++){int r=g.step();if(r){endWave(r);break;}}
 }
 void footer(const char*s,Color c=blue){
  box(0,122,W,13,navy);box(0,122,W,1,lineBlue);mid(120,126,s,c);
 }
 void gauges(){
  txt(7,6,"M",blue);bar(16,7,20,5,data.volume,4,cyan,5);
  txt(45,6,"B",blue);bar(54,7,25,5,data.bright+1,5,gold,5);
 }
 void home(){
  stars(uiTime);
  sprite(81,39,62);sprite(82,211,36);
  for(int i=0;i<6;i++){
   int u=(uiTime*(1+i%3)+i*65)%405;
   int x=238-i*23-u/2,y=u-50;
   stroke(x,y,x+10,y-18,lineBlue);stroke(x,y,x+4,y-8,red);
   dot(x,y,gold);
  }
  txt(7,6,"FREE",cyan);txt(32,6,"ZZZ",white);
  txt(59,6,"/  ORBITAL DEFENSE",blue);
  mid(101,23,"KESSLER",ink,3);mid(100,21,"KESSLER",white,3);
  box(39,44,122,1,cyan);
  int top=data.validRun?53:64;
  box(80,top-3,155,100-top+4,navy);
  if(data.validRun){
   if(nav==0)box(80,53,155,14,lineBlue);
   txt(87,56,"ПРОДОЛЖИТЬ",nav==0?cyan:blue);txt(191,56,"W",gold);num(201,56,data.run.wave,gold,2);
  }
  if(nav==1)box(80,68,155,14,lineBlue);
  txt(85,71,"<",cyan);mid(156,71,modes[modePick],nav==1?white:blue);txt(224,71,">",cyan);
  if(nav==2)box(80,83,155,14,lineBlue);
  mid(156,86,"КАК ИГРАТЬ",nav==2?cyan:blue);
  box(77,100,161,10,ink);int m=nav==0?data.run.mode:modePick;
  if(m==SANDBOX)mid(156,102,"ЛЮБАЯ ВОЛНА / БЕЗ ЛИМИТА",gold);
  else if(data.high[m]){txt(85,102,"РЕКОРД",gold);num(129,102,data.high[m]);txt(192,102,"W",blue);num(200,102,data.best[m],white,2);}
  else mid(156,102,m==HARDCORE?"ОДНА ЖИЗНЬ / БЕЗ РЕМОНТА":m==CAMPAIGN?"50 ВОЛН / 5 БОССОВ":"ДЕРЖИСЬ КАК МОЖНО ДОЛЬШЕ",gold);
  footer("A D РЕЖИМ   E Z ВЫБОР   ENTER СТАРТ",white);
 }
 void plan(){
  stars(uiTime);hud(g,speed);
  box(4,16,232,18,navy);
  txt(9,21,"ВОЛНА",cyan);num(46,21,g.wave,gold,2);
  mid(149,21,g.label(),g.raid()?red:white);
  if(g.raid())sprite(24+g.bossNo(),39,66);
  else {sprite(16,34,63);sprite(12,60,78);}
  box(75,38,161,49,navy);
  auto &a=g.t[sel];
  txt(80,42,"#",gold);num(88,42,sel+1,gold);
  txt(101,42,a.type>=0?spec[a.type].name:"СВОБОДНО",white);
  if(a.type>=0){txt(212,42,"L",cyan);num(220,42,a.level,cyan);}
  txt(80,55,"HP",blue);num(98,55,g.hp,g.hp<35?red:cyan);
  txt(128,55,"СЕТЬ",blue);num(175,55,g.power,g.power>g.grid?red:green,1,true);txt(179,55,"/",blue);num(187,55,g.grid);
  txt(80,68,g.mode==SANDBOX?"Q R ВОЛНА    J БОСС":"C РЕМОНТ    H ПОМОЩЬ",gold);
  if(route)txt(80,78,routing[g.focus],cyan);else txt(80,78,"E Z ЭНЕРГИЯ    TAB МЕНЮ",blue);
  box(0,90,240,12,ink);mid(120,93,"A D СЛОТ  SPACE МОДУЛЬ  ENTER БОЙ",white);
  deck(g,sel);
 }
 void shop(){
  box(0,0,240,135,ink);
  bool buy=page==SHOP;
  auto &a=g.t[sel];int k=buy?pick:a.type;
  auto &s=spec[k];
  txt(6,5,buy?"МОНТАЖ":"МОДУЛЬ",cyan);txt(48,5,"#",blue);num(55,5,sel+1);
  sprite(60,186,8);num(231,5,g.cash,gold,1,true);
  box(5,16,230,1,lineBlue);
  if(buy){
   for(int i=0;i<12;i++){
    int x=5+i%4*29,y=21+i/4*24;box(x,y,27,22,i==pick?lineBlue:navy);
    if(i==pick)outline(x,y,27,22,gold);
    sprite(i,x+13,y+11,false,g.cash<spec[i].cost?3:0);
   }
   sprite(69+k,174,49);
   mid(174,81,s.name,white);
   txt(8,97,"ЦЕНА",blue);num(39,97,s.cost,g.cash<s.cost?red:gold);
   txt(79,97,"СЕТЬ",blue);num(110,97,-s.power,s.power<0?green:cyan);
   if(k<SHIELD){txt(149,97,"УРОН",blue);num(180,97,s.damage,white);}
   mid(120,110,s.desc,cyan);
   footer("A D E Z ВЫБОР   ENTER КУПИТЬ   DEL",white);
  }else{
   sprite(69+k,36,51);txt(75,21,s.name,white);txt(211,21,"L",gold);num(220,21,a.level,gold);
   txt(75,35,details[k],blue);
   if(a.level==2){
    txt(75,48,"A D   ВЫБОР ВЕТКИ",cyan);
    txt(75,60,k==COOLER?"1 ХОЛОД":k==SHIELD?"1 ЗАПАС":k==REACTOR?"1 МОЩНОСТЬ":"1 МОЩЬ",path==1?gold:blue);
    txt(152,60,k>=SHIELD?"2 ЭКО":"2 ТЕМП",path==2?gold:blue);
   }else{
    txt(75,48,"СЕТЬ",blue);num(108,48,-a.power(),cyan);
    if(k<SHIELD){txt(149,48,"РАДИУС",blue);num(193,48,a.range(),white);}
    txt(75,60,a.branch==1?"ВЕТКА 1":a.branch==2?"ВЕТКА 2":"ВЫБОР ВЕТКИ НА УР. 3",gold);
   }
   for(int i=0;i<5;i++)box(75+i*29,75,26,4,i<a.level?cyan:lineBlue);
   if(a.level<5){txt(7,90,"УЛУЧШИТЬ",white);num(61,90,a.price(),g.cash>=a.price()?gold:red);}
   else txt(7,90,"МАКСИМУМ",green);
   txt(132,90,"ПРОДАТЬ",blue);num(182,90,g.resale(sel),gold);
   mid(120,108,s.desc,cyan);
   footer("ENTER УЛУЧШИТЬ   X ПРОДАТЬ   DEL",white);
  }
 }

 void draw(){
  switch(page){
   case HOME:home();break;
   case PLAN:plan();break;
   case BATTLE:fight(g,sel,speed,route);break;
   case SHOP:case SERVICE:shop();break;
   case MANUAL:
    box(0,0,240,135,ink);
    txt(8,7,help[pageNo][0],cyan,2);num(211,9,pageNo+1);txt(218,9,"/4",blue);
    box(6,26,228,1,lineBlue);
    for(int i=1;i<8;i++)txt(7,22+i*12,help[pageNo][i],i==1?gold:i%2?blue:white);
    footer("A D СТРАНИЦА   H НАЗАД");break;
   case PAUSE:
    fight(g,sel,speed,0);fade();box(24,16,192,100,navy);
    mid(120,24,"ПАУЗА",cyan,2);mid(120,48,"TAB  ПРОДОЛЖИТЬ");
    mid(120,62,"H  УПРАВЛЕНИЕ");mid(120,76,"M  ЗВУК    B  ЯРКОСТЬ");
    mid(120,97,"X  ВЫХОД В МЕНЮ",gold);gauges();break;
   case ASK:case EXITRUN:
    stars(uiTime);
    mid(120,32,page==ASK?"НОВАЯ ИГРА?":"ВЫЙТИ?",gold,2);
    mid(120,63,page==ASK?"ПРЕЖНИЙ ЗАБЕГ БУДЕТ ЗАМЕНЁН":g.mode==SANDBOX?"ПЕСОЧНИЦА БЕЗ СОХРАНЕНИЯ":"ПОВТОР С НАЧАЛА ВОЛНЫ",white);
    mid(120,89,"ENTER ДА    DEL НЕТ",cyan);break;
   default:{
    stars(uiTime);bool lost=page==LOSS;
    mid(120,10,lost?"ПРОБОЙ":page==VICTORY?"ОРБИТА СПАСЕНА":"ПЕРЕХВАТ",lost?red:cyan,2);
    sprite(lost?88:page==VICTORY?87:81,47,69);
    if(lost)sprite(52,56,61);
    box(94,35,140,71,navy);
    txt(99,41,"ВОЛНА",blue);num(225,41,g.wave,white,2,true);
    txt(99,54,"СБИТО",blue);num(225,54,g.waveKills,white,1,true);
    txt(99,67,"ЛУЧШАЯ ЦЕПЬ",blue);num(225,67,g.chainBest,gold,1,true);
    txt(99,80,"ОЧКИ",blue);num(225,80,g.points,white,1,true);
    if(!lost){txt(99,93,"БОНУС",green);num(225,93,g.payout,green,1,true);}
    if(page==RESULT)footer("ENTER  К СЛЕДУЮЩЕЙ ВОЛНЕ",white);
    else if(lost&&g.mode!=HARDCORE)footer("ENTER  ПОВТОР    DEL  МЕНЮ",gold);
    else footer("ENTER  ГЛАВНОЕ МЕНЮ",white);
   }break;
  }
  if(notice&&note){int y=page==BATTLE?28:page==PLAN?90:106;box(0,y,240,13,navy);mid(120,y+3,messages[note],gold);}
  if(saveError){box(80,0,160,12,ink);right(236,2,messages[NOAUTO],red);}
 }
};
}

