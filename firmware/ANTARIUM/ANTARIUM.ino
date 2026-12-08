#include <M5Cardputer.h>
#include <Preferences.h>
#include <math.h>
#include <stdint.h>

static constexpr int SW=240, SH=135, ANT_COUNT=24;
static constexpr uint16_t C_BLACK=0x0000, C_WHITE=0xFFFF, C_RED=0xF800, DARK=0x2104, SOIL=0x4208, SOIL2=0x630C, GREY=0x8410, FOOD=0xFEC0, GREEN=0x07E0;
M5Canvas fb(&M5Cardputer.Display);
Preferences saveData;

enum Screen : uint8_t { COLONY, UPGRADES, STATISTICS };
struct Ant { float x,y,tx,ty,speed; uint8_t state,phase; };
struct Room { int16_t x,y,w,h; uint8_t type; };
static Ant ants[ANT_COUNT];
static Room rooms[]={{8,72,48,29,0},{67,49,44,25,1},{126,70,42,27,2},{176,43,48,27,3},{86,94,40,18,0}};
static constexpr int ROOM_COUNT=sizeof(rooms)/sizeof(rooms[0]);

static uint64_t food=35, lifetimeFood=35;
static uint32_t population=6, workers=5, soldiers=0, scouts=0, eggs=1, level=1;
static uint32_t storage=100, area=1, defense=0, clicks=0, upgradesBought=0;
static uint32_t workerLevel=0,speedLevel=0,storageLevel=0,queenLevel=0,scoutLevel=0;
static float foodRate=0.0f;
static Screen screen=COLONY;
static int shopSelection=0;
static uint32_t lastTick=0,lastDraw=0,lastSave=0,lastEvent=0;
static bool dirty=true,wasEnter=false,wasSpace=false,wasUp=false,wasDown=false,wasU=false,wasI=false,wasBack=false;
static uint8_t eventType=0;
static uint32_t eventUntil=0;
static char eventText[24]="";
static uint32_t rngState=0xA17A21u;

static uint32_t rnd(){rngState^=rngState<<13;rngState^=rngState>>17;rngState^=rngState<<5;return rngState;}
static bool edge(bool now,bool &old){bool hit=now&&!old;old=now;return hit;}
static uint32_t clamp32(uint64_t v){return v>0xFFFFFFFFu?0xFFFFFFFFu:(uint32_t)v;}
static void centerText(const char*s,int x,int y,uint16_t c){fb.setTextColor(c,C_BLACK);int w=(int)strlen(s)*6;fb.setCursor(x-w/2,y);fb.print(s);}
static void rightText(const char*s,int x,int y,uint16_t c){fb.setTextColor(c,C_BLACK);int w=(int)strlen(s)*6;fb.setCursor(x-w,y);fb.print(s);}
static void fmt(uint64_t v,char*out){if(v>=1000000ULL)snprintf(out,16,"%.1fM",v/1000000.0);else if(v>=10000ULL)snprintf(out,16,"%.1fK",v/1000.0);else snprintf(out,16,"%llu",(unsigned long long)v);}
static void saveGame(){
  saveData.putULong64("food",food);saveData.putULong64("life",lifetimeFood);
  saveData.putUInt("pop",population);saveData.putUInt("work",workers);saveData.putUInt("sold",soldiers);saveData.putUInt("scout",scouts);
  saveData.putUInt("eggs",eggs);saveData.putUInt("level",level);saveData.putUInt("store",storage);saveData.putUInt("area",area);
  saveData.putUInt("def",defense);saveData.putUInt("clicks",clicks);saveData.putUInt("wlv",workerLevel);saveData.putUInt("slv",speedLevel);
  saveData.putUInt("tlv",storageLevel);saveData.putUInt("qlv",queenLevel);saveData.putUInt("rlv",scoutLevel);
  saveData.putUInt("upg",upgradesBought);saveData.putUInt("last",millis());lastSave=millis();
}
static void loadGame(){
  saveData.begin("antarium",false);
  food=saveData.getULong64("food",35);lifetimeFood=saveData.getULong64("life",35);
  population=saveData.getUInt("pop",6);workers=saveData.getUInt("work",5);soldiers=saveData.getUInt("sold",0);scouts=saveData.getUInt("scout",0);
  eggs=saveData.getUInt("eggs",1);level=saveData.getUInt("level",1);storage=saveData.getUInt("store",100);area=saveData.getUInt("area",1);
  defense=saveData.getUInt("def",0);clicks=saveData.getUInt("clicks",0);workerLevel=saveData.getUInt("wlv",0);speedLevel=saveData.getUInt("slv",0);
  storageLevel=saveData.getUInt("tlv",0);queenLevel=saveData.getUInt("qlv",0);scoutLevel=saveData.getUInt("rlv",0);upgradesBought=saveData.getUInt("upg",0);
  if(population<1||population>1000000){population=6;workers=5;food=35;}
  if(storage<100)storage=100;if(food>storage)food=storage;
}
static void initAnts(){
  for(int i=0;i<ANT_COUNT;i++){ants[i].x=110+(int)(rnd()%24)-12;ants[i].y=82+(int)(rnd()%15)-7;ants[i].tx=ants[i].x;ants[i].ty=ants[i].y;ants[i].speed=14+(rnd()%18);ants[i].state=i%4;ants[i].phase=rnd()%8;}
}
static uint32_t costFor(int id){
  switch(id){case 0:return 25+workerLevel*workerLevel*18;case 1:return 40+speedLevel*speedLevel*30;case 2:return 55+storageLevel*storageLevel*45;case 3:return 90+queenLevel*queenLevel*80;default:return 70+scoutLevel*scoutLevel*55;}
}
static const char* upgradeName(int id){static const char*n[]={"MORE WORKERS","FASTER WORKERS","BIGGER STORAGE","QUEEN NURSERY","SCOUT TEAM"};return n[id%5];}
static const char* upgradeDesc(int id){static const char*d[]={"+3 WORKERS","CARRY +25%","CAPACITY +100","EGGS +1 / CYCLE","+1 SCOUT"};return d[id%5];}
static void buyUpgrade(){
  uint32_t cost=costFor(shopSelection);if(food<cost)return;food-=cost;upgradesBought++;
  switch(shopSelection){
    case 0:workerLevel++;workers+=3;population+=3;break;
    case 1:speedLevel++;break;
    case 2:storageLevel++;storage+=100;break;
    case 3:queenLevel++;eggs++;break;
    case 4:scoutLevel++;scouts++;population++;break;
  }
  level=1+upgradesBought/3;saveGame();dirty=true;
}
static void addFood(uint32_t amount){uint64_t next=food+amount;if(next>storage)next=storage;uint64_t gained=next-food;food=next;lifetimeFood+=gained;}
static void triggerEvent(){
  uint32_t r=rnd()%100;
  if(r<42){eventType=1;addFood(18+area*7);strcpy(eventText,"FOOD DISCOVERY!");}
  else if(r<72){eventType=2;eggs++;strcpy(eventText,"FRESH EGGS!");}
  else if(r<90){eventType=3;defense++;strcpy(eventText,"COLONY STRONGER!");}
  else {eventType=4;addFood(60+area*15);strcpy(eventText,"GOLDEN SEED!");}
  eventUntil=millis()+2600;dirty=true;
}
static void simulate(uint32_t dt){
  float seconds=dt/1000.0f;
  float rate=(workers*(0.12f+speedLevel*0.055f)+scouts*0.22f)*(1.0f+workerLevel*0.12f);
  foodRate=rate;
  uint32_t produced=(uint32_t)(rate*seconds*10.0f);if(produced)addFood(produced);
  static float eggTimer=0;eggTimer+=seconds;
  float interval=18.0f/(1.0f+queenLevel*0.35f);
  if(eggTimer>=interval){eggTimer-=interval;if(food>=4&&population<storage*2){food-=4;eggs++;}}
  static float hatchTimer=0;hatchTimer+=seconds;
  if(hatchTimer>=12.0f){hatchTimer-=12.0f;if(eggs>0&&food>=8){eggs--;food-=8;population++;workers++;}}
  if(population>1 && food==0){static float hunger=0;hunger+=seconds;if(hunger>90){hunger=0;if(workers>1){workers--;population--;}}}
  if(area<6&&population>=(uint32_t)(12*area+8)&&food>=50*area){food-=50*area;area++;level++;strcpy(eventText,"NEW CHAMBER!");eventType=5;eventUntil=millis()+3000;}
  if(millis()-lastEvent>45000+(rnd()%30000)){lastEvent=millis();triggerEvent();}
  if(millis()-lastSave>15000)saveGame();
}
static void chooseTarget(Ant&a){
  uint32_t r=rnd()%100;
  if(r<20){a.tx=204+(int)(rnd()%24)-12;a.ty=28+(int)(rnd()%8);}
  else {const Room &rm=rooms[rnd()%ROOM_COUNT];a.tx=rm.x+5+rnd()%(rm.w-10);a.ty=rm.y+5+rnd()%(rm.h-10);}
  a.state=(r<20)?1:0;
}
static void updateAnts(float dt){
  for(int i=0;i<ANT_COUNT;i++){
    Ant&a=ants[i];if(fabsf(a.x-a.tx)+fabsf(a.y-a.ty)<2.0f)chooseTarget(a);
    float dx=a.tx-a.x,dy=a.ty-a.y,d=sqrtf(dx*dx+dy*dy);if(d>0.1f){float step=a.speed*(1.0f+speedLevel*.16f)*dt;if(step>d)step=d;a.x+=dx/d*step;a.y+=dy/d*step;}
    if(a.x<3)a.x=3;if(a.x>235)a.x=235;if(a.y<26)a.y=26;if(a.y>108)a.y=108;
  }
}
static void drawAnt(int x,int y,int frame){
  fb.drawPixel(x,y,C_WHITE);fb.drawPixel(x+1,y,C_WHITE);fb.drawPixel(x+3,y,C_WHITE);
  fb.drawPixel(x-1,y-1,C_WHITE);fb.drawPixel(x+1,y-1,C_WHITE);fb.drawPixel(x+3,y-1,C_WHITE);
  if(frame&1){fb.drawPixel(x,y+1,C_WHITE);fb.drawPixel(x+2,y+1,C_WHITE);fb.drawPixel(x+4,y+1,C_WHITE);}
  fb.drawPixel(x-1,y-2,C_RED);
}
static void drawRoom(const Room&r){
  fb.fillRoundRect(r.x,r.y,r.w,r.h,4,SOIL);fb.drawRoundRect(r.x,r.y,r.w,r.h,4,GREY);
  if(r.type==1){for(int i=0;i<4;i++){int x=r.x+9+i*8;fb.drawCircle(x,r.y+13,3,C_WHITE);}}
  else if(r.type==2){for(int i=0;i<4;i++)fb.fillCircle(r.x+9+i*8,r.y+16,2,FOOD);}
  else if(r.type==3){fb.drawCircle(r.x+r.w/2,r.y+13,7,C_RED);fb.drawCircle(r.x+r.w/2,r.y+13,3,C_WHITE);fb.drawFastHLine(r.x+7,r.y+21,r.w-14,GREY);}
  else {fb.drawFastHLine(r.x+8,r.y+13,r.w-16,GREY);}
}
static void drawColony(){
  fb.fillScreen(C_BLACK);
  fb.setTextSize(1);fb.setTextColor(C_WHITE,C_BLACK);fb.setCursor(5,3);fb.print("ANTARIUM");
  fb.setTextColor(C_RED,C_BLACK);fb.setCursor(177,3);fb.printf("LV.%lu",(unsigned long)level);
  fb.drawFastHLine(4,14,232,GREY);
  char f[16];fmt(food,f);fb.setTextColor(FOOD,C_BLACK);fb.setCursor(6,18);fb.printf("F:%s",f);
  fb.setTextColor(C_WHITE,C_BLACK);fb.setCursor(91,18);fb.printf("ANTS:%lu",(unsigned long)population);
  fb.setTextColor(GREY,C_BLACK);fb.setCursor(183,18);fb.printf("EGG:%lu",(unsigned long)eggs);
  fb.drawFastHLine(0,27,240,SOIL2);
  // Surface and grass line
  fb.drawFastHLine(0,30,240,GREY);for(int x=4;x<240;x+=13){fb.drawLine(x,30,x-2,26,GREY);fb.drawLine(x,30,x+2,27,GREY);}
  // Main entrance and connected nest tunnels
  fb.fillRect(108,29,24,17,C_BLACK);fb.drawRoundRect(105,27,30,23,5,C_WHITE);fb.drawFastHLine(117,43,7,C_RED);
  fb.drawLine(120,49,120,56,GREY);fb.drawLine(120,56,30,56,GREY);fb.drawLine(30,56,30,70,GREY);
  fb.drawLine(120,56,88,56,GREY);fb.drawLine(88,56,88,49,GREY);fb.drawLine(120,56,147,56,GREY);fb.drawLine(147,56,147,70,GREY);
  fb.drawLine(120,56,200,56,GREY);fb.drawLine(200,56,200,43,GREY);
  for(int i=0;i<ROOM_COUNT;i++)if(i<area+1)drawRoom(rooms[i]);
  // Queen in the nursery
  fb.fillCircle(147,82,5,C_RED);fb.fillCircle(147,82,2,C_WHITE);fb.drawLine(143,77,139,73,C_RED);fb.drawLine(151,77,155,73,C_RED);
  // Eggs and food piles
  for(int i=0;i<eggs&&i<7;i++)fb.fillEllipse(188+(i%4)*7,58+(i/4)*6,3,2,C_WHITE);
  for(int i=0;i<4&&food>0;i++)fb.fillCircle(25+i*7,89-(i%2)*4,2,FOOD);
  // Animated visible workers
  for(int i=0;i<ANT_COUNT;i++)drawAnt((int)ants[i].x,(int)ants[i].y,(int)(ants[i].phase+(millis()/180)));
  // Surface food crumb
  fb.fillCircle(218,29,3,FOOD);
  if(eventUntil>millis()){fb.fillRoundRect(55,60,130,17,3,C_BLACK);fb.drawRoundRect(55,60,130,17,3,C_RED);centerText(eventText,120,65,C_RED);}
  fb.drawFastHLine(0,112,240,GREY);
  fb.fillRoundRect(4,116,100,16,3,C_RED);centerText("TAP! + FOOD",54,120,C_WHITE);
  fb.drawRoundRect(111,116,60,16,3,GREY);centerText("UPGRADE",141,120,C_WHITE);
  fb.drawRoundRect(178,116,58,16,3,GREY);centerText("STATS",207,120,C_WHITE);
  fb.pushSprite(0,0);
}
static void drawUpgrades(){
  fb.fillScreen(C_BLACK);fb.setTextSize(1);fb.setTextColor(C_RED,C_BLACK);fb.setCursor(8,5);fb.print("COLONY UPGRADES");
  fb.drawFastHLine(5,16,230,GREY);
  for(int i=0;i<5;i++){
    int y=22+i*21;bool sel=i==shopSelection;fb.drawRoundRect(5,y,230,19,3,sel?C_RED:GREY);
    fb.setTextColor(sel?C_WHITE:GREY,C_BLACK);fb.setCursor(10,y+3);fb.print(upgradeName(i));
    fb.setTextColor(GREY,C_BLACK);fb.setCursor(10,y+11);fb.print(upgradeDesc(i));
    char c[16];fmt(costFor(i),c);rightText(c,229,y+6,FOOD);
  }
  fb.setTextColor(C_WHITE,C_BLACK);fb.setCursor(8,130);fb.print("W/S SELECT  ENTER BUY  U BACK");fb.pushSprite(0,0);
}
static void drawStats(){
  fb.fillScreen(C_BLACK);fb.setTextSize(1);fb.setTextColor(C_RED,C_BLACK);fb.setCursor(8,5);fb.print("COLONY STATISTICS");
  fb.drawFastHLine(5,16,230,GREY);
  fb.setTextColor(C_WHITE,C_BLACK);fb.setCursor(10,25);fb.printf("TOTAL ANTS: %lu",(unsigned long)population);
  fb.setCursor(10,41);fb.printf("WORKERS: %lu",(unsigned long)workers);
  fb.setCursor(10,57);fb.printf("SOLDIERS: %lu",(unsigned long)soldiers);
  fb.setCursor(10,73);fb.printf("FOOD STORED: %llu",(unsigned long long)food);
  fb.setCursor(10,89);fb.printf("LIFETIME FOOD: %llu",(unsigned long long)lifetimeFood);
  fb.setCursor(10,105);fb.printf("NEST AREA: %lu / 6",(unsigned long)area);
  fb.setTextColor(GREY,C_BLACK);fb.setCursor(8,130);fb.print("I / ENTER: BACK");fb.pushSprite(0,0);
}
static void render(){if(screen==COLONY)drawColony();else if(screen==UPGRADES)drawUpgrades();else drawStats();dirty=false;}
void setup(){
  auto cfg=M5.config();M5Cardputer.begin(cfg,true);M5Cardputer.Display.setRotation(0);M5Cardputer.Display.setBrightness(110);
  fb.setColorDepth(16);fb.createSprite(SW,SH);fb.setTextSize(1);
  loadGame();rngState^=esp_random();initAnts();lastTick=millis();lastDraw=lastTick;lastEvent=lastTick;
  render();
}
void loop(){
  M5Cardputer.update();uint32_t now=millis();auto k=M5Cardputer.Keyboard.keysState();
  bool enter=edge(k.enter,wasEnter),space=edge(k.space,wasSpace);
  bool up=edge(M5Cardputer.Keyboard.isKeyPressed('w'),wasUp);
  bool down=edge(M5Cardputer.Keyboard.isKeyPressed('s'),wasDown);
  bool u=edge(M5Cardputer.Keyboard.isKeyPressed('u'),wasU);
  bool i=edge(M5Cardputer.Keyboard.isKeyPressed('i'),wasI);
  bool back=edge(M5Cardputer.Keyboard.isKeyPressed('b'),wasBack);
  if(screen==COLONY){
    if(space||enter){clicks++;addFood(1+workerLevel/2);if(clicks%25==0)triggerEvent();dirty=true;}
    if(u) {screen=UPGRADES;dirty=true;}
    if(i) {screen=STATISTICS;dirty=true;}
  }else if(screen==UPGRADES){
    if(up){shopSelection=(shopSelection+4)%5;dirty=true;}
    if(down){shopSelection=(shopSelection+1)%5;dirty=true;}
    if(enter||space)buyUpgrade();
    if(u||back){screen=COLONY;dirty=true;}
  }else{
    if(i||enter||space||back){screen=COLONY;dirty=true;}
  }
  uint32_t dt=now-lastTick;if(dt>250)dt=250;lastTick=now;
  simulate(dt);updateAnts(dt/1000.0f);
  if(dirty||now-lastDraw>=80){render();lastDraw=now;}
}
