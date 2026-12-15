#include <M5Cardputer.h>
#include <Preferences.h>
#include <math.h>
static constexpr int SW=240, SH=135, MAX_BUBBLES=22;
M5Canvas frame(&M5Cardputer.Display); Preferences prefs;
struct Palette{const char* name;uint32_t bg,grid,bubble,accent;};
const Palette palettes[]={
 {"MATRIX",0x020805,0x0B2815,0x00FF75,0x9DFFC1},{"OCEAN",0x020B18,0x0B2B49,0x35C9FF,0xB6F1FF},
 {"VIOLET",0x0B0615,0x2B1744,0xC58AFF,0xF0D8FF},{"EMBER",0x100603,0x3B1A0B,0xFF9A42,0xFFE0A8},
 {"ROSE",0x10040B,0x3A1025,0xFF5C9D,0xFFD0E4},{"MONO",0x050505,0x303030,0xE8F0E9,0xFFFFFF}};
const int PC=sizeof(palettes)/sizeof(palettes[0]);
const char* shapes[]={"ROUND","HEX","SQUARE","RING","DIAMOND"};
struct Bubble{float x,y,vx,vy,r;}; Bubble balls[MAX_BUBBLES];
int count=15,palette=0,shape=0,bubbleColor=0;bool paused=false,menu=false,imuReady=false;
const uint32_t bubbleColors[]={0x00FF75,0x35C9FF,0xC58AFF,0xFF9A42,0xFF5C9D,0xE8F0E9,0xFFD84A,0xFF4A4A};
const char* bubbleColorNames[]={"GREEN","CYAN","VIOLET","AMBER","PINK","WHITE","GOLD","RED"};
const int BC=sizeof(bubbleColors)/sizeof(bubbleColors[0]);
float tiltX=0,tiltY=0,zeroX=0,zeroY=0,gyroBias[3]={0,0,0},gravity[3]={0,0,1};bool fusionInit=false;uint32_t lastFrame=0;
uint16_t C(uint32_t c){return ((c>>8)&0xF800)|((c>>5)&0x07E0)|((c>>3)&0x1F);}
const Palette& P(){return palettes[palette];}
void save(){prefs.putUChar("palette",palette);prefs.putUChar("shape",shape);prefs.putUChar("count",count);prefs.putUChar("bcolor",bubbleColor);}
void spawn(int i){Bubble& b=balls[i];b.r=random(5,11);b.x=random((int)b.r+3,SW-(int)b.r-3);b.y=random(30,SH-(int)b.r-3);b.vx=random(-25,26)*.1f;b.vy=random(-20,21)*.1f;}
void reset(){for(int i=0;i<count;i++)spawn(i);}
void calibrate(){float x=0,y=0,z=0,gx=0,gy=0,gz=0;int n=0;for(int i=0;i<45;i++){M5Cardputer.update();float a,b,c,rx,ry,rz;if(M5.Imu.getAccel(&a,&b,&c)){M5.Imu.getGyro(&rx,&ry,&rz);x+=a;y+=b;z+=c;gx+=rx;gy+=ry;gz+=rz;n++;}delay(8);}if(n){zeroX=x/n;zeroY=y/n;gyroBias[0]=gx/n;gyroBias[1]=gy/n;gyroBias[2]=gz/n;gravity[0]=zeroX;gravity[1]=zeroY;gravity[2]=z/n;fusionInit=true;tiltX=tiltY=0;}}
void readTilt(float dt){float a[3],g[3];if(!M5.Imu.getAccel(&a[0],&a[1],&a[2]))return;M5.Imu.getGyro(&g[0],&g[1],&g[2]);if(!fusionInit){for(int i=0;i<3;i++)gravity[i]=a[i];fusionInit=true;}\n float w0=(g[0]-gyroBias[0])*0.0174533f,w1=(g[1]-gyroBias[1])*0.0174533f,w2=(g[2]-gyroBias[2])*0.0174533f;\n float d0=-(w1*gravity[2]-w2*gravity[1]),d1=-(w2*gravity[0]-w0*gravity[2]),d2=-(w0*gravity[1]-w1*gravity[0]);\n float blend=0.35f/(0.35f+dt);for(int i=0;i<3;i++)gravity[i]=blend*(gravity[i]+(i==0?d0:(i==1?d1:d2))*dt)+(1.f-blend)*a[i];\n float tx=constrain((gravity[0]-zeroX)*1.25f,-1.f,1.f),ty=constrain((gravity[1]-zeroY)*1.25f,-1.f,1.f);float k=1.f-expf(-dt*7.f);tiltX+=(tx-tiltX)*k;tiltY+=(ty-tiltY)*k;}
void update(float dt){
 float gx=tiltX*260.f,gy=tiltY*260.f;
 for(int i=0;i<count;i++){Bubble& b=balls[i];b.vx+=gx*dt;b.vy+=gy*dt;float d=powf(.985f,dt*60.f);b.vx*=d;b.vy*=d;b.x+=b.vx*dt;b.y+=b.vy*dt;
 if(b.x<b.r+2){b.x=b.r+2;b.vx=fabsf(b.vx)*.72f;}if(b.x>SW-b.r-2){b.x=SW-b.r-2;b.vx=-fabsf(b.vx)*.72f;}
 if(b.y<27+b.r){b.y=27+b.r;b.vy=fabsf(b.vy)*.72f;}if(b.y>SH-b.r-2){b.y=SH-b.r-2;b.vy=-fabsf(b.vy)*.72f;}}
 for(int i=0;i<count;i++)for(int j=i+1;j<count;j++){Bubble&a=balls[i];Bubble&b=balls[j];float dx=b.x-a.x,dy=b.y-a.y,d2=dx*dx+dy*dy,m=a.r+b.r;if(d2<m*m&&d2>.01f){float d=sqrtf(d2),nx=dx/d,ny=dy/d,o=(m-d)*.5f;a.x-=nx*o;a.y-=ny*o;b.x+=nx*o;b.y+=ny*o;float rel=(b.vx-a.vx)*nx+(b.vy-a.vy)*ny;if(rel<0){float q=rel*.78f;a.vx+=q*nx;a.vy+=q*ny;b.vx-=q*nx;b.vy-=q*ny;}}}
}
void drawBubble(const Bubble&b){
 int x=b.x,y=b.y,r=b.r;uint16_t bc=C(bubbleColors[bubbleColor]),hi=C(P().accent),white=C(0xFFFFFF);
 switch(shape){
 case 0:frame.fillCircle(x,y,r,bc);frame.drawCircle(x-2,y-2,max(1,r/3),hi);frame.drawArc(x,y,r-2,r-2,205,285,white);break;
 case 1:for(int q=0;q<6;q++){float a=q*1.04719755f-1.5707963f,b=(q+1)*1.04719755f-1.5707963f;int x1=x+cosf(a)*r,y1=y+sinf(a)*r,x2=x+cosf(b)*r,y2=y+sinf(b)*r;frame.fillTriangle(x,y,x1,y1,x2,y2,bc);frame.drawLine(x1,y1,x2,y2,hi);}break;
 case 2:frame.fillRoundRect(x-r,y-r,2*r,2*r,2,bc);frame.drawRoundRect(x-r,y-r,2*r,2*r,2,hi);break;
 case 3:frame.drawCircle(x,y,r,bc);frame.drawCircle(x,y,max(2,r-3),hi);frame.drawPixel(x-r/3,y-r/3,white);break;
 default:frame.fillTriangle(x,y,x,y-r,x+r,y,bc);frame.fillTriangle(x,y,x+r,y,x,y+r,bc);frame.fillTriangle(x,y,x,y+r,x-r,y,bc);frame.fillTriangle(x,y,x-r,y,x,y-r,bc);frame.drawLine(x,y-r,x+r,y,hi);frame.drawLine(x+r,y,x,y+r,hi);frame.drawLine(x,y+r,x-r,y,hi);frame.drawLine(x-r,y,x,y-r,hi);break;
 }
}
void background(){frame.fillScreen(C(P().bg));int ox=tiltX*5,oy=tiltY*5;for(int x=-12;x<SW+12;x+=20)frame.drawFastVLine(x+ox,24,SH-24,C(P().grid));for(int y=24;y<SH;y+=20)frame.drawFastHLine(0,y+oy,SW,C(P().grid));}
void hud(){frame.fillRect(0,0,SW,22,C(P().bg));frame.drawFastHLine(0,22,SW,C(P().bubble));frame.setTextSize(1);frame.setTextColor(C(P().accent),C(P().bg));frame.setCursor(5,7);frame.print("BUBBLE CELLS");frame.setTextColor(C(P().bubble),C(P().bg));frame.setCursor(150,7);frame.printf("%s %02d",P().name,count);if(paused){frame.fillRect(82,54,76,25,C(P().bg));frame.drawRect(82,54,76,25,C(P().accent));frame.setCursor(99,63);frame.print("PAUSED");}}
void drawMenu(){frame.fillScreen(C(P().bg));frame.setTextColor(C(P().bubble),C(P().bg));frame.setTextSize(2);frame.setCursor(42,12);frame.print("BUBBLE CELLS");frame.setTextSize(1);frame.setTextColor(C(P().accent),C(P().bg));frame.setCursor(27,43);frame.printf("BUBBLES : %02d",count);frame.setCursor(27,58);frame.printf("SHAPE : %s",shapes[shape]);frame.setCursor(27,73);frame.printf("BACKGROUND: %s",P().name);frame.setCursor(27,88);frame.printf("BUBBLE COLOR: %s",bubbleColorNames[bubbleColor]);frame.setCursor(27,103);frame.printf("IMU : %s",imuReady?"READY":"NOT FOUND");frame.drawFastHLine(20,112,200,C(P().grid));frame.setCursor(13,121);frame.print("ENTER PLAY  C COLOR  S SHAPE  B BG");}
void keys(){auto k=M5Cardputer.Keyboard.keysState();if(!M5Cardputer.Keyboard.isChange()||!M5Cardputer.Keyboard.isPressed())return;if(k.enter){menu=!menu;paused=false;return;}for(char ch:k.word){if(ch=='c'||ch=='C')bubbleColor=(bubbleColor+1)%BC;else if(ch=='s'||ch=='S')shape=(shape+1)%5;else if(ch=='b'||ch=='B')palette=(palette+1)%PC;else if(ch=='z'||ch=='Z')calibrate();else if(ch=='r'||ch=='R')reset();else if(ch==' ')paused=!paused;else if(ch=='+'||ch=='='){if(count<MAX_BUBBLES){count++;spawn(count-1);}}else if(ch=='-'||ch=='_'){if(count>6)count--;}else if(ch==96)menu=!menu;save();}}
void setup(){auto cfg=M5.config();M5Cardputer.begin(cfg,true);M5Cardputer.Display.setRotation(0);M5Cardputer.Display.setBrightness(150);frame.setColorDepth(16);if(!frame.createSprite(SW,SH)){M5Cardputer.Display.fillScreen(TFT_RED);while(true)delay(1000);}frame.setFont(&fonts::Font0);prefs.begin("bubcells",false);palette=prefs.getUChar("palette",0);shape=prefs.getUChar("shape",0);count=constrain(prefs.getUChar("count",15),6,MAX_BUBBLES);if(palette>=PC)palette=0;if(shape>=5)shape=0;bubbleColor=prefs.getUChar("bcolor",0);if(bubbleColor>=BC)bubbleColor=0;randomSeed(esp_random());reset();imuReady=M5.Imu.isEnabled();if(imuReady){delay(250);calibrate();}}
void loop(){M5Cardputer.update();keys();uint32_t now=millis();float dt=(now-lastFrame)*.001f;if(dt<.001f)dt=.001f;if(dt>.05f)dt=.05f;lastFrame=now;if(imuReady)readTilt(dt);if(menu)drawMenu();else{if(!paused)update(dt);background();for(int i=0;i<count;i++)drawBubble(balls[i]);hud();frame.setTextColor(C(P().accent),C(P().bg));frame.setCursor(5,SH-10);frame.print("TILT FLOW  Z ZERO  SPACE HOLD");}frame.pushSprite(0,0);delay(1);}
