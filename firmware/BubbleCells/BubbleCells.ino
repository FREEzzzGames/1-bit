#include <M5Cardputer.h>
#include <Preferences.h>
#include <math.h>

// BUBBLE CELLS — reference-inspired grid interaction for Cardputer ADV
// Native display orientation: 240x135, rotation 0.
// Tilt moves the selector. SPACE grabs/releases a cell.

static constexpr int W=240,H=135,COLS=15,ROWS=7,CELL=15;
static constexpr int GRID_X=7,GRID_Y=18,COUNT=COLS*ROWS;
static constexpr uint32_t CFG_MAGIC=0xBC202612;

M5Canvas cv(&M5Cardputer.Display);
Preferences prefs;

struct Theme { const char* name; uint32_t bg,grid,dim,accent; };
const Theme themes[]={
 {"MATRIX",0x010704,0x082415,0x03120A,0x00FF75},
 {"OCEAN",0x020914,0x0B2944,0x061625,0x38CFFF},
 {"VIOLET",0x080510,0x28143A,0x12091D,0xC58AFF},
 {"AMBER",0x0C0602,0x39200A,0x1B0E04,0xFFAA42},
 {"ROSE",0x10040A,0x391025,0x1D0812,0xFF5C9D},
 {"MONO",0x030303,0x303030,0x111111,0xE8F0E9}
};
const int THEME_N=sizeof(themes)/sizeof(themes[0]);
struct BubbleColor { const char* name; uint32_t rgb; };
const BubbleColor colors[]={
 {"GREEN",0x00FF75},{"CYAN",0x35C9FF},{"VIOLET",0xC58AFF},{"AMBER",0xFF9A42},
 {"PINK",0xFF5C9D},{"WHITE",0xE8F0E9},{"GOLD",0xFFD84A},{"RED",0xFF4A4A}
};
const int COLOR_N=sizeof(colors)/sizeof(colors[0]);
const char* styles[]={"NEON RING","SOLID","DOUBLE RING","HEX RING"};
const int STYLE_N=4;

struct Cell { bool filled; };
Cell cells[COUNT];
int themeId=0,colorId=0,styleId=0;
bool paused=false,inMenu=false,dragging=false,imuOk=false;
int selected=-1,cursorCell=COUNT/2;
float cursorX=(COLS-1)*0.5f,cursorY=(ROWS-1)*0.5f,cursorOffsetX=0,cursorOffsetY=0;
float accelZero[3]={0,0,1},gyroBias[3]={0,0,0},gravity[3]={0,0,1};
float tiltX=0,tiltY=0,angleX=0,angleY=0;
bool fusionReady=false;
uint32_t lastFrame=0,lastSave=0;

static uint16_t rgb565(uint32_t c){return ((c>>8)&0xF800)|((c>>5)&0x07E0)|((c>>3)&0x1F);}
static uint32_t scaleRGB(uint32_t c,float k){
 int r=((c>>16)&255)*k,g=((c>>8)&255)*k,b=(c&255)*k;
 return (constrain(r,0,255)<<16)|(constrain(g,0,255)<<8)|constrain(b,0,255);
}
static uint16_t color565(uint32_t c){return rgb565(c);}
const Theme& T(){return themes[themeId];}
int indexOf(int x,int y){return y*COLS+x;}
int cellX(int i){return i%COLS;}
int cellY(int i){return i/COLS;}
int px(int x){return GRID_X+x*CELL+CELL/2;}
int py(int y){return GRID_Y+y*CELL+CELL/2;}

void saveSettings(){
 prefs.putUChar("theme",themeId);prefs.putUChar("color",colorId);
 prefs.putUChar("style",styleId);
}
void resetField(){for(int i=0;i<COUNT;i++)cells[i].filled=true;dragging=false;selected=-1;}
void loadSettings(){
 themeId=prefs.getUChar("theme",0);colorId=prefs.getUChar("color",0);styleId=prefs.getUChar("style",0);
 if(themeId>=THEME_N)themeId=0;if(colorId>=COLOR_N)colorId=0;if(styleId>=STYLE_N)styleId=0;
}
void calibrate(){
 float sa[3]={0,0,0},sg[3]={0,0,0};int n=0;uint32_t t0=millis();
 while(millis()-t0<1100){
  M5Cardputer.update();float a[3],g[3];
  if(M5.Imu.getAccel(&a[0],&a[1],&a[2])){
   M5.Imu.getGyro(&g[0],&g[1],&g[2]);n++;
   for(int i=0;i<3;i++){sa[i]+=a[i];sg[i]+=g[i];}
  }
  delay(4);
 }
 if(n>10){
  for(int i=0;i<3;i++){accelZero[i]=sa[i]/n;gyroBias[i]=sg[i]/n;gravity[i]=accelZero[i];}
  fusionReady=true;angleX=angleY=tiltX=tiltY=0;
 }
}
void updateIMU(float dt){
 float a[3],g[3];if(!M5.Imu.getAccel(&a[0],&a[1],&a[2]))return;
 M5.Imu.getGyro(&g[0],&g[1],&g[2]);
 if(!fusionReady){for(int i=0;i<3;i++)gravity[i]=a[i];fusionReady=true;}
 // Complementary accelerometer/gyroscope fusion, same vector convention as TiltAll.
 float w0=(g[0]-gyroBias[0])*0.0174533f;
 float w1=(g[1]-gyroBias[1])*0.0174533f;
 float w2=(g[2]-gyroBias[2])*0.0174533f;
 float d0=-(w1*gravity[2]-w2*gravity[1]);
 float d1=-(w2*gravity[0]-w0*gravity[2]);
 float d2=-(w0*gravity[1]-w1*gravity[0]);
 float al=0.35f/(0.35f+dt);
 gravity[0]=al*(gravity[0]+d0*dt)+(1-al)*a[0];
 gravity[1]=al*(gravity[1]+d1*dt)+(1-al)*a[1];
 gravity[2]=al*(gravity[2]+d2*dt)+(1-al)*a[2];
 // Zero is the calibrated horizontal pose. ±25 degrees span the board.
 float ax=asinf(constrain(gravity[0]-accelZero[0],-1.f,1.f))*57.29578f;
 float ay=asinf(constrain(gravity[1]-accelZero[1],-1.f,1.f))*57.29578f;
 float k=dt/(0.09f+dt);angleX+=k*(ax-angleX);angleY+=k*(ay-angleY);
 tiltX=constrain(angleX/25.f,-1.f,1.f);
 tiltY=constrain(angleY/25.f,-1.f,1.f);
}
void updateCursor(){
 // Device tilt maps to a stable 2D grid cursor; keyboard nudges are available too.
 cursorX=(tiltX+1.f)*0.5f*(COLS-1)+cursorOffsetX;
 cursorY=(tiltY+1.f)*0.5f*(ROWS-1)+cursorOffsetY;
 cursorX=constrain(cursorX,0.f,(float)COLS-1);
 cursorY=constrain(cursorY,0.f,(float)ROWS-1);
 int tx=constrain((int)roundf(cursorX),0,COLS-1);
 int ty=constrain((int)roundf(cursorY),0,ROWS-1);
 cursorCell=indexOf(tx,ty);
}
void drawGlowRing(int x,int y,int r,uint32_t base){
 uint16_t c1=color565(scaleRGB(base,0.12f)),c2=color565(scaleRGB(base,0.28f));
 uint16_t c3=color565(scaleRGB(base,0.62f)),c4=color565(base);
 cv.drawCircle(x,y,r+3,c1);cv.drawCircle(x,y,r+2,c2);
 cv.drawCircle(x,y,r+1,c3);cv.drawCircle(x,y,r,c4);
}
void drawHex(int x,int y,int r,uint16_t c){
 int vx[6],vy[6];for(int i=0;i<6;i++){float a=i*1.04719755f-1.5707963f;vx[i]=x+cosf(a)*r;vy[i]=y+sinf(a)*r;}
 for(int i=0;i<6;i++)cv.drawLine(vx[i],vy[i],vx[(i+1)%6],vy[(i+1)%6],c);
}
void drawBubble(int x,int y,bool moving=false){
 uint32_t base=colors[colorId].rgb;int r=5;
 if(styleId==0){drawGlowRing(x,y,r,base);}
 else if(styleId==1){
  cv.fillCircle(x,y,r,color565(scaleRGB(base,0.24f)));
  cv.drawCircle(x,y,r,color565(base));cv.drawPixel(x-2,y-2,color565(0xFFFFFF));
 }else if(styleId==2){
  drawGlowRing(x,y,r,base);cv.drawCircle(x,y,2,color565(scaleRGB(base,0.65f)));
 }else{
  uint16_t c=color565(base);drawHex(x,y,6,color565(scaleRGB(base,0.15f)));drawHex(x,y,5,c);
 }
 if(moving){cv.drawCircle(x,y,8,color565(T().accent));cv.drawCircle(x,y,9,color565(scaleRGB(T().accent,0.35f)));}
}
void drawBackground(){
 cv.fillSprite(color565(T().bg));
 // Restrained Matrix-like code traces in the margins and behind the grid.
 for(int x=5;x<W;x+=31){
  int yy=(millis()/95+x*13)%H;
  cv.drawFastVLine(x,yy,7,color565(T().dim));
  cv.drawPixel(x,yy+9,color565(T().grid));
 }
 for(int y=GRID_Y-3;y<GRID_Y+ROWS*CELL+2;y+=CELL)cv.drawFastHLine(2,y,W-4,color565(T().dim));
}
void drawField(){
 int target=cursorCell;
 for(int y=0;y<ROWS;y++)for(int x=0;x<COLS;x++){
  int i=indexOf(x,y);if(!cells[i].filled)continue;
  if(dragging&&i==selected)continue;
  drawBubble(px(x),py(y),!dragging&&i==target);
 }
 if(dragging&&selected>=0){
  int tx=constrain((int)roundf(cursorX),0,COLS-1),ty=constrain((int)roundf(cursorY),0,ROWS-1);
  int x=px(tx),y=py(ty);drawBubble(x,y,true);
  cv.drawRect(x-7,y-7,15,15,color565(T().accent));
 }else{
  int x=px(cellX(target)),y=py(cellY(target));
  cv.drawCircle(x,y,8,color565(T().accent));cv.drawCircle(x,y,9,color565(scaleRGB(T().accent,0.3f)));
 }
}
int filledCount(){int n=0;for(int i=0;i<COUNT;i++)if(cells[i].filled)n++;return n;}
void drawHUD(){
 cv.fillRect(0,0,W,15,color565(T().bg));
 cv.setTextSize(1);cv.setTextColor(color565(T().accent),color565(T().bg));
 cv.setCursor(5,4);cv.print("FREEzzz / BUBBLE CELLS");
 cv.setTextColor(color565(colors[colorId].rgb),color565(T().bg));
 cv.setCursor(181,4);cv.printf("%s",colors[colorId].name);
 cv.drawFastHLine(4,15,W-8,color565(T().grid));
 cv.fillRect(0,124,W,11,color565(T().bg));
 cv.setTextColor(color565(T().accent),color565(T().bg));cv.setCursor(5,127);
 if(paused)cv.print("PAUSED  P RESUME");
 else if(dragging)cv.print("TILT TO MOVE  SPACE DROP");
 else cv.print("TILT SELECT  SPACE GRAB");
 cv.setTextColor(color565(T().grid),color565(T().bg));cv.setCursor(190,127);
 cv.printf("%02d/%02d",filledCount(),COUNT);
}
void drawMenu(){
 cv.fillSprite(color565(T().bg));cv.setTextSize(2);cv.setTextColor(color565(T().accent));
 cv.setCursor(34,8);cv.print("BUBBLE CELLS");
 cv.setTextSize(1);cv.setTextColor(color565(T().grid));
 cv.setCursor(28,37);cv.printf("BACKGROUND  B  %s",T().name);
 cv.setCursor(28,53);cv.printf("BUBBLE COLOR C  %s",colors[colorId].name);
 cv.setCursor(28,69);cv.printf("CELL STYLE   S  %s",styles[styleId]);
 cv.setCursor(28,85);cv.printf("IMU          %s",imuOk?"READY":"NOT FOUND");
 cv.setCursor(28,101);cv.print("Z CALIBRATE   R RESET FIELD");
 cv.drawFastHLine(20,116,200,color565(T().grid));
 cv.setCursor(17,123);cv.print("ENTER BACK   SPACE GRAB / DROP");
}
void cycleTheme(){themeId=(themeId+1)%THEME_N;saveSettings();}
void cycleColor(){colorId=(colorId+1)%COLOR_N;saveSettings();}
void cycleStyle(){styleId=(styleId+1)%STYLE_N;saveSettings();}
void dropCell(){
 if(selected<0)return;
 int tx=constrain((int)roundf(cursorX),0,COLS-1),ty=constrain((int)roundf(cursorY),0,ROWS-1);
 int dst=indexOf(tx,ty);
 if(dst!=selected){
  bool tmp=cells[dst].filled;cells[dst].filled=cells[selected].filled;cells[selected].filled=tmp;
 }
 dragging=false;selected=-1;
}
void toggleGrab(){
 if(!dragging){
  if(cursorCell>=0&&cursorCell<COUNT&&cells[cursorCell].filled){selected=cursorCell;dragging=true;}
 }else dropCell();
}
void handleKeys(){
 if(!M5Cardputer.Keyboard.isChange()||!M5Cardputer.Keyboard.isPressed())return;
 auto k=M5Cardputer.Keyboard.keysState();
 if(k.enter){inMenu=!inMenu;return;}
 for(char ch:k.word){
  if(ch==' '){toggleGrab();}
  else if(ch=='c'||ch=='C')cycleColor();
  else if(ch=='b'||ch=='B')cycleTheme();
  else if(ch=='s'||ch=='S')cycleStyle();
  else if(ch=='z'||ch=='Z')calibrate();
  else if(ch=='r'||ch=='R'){resetField();}
  else if(ch=='p'||ch=='P')paused=!paused;
  else if(ch=='a'||ch=='A')cursorOffsetX=max(-14.f,cursorOffsetX-0.5f);
  else if(ch=='d'||ch=='D')cursorOffsetX=min(14.f,cursorOffsetX+0.5f);
  else if(ch=='w'||ch=='W')cursorOffsetY=max(-6.f,cursorOffsetY-0.5f);
  else if(ch=='x'||ch=='X')cursorOffsetY=min(6.f,cursorOffsetY+0.5f);
 }
}
void setup(){
 auto cfg=M5.config();M5Cardputer.begin(cfg,true);
 M5Cardputer.Display.setRotation(0);M5Cardputer.Display.setBrightness(150);
 cv.setColorDepth(16);if(!cv.createSprite(W,H)){M5Cardputer.Display.fillScreen(TFT_RED);while(true)delay(1000);}
 cv.setFont(&fonts::Font0);prefs.begin("bubblegrid",false);loadSettings();resetField();
 imuOk=M5.Imu.isEnabled();if(imuOk){delay(250);calibrate();}
}
void loop(){
 M5Cardputer.update();handleKeys();
 uint32_t now=millis();float dt=(now-lastFrame)*0.001f;
 if(dt<0.001f)dt=0.001f;if(dt>0.05f)dt=0.05f;lastFrame=now;
 if(imuOk&&!paused&&!inMenu)updateIMU(dt);
 if(!paused&&!inMenu)updateCursor();
 if(inMenu)drawMenu();
 else{
  drawBackground();if(!paused)drawField();else{drawField();cv.drawRect(88,52,64,24,color565(T().accent));cv.setTextColor(color565(T().accent));cv.setCursor(103,60);cv.print("PAUSED");}
  drawHUD();
 }
 cv.pushSprite(0,0);delay(8);
}
