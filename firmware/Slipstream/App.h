#pragma once
#include "Model.h"
namespace air {
struct Game : Sim, Model {
 void title(int y,const char* s,const char* r){
  bar(0,y,240,15,ink);bar(0,y,3,15,amber);text(8,y+4,s,snow);rightText(235,y+4,r,blue);
 }
 void footer(const char*s){
  bar(0,122,240,13,mid);midText(120,125,s,snow);
 }
 void medal(int x,int y,int n){
  for(int j=0;j<3;j++){
   int u=x+8*j;C c=j<n?gold:hex(0x41586e);
   bar(u,y,1,7,c);bar(u-1,y+1,3,5,c);bar(u-2,y+2,5,3,c);
  }
 }
 void hangar(){
  landscape(*this,true);
  shade(0,15,240,76,ink,6);
  model(*this,true);
  bar(0,0,240,16,ink);band(-4,0,28,16,amber);band(25,0,3,16,gold);
  for(int j=0;j<3;j++)line(1+j*6,11,8+j*6,4,ink);
  text(34,5,"SLIPSTREAM",snow,1,3);text(103,5,"//",amber);
  const char* skyName[]={"ДЕНЬ","ЗАКАТ","НОЧЬ"};
  text(122,5,"Q",blue);text(131,5,skyName[log.light],snow);
  text(168,5,"E",blue);text(177,5,"ВЕТЕР",grey);num(210,5,log.wind,snow);
  text(228,5,"H",gold);
  const Plane& a=plane();
  shade(0,16,96,72,ink,29);bar(0,16,2,72,amber);
  text(7,21,"A/D",blue);text(31,21,a.tag,grey);
  text(7,33,a.name,snow);
  num(7,46,a.cruise,gold,2);text(47,45,"КМ/Ч",snow);
  text(47,54,log.plane==5?"МАКС":"КРЕЙС",grey);
  if(log.plane==4){
   text(7,66,"ПРЕДЕЛ",grey);text(53,66,"+/-10G",snow);
  }else{
   text(7,66,"РАЗБЕГ",grey);num(79,66,a.run,snow,1,2);text(85,66,"М",grey);
  }
  text(7,77,log.plane==5?"ПОСАДКА":"СРЫВ",grey);num(79,77,log.plane==5?165:a.stall,snow,1,2);
  if(!log.mission){
   int w=width(airports[log.base].name);
   bar(217-w,76,w+21,11,ink);text(221-w,78,"N",blue);rightText(235,78,airports[log.base].name,snow);
  }else if(log.best[log.mission]){
   bar(154,76,84,11,ink);medal(159,78,log.stars[log.mission]);ti(186,78,log.best[log.mission],gold);
  }
  bar(0,88,240,34,ink);bar(0,88,240,1,blue);
  text(6,94,"W/S",blue);num(32,94,log.mission,gold,1,0,2);
  text(51,94,job().name,snow);
  for(int i=0;i<tasks;i++)bar(172+5*i,95,3,5,i==int(log.mission)?gold:log.stars[i]?blue:mid);
  text(6,108,job().hint,grey);
  bar(0,121,240,14,mid);band(-5,121,79,14,amber);text(6,125,"ENTER СТАРТ",ink);
  text(82,125,"H ПОМОЩЬ",snow);text(140,125,"V",blue);num(149,125,log.volume,snow);
  if(saveError)text(164,125,"ОШИБКА NVS",red);
  else{medal(177,125,3);num(202,125,log.medals(),gold);text(215,125,"/36",grey);}
 }
 void gauge(int x,int y,float t,C color){
  oval(x,y,13,13,hex(0x607583));oval(x,y,12,12,ink);
  for(int i=0;i<11;i++){
   float a=rad*(-132+i*26.4f);
   pixel(int(x+10.5f*sn(a)),int(y-10.5f*cs(a)),i<9?snow:red);
  }
  float a=rad*(unit(t)*264-132);line(x,y,int(x+9*sn(a)),int(y-9*cs(a)),color);bar(x-1,y-1,3,3,snow);
 }
 void pit(){
  for(int j=0;j<26;j++){
   int u=mag(j-15)*3;
   bar(0,109+j,240,1,ink);bar(42+u,109+j,156-2*u,1,mid);
  }
  for(int s=-1;s<=1;s+=2){
   for(int i=0;i<5;i++){
    line(120+s*(84+i),100,120+s*(110+i),13,i==4?grey:ink);
    line(120+s*(80+i),102,120+s*(120+i),110,ink);
   }
  }
  bar(41,104,158,9,ink);bar(53,101,134,3,mid);bar(65,100,110,1,grey);
  bar(80,104,80,30,ink);
  gauge(18,119,f.speed/(plane().vmax()*1.23f),gold);
  gauge(54,118,f.throttle,blue);
  gauge(186,118,.5f+f.climb/45,blue);
  gauge(222,119,(int(f.p.z)%1000)/1000.f,gold);
  num(86,107,int(100*f.throttle),snow);text(105,107,"%",blue);
  text(121,107,"MSL",grey);num(157,117,int(f.p.z),gold,1,2);
  text(84,117,"G",grey);num(93,117,int(ab(f.load)*10+.5f)/10,snow);
  text(105,117,".",snow);num(111,117,int(ab(f.load)*10+.5f)%10,snow);
  bar(84,129,72,2,mid);bar(84,129,int(72*f.throttle),2,blue);
  // Pitch ladder relative to the earth horizon.
  for(int j=-4;j<=4;j++){
   V dir=nose(f.yaw)*cs(j*rad*10)+Z*sn(j*rad*10);
   V d=cam.to(dir);if(d.y<.5f)continue;
   Point p=project(d*500);
   if(p.y<25||p.y>95)continue;
   for(int s=-1;s<=1;s+=2){
    int len=j==0?31:16;
    float x=cam.right.x*cs(f.yaw)-cam.right.y*sn(f.yaw),y=cam.up.y*sn(f.yaw)-cam.up.x*cs(f.yaw);
    line(int(p.x+8*s*x),int(p.y+8*s*y),int(p.x+len*s*x),int(p.y+len*s*y),j==0?snow:blue);
   }
  }
 }
 void guidance(){
  V diff0=delta(target(),f.p);V dir=cam.to(diff0);
  float away=flat(diff0).len();
  bool marker=objective();
  bool seek=marker||job().kind==FREE||job().kind==LAND||job().kind==DELIVER;
  if(seek){
  float adj=angle(bearing(diff0)-f.yaw);
  int ax=120+int(limit(adj*56,-67.f,67.f));
  bar(ax-2,12,5,2,gold);bar(ax-1,14,3,1,gold);pixel(ax,15,gold);
  if(dir.y>0){
   float px=120+dir.x*focal/big(dir.y,.1f),py=65-dir.z*focal/big(dir.y,.1f);
   int cx=int(limit(px,12.f,227.f)),cy=int(limit(py,25.f,log.cam?91.f:110.f));
   if(px<12||px>227||py<25||py>110){
    stroke(cx-3,cy-3,px<12?"<":px>227?">":py<25?"+":"-",gold);
   }else if(!marker||job().kind==SURVEY||away>2100){
    for(int s=-1;s<=1;s+=2){
     line(cx+s*5,cy,cx,cy-5,ink);line(cx+s*5,cy,cx,cy+5,ink);
     line(cx+s*4,cy,cx,cy-4,gold);line(cx+s*4,cy,cx,cy+4,gold);
    }
    if(!marker&&away>2200&&cy<92){
     const char* name=airports[f.nav].name;
     int x=cx<140?cx+17:cx-17-width(name);
     if(cy<40||x>42)stroke(x,cy-3,name,snow);
    }
   }
  }else{
   banner(20,adj<0?"< ЦЕЛЬ СЗАДИ":"ЦЕЛЬ СЗАДИ >",gold);
  }
  }
  if(log.cam)return;
  shade(0,119,240,16,ink,28);
  text(4,124,"ТЯГА",grey);bar(32,125,32,5,mid);bar(32,125,int(32*f.throttle),5,f.brake?red:blue);
  num(68,124,int(f.throttle*100+.5f),snow);
  if(marker){
   if(job().kind==SURVEY)text(92,124,"O",gold);
   num(104,124,f.gate+1,blue);text(111,124,"/",grey);num(119,124,job().n,snow);
   int dh=int(diff0.z);
   text(130,124,dh>=0?"+":"-",gold);num(137,124,mag(dh),gold);
  }else if(log.mission)ti(91,124,f.frames*TICK,gold);
  else{ text(96,124,"XP",blue);num(112,124,f.score,snow);}
  if(seek){text(168,124,"M",blue);num(219,124,int(away),snow,1,2);text(224,124,"М",grey);}
  else{text(164,124,"XP",blue);num(231,124,f.score,snow,1,2);}
 }
 void hud(){
  if(f.simple)return;
  bool cockpit=log.cam;
  if(cockpit)pit();
  bar(0,0,W,12,ink);
  for(int i=-3;i<=3;i++){int x=120+9*i;bar(x,8-(mag(i)%3==0?2:0),1,3,grey);}
  bar(102,0,37,12,mid);num(120,2,deg(f.yaw),snow,1,1,3);
  text(5,2,job().kind==FREE?"FREE":"ЗАДАНИЕ",blue);
  if(!log.mission)text(33,2,plane().tag,grey);
  text(195,2,f.glide?"ЗАХОД":f.ground?"ПОЛОСА":f.acro?"АКРО":"АССИСТ",f.acro?gold:blue);
  guidance();
  int v=int(f.speed*3.6f+.5f),alt=big(0,int(f.agl+.5f));
  for(int side=-1;side<=1;side+=2){
   int x=side<0?2:203;
   shade(x,45,35,34,ink,28);
   midText(x+17,48,side<0?"КМ/Ч":"AGL М",grey);
   if(side<0)num(x+17,59,v,f.stall?red:blue,2,1);
   else num(x+17,alt>=1000?61:59,alt,f.agl<35?gold:snow,alt>=1000?1:2,1);
   for(int i=-4;i<=4;i++)bar(side<0?38:198,62+i*5,mag(i)%2?2:4,1,ink);
  }
  bar(201,82,37,11,ink);text(204,84,f.climb<0?"-":"+",blue);num(233,84,int(ab(f.climb)+.5f),snow,1,2);
  if(f.chain){bar(3,82,27,11,ink);text(10,84,"X",gold);num(18,84,f.chain,snow);}
  if(f.brake){bar(3,95,39,11,ink);text(5,97,"ТОРМОЗ",red);}
  Point v0=project(cam.to(f.heading())*500);
  int cy=cockpit?65:limit(int(v0.y),39,67);
  for(int i=-1;i<=1;i+=2){
   bar(119+(i>0?4:-11),cy-1,9,3,ink);bar(120+(i>0?4:-11),cy,8,1,snow);
  }
  bar(119,cy-1,3,3,ink);pixel(120,cy,gold);
  if(f.notice>0&&!(f.ground&&f.touch>=0))banner(cockpit?88:106,f.msg,gold);
  const char* status=nullptr;
  if(f.stall)status="СРЫВ / I ТЯГА";
  else if(f.ground&&f.touch>=0)status="ПРОБЕЛ ТОРМОЗ";
  else if(f.ground)status=f.speed>=plane().vs()*1.18f?"W НАБОР":"I ГАЗ / W ВЗЛЁТ";
  else if(f.agl<26&&f.climb< -5)status="ЗЕМЛЯ / W ВВЕРХ";
  else if(job().kind==SURVEY&&objective()&&delta(f.p,target()).len()<job().markers[f.gate].r)status="O СНИМОК";
  else if(f.frames<180&&log.mission&&f.frames>3&&!f.acro&&!f.glide)status=job().hint;
  else if(f.frames<142&&!log.mission)status="H ПОМОЩЬ / C КАБИНА / M КАРТА";
  else if(job().kind==SHOW&&f.frames>180){
   bar(79,18,82,11,ink);text(83,20,"ТРЮКИ",snow);num(132,20,bits(f.mask),gold);text(140,20,"/3",grey);
  }
  if(status)banner(18,status,f.stall?red:snow);
  if(f.acro&&!objective()&&job().kind!=FREE&&(ab(f.spin)+ab(f.arc)>.05f)){
   bar(88,31,64,3,ink);bar(89,32,int(62*big(ab(f.spin),ab(f.arc))/tau),1,gold);
  }
 }
 void chart(){
  bar(0,0,W,H,ink);title(0,"АРХИПЕЛАГ / 23 КМ","M НАЗАД");
  const int x0=7,y0=20;
  pal=&skies[0];
  for(int y=0;y<96;y++)for(int x=0;x<96;x++){
   int h=elev(x,y);
   C c=terrain(h,limit((elev(x-1,y)-h)/11,-13,15),hash2(x,y));
   if((x%16==0||y%16==0)&&!h)c=tint(c,snow,4);
   pixel(x+x0,y0+95-y,c);
  }
  auto mp=[](V v){return V{7+wrap(v.x)/cell,115-wrap(v.y)/cell,0};};
  V ship=mp(f.p),next=mp(target());
  V d=delta(target(),f.p);
  for(int i=0;i<64;i+=2){
   V p=mp(f.p+d*(i/64.f));pixel(int(p.x),int(p.y),snow);
  }
  if(job().markers)for(int j=0;j<job().n;j++){
   V point=mp(job().markers[j].pos());bar(int(point.x)-1,int(point.y)-1,3,3,j<f.gate?mid:gold);
  }
  for(int i=0;i<hubs;i++){
   V p=mp(airports[i].origin());
   bar(int(p.x)-2,int(p.y)-4,5,9,ink);num(int(p.x)-2,int(p.y)-3,i+1,i==f.nav&&!objective()?gold:snow);
   int y=23+i*11;
   num(114,y,i+1,blue);text(125,y,airports[i].name,i==f.nav&&!objective()?gold:snow);
   if(log.visited&(1u<<i))text(176,y,"+",blue);
   num(224,y,int(flat(delta(airports[i].origin(),f.p)).len()),grey,1,2);text(228,y,"М",grey);
  }
  frame(int(next.x)-4,int(next.y)-5,9,11,gold);
  V a=f.heading();
  int x=int(ship.x),y=int(ship.y);oval(x,y,3,3,ink);oval(x,y,2,2,amber);
  line(x,y,x+int(a.x*7),y-int(a.y*7),snow);
  text(114,93,"MSL",grey);num(141,93,int(f.p.z),snow);
  text(179,93,"КУРС",grey);num(211,93,deg(bearing(d)),gold,1,0,3);
  if(objective()){text(114,107,"ЦЕЛЬ MSL",blue);num(170,107,int(target().z),gold);}
  else{ text(114,107,"ПОСАДКИ",blue);num(170,107,log.landings,gold); }
  footer(log.mission?"СЕВЕР СВЕРХУ / ПОЛЁТ НА ПАУЗЕ":"A/D ВЫБОР ВПП / ENTER В ПОЛЁТ");
 }
 void help(){
  static constexpr const char* sections[]={"АНГАР","УПРАВЛЕНИЕ","ПИЛОТАЖ","ПОСАДКА","БОРТОВОЙ ЖУРНАЛ"};
  static constexpr const char* rows[][8]={
   {"A/D    САМОЛЁТ","W/S    ВЫБОР ЗАДАНИЯ","ENTER  СТАРТ В ВОЗДУХЕ В СВОБОДНОМ","ПРОБЕЛ СТАРТ НА ВПП В СВОБОДНОМ","N      ВЫБОР АЭРОДРОМА В СВОБОДНОМ","Q / E  ОСВЕЩЕНИЕ / ВЕТЕР 0-2","V      ЗВУК 0-4 / P ПАУЗА В ПОЛЁТЕ","РЕКОРДЫ СОХРАНЯЮТСЯ АВТОМАТИЧЕСКИ"},
   {"W/S    НОС ВВЕРХ / ВНИЗ","A/D    КРЕН ВЛЕВО / ВПРАВО","Q/E    РУЛЬ НАПРАВЛЕНИЯ","I/K    ТЯГА + / -    ПРОБЕЛ ТОРМОЗ","X      ВЫРАВНИВАНИЕ И ВЫХОД ИЗ АКРО","C / B  КАБИНА / СКРЫТЬ ПРИБОРЫ","M / N  КАРТА / СЛЕДУЮЩАЯ ВПП","AGL НАД ЗЕМЛЁЙ / MSL НАД МОРЕМ"},
   {"F АКРО ДЛЯ PITTS / EXTRA / L-39C","I ПОЛНЫЙ ГАЗ / T ВКЛЮЧИТЬ ДЫМ","БОЧКА      ДЕРЖИ A ИЛИ D НА 360","ПЕТЛЯ      ДЕРЖИ W НА 360","НА СПИНЕ   КРЕН 180 НА 2 СЕК","НА НОЖЕ    КРЕН 90 НА 2 СЕК","БРЕЮЩИЙ    НИЖЕ 35 М НА 3 СЕК","СОЕДИНЯЙ ЗА 7 СЕК ДЛЯ КОМБО X5"},
   {"СВЕРЬ КУРС НА КАРТЕ КЛАВИШЕЙ M","ПОЛОСЫ ИДУТ С СЕВЕРА НА ЮГ","ЗАЙДИ ПО ОСИ НИЖЕ 130 М НА КМ","G ПОМОЩЬ НА ФИНАЛЕ 0.65-3.6 КМ","W S A D ИЛИ X ОТКЛЮЧАЮТ ПОМОЩЬ","СНИЖЕНИЕ МЕНЬШЕ 5 М/С К КАСАНИЮ","ПОСЛЕ КАСАНИЯ ДЕРЖИ ПРОБЕЛ","ВЗЛЁТ  I ДО РАЗГОНА И ДЕРЖИ W"}
  };
  bar(0,0,W,H,ink);title(0,sections[book],"H ЗАКРЫТЬ");
  if(book==4){
   text(8,22,"РЕКОРД XP",grey);num(114,22,log.top,gold,1,2);
   text(129,22,"ПОСАДКИ",grey);num(231,22,log.landings,snow,1,2);
   text(8,38,"ФИГУРЫ",blue);text(129,38,"АЭРОДРОМЫ",blue);
   for(int i=0;i<6;i++){
    int y=53+i*11;
    if(i<5){
     bool v=log.tricks&(1u<<i);
     text(8,y,v?"+":"-",v?gold:grey);text(20,y,moves[i],v?snow:grey);
    }
    bool v=log.visited&(1u<<i);
    text(129,y,v?"+":"-",v?gold:grey);text(141,y,airports[i].name,v?snow:grey);
   }
  }else for(int i=0;i<8;i++){if(i%2==0)bar(2,18+i*13,236,12,mid);text(6,21+i*13,rows[book][i],i==0?gold:snow);}
  footer("A/D СТРАНИЦА");num(182,125,book+1,blue);text(189,125,"/5",snow);
 }
 void card(){
  bool pause=page==PAUSED;
  shade(0,0,240,135,ink,23);
  bar(18,14,204,107,ink);bar(18,14,204,2,pause?blue:f.win?gold:red);
  midText(120,23,pause?"ПАУЗА":f.win?"ВЫПОЛНЕНО":"АВАРИЯ",pause?blue:f.win?gold:red,2,4);
  midText(120,44,pause?job().name:f.reason,snow);
  if(pause){
   midText(120,60,"ENTER ПРОДОЛЖИТЬ",blue);
   midText(120,75,"R СНАЧАЛА / Z АНГАР",snow);
   midText(120,90,"H СПРАВКА / V ГРОМКОСТЬ",grey);
   num(120,105,log.volume,gold,1,1);
  }else{
   text(31,60,"ВРЕМЯ",grey);ti(66,60,f.ms,snow);text(132,60,"XP",blue);num(155,60,f.score,snow);
   if(f.win){medal(39,77,f.stars);text(79,77,"ЛУЧШЕЕ",grey);ti(128,77,log.best[log.mission],gold);}
   else{ text(31,77,"ПУТЬ М",grey);num(75,77,int(f.dist),snow);text(132,77,"ТРЮКИ",grey);num(170,77,bits(f.mask),gold); }
   midText(120,94,"ENTER ПОВТОР / Z АНГАР",blue);
   midText(120,108,f.win?"N СЛЕДУЮЩЕЕ ЗАДАНИЕ":"H СПРАВКА",grey);
  }
 }
 void draw(){
  if(page==HOME){hangar();return;}
  if(page==BOOK){help();return;}
  if(page==MAP){chart();return;}
  landscape(*this,false);
  if(!log.cam)model(*this,false);
  if(page==AIR)hud();else card();
 }
};
}
