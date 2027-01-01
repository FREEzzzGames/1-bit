#pragma once
#include "Canvas.h"
namespace canopy {
enum Screen {FARM,SHOP,MARKET,ORDERS,STATS,TITLE,PAUSED,HELP,VICTORY,RESTART};
constexpr const char* places[]={"ЛОФТ","КРЫША","ТЕПЛИЦА","ДОЛИНА","БАШНЯ","РИВЬЕРА"};
constexpr const char* clients[]={"МАКС","ИРИС","СЭМ","ДЖЕСС","КАЙ","ЭВА"};
constexpr const char* items[]={"СБОРЩИКИ","ПРОДАВЦЫ","СИЛА КЛИКА","СКЛАД","БРЕНД","ПЕРЕЕЗД"};
constexpr const char* events[]={"ОБЫЧНЫЙ СПРОС","ФЕСТИВАЛЬ","СБОР X2","СПАД СПРОСА","АУКЦИОН"};
constexpr const char* modes[]={"АВТО",">=115%","СТОП"};
constexpr const char* medals[]={"ПЕРВЫЕ 50","КОМАНДА","В РИТМЕ","СДЕЛКА","КАПИТАЛ","НА ПИКЕ","ТУРБО","ПОД СТЕКЛОМ","ПАРТНЁР","МИЛЛИОН","ВИД НА МОРЕ","МАГНАТ"};
constexpr const char* targets[]={"50 СБОРОВ","СБОР И СБЫТ","СЕРИЯ 20","СДАТЬ ЗАКАЗ","ОБОРОТ $1000","СБЫТ ОТ 135%","ТУРБО 3 РАЗА","В ТЕПЛИЦУ","12 ЗАКАЗОВ","СБЫТ 1М ШТ","НА РИВЬЕРУ","ЦЕЛЬ СЕЗОНА"};
constexpr const char* hints[]={"1  МОЯ ФЕРМА","2  РАЗВИТИЕ","3  БИРЖА","4  ЗАКАЗЫ","5  СЕЗОН","УПРАВЛЕНИЕ"};
constexpr const char* notes[][7]={
 {"SPACE  СОБРАТЬ","ENTER  ПРОДАТЬ ВСЁ","ДЕРЖИ SPACE ДЛЯ","МЕДЛЕННОГО СБОРА.","20 БЫСТРЫХ НАЖАТИЙ","ДАЮТ СЕРИЮ X2.","F  ТУРБО X3 НА 12 С"},
 {"E/Z  ВЫБОР СТРОКИ","ENTER  КУПИТЬ","СБОРЩИК ДАЁТ ТОВАР.","ПРОДАВЕЦ ДАЁТ ДОХОД.","БРЕНД ПОВЫШАЕТ ЦЕНУ.","ПЕРЕЕЗД РАСШИРЯЕТ","ЛИМИТЫ И ВСЮ ФЕРМУ."},
 {"КУРС КАЖДЫЕ 6 С.","E/Z  РАЗМЕР ЛОТА","ENTER  ПРОДАТЬ ЛОТ","Q  РЕЖИМ ПРОДАВЦОВ","АВТО  ВСЕГДА","115%  ОТ ЭТОГО КУРСА","СТОП  КОПИТЬ ТОВАР"},
 {"E/Z  ВЫБРАТЬ ЗАКАЗ","ENTER  ВЗЯТЬ РЕЗЕРВ","ИЛИ СНЯТЬ ЕГО.","РЕЗЕРВ ЗАЩИЩЁН","ОТ ПРОДАЖИ НА БИРЖЕ.","ЕСТЬ ВЕСЬ ОБЪЁМ?","ENTER  СДАТЬ В СРОК"},
 {"E/Z  ЛИСТАТЬ ЦЕЛИ","ЗНАЧОК ДАЁТ +2%","К БАЗОВОЙ ЦЕНЕ.","ДОЙДИ ДО РИВЬЕРЫ","И ОБОРОТА В $3B.","НОВЫЙ СЕЗОН ДАЁТ","ЕЩЁ +30% К ЦЕНЕ."},
 {"A/D  ВКЛАДКИ 1-5","DEL  НА ФЕРМУ","P  ПАУЗА","R  ПОВОРОТ","V  СОХРАНИТЬ","M  ЗВУК   B  СВЕТ","H  ЗАКРЫТЬ СПРАВКУ"}
};
struct Flying {uint32_t val=0;int x=0,y=0,age=0;bool cash=false;};
struct App:Canvas {
 Game g;Data& d=g.d;
 uint32_t frame=0,fx=92071;int page=TITLE,previous=FARM,beforeHelp=FARM;
 int row=0,lot=0,order=0,stat=0,guide=0,repeat=0,spark=0,burst=0;
 int delaySave=0,toastTime=0,saveLed=0,saveStatus=0;
 bool dirty=false,manualSave=false,loaded=false;
 Flying fly[5];Str toast;Ink toastInk=lime;
 int x=0,y=0,pw=0,ph=0;
 void begin(uint32_t seed,bool fromSave){
  loaded=fromSave;if(!fromSave)g.init(seed);
  if(d.holdOrder)order=int(d.holdOrder)-1;
 }
 void mark(int wait=30*HZ){
  if(!dirty||wait<delaySave)delaySave=wait;
  dirty=true;
 }
 Data snapshot()const{Data tmp=d;tmp.seq++;tmp.checksum=tmp.sum();return tmp;}
 void saved(int status){
  saveStatus=status?status:-1;
  if(status>0){d.seq++;dirty=false;loaded=true;saveLed=26;}
  else{delaySave=HZ*20;dirty=true;}
  if(manualSave||!status)message(!status?"СБОЙ СОХРАНЕНИЯ":status==3?"СОХРАНЕНО NVS + SD":status==2?"СОХРАНЕНО НА SD":status==4?"СОХРАНЕНО В БРАУЗЕРЕ":"СОХРАНЕНО В NVS",status?jade:coral,36);
  manualSave=false;
 }
 void message(const char*t,Ink color=lime,int n=24){toast=t;toastTime=n;toastInk=color;}
 void announce(U value,bool money=false){
  Flying &p=fly[spark++%5];spark%=5;
  p={uint32_t(lesser(value,U(0xffffffffu))),42+int(nextRandom(fx)%50),money?68:79,16,money};
 }
 void harvest(bool manual){
  uint32_t plus=g.tap(manual);
  if(plus){announce(plus);mark();}
  else if(manual&&!toastTime)message("СКЛАД ПОЛОН",gold,14);
 }
 void change(int p){page=p;repeat=toastTime=0;g.effect(PRESS);}
 void buy(){
  auto res=g.buy(row);
  if(res==DONE){mark(40);if(!g.moved)message(Str("КУПЛЕНО  ").put(items[row]),lime,15);}
  else{
   g.effect(BUZZ);
   if(res==NEED_CASH)message(Str("НУЖНО ЕЩЁ ").money(d.cost(row)-d.balance),gold);
   else message(res==LOCKED?"НУЖЕН ПЕРЕЕЗД":"МАКСИМУМ",gold);
  }
 }
 uint32_t amount()const{return (d.freeUnits()+((1u<<lot)-1))>>lot;}
 void trade(){
  U income=g.sell(page==FARM?d.freeUnits():amount());
  if(!income){message(d.stock?"ТОВАР В РЕЗЕРВЕ":"СКЛАД ПУСТ",gold,16);g.effect(BUZZ);return;}
  if(page==FARM&&income<0xffffffffu)announce(income,true);else message(Str("+").money(income),gold);
  mark();
 }
 void deal(){
  U income=g.sign(order);mark(35);
  if(income)message(Str("ЗАКАЗ  +").money(income),gold,32);
  else message(d.holdOrder?"РЕЗЕРВ ВКЛЮЧЁН":"РЕЗЕРВ СНЯТ",jade);
 }
 void key(int k){
  if(k=='r'){d.wide^=1;mark(6);g.effect(CHIME);return;}
  if(k=='v'){mark(0);manualSave=true;g.effect(CHIME);return;}
  if(k=='m'||k=='b'){
   uint32_t& v=k=='m'?d.sound:d.light;v=(v+1)%5;mark(18);g.effect(CHIME);
   if(k=='m')message(Str("ЗВУК ").num(v*25).ch('%'));else message(Str("ЯРКОСТЬ ").num(20+20*v).ch('%'));
   return;
  }
  if(page==HELP){
   if(k=='h'||k==8||k==10){change(beforeHelp);return;}
   int dir=(k=='a'||k=='e')?-1:1;guide=k>='1'&&k<='5'?k-'1':(guide+dir+6)%6;g.effect(PRESS);return;
  }
  if(k=='h'){guide=page<=STATS?page:0;beforeHelp=page;change(HELP);return;}
  if(page==RESTART){
   if(k==10){g.nextSeason();row=lot=order=stat=burst=0;change(FARM);mark(0);message("НОВЫЙ СЕЗОН",lime,36);}
   else change(STATS);
   return;
  }
  if(page==VICTORY){if(k==10||k==8||k==32){stat=0;change(STATS);}return;}
  if(page==TITLE){
   if(k==10||k==32||k==8||(k>='1'&&k<='5')){
    change(k>='1'&&k<='5'?k-'1':FARM);if(k==32)harvest(true);
    if(!loaded)mark(60);
   }return;
  }
  if(page==PAUSED){if(k=='p'||k==8||k==10||k==32)change(previous);return;}
  if(k=='p'||(k==8&&page==FARM)){previous=page;change(PAUSED);mark(0);return;}
  if(k==8){change(FARM);return;}
  if(k>='1'&&k<='5'){change(k-'1');return;}
  if(k=='a'||k=='d'||k==9||k==','||k=='/'){change((page+((k=='a'||k==',')?4:1))%5);return;}
  if(k==32){harvest(true);return;}
  if(k=='q'){d.mode=(d.mode+1)%3;mark(30);message(Str("АВТОСБЫТ ").put(modes[d.mode]),water);g.effect(CHIME);return;}
  if(k=='f'){
   if(g.fire()){mark(40);message("ТУРБО X3",gold);burst=26;}
   else message(d.boost?"ТУРБО АКТИВНО":Str("ЗАРЯД ").num(d.energy/10).ch('%').b,gold,15);
   return;
  }
  if(k=='e'||k=='z'||k=='w'||k=='s'||k==';'||k=='.'){
   int dir=k=='e'||k=='w'||k==';'?-1:1;
   if(page==SHOP)row=(row+dir+ITEMS)%ITEMS;
   if(page==MARKET)lot=(lot+dir+3)%3;
   if(page==ORDERS)order=(order+dir+3)%3;
   if(page==STATS)stat=(stat+dir+BADGES+2)%(BADGES+2);
   if(page==FARM)change(dir>0?SHOP:ORDERS);
   toastTime=0;g.effect(PRESS);return;
  }
  if(k==10){
   if(page==FARM||page==MARKET)trade();
   else if(page==SHOP)buy();
   else if(page==ORDERS)deal();
   else if(page==STATS){
    if(d.cleared)change(RESTART);else{row=SITE;change(SHOP);}
   }
  }
 }
 void tick(bool space=false){
  ++frame;
  if(toastTime)--toastTime;
  if(saveLed)--saveLed;
  if(delaySave)--delaySave;
  if(page>STATS)return;
  if(burst)--burst;
  for(auto &p:fly)if(p.age){--p.age;p.y-=p.age>8?2:1;}
  if(space){++repeat;if(repeat>=6){harvest(false);repeat=1;}}else repeat=0;
  g.step();
  if(d.ticks==0)mark();
  if(g.victory){g.victory=false;change(VICTORY);mark(0);burst=50;}
  else if(g.moved){g.moved=false;change(FARM);burst=44;message(Str("ОТКРЫТО  ").put(places[d.zone()]),lime,40);mark(0);}
  else if(g.expired){g.expired=false;message("РЕЗЕРВ ИСТЁК",coral);}
  else if(g.charged){g.charged=false;message("F  ТУРБО ГОТОВО",gold);}
  else if(g.discovered&&!toastTime){
   int i=0;while(!((g.discovered>>i)&1))i++;
   g.discovered^=1u<<i;message(Str("+2%  ").put(medals[i]),jade,25);mark(50);
  }
 }
 #include "Screens.h"
};
}
