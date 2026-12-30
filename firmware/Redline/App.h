#pragma once
#include <stddef.h>
#include "Cluster.h"
namespace rl {
struct App:Cluster {
 void bar(const char*s,const char*rightSide){
  box(0,0,W,H,bg);box(0,0,W,18,plate);
  text(5,5,s,accent);right(130,5,rightSide,fg);span(4,17,127,lowlight);
 }
 void controls(const char*a,const char*b){
  span(5,211,125,quiet);mid(216,a,dim);mid(229,b,accent);
 }
 void garage(){
  const auto&c=cars[pick];
  if(!o.s[TONE])accent=o.s[THEME]==1?tint(c.accent,0x06102a,117):c.accent;
  char k[48];snprintf(k,sizeof k,"%02d / %02d",pick+1,countCars);
  bar(o.fav[pick]?"ИЗБРАННОЕ":"ГАРАЖ",k);
  mid(25,c.brand,accent,1,2);
  if(length(c.name)<=11)mid(39,c.name,fg,2,1);else mid(42,c.name,fg,1,2);
  label(-1,62,dim,"%s  %d.%d L  %s  %dG",motifs[c.motor],c.dl/10,c.dl%10,axis(c),c.gears);
  box(4,77,127,56,plate);
  for(int j=0;j<5;j++)line(8,81+j*12,126,81+j*12,quiet,2);
  for(int j=0;j<7;j++)line(8+j*19,81,8+j*19,129,quiet,2);
  Drive chart;chart.index=pick;
  int p1=0,t1=0;
  for(int x=0;x<=118;x++){
   float rpm=c.idle()+(c.limit-c.idle())*x/118.f;
   float t=chart.curve(rpm),p=t*rpm/7023.5f;
   int t2=128-nearint(43*t/c.nm),p2=128-nearint(43*p/c.ps);
   if(x){line(x+7,t1,x+8,t2,dim);line(x+7,p1,x+8,p2,accent);line(x+7,p1-1,x+8,p2-1,accent);}
   t1=t2;p1=p2;
  }
  label(5,139,accent,"%d PS",c.ps);label(-2,139,dim,"%d NM",c.nm);
  label(5,155,dim,"0-100 KM/H");label(-2,155,fg,"%d.%02d S",c.cs100/100,c.cs100%100);
  label(5,169,dim,"МАКС");label(-2,169,fg,"%d KM/H",c.vmax);
  label(5,183,dim,"ПАНЕЛЬ");label(-2,183,accent,"#%02d",c.id+1);
  label(5,197,dim,"ЛИЧНЫЙ 100");int best=o.best[pick];
  if(best)label(-2,197,fg,"%d.%02d S",best/100,best%100);else right(130,197,"--.-- S",dim);
  controls("A/D АВТО  E/Z МАРКА","F +   J >   ENTER OK");
 }
 void options(){
  char k[30];snprintf(k,sizeof k,"%02d / %02d",opt+1,int(COUNT));
  bar(opt<VOICE?"ПАНЕЛЬ":opt<BOX?"АКУСТИКА":"ДИНАМИКА",k);
  int first=clip(opt-5,0,COUNT-11);
  for(int i=first;i<first+11;i++){
   bool selected=opt==i;
   int y=26+16*(i-first);
   char buf[40];value(i,buf,sizeof buf);
   if(selected){box(2,y-4,131,15,accent);}
   else if(i==BOX||i==VOICE)span(5,y-5,125,quiet);
   text(5,y,labels[i],selected?bg:dim);right(130,y,buf,selected?bg:fg);
  }
  controls("E/Z ПУНКТ  A/D ВЫБОР","TAB РАЗДЕЛ   ENTER OK");
 }
 void guidePage(){
  static const char* help[][12]={
   {"E   ГАЗ","X   ПОЛГАЗА","Z   ТОРМОЗ","C   РУЧНИК","H   ГУДОК","M   АВТО / РУЧНАЯ","A/D ПЕРЕДАЧА -/+","N   НЕЙТРАЛЬ","R   ЗАДНИЙ ХОД","D   ВПЕРЕД","SPACE МОТОР","0   НОВЫЙ СТАРТ"},
   {"G   ГАРАЖ","A/D АВТО  E/Z МАРКА","F   В ИЗБРАННОЕ","J   ПО ИЗБРАННОМУ","1-9 ПРЫЖОК В СПИСКЕ","O   НАСТРОЙКИ","E/Z ПУНКТ A/D ВЫБОР","TAB ПЕРЕЙТИ К БЛОКУ","0   СБРОС ПУНКТА","T   ЗАМЕРЫ","DEL НАЗАД","K   СПРАВКА"},
   {"B   ПАНЕЛЬ","P   ЦВЕТ","I   ДАННЫЕ","1-5 СТРАНИЦЫ ДАННЫХ","V   ЗВУК МОТОРА","U   БЕЗ ЗВУКА","-/= ГРОМКОСТЬ","Q/W ПОВОРОТНИКИ","Y   АВАРИЙКА","L   БЛИЖНИЙ СВЕТ","ЗЕЛЕНЫЙ  ГАЗ","КРАСНЫЙ  ТОРМОЗ"}
  };
  char k[10];snprintf(k,sizeof k,"%d / 3",1+guide%3);
  bar("КЛАВИШИ",k);
  for(int i=0;i<12;i++){
   if(!(i%2))box(3,22+i*15,129,15,plate);
   text(7,26+i*15,help[guide][i],i%2?fg:accent);
  }
  controls("A/D  СТРАНИЦА","ENTER  НАЗАД");
 }
 void watch(int y,const char*name,int time,bool live=false){
  text(5,y,name,dim);
  if(time>0)label(-2,y,live?accent:fg,"%d.%02d S",time/100,time%100);else right(130,y,"--.-- S",lowlight);
 }
 void stats(){
  const auto&l=d.lap;bar("ЗАМЕРЫ",roads[o.s[ROAD]]);
  mid(25,d.spec().name,accent);
  int t=l.zero?l.zero:l.ticks;
  number(67,41,(t/100)%10000,27,fg,2,1);
  label(-1,75,dim,"+ 0.%02d S    0-100",t%100);
  span(5,90,125,quiet);
  watch(98,"0-100 KM/H",t,!l.zero);watch(111,"ЛУЧШИЙ 100",o.best[o.car]);
  watch(124,"100-200",l.two);
  watch(137,"402 M",l.quarter?l.quarter:l.ticks,!l.quarter);watch(150,"ЛУЧШИЙ 402",o.quarter[o.car]);
  label(5,163,dim,"ФИНИШ 402");label(-2,163,fg,"%d KM/H",l.trap);
  label(5,176,dim,"100-0 KM/H");label(-2,176,fg,"%d.%d M",l.braked/10,l.braked%10);
  label(5,189,dim,"МАКС");label(-2,189,fg,"%d KM/H",o.top[o.car]);
  label(-1,202,accent,"%d KM/H    %d RPM",nearint(d.speed),rev);
  controls("E ГАЗ  Z ТОРМОЗ","0 СТАРТ   T ПАНЕЛЬ");
 }
 void draw(){
  prepare();
  switch(page){
   case GARAGE:garage();break;
   case GUIDE:guidePage();break;
   case OPTIONS:if(toast&&opt<INFO)cluster();else options();break;
   case STATS:stats();break;
   default:cluster();break;
  }
 }
};
// A/B records allow a previous session to survive an interrupted flash write.
struct Record {
 uint32_t version=0x524c0101,serial=0;
 Options options;
 uint32_t stamp=0;
 uint32_t checksum()const{
  uint32_t x=2166136261UL;auto p=reinterpret_cast<const uint8_t*>(this);
  for(size_t j=0;j<offsetof(Record,stamp);j++)x=(x^p[j])*16777619UL;
  return x;
 }
 bool ok()const{return version==0x524c0101&&serial&&options.valid()&&checksum()==stamp;}
};
template<class Media> struct Saves {
 Media& disk;uint32_t serial=0;
 bool load(Options&o){
  Record r{};
  for(int i=0;i<2;++i)if(disk.read(i,r)&&r.ok()&&r.serial>serial){
   o=r.options;serial=r.serial;
  }
  return serial!=0;
 }
 bool commit(const Options&o){
  Record r{};r.options=o;r.serial=serial+1;r.stamp=r.checksum();
  const int slot=r.serial%2;
  if(!disk.write(slot,r))return false;
  uint32_t old=r.stamp;
  if(!disk.read(slot,r)||!r.ok()||r.stamp!=old||r.serial!=serial+1)return false;
  serial=r.serial;return true;
 }
};
}
