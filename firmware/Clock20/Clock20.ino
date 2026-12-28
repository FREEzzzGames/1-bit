#include <M5Cardputer.h>
#include <WiFi.h>
#include <Preferences.h>
#include <time.h>
#include <sys/time.h>
#include <esp_sntp.h>
#include <math.h>

M5Canvas cv(&M5Cardputer.Display);
Preferences prefs;
const char* names[]={"CLASSIC","RAILWAY","DIVER","PILOT","LCD","FLIP","NIXIE","SEVEN SEG","MINIMAL","BINARY","MATRIX","ORBIT","RINGS","RADAR","HUD","MONO TYPE","WORLD","HOURGLASS","WORD CLOCK","DAY PROGRESS"};
const int N=sizeof(names)/sizeof(names[0]);
const char* tz="CET-1CEST,M3.5.0,M10.5.0/3";
const uint16_t themes[][4]={{0x0000,0xF7BE,0x07E0,0x29A5},{0x0000,0xFFFF,0xF9A0,0x39C7},{0x0843,0xFFFF,0x07FF,0x320A},{0x0821,0xFFDE,0xFD20,0x4208},{0xEF7D,0x1082,0xC840,0xC638},{0x1008,0xFFFF,0xF81F,0x4010}};
int W,H,cx,cy,R,face=0,palette=0,light=2,battery=0;bool wide,autoFace=false,ampm=false,dirty=true,prefOK=false,timeTrusted=false;
uint16_t bg,fg,ac,dim;
const int levels[]={25,70,145,235};
uint32_t lastDraw=0,lastSec=0,lastBattery=0,lastCycle=0,netStart=0,lastSync=0;
enum Page{CLOCK,MENU,SETTIME,SSID,PASS,HELP}; Page page=CLOCK;
enum Net{OFF,CONNECTING,SYNCING,GOOD,FAILED}; Net net=OFF;
volatile bool synced=false;
String input,ssid,password;bool masked=false;
const double PI2=6.283185307179586;
struct T{int h,m,s,day,month,year,weekday; bool valid;};
T nowTime(){time_t n=time(nullptr);tm t{};localtime_r(&n,&t);return {t.tm_hour,t.tm_min,t.tm_sec,t.tm_mday,t.tm_mon+1,t.tm_year+1900,t.tm_wday,n>=1704067200};}
int hh(T t){return ampm?(t.h%12?t.h%12:12):t.h;}
void txt(const char* s,int x,int y,int size,uint16_t c){cv.setTextFont(1);cv.setTextSize(size);cv.setTextDatum(middle_center);cv.setTextColor(c);cv.drawString(s,x,y);}
void left(const char* s,int x,int y,int size,uint16_t c){cv.setTextFont(1);cv.setTextSize(size);cv.setTextDatum(middle_left);cv.setTextColor(c);cv.drawString(s,x,y);}
void fit(const char* s,int x,int y,int maxw,int maxs,uint16_t c){int k=max(1,min(maxs,maxw/max(1,int(strlen(s))*6)));txt(s,x,y,k,c);}
void polar(double n,int rad,int& x,int& y){double a=n*PI2;y=cy-int(cos(a)*rad);x=cx+int(sin(a)*rad);}
void ray(double n,int from,int to,uint16_t c,int thick=1){int x,y,u,v;polar(n,from,x,y);polar(n,to,u,v);cv.drawLine(x,y,u,v,c);if(thick>1){cv.drawLine(x+1,y,u+1,v,c);cv.drawLine(x,y+1,u,v+1,c);}}
void ticks(int count,uint16_t c,int r){for(int i=0;i<count;i++)ray(double(i)/count,r-(i%5==0?7:3),r,i%5==0?c:dim);}
void hands(T t,bool bold=true){ray((t.h%12+t.m/60.0)/12,0,R*55/100,fg,bold?3:1);ray((t.m+t.s/60.0)/60,0,R*82/100,fg,2);ray(t.s/60.0,-R/7,R*9/10,ac);cv.fillCircle(cx,cy,3,ac);}
void arcDots(int x,int y,int r,int used,int total,uint16_t c){for(int i=0;i<total;i++){double a=i*PI2/total;int px=x+int(sin(a)*r),py=y-int(cos(a)*r);cv.fillCircle(px,py,total>24?1:2,i<used?c:dim);}}
void segDigit(int n,int x,int y,int d,int height,uint16_t c){const uint8_t bits[]={63,6,91,79,102,109,125,7,127,111};int q=max(2,height/11),mid=height/2;auto bar=[&](int bit,int x0,int y0,int w,int h){cv.fillRoundRect(x0,y0,w,h,1,(bits[n]&(1<<bit))?c:dim);};bar(0,x+q,y,d-2*q,q);bar(1,x+d-q,y+q,q,mid-q);bar(2,x+d-q,y+mid,q,mid-q);bar(3,x+q,y+height-q,d-2*q,q);bar(4,x,y+mid,q,mid-q);bar(5,x,y+q,q,mid-q);bar(6,x+q,y+mid-q/2,d-2*q,q);}
void big(T t,int y,int style=0){char b[12];snprintf(b,sizeof(b),"%02d:%02d",hh(t),t.m);fit(b,cx,y,W-10,style?5:7,style?ac:fg);}
void tinyDate(T t,int y){char b[35];const char* d[]={"SUN","MON","TUE","WED","THU","FRI","SAT"};snprintf(b,sizeof(b),"%s %02d.%02d.%04d",d[t.weekday],t.day,t.month,t.year);fit(b,cx,y,W-10,1,dim==bg?fg:fg);}
void second(T t,int y){char b[12];snprintf(b,sizeof(b),"%02d SEC%s",t.s,ampm?(t.h>=12?" PM":" AM"):"");txt(b,cx,y,1,ac);}
void frame(T t){
 bg=themes[palette][0];fg=themes[palette][1];ac=themes[palette][2];dim=themes[palette][3];cv.fillSprite(bg);
 cv.drawFastHLine(0,14,W,dim);left(names[face],4,7,1,ac);
 char bt[12];snprintf(bt,sizeof(bt),"%d%%",battery);txt(bt,W-17,7,1,fg);
 cy=(H+2)/2;cx=W/2;R=min(W/2-9,(H-36)/2);int top=18,bot=H-22;
 int h=hh(t),m=t.m,s=t.s;
 switch(face){
 case 0: // classic
   cv.drawCircle(cx,cy,R,fg);cv.drawCircle(cx,cy,R-2,dim);ticks(60,fg,R-3);
   for(int i=1;i<=12;i++){int x,y;polar(i/12.0,R-16,x,y);char b[4];snprintf(b,sizeof(b),"%d",i);txt(b,x,y,1,fg);}hands(t);break;
 case 1: // railway
   cv.fillCircle(cx,cy,R,fg);cv.fillCircle(cx,cy,R-3,bg);
   ticks(60,fg,R-4);for(int i=0;i<12;i++)ray(i/12.0,R-13,R-4,fg,3);
   hands(t);{int x,y;polar(s/60.0,R*73/100,x,y);cv.fillCircle(x,y,4,ac);}break;
 case 2: // diver
   cv.drawCircle(cx,cy,R,ac);cv.drawCircle(cx,cy,R-4,dim);ticks(60,fg,R-7);
   for(int i=0;i<12;i++){int x,y;polar(i/12.0,R-16,x,y);cv.fillCircle(x,y,i%3==0?4:2,fg);}hands(t);break;
 case 3: // pilot
   cv.drawCircle(cx,cy,R,dim);ticks(60,fg,R);
   for(int i=0;i<12;i++){int x,y;polar(i/12.0,R-12,x,y);char b[4];snprintf(b,sizeof(b),"%02d",i?i*5:60);txt(b,x,y,1,fg);}hands(t,false);break;
 case 4: // LCD
   cv.fillRoundRect(7,top+9,W-14,bot-top-18,5,dim);
   big(t,cy-5,1);second(t,cy+21);break;
 case 5: { // flip
   int dw=(W-22)/2,dh=min(64,bot-top-12),y=cy-dh/2;
   cv.fillRoundRect(6,y,dw,dh,5,dim);cv.fillRoundRect(W-6-dw,y,dw,dh,5,dim);
   char a[4],b[4];snprintf(a,sizeof(a),"%02d",h);snprintf(b,sizeof(b),"%02d",m);
   fit(a,6+dw/2,cy,dw-6,5,fg);fit(b,W-6-dw/2,cy,dw-6,5,fg);
   cv.drawFastHLine(6,cy,dw,bg);cv.drawFastHLine(W-6-dw,cy,dw,bg);break;}
 case 6:{ // nixie tubes
   int dw=(W-16)/4,dh=min(64,bot-top-14);int ds[]={h/10,h%10,m/10,m%10};
   for(int i=0;i<4;i++){int x=8+i*dw+dw/2;cv.drawRoundRect(x-dw/2+2,cy-dh/2,dw-4,dh,7,dim);char b[2]={char('0'+ds[i]),0};fit(b,x,cy,dw-8,5,ac);for(int j=0;j<3;j++)cv.drawFastHLine(x-dw/3,cy+dh/2-5-j*3,dw*2/3,dim);}break;}
 case 7:{ // seven segment
   int dw=(W-26)/4,dh=min(65,bot-top-12),x=(W-(4*dw+16))/2,y=cy-dh/2;
   int ds[]={h/10,h%10,m/10,m%10};
   for(int i=0;i<4;i++)segDigit(ds[i],x+i*(dw+2)+(i>=2?8:0),y,dw-2,dh,ac);
   cv.fillCircle(cx,cy-8,2,fg);cv.fillCircle(cx,cy+8,2,fg);break;}
 case 8: big(t,cy-7);cv.drawFastHLine(cx-W/5,cy+21,W*2/5,ac);break;
 case 9:{ // binary: six digit columns, four bits
   int ds[]={h/10,h%10,m/10,m%10,s/10,s%10};int dx=min(26,(W-12)/6),dy=min(14,(bot-top-14)/4),y=cy-2*dy;
   for(int c=0;c<6;c++)for(int r=0;r<4;r++){int x=cx+(2*c-5)*dx/2;int yy=y+r*dy;
      cv.drawCircle(x,yy,dy/3,dim);if(ds[c]&(1<<(3-r)))cv.fillCircle(x,yy,dy/3,ac);}
   char b[16];snprintf(b,sizeof(b),"%02d:%02d:%02d",h,m,s);txt(b,cx,cy+2*dy,1,fg);break;}
 case 10: // matrix
   for(int y=top+3;y<bot;y+=9)for(int x=5;x<W;x+=9){char b[2]={char('0'+((x*13+y*7+s)%2)),0};txt(b,x,y,1,dim);}
   cv.fillRoundRect(4,cy-23,W-8,46,3,bg);big(t,cy,1);break;
 case 11:{ // orbit
   cv.drawCircle(cx,cy,R,dim);cv.drawCircle(cx,cy,R*2/3,dim);cv.drawCircle(cx,cy,R/3,dim);
   int x,y;polar(s/60.0,R,x,y);cv.fillCircle(x,y,3,ac);polar(m/60.0,R*2/3,x,y);cv.fillCircle(x,y,4,fg);polar((t.h%12)/12.0,R/3,x,y);cv.fillCircle(x,y,4,ac);
   char b[10];snprintf(b,sizeof(b),"%02d:%02d",h,m);fit(b,cx,cy,R*2/3,2,fg);break;}
 case 12: // rings
   arcDots(cx,cy,R,s,60,ac);arcDots(cx,cy,R-9,m,60,fg);arcDots(cx,cy,R-18,t.h%12,12,ac);
   {char b[10];snprintf(b,sizeof(b),"%02d:%02d",h,m);fit(b,cx,cy,2*(R-22),3,fg);}break;
 case 13: // radar
   for(int k=1;k<=3;k++)cv.drawCircle(cx,cy,R*k/3,dim);
   cv.drawFastHLine(cx-R,cy,R*2,dim);cv.drawFastVLine(cx,cy-R,R*2,dim);for(int j=0;j<6;j++)ray((s-j)/60.0,0,R,j==0?ac:dim);
   {int x,y;polar(m/60.0,R*2/3,x,y);cv.fillCircle(x,y,4,fg);}
   {char b[10];snprintf(b,sizeof(b),"%02d:%02d",h,m);cv.fillRect(cx-18,cy-5,36,10,bg);txt(b,cx,cy,1,fg);}break;
 case 14: // HUD
   cv.drawRect(7,top+4,W-14,bot-top-8,dim);cv.drawFastHLine(7,top+4,W/4,ac);cv.drawFastHLine(W*3/4-7,bot-5,W/4,ac);
   big(t,cy-8);second(t,cy+18);cv.fillRect(12,bot-12,(W-24)*s/60,3,ac);break;
 case 15:{ // typographic hours & minutes
   char a[4],b[4];snprintf(a,sizeof(a),"%02d",h);snprintf(b,sizeof(b),"%02d",m);
   if(wide){fit(a,W/4,cy,W/2-4,6,fg);fit(b,W*3/4,cy,W/2-4,6,ac);cv.drawFastVLine(cx,top+9,bot-top-18,dim);}
   else{fit(a,cx,cy-35,W-10,7,fg);fit(b,cx,cy+35,W-10,7,ac);cv.drawFastHLine(8,cy,W-16,dim);}break;}
 case 16:{ // world times use UTC fixed for UTC, London/NY standard via POSIX zones handled based on epoch
   time_t n=time(nullptr); tm u{};gmtime_r(&n,&u);char b[32];int yy=cy-25;
   snprintf(b,sizeof(b),"LOCAL  %02d:%02d",t.h,m);fit(b,cx,yy,W-12,2,fg);
   snprintf(b,sizeof(b),"UTC    %02d:%02d",u.tm_hour,u.tm_min);fit(b,cx,yy+25,W-12,2,ac);
   snprintf(b,sizeof(b),"TOKYO  %02d:%02d",(u.tm_hour+9)%24,u.tm_min);fit(b,cx,yy+50,W-12,2,fg);break;}
 case 17:{ // hourglass seconds
   int d=R-5, y1=cy-d,y2=cy+d;cv.drawLine(cx-d/2,y1,cx+d/2,y1,fg);cv.drawLine(cx-d/2,y2,cx+d/2,y2,fg);
   cv.drawLine(cx-d/2,y1,cx+d/2,y2,dim);cv.drawLine(cx+d/2,y1,cx-d/2,y2,dim);
   for(int j=1;j<d;j++){int q=j/2;if(j>d*s/60)cv.drawFastHLine(cx-q,cy-j,2*q+1,ac);if(j>d*(60-s)/60)cv.drawFastHLine(cx-q,cy+j,2*q+1,ac);}
   char b[10];snprintf(b,sizeof(b),"%02d:%02d",h,m);txt(b,wide?W*3/4:cx,wide?cy:bot-7,1,fg);break;}
 case 18:{ // word clock exact time
   const char* nums[]={"TWELVE","ONE","TWO","THREE","FOUR","FIVE","SIX","SEVEN","EIGHT","NINE","TEN","ELEVEN"};
   const char* tens[]={"","TEN","TWENTY","THIRTY","FORTY","FIFTY"};
   const char* smalls[]={"ZERO","ONE","TWO","THREE","FOUR","FIVE","SIX","SEVEN","EIGHT","NINE","TEN","ELEVEN","TWELVE","THIRTEEN","FOURTEEN","FIFTEEN","SIXTEEN","SEVENTEEN","EIGHTEEN","NINETEEN"};
   char b[28];fit(nums[t.h%12],cx,cy-22,W-10,3,fg);
   if(!m)snprintf(b,sizeof(b),"O'CLOCK");else if(m<20)snprintf(b,sizeof(b),"%s",smalls[m]);else snprintf(b,sizeof(b),"%s %s",tens[m/10],m%10?smalls[m%10]:"");
   fit(b,cx,cy+9,W-10,3,ac);txt(t.h>=12?"PM":"AM",cx,cy+34,1,fg);break;}
 case 19:{ // day progress
   big(t,cy-17);int daySec=t.h*3600+m*60+s;
   cv.drawRect(9,cy+9,W-18,12,dim);cv.fillRect(11,cy+11,(W-22)*daySec/86400,8,ac);
   char b[32];snprintf(b,sizeof(b),"DAY %d%%  /  %02d SEC",daySec*100/86400,s);fit(b,cx,cy+31,W-10,1,fg);break;}
 }
 cv.drawFastHLine(0,H-15,W,dim);
 char foot[38];snprintf(foot,sizeof(foot),"%02d.%02d  %02d:%02d:%02d %s",t.day,t.month,h,m,s,ampm?(t.h>=12?"PM":"AM"):"");
 fit(foot,cx,H-7,W-5,1,fg);
 if(!t.valid){cv.fillRoundRect(3,cy-18,W-6,36,4,bg);cv.drawRoundRect(3,cy-18,W-6,36,4,ac);fit("SET TIME",cx,cy-6,W-10,2,ac);fit("W: WiFi   T: manual",cx,cy+9,W-10,1,fg);}
 if(net==CONNECTING||net==SYNCING){cv.fillRect(0,H-15,W,15,bg);fit(net==CONNECTING?"CONNECTING WiFi":"SYNCING NTP",cx,H-7,W-5,1,ac);}
 else if(net==FAILED){cv.fillRect(0,H-15,W,15,bg);fit("NTP failed / S retry",cx,H-7,W-5,1,ac);}
}
void save(){if(!prefOK)return;prefs.putUChar("face",face);prefs.putUChar("theme",palette);prefs.putUChar("light",light);prefs.putBool("auto",autoFace);prefs.putBool("12h",ampm);}
void selectFace(int delta){face=(face+delta+N)%N;lastCycle=millis();save();dirty=true;}
void onSync(struct timeval*){synced=true;}
void startSync(){if(!ssid.length()){page=SSID;input="";dirty=true;return;}synced=false;WiFi.mode(WIFI_STA);WiFi.begin(ssid.c_str(),password.c_str());net=CONNECTING;netStart=millis();lastSync=netStart;dirty=true;}
void pollNet(){uint32_t ms=millis();if(net==CONNECTING&&WiFi.status()==WL_CONNECTED){configTzTime(tz,"pool.ntp.org","time.cloudflare.com","time.google.com");net=SYNCING;netStart=ms;dirty=true;}
 if(net==SYNCING&&synced){timeTrusted=true;net=GOOD;WiFi.disconnect(false,false);WiFi.mode(WIFI_OFF);dirty=true;}
 if((net==CONNECTING||net==SYNCING)&&ms-netStart>20000){net=FAILED;WiFi.disconnect(false,false);WiFi.mode(WIFI_OFF);dirty=true;}
 if(ssid.length()&&(net==OFF||net==GOOD||net==FAILED)&&ms-lastSync>21600000UL)startSync();
}
bool manualTime(const String& a){if(a.length()!=12)return false;for(unsigned i=0;i<a.length();i++)if(!isdigit(a[i]))return false;
 tm t{};t.tm_year=a.substring(0,4).toInt()-1900;t.tm_mon=a.substring(4,6).toInt()-1;t.tm_mday=a.substring(6,8).toInt();t.tm_hour=a.substring(8,10).toInt();t.tm_min=a.substring(10,12).toInt();t.tm_isdst=-1;
 if(t.tm_year<124||t.tm_year>199||t.tm_mon<0||t.tm_mon>11||t.tm_mday<1||t.tm_mday>31||t.tm_hour<0||t.tm_hour>23||t.tm_min<0||t.tm_min>59)return false;
 tm original=t;time_t epoch=mktime(&t);if(epoch<1704067200||original.tm_mday!=t.tm_mday||original.tm_hour!=t.tm_hour||original.tm_mon!=t.tm_mon)return false;
 timeval v{epoch,0};settimeofday(&v,nullptr);timeTrusted=true;return true;}
String message;
void menuDraw(){
 bg=themes[palette][0];fg=themes[palette][1];ac=themes[palette][2];dim=themes[palette][3];cv.fillSprite(bg);
 if(page==MENU){txt("CLOCK COLLECTION",cx,9,1,ac);int rows=(H-40)/16,start=max(0,min(face-rows/2,N-rows));for(int i=0;i<rows&&start+i<N;i++){int j=start+i,y=22+i*16;if(j==face)cv.fillRoundRect(3,y-7,W-6,15,3,dim);char b[44];snprintf(b,sizeof(b),"%02d  %s",j+1,names[j]);left(b,7,y,1,j==face?ac:fg);}fit("E/Z select  ENTER OK",cx,H-7,W-5,1,fg);}
 else if(page==HELP){const char* lines[]={"A / D  FACE","M  COLLECTION","C  COLOR","B  BRIGHTNESS","SPACE  AUTO CYCLE","H  12/24H","W  WIFI SETUP","S  SYNC NTP","T  MANUAL TIME","DEL / ENTER  BACK"};txt("CONTROLS",cx,9,1,ac);if(wide){for(int i=0;i<10;i++)left(lines[i],i<5?5:W/2+3,28+(i%5)*17,1,fg);}else for(int i=0;i<10;i++)left(lines[i],5,25+i*17,1,fg);}
 else {const char* title=page==SETTIME?"MANUAL TIME":page==SSID?"WIFI NETWORK":"WIFI PASSWORD";txt(title,cx,16,2,ac);fit(page==SETTIME?"YYYYMMDDHHMM":page==SSID?"Type SSID":"Type password",cx,cy-23,W-8,1,fg);
   String show=input;if(page==PASS){show="";for(unsigned i=0;i<input.length();i++)show+="*";}int maxChars=(W-12)/6;if(show.length()>maxChars)show=show.substring(show.length()-maxChars);
   cv.drawRoundRect(4,cy-10,W-8,23,3,dim);txt(show.c_str(),cx,cy+1,1,fg);fit(message.length()?message.c_str():"ENTER submit / DEL erase",cx,cy+25,W-6,1,ac);fit("ESC: G0",cx,H-8,W-6,1,fg);}
}
void keys(){
 if(M5Cardputer.BtnA.wasPressed()){page=page==CLOCK?MENU:CLOCK;message="";dirty=true;return;}
 if(!M5Cardputer.Keyboard.isChange()||!M5Cardputer.Keyboard.isPressed())return;
 auto k=M5Cardputer.Keyboard.keysState();dirty=true;
 if(page==SSID||page==PASS||page==SETTIME){
   if(k.del&&input.length())input.remove(input.length()-1);
   if(k.space&&page!=SETTIME)input+=" ";
   for(char c:k.word)if(c>=32&&c<=126&&c!=' '&&input.length()<(page==SSID?32:page==PASS?63:12)&&(page!=SETTIME||isdigit(c)))input+=c;
   if(k.enter){if(page==SETTIME){if(manualTime(input)){page=CLOCK;net=OFF;message="";}else message="INVALID DATE / TIME";}
      else if(page==SSID){if(!input.length()){message="ENTER NETWORK NAME";return;}ssid=input;input="";message="";page=PASS;}
      else {password=input;if(prefOK){prefs.putString("ssid",ssid);prefs.putString("pass",password);}input="";page=CLOCK;message="";startSync();}
   }return;}
 if(page==HELP){if(k.del||k.enter||k.space||k.word.size())page=CLOCK;return;}
 if(page==MENU){if(k.enter||k.del||k.space){page=CLOCK;return;}for(char c:k.word){if(c=='e'||c=='a'||c==';')selectFace(-1);if(c=='z'||c=='d'||c=='.')selectFace(1);}return;}
 if(k.del){page=HELP;return;}if(k.enter){page=MENU;return;}if(k.space){autoFace=!autoFace;lastCycle=millis();save();}
 for(char c:k.word){if(c=='a')selectFace(-1);else if(c=='d')selectFace(1);else if(c=='m')page=MENU;else if(c=='c'){palette=(palette+1)%6;save();}
 else if(c=='b'){light=(light+1)%4;M5.Display.setBrightness(levels[light]);save();}else if(c=='h'){ampm=!ampm;save();}
 else if(c=='w'){page=SSID;input="";message="";}else if(c=='s')startSync();else if(c=='t'){page=SETTIME;input="";message="";}else if(c=='?')page=HELP;}
}
void setup(){auto cfg=M5.config();cfg.internal_imu=false;cfg.internal_spk=false;cfg.internal_mic=false;
 M5Cardputer.begin(cfg,true);M5Cardputer.Display.setRotation(0);W=M5.Display.width();H=M5.Display.height();wide=W>H;cx=W/2;cy=H/2;
 cv.setColorDepth(16);if(!cv.createSprite(W,H)){M5.Display.fillScreen(0);M5.Display.print("Memory error");while(true)delay(100);}
 prefOK=prefs.begin("fzclock20",false);if(prefOK){face=prefs.getUChar("face",0)%N;palette=prefs.getUChar("theme",0)%6;light=prefs.getUChar("light",2)%4;autoFace=prefs.getBool("auto",false);ampm=prefs.getBool("12h",false);ssid=prefs.getString("ssid","");password=prefs.getString("pass","");}
 M5.Display.setBrightness(levels[light]);setenv("TZ",tz,1);tzset();sntp_set_time_sync_notification_cb(onSync);
 battery=max(0,min(100,int(M5.Power.getBatteryLevel())));lastBattery=lastCycle=millis();
 if(ssid.length())startSync();else net=OFF;
}
void loop(){M5Cardputer.update();keys();pollNet();uint32_t ms=millis();
 if(ms-lastBattery>30000){battery=max(0,min(100,int(M5.Power.getBatteryLevel())));lastBattery=ms;dirty=true;}
 if(page==CLOCK&&autoFace&&ms-lastCycle>=30000){face=(face+1)%N;lastCycle=ms;dirty=true;}
 T t=nowTime();if(dirty||(page==CLOCK&&ms-lastDraw>=250)){dirty=false;lastDraw=ms;if(page==CLOCK)frame(t);else menuDraw();cv.pushSprite(0,0);}
 delay(15);
}
