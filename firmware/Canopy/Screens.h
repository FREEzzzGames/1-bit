// Drawing members of App. Each view is composed for the physical panel, with no display scaling.
 void dust(bool bright=false){
  uint32_t v=19502;
  for(uint32_t i=0;i<19;++i){
   int a=nextRandom(v)%131+2;
   int t=(frame+nextRandom(v))%512;
   int b=120-int(((i%3+1)*t)%392)/4;
   int f=int((t+i*3)%48);if(f>24)f=48-f;
   a+=f/6-2;
   if(i%5==1&&f>21)sparkle(a,b,bright?lime:paper);
   else if(f>4)shade(a,b,1,1,i%3==0?paper:gold,f+5);
  }
  if(burst)for(int i=0;i<25;i++){
   int t=(48-burst+i)%30;
   int dx=int(nextRandom(v)%25)-12,dy=2+int(nextRandom(v)%14);
   int a=67+dx*t/3,b=80-dy*t/2+t*t/6;
   if(a>0&&a<134&&b>0&&b<134)rect(a,b,2,1+(i%2),i%3?lime:gold);
  }
 }
 int lx()const{return x+7;}
 int rx()const{return x+pw-8;}
 int cx()const{return x+pw/2;}
 int at(int a,int b)const{return y+(d.wide?a:b);}
 void panel(){
  rect(x,y,pw,ph,dark);
  if(d.wide)rect(x,0,1,135,edge);else rect(0,y,135,1,edge);
 }
 void nav(){
  int top=h-18;rect(x,top,pw,18,baseInk);
  for(int i=0;i<5;i++){
   int width=pw/5,x1=x+width*i;
   bool active=page==i;
   if(active)rect(x1,top,width,18,lime);
   text(x1+width/2-8,top+6,Str().num(i+1),active?dark:muted);
   icon(i,x1+width/2-1,top+4,active?dark:paper);
   if(i==3&&d.holdOrder&&d.stock>=d.reserved())rect(x1+width-4,top+1,3,3,gold);
  }
 }
 void rowPair(int yy,const char*left,const char*value,Ink color=paper){
#ifdef CANOPY_TEST
  if(size(left)+size(value)>pw-16){fprintf(stderr,"Panel overflow %d: %s + %s\n",pw,left,value);abort();}
#endif
  text(lx(),yy,left,muted);right(rx(),yy,value,color);
 }
 void action(int yy,const char*value,Ink col=lime){
  cut(x+5,yy,pw-10,15,col);center(cx(),yy+4,value,dark);
 }
 void startPage(){
  picture(d.zone());dust(true);photoFade(0,27,false);photoFade(53,82,true);
  text(7,7,"FREEZZZ",paper);right(128,7,"ADV / 01",lime);
  if(page==TITLE){
   shade(0,78,135,42,dark,8);logo(85);center(67,120,"CANNABIS TYCOON",paper);
  }else if(page==VICTORY){center(67,85,"МАГНАТ",gold,2);center(67,109,"СЕЗОН ЗАВЕРШЁН",paper);}
  else if(page==RESTART){center(67,84,"РЕСТАРТ?",gold,2);center(67,110,"КАССА И ФЕРМА С НУЛЯ",paper);}
  else {center(67,85,"ПАУЗА",paper,2);center(67,110,Str().time(d.seconds),lime);}
  panel();
  if(page==VICTORY||page==RESTART){
   bool win=page==VICTORY;
   center(cx(),at(10,7),win?"ОБОРОТ СЕЗОНА":"НОВЫЙ СЕЗОН",gold);
   center(cx(),at(31,23),win?Str().money(d.revenue).b:"+30%",lime,2);
   center(cx(),at(56,44),win?Str().time(d.seconds).b:"К ЦЕНЕ ТОВАРА",paper);
   center(cx(),at(75,60),win?"МОЖНО ИГРАТЬ":"DEL  ОТМЕНА",muted);
   if(win)center(cx(),at(85,70),"ДАЛЬШЕ",muted);
   action(at(108,85),win?"ENTER  ДАЛЬШЕ":"ENTER  СБРОС",win?lime:coral);return;
  }
  bool resume=loaded||page==PAUSED;
  if(resume){
   rowPair(at(9,7),"СЕЗОН",Str().num(d.season+1),lime);
   big(lx(),at(26,20),Str().money(d.balance),pw-14);
   rowPair(at(50,40),"ФЕРМА",places[d.zone()],gold);
  }else{
   text(lx(),at(9,7),"СВОЯ ФЕРМА",lime);
   text(lx(),at(27,21),"SPACE  СБОР");
   text(lx(),at(43,34),"ENTER  ПРОДАЖА");
   text(lx(),at(59,47),"A/D  ВКЛАДКИ",muted);
  }
  action(at(79,60),resume?"ENTER  ДАЛЬШЕ":"ENTER  НАЧАТЬ",frame%46<39?lime:jade);
  text(lx(),at(103,81),"R  ПОВОРОТ",paper);
  text(lx(),at(117,93),"H  ПОМОЩЬ",muted);
 }
 void home(){
  picture(d.zone());dust();photoFade(0,32,false);photoFade(79,56,true);
  chip(5,5,Str().num(d.zone()+1,2),lime);
  text(30,8,places[d.zone()],paper);
  if(d.holdOrder)chip(105,5,Str("#").num(d.holdOrder),d.stock>=d.reserved()?gold:water);
  else if(d.event!=NORMAL)chip(93,5,Str().num(d.eventLeft).put(" С"),d.event==SLUMP?coral:gold);
  if(d.event!=NORMAL) {
   cut(5,22,size(events[d.event])+8,13,dark);text(9,25,events[d.event],d.event==SLUMP?coral:gold);
  }
  for(const auto&p:fly)if(p.age){
   Str s("+");if(p.cash)s.money(p.val);else s.small(p.val);
   int a=bound(p.x,4+size(s)/2,130-size(s)/2);
   cut(a-size(s)/2-3,p.y-3,size(s)+6,13,dark);center(a,p.y,s,p.cash?gold:lime);
  }
  if(g.streak>=4){
   Str s("X");s.put(g.streak==20?"2":g.streak>=10?"1.5":"1");
   chip(5,78,s,g.streak>=20?gold:paper);bar(6,93,33,2,g.streak,20,lime);
  }
  if(d.stock==d.cap())chip(47,78,"СКЛАД ПОЛОН",coral);
  text(6,100,d.boost?"X3":"F",d.boost||d.energy>=1000?gold:paper);
  bar(21,102,55,4,d.boost?d.boost:d.energy,d.boost?12*HZ:1000,d.boost?gold:lime);
  if(d.boost)right(128,100,Str().num((d.boost+19)/20).put(" С"),gold);
  else if(d.energy==1000)right(128,100,"ТУРБО",gold);
  else if(d.holdOrder&&d.stock>=d.reserved())right(128,100,"4 СДАТЬ",gold);
  else if(!d.level[CREW]&&d.balance>=d.cost(CREW))right(128,100,"2 НАЙМ",lime);
  else right(128,100,"A/D МЕНЮ",paper);
  chip(5,115,"SPC",lime);text(34,118,"СБОР");chip(68,115,"ENT",gold);text(98,118,"СБЫТ");
  panel();
  if(d.wide){
   icon(11,lx()-1,6,gold);text(lx()+13,7,"КАССА",gold);
   big(lx(),21,Str().money(d.balance),pw-14);
   center(cx(),44,Str().small(d.stock).put(" / ").small(d.cap()),paper);
   bar(lx(),56,pw-14,4,d.stock,d.cap(),d.stock==d.cap()?coral:jade);
   rowPair(70,"ЦЕНА",Str().money(d.price()),d.market>=100?lime:coral);
   rowPair(86,"СБОР",Str("+").small(d.rate(CREW)).put("/С"),jade);
   rowPair(102,"СБЫТ",d.canAuto()?Str("-").small(d.rate(AGENT)).put("/С").b:modes[d.mode],gold);
  }else{
   text(lx(),y+7,"КАССА",gold);right(rx(),y+7,"ЦЕНА",muted);
   big(lx(),y+19,Str().money(d.balance),80);right(rx(),y+24,Str().money(d.price()),d.market>=100?lime:coral);
   rowPair(y+42,"СКЛАД",Str().small(d.stock).ch('/').small(d.cap()));
   bar(lx(),y+54,pw-14,4,d.stock,d.cap(),d.stock==d.cap()?coral:jade);
   icon(5,7,y+67,jade);text(21,y+68,Str("+").small(d.rate(CREW)).put("/С"),jade);
   icon(6,71,y+67,gold);right(rx(),y+68,d.canAuto()?Str("-").small(d.rate(AGENT)).put("/С").b:modes[d.mode],gold);
  }
 }
 void heading(const char*label,const char*trailing="E/Z"){
  text(6,7,label,lime);right(128,7,trailing,muted);rect(6,19,123,1,edge);
 }
 Str metric(const Data &t){
  Str s;
  if(row==CREW||row==AGENT)s.small(t.rate(row,false)).put("/С");
  if(row==HANDS)s.ch('+').small(t.hands());
  if(row==STORE)s.small(t.cap());
  if(row==LABEL)s.ch('+').num(t.level[LABEL]*15).ch('%');
  if(row==SITE)s.ch('X').num(t.scale());
  return s;
 }
 void shop(){
  rect(0,0,135,135,baseInk);heading("РАЗВИТИЕ","E/Z");
  for(int i=0;i<ITEMS;i++){
   int yy=23+i*18;bool sel=i==row,locked=int(d.level[i])>=d.levelCap(i);
   if(sel)cut(3,yy,129,17,lime);
   Ink c=sel?dark:locked?muted:paper;
   icon(5+i,8,yy+4,sel?dark:locked?muted:jade);text(24,yy+5,items[i],c);
   if(i==SITE)right(119,yy+5,Str().num(d.zone()+1).put("/6"),c);
   else right(119,yy+5,Str().num(d.level[i],2),c);
   if(!locked&&d.balance>=d.cost(i))rect(124,yy+7,4,4,sel?dark:gold);
  }
  panel();
  bool maxed=int(d.level[row])>=d.levelCap(row);
  U price=d.cost(row);bool can=!maxed&&d.balance>=price;
  rowPair(at(8,6),"ЕСТЬ",Str().money(d.balance),gold);
  if(maxed){
   center(cx(),at(33,24),"ЛИМИТ",paper,2);
   center(cx(),at(59,45),d.zone()==5?"МАКСИМУМ":"НУЖЕН ПЕРЕЕЗД",muted);
   if(d.zone()<5)center(cx(),at(81,63),places[d.zone()+1],lime);
  }else{
   Data next=d;next.level[row]++;
   if(row==SITE){
    int side=d.wide?36:27;picture(next.zone(),lx(),at(25,19),side);
    text(lx()+side+4,at(29,22),places[next.zone()],lime);
    text(lx()+side+4,at(44,37),metric(next),paper);
   }else{
    rowPair(at(29,21),"СЕЙЧАС",metric(d));rowPair(at(44,34),"БУДЕТ",metric(next),lime);
   }
   big(lx(),at(68,49),Str().money(price),pw-12,can?lime:paper);
   bar(lx(),at(88,65),pw-14,2,d.balance,price,gold);
   action(at(96,69),can?"ENTER КУПИТЬ":"МАЛО ДЕНЕГ",can?lime:muted);
  }
 }
 void graph(){
  rect(0,0,135,135,baseInk);heading("БИРЖА",Str().num(6-d.seconds%6).put(" С"));
  auto tone=d.market>=100?lime:coral;
  big(6,26,Str().money(d.price()),91,paper);
  right(128,31,Str().num(d.market).ch('%'),tone);
  for(int yy=48;yy<100;yy+=13)rect(7,yy,121,1,edge);
  for(int xx=7;xx<=127;xx+=20)rect(xx,48,1,52,edge);
  for(int i=1;i<HISTORY;i++){
   int a=i*5+5,p=100-(int(d.history[i-1])-60)*52/115,q=100-(int(d.history[i])-60)*52/115;
   Ink col=p<=q?coral:lime;if(p==q)col=paper;
   for(int j=0;j<5;j++){
    int yy=p+(q-p)*j/5;
    rect(a+j,yy,1,101-yy,mix(baseInk,col,6));
   }
   line(a,p,a+5,q,col);line(a,p-1,a+5,q-1,col);
   if(i==HISTORY-1)cut(a+3,q-2,5,5,tone);
  }
  for(int i=7;i<=126;i+=5)dot(i,82,muted);
  center(67,108,events[d.event],d.event==SLUMP?coral:gold);
  if(d.event)bar(8,123,119,3,d.eventLeft,24,gold);else center(67,121,"БАЗА 100%",muted);
  panel();rowPair(at(8,6),"E/Z ЛОТ",Str().num(100>>lot).ch('%'),lime);
  rowPair(at(28,21),"ШТУК",Str().small(amount()));
  big(lx(),at(44,34),Str().money(U(amount())*d.price()),pw-14,gold);
  action(at(68,53),"ENTER ПРОДАТЬ",amount()?gold:muted);
  rowPair(at(96,74),"Q СБЫТ",modes[d.mode],water);
 }
 void orders(){
  rect(0,0,135,135,baseInk);
  auto &a=d.offers[order];bool mine=int(d.holdOrder)==order+1,done=d.stock>=a.units;
  picture(a.who,14,0,106,true);
  for(int i=0;i<13;i++){
   shade(14+i,0,1,106,baseInk,(12-i)*32/12);shade(119-i,0,1,106,baseInk,(12-i)*32/12);
  }
  photoFade(0,24,false);photoFade(72,34,true);
  text(5,6,"ЗАКАЗ",paper);chip(94,3,Str().num(order+1).put("/3"),mine?gold:lime);
  center(67,86,clients[a.who],paper,2);
  text(6,111,"E/Z",muted);right(128,111,Str().time(a.seconds),a.seconds<=15?coral:paper);
  if(mine)center(61,111,"РЕЗЕРВ",gold);
  else if(done)center(61,111,"ГОТОВ",lime);
  for(int i=0;i<3;i++)rect(6+42*i,125,39,3,i==order?lime:int(d.holdOrder)==i+1?gold:edge);
  panel();
  center(cx(),at(9,6),Str().small(d.stock).ch('/').small(a.units),paper);
  bar(lx(),at(23,18),pw-14,4,d.stock,a.units,done?lime:water);
  rowPair(at(36,28),"ЦЕНА",Str().money(a.cents),jade);
  if(d.wide)text(lx(),at(56,0),"ВЫПЛАТА",muted);
  big(lx(),at(69,43),Str().money(a.payout()),pw-14,gold);
  action(at(94,65),done?"ENTER  СДАТЬ":mine?"ENTER  СНЯТЬ":"ENTER РЕЗЕРВ",done?lime:mine?gold:water);
 }
 void season(){
  picture(5,0,0,135,false,20);photoFade(0,38,false);photoFade(40,95,true);
  text(6,7,Str("СЕЗОН ").num(d.season+1),paper);right(128,7,"E/Z",lime);
  if(stat<2){
   text(7,56,stat?"ВСЕГО ЗА ИГРУ":"ОБОРОТ",paper);
   big(7,70,Str().money(stat?d.lifetime:d.revenue),120,gold);
   if(!stat){
    bar(7,92,121,4,d.revenue,GOAL,lime);
    text(7,104,"ЦЕЛЬ  $3B + РИВЬЕРА",paper);text(7,119,Str("ЛОКАЦИИ  ").num(d.zone()+1).put("/6"),lime);
   }else{
    text(7,94,"ЛУЧШИЙ СЕЗОН",paper);
    text(7,110,d.record?Str().time(d.record).b:"--:--",lime);
   }
  }else{
   int i=stat-2;bool done=d.medals&(1u<<i);
   icon(4,47,25,done?gold:muted,4);
   center(67,76,medals[i],paper);
   center(67,95,targets[i],lime);
   center(67,115,done?"+2% К ЦЕНЕ":"НЕ ПОЛУЧЕНО",done?gold:muted);
  }
  panel();
  if(stat==1){
   rowPair(at(10,6),"ВРЕМЯ",Str().time(lesser<uint32_t>(d.seconds,3599999u)));
   rowPair(at(31,22),"СБОР",Str().small(d.crops),lime);
   rowPair(at(51,37),"СБЫТ",Str().small(d.shipped),gold);
   rowPair(at(71,52),"КЛИКИ",Str().small(d.taps),paper);
   rowPair(at(93,68),"ТУРБО",Str().small(d.boosts),water);
  }else{
   rowPair(at(10,6),"ЗНАЧКИ",Str().num(d.count()).put("/12"),gold);
   rowPair(at(29,20),"ЗАКАЗЫ",Str().small(d.delivered),lime);
   rowPair(at(48,34),"К ЦЕНЕ",Str("+").num(d.premium()).ch('%'),jade);
   center(cx(),at(71,51),Str("E/Z  ").num(stat+1).put("/14"),muted);
   action(at(94,68),d.cleared?"ENTER  СЕЗОН":"ENTER  ПЕРЕЕЗД",d.cleared?gold:lime);
  }
 }
 void help(){
  rect(0,0,135,135,baseInk);heading(hints[guide],Str().num(guide+1).put("/6"));
  for(int i=0;i<7;i++)text(5,28+15*i,notes[guide][i],i<2?paper:muted);
  panel();text(lx(),at(10,7),"A/D  ЛИСТАТЬ",lime);
  text(lx(),at(27,21),"H  ЗАКРЫТЬ",paper);
  text(lx(),at(52,41),"R  ПОВОРОТ",water);text(lx(),at(69,55),"V  СОХРАНИТЬ",water);
  text(lx(),at(86,69),"P  ПАУЗА",water);
  text(lx(),at(105,86),"АВТОЗАПИСЬ 30 С",muted);
 }
 void draw(){
  w=d.wide?240:135;h=d.wide?135:240;
  x=d.wide?135:0;y=d.wide?0:135;pw=w-x;ph=h-y;
  switch(page){
   case FARM:home();break;
   case SHOP:shop();break;
   case MARKET:graph();break;
   case ORDERS:orders();break;
   case STATS:season();break;
   case HELP:help();break;
   default:startPage();break;
  }
  if(page<=STATS)nav();
  if(toastTime){
   int width=size(toast)+10;
   cut(67-width/2,36,width,17,dark);center(67,41,toast,toastInk);
   rect(67-width/2+4,51,width-8,1,toastInk);
  }
  if(saveLed||saveStatus<0){
   rect(w-5,d.wide?4:139,3,3,saveStatus<0?coral:jade);
  }
 }
