// ============================================================
//  MATBOX - коробка с материалами для M5Stack Cardputer ADV
//  Шарики, дробь, блёстки.
//  Гравитация = наклон устройства (IMU), встряска перемешивает.
//
//  Каждая клавиша = точка на экране (раскладка 14x4).
//  Держишь клавишу - в этом месте сыплется материал.
//
//  Управление:
//    G0           - меню настроек
//    Fn + <- / -> - предыдущий / следующий материал
//    Fn + ^ / v   - громкость
//    Fn + Tab     - следующая палитра
//    Fn + Del     - очистить коробку
//  В меню: стрелки (или W A S D), Enter / Space - действие, G0 - закрыть
//  Если гравитация тянет не туда - меню, пункт TILT MAP.
//
// ============================================================
#include <M5Cardputer.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WebServer.h>
#include <math.h>
#include "MatBoxTypes.h"

M5Canvas cv(&M5Cardputer.Display);
Preferences prefs;
WebServer web(80);
String wifiSsid, wifiPass;
bool wifiReady = false;
uint32_t lastWebPoll = 0;
uint32_t lastWifiAttempt = 0;

// Очередь частиц, пересыпающихся с Cardputer на телефон.
struct PourPacket { float y, vx, vy, r; uint16_t col; uint8_t kind; };
const int POUR_Q = 48;
PourPacket pourQueue[POUR_Q];
PourPacket incomingQueue[POUR_Q];
volatile int pourHead = 0, pourTail = 0;
volatile int incomingHead = 0, incomingTail = 0;
void setScene(int s);

const int SW = 240, SH = 135;

// ---------- сцены ----------
enum Scene { S_BALLS = 0, S_BEADS, S_GLITTER, N_SCENES };
const char* SCENE_NAMES[N_SCENES] = {"BALLS", "BEADS", "GLITTER"};
const int N_PAL = 6;
const char* PAL_NAMES[N_PAL] = {"RAINBOW", "PASTEL", "NEON", "DESERT", "OCEAN", "MONO"};

int  scene = S_BALLS;
int  pal = 0;
int  volLvl = 6;
int  brush = 2;            // 1..3
int  tiltMap = 0;          // 0..7
bool flipped = false;
int  baseRot = 0;

// ---------- клавиатура ----------
const int COLS = 14, ROWS = 4;
inline int cellX(int c) { return 9 + c * 17; }
inline int cellY(int r) { return 17 + r * 27; }
bool prevDown[ROWS][COLS];
bool curDown[ROWS][COLS];
bool fnDown = false, fnUsed = false;

// ---------- интерфейс ----------
bool menuOpen = false;
int  menuSel = 0;
const int MENU_N = 7;
String toastText;
uint32_t toastUntil = 0;

// ============================================================
//  Цвет
// ============================================================
RGB unpack(uint16_t c) {
  return { (uint8_t)(((c >> 11) & 31) * 255 / 31), (uint8_t)(((c >> 5) & 63) * 255 / 63), (uint8_t)((c & 31) * 255 / 31) };
}
uint16_t mk(int r, int g, int b) {
  r = constrain(r, 0, 255); g = constrain(g, 0, 255); b = constrain(b, 0, 255);
  return (uint16_t)cv.color565(r, g, b);
}
uint16_t dimc(uint16_t c, float k) { RGB p = unpack(c); return mk(p.r * k, p.g * k, p.b * k); }
uint16_t lighten(uint16_t c, float k) {
  RGB p = unpack(c);
  return mk(p.r + (255 - p.r) * k, p.g + (255 - p.g) * k, p.b + (255 - p.b) * k);
}
uint16_t hsv(float h, float s, float v) {
  h = fmodf(h, 360.0f); if (h < 0) h += 360.0f;
  float c = v * s, x = c * (1.0f - fabsf(fmodf(h / 60.0f, 2.0f) - 1.0f)), m = v - c;
  float r = 0, g = 0, b = 0;
  switch ((int)(h / 60.0f)) {
    case 0: r = c; g = x; break;
    case 1: r = x; g = c; break;
    case 2: g = c; b = x; break;
    case 3: g = x; b = c; break;
    case 4: r = x; b = c; break;
    default: r = c; b = x; break;
  }
  return mk((r + m) * 255, (g + m) * 255, (b + m) * 255);
}

float frand() { return ((int)(esp_random() & 0xFFFF) - 32768) / 32768.0f; }   // -1..1
float rrange(float a, float b) { return a + (b - a) * ((esp_random() & 0xFFFF) / 65535.0f); }

// цвет из палитры, t = 0..1
uint16_t palColor(int p, float t) {
  switch (p) {
    case 0: return hsv(t * 360.0f, 0.85f, 1.0f);
    case 1: return hsv(t * 360.0f, 0.38f, 1.0f);
    case 2: return hsv(300.0f + floorf(t * 5.0f) * 72.0f, 1.0f, 1.0f);
    case 3: return hsv(18.0f + t * 38.0f, 0.55f + 0.3f * t, 0.92f);
    case 4: return hsv(170.0f + t * 80.0f, 0.75f, 0.95f);
    default: return hsv(210.0f, 0.06f, 0.55f + 0.45f * t);
  }
}
uint16_t waterBase() {
  const float hue[N_PAL] = {210, 195, 180, 200, 205, 210};
  float sat = (pal == 5) ? 0.25f : 0.75f;
  return hsv(hue[pal], sat, 0.95f);
}
uint16_t shade(uint16_t c, float spread) { return dimc(c, 1.0f - spread + spread * ((esp_random() & 255) / 255.0f)); }

// ============================================================
//  Звук
// ============================================================
const int SR = 16000;
const int TOK_LEN = 700,   NV_TOK = 6;
const int BEAD_LEN = 300,  NV_BEAD = 3;
const int HISS_LEN = 1400, NV_HISS = 4;
const int BLOOP_LEN = 1000, NV_BLOOP = 4;
const int CHIME_LEN = 2000, NV_CHIME = 4;

static int16_t tokBuf[NV_TOK][TOK_LEN];
static int16_t beadBuf[NV_BEAD][BEAD_LEN];
static int16_t hissBuf[NV_HISS][HISS_LEN];
static int16_t bloopBuf[NV_BLOOP][BLOOP_LEN];
static int16_t chimeBuf[NV_CHIME][CHIME_LEN];

void finishBuf(int16_t* b, int n, float s, int i, float peak) {
  s = tanhf(s) * peak;
  int fade = 100;
  if (i > n - fade) s *= (float)(n - i) / fade;
  b[i] = (int16_t)(s * 30000.0f);
}

void genTok(int16_t* b, int n) {          // стеклянный "ток" шарика
  float f = rrange(700, 1800), ph = 0;
  for (int i = 0; i < n; i++) {
    float t = (float)i / SR;
    ph += 2.0f * PI * f / SR;
    float s = (sinf(ph) + 0.4f * sinf(2.76f * ph)) * expf(-t / 0.014f) + frand() * expf(-t / 0.0008f) * 0.7f;
    finishBuf(b, n, s, i, 0.9f);
  }
}
void genBead(int16_t* b, int n) {         // мелкий металлический тик
  float f = rrange(2500, 4000), ph = 0;
  for (int i = 0; i < n; i++) {
    float t = (float)i / SR;
    ph += 2.0f * PI * f / SR;
    float s = sinf(ph) * expf(-t / 0.004f) + frand() * expf(-t / 0.0005f) * 0.6f;
    finishBuf(b, n, s, i, 0.8f);
  }
}
void genHiss(int16_t* b, int n) {         // шорох песка
  float a = 0, c = 0;
  for (int i = 0; i < n; i++) {
    float t = (float)i / SR;
    float nz = frand();
    a += 0.5f * (nz - a);
    c += 0.08f * (nz - c);
    float env = fminf(1.0f, t / 0.006f) * expf(-t / 0.03f);
    finishBuf(b, n, (a - c) * env * 2.2f, i, 0.8f);
  }
}
void genBloop(int16_t* b, int n) {        // бульк воды
  float f0 = rrange(220, 320), f1 = rrange(600, 850), ph = 0;
  for (int i = 0; i < n; i++) {
    float t = (float)i / SR;
    float f = f0 + (f1 - f0) * (1.0f - expf(-t * 45.0f));
    ph += 2.0f * PI * f / SR;
    finishBuf(b, n, sinf(ph) * expf(-t / 0.035f) * 1.1f, i, 0.85f);
  }
}
void genChime(int16_t* b, int n) {        // звон блёсток
  float f = rrange(1200, 2400), ph = 0, ph2 = 0;
  for (int i = 0; i < n; i++) {
    float t = (float)i / SR;
    ph += 2.0f * PI * f / SR;
    ph2 += 2.0f * PI * f * 2.76f / SR;
    float s = (sinf(ph) + 0.35f * sinf(ph2)) * expf(-t / 0.05f);
    finishBuf(b, n, s, i, 0.7f);
  }
}
void genAllSounds() {
  for (int v = 0; v < NV_TOK; v++)   genTok(tokBuf[v], TOK_LEN);
  for (int v = 0; v < NV_BEAD; v++)  genBead(beadBuf[v], BEAD_LEN);
  for (int v = 0; v < NV_HISS; v++)  genHiss(hissBuf[v], HISS_LEN);
  for (int v = 0; v < NV_BLOOP; v++) genBloop(bloopBuf[v], BLOOP_LEN);
  for (int v = 0; v < NV_CHIME; v++) genChime(chimeBuf[v], CHIME_LEN);
}

int chRot = 1;
void playBuf(const int16_t* b, size_t n, uint32_t rate, uint8_t vol = 255) {
  if (volLvl <= 0) return;
  M5Cardputer.Speaker.setChannelVolume(chRot, vol);
  M5Cardputer.Speaker.playRaw(b, n, rate, false, 1, chRot, true);
  chRot++; if (chRot > 5) chRot = 1;
}
void applyVolume() {
  uint8_t v = (volLvl == 0) ? 0 : (uint8_t)(40 + volLvl * 21);
  M5Cardputer.Speaker.setVolume(v);
}

uint32_t lastClickMs = 0, lastPourSnd = 0;
int clicksThisFrame = 0;

void playImpact(float speed, float r, bool bead) {
  uint32_t now = millis();
  if (clicksThisFrame >= 3 || now - lastClickMs < 8) return;
  clicksThisFrame++; lastClickMs = now;
  uint8_t vol = (uint8_t)constrain(40 + speed * 0.9f, 40, 255);
  if (bead) {
    playBuf(beadBuf[random(NV_BEAD)], BEAD_LEN, SR + random(-1200, 1200), vol);
  } else {
    float rate = SR * sqrtf(7.0f / fmaxf(r, 2.5f));
    playBuf(tokBuf[random(NV_TOK)], TOK_LEN, (uint32_t)constrain(rate + random(-600, 600), 9000, 34000), vol);
  }
}

// ============================================================
//  Датчик наклона
// ============================================================
float gRawX = 0, gRawY = 0, gMag = 1.0f;     // быстрый (для шариков), в g
float gSlowX = 0, gSlowY = 0;                // медленный (направление для песка)
uint32_t lastShakeMs = 0;
bool shakeEvent = false;

void readImu(uint32_t now) {
  float ax, ay, az;
  M5.Imu.update();
  if (!M5.Imu.getAccel(&ax, &ay, &az)) return;
  gMag = sqrtf(ax * ax + ay * ay + az * az);
  float sx = ax, sy = ay;
  if (tiltMap & 1) { float t = sx; sx = sy; sy = t; }
  if (tiltMap & 2) sx = -sx;
  if (tiltMap & 4) sy = -sy;
  if (flipped) { sx = -sx; sy = -sy; }
  gRawX += 0.6f * (constrain(sx, -3.0f, 3.0f) - gRawX);
  gRawY += 0.6f * (constrain(sy, -3.0f, 3.0f) - gRawY);
  gSlowX += 0.12f * (constrain(sx, -1.5f, 1.5f) - gSlowX);
  gSlowY += 0.12f * (constrain(sy, -1.5f, 1.5f) - gSlowY);
  if (fabsf(gMag - 1.0f) > 0.9f && now - lastShakeMs > 160) { lastShakeMs = now; shakeEvent = true; }
}

// ============================================================
//  Шарики и дробь (жёсткие круги)
// ============================================================
const int MAXB = 140;
Ball balls[MAXB];
int ballCap = 48, ballNext = 0;

void handleIn() {
  String body = web.arg("plain");
  int pos = 0;
  while (pos < body.length()) {
    int end = body.indexOf('\n', pos);
    if (end < 0) end = body.length();
    String line = body.substring(pos, end);
    float y, vx, vy, r;
    unsigned int col, kind;
    if (sscanf(line.c_str(), "%f,%f,%f,%f,%u,%u", &y, &vx, &vy, &r, &col, &kind) == 6) {
      if (kind == 2) {
        int next = (incomingHead + 1) % POUR_Q;
        if (next != incomingTail) {
          incomingQueue[incomingHead] = {y, vx, vy, r, (uint16_t)col, 2};
          incomingHead = next;
        }
      } else {
        int idx = -1;
        for (int i = 0; i < ballCap; i++) if (!balls[i].on) { idx = i; break; }
        if (idx >= 0) {
          Ball& b = balls[idx];
          b.x = SW - constrain(r, 2.0f, 12.0f) - 2;
          b.y = constrain(y, 2.0f, (float)SH - 2);
          b.vx = -fabsf(vx); b.vy = vy;
          b.r = constrain(r, 2.0f, 12.0f);
          b.col = (uint16_t)col; b.on = true;
        }
      }
    }
    pos = end + 1;
  }
  lastWebPoll = millis();
  web.send(200, "text/plain", "OK");
}


void clearBalls() { for (auto& b : balls) b.on = false; ballNext = 0; }

void spawnBall(float x, float y, float r) {
  int idx = -1;
  for (int i = 0; i < ballCap; i++) if (!balls[i].on) { idx = i; break; }
  if (idx < 0) { idx = ballNext % ballCap; ballNext++; }
  Ball& b = balls[idx];
  b.x = x; b.y = y; b.r = r;
  b.vx = frand() * 60; b.vy = frand() * 60;
  b.col = palColor(pal, rrange(0, 1));
  b.on = true;
}


// ============================================================
//  Локальный Wi-Fi мост Cardputer <-> браузер телефона
// ============================================================
const char MATBOX_HTML[] PROGMEM = R"MATBOXHTML(
<!doctype html><html lang="ru"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>MatBox Link</title>
<style>
*{box-sizing:border-box}html,body{margin:0;width:100%;height:100%;background:#07090e;color:#e8edf5;font:14px system-ui;overflow:hidden}
body{display:flex;flex-direction:column;padding:10px;gap:8px}
header{display:flex;justify-content:space-between;align-items:center;font:12px monospace;color:#9daabd}
#status{color:#69e6b2}main{flex:1;min-height:0;display:flex;align-items:center;justify-content:center}
canvas{width:100%;max-height:100%;aspect-ratio:16/9;background:#080b12;border:1px solid #283447;border-radius:4px;touch-action:none}
nav{display:flex;gap:6px;flex-wrap:wrap;justify-content:center}
button,select{background:#121925;color:#e8edf5;border:1px solid #34445c;padding:8px 11px;border-radius:4px;font:12px monospace}
button:active{background:#27364a}.hint{text-align:center;color:#718096;font:10px monospace}
</style></head><body>
<header><span>MATBOX / PHONE CHAMBER</span><span id="status">CONNECTING</span></header>
<main><canvas id="c" width="480" height="270"></canvas></main>
<nav><select id="mat"><option value="0">BALLS</option><option value="1">BEADS</option><option value="2">GLITTER</option></select>
<select id="pal"><option value="0">RAINBOW</option><option value="1">PASTEL</option><option value="2">NEON</option><option value="3">DESERT</option><option value="4">OCEAN</option><option value="5">MONO</option></select>
<button id="sensor">ENABLE GYRO</button><button id="pour">POUR</button></nav>
<div class="hint">Tilt phone to move contents · particles cross the left edge into Cardputer</div>
<script>
(()=>{
const c=document.getElementById('c'),ctx=c.getContext('2d'),status=document.getElementById('status');
const W=c.width,H=c.height,balls=[];let gx=0,gy=0,scene=0,pal=0,last=0,connected=false;
const palette=t=>{let h=t*360,s=.85,v=1;if(pal===1)s=.38;if(pal===2)h=300+Math.floor(t*5)*72;if(pal===3){h=18+t*38;s=.7;v=.92}if(pal===4){h=170+t*80;s=.75;v=.95}if(pal===5){h=210;s=.06;v=.55+.45*t}
let f=n=>{let k=(n+h/60)%6;return Math.round(255*v*(1-s*Math.max(0,Math.min(k,4-k,1))))};return `rgb(${f(5)},${f(3)},${f(1)})`};
function add(x,y,vx,vy,r,col,kind=0){balls.push({x,y,vx,vy,r,col,kind});}
function rand(a,b){return a+Math.random()*(b-a)}
function pour(){for(let i=0;i<(scene===2?10:scene===1?8:3);i++)add(rand(W*.35,W*.65),8,rand(-45,45),rand(0,40),scene===1?3:rand(5,10),palette(Math.random()),scene)}
c.addEventListener('pointerdown',e=>{let r=c.getBoundingClientRect();for(let i=0;i<5;i++)add((e.clientX-r.left)/r.width*W,(e.clientY-r.top)/r.height*H,rand(-35,35),rand(-25,25),rand(4,9),palette(Math.random()),scene)});
document.getElementById('pour').onclick=pour;
document.getElementById('mat').onchange=e=>{scene=+e.target.value;fetch('/cfg?scene='+scene+'&pal='+pal).catch(()=>{})};
document.getElementById('pal').onchange=e=>{pal=+e.target.value;fetch('/cfg?scene='+scene+'&pal='+pal).catch(()=>{})};
document.getElementById('sensor').onclick=async()=>{
 try{if(typeof DeviceOrientationEvent!=='undefined'&&typeof DeviceOrientationEvent.requestPermission==='function'){let p=await DeviceOrientationEvent.requestPermission();if(p!=='granted')throw 0}
 window.addEventListener('deviceorientation',e=>{gx=Math.max(-1.5,Math.min(1.5,Math.sin((e.gamma||0)*Math.PI/180)));gy=Math.max(-1.5,Math.min(1.5,Math.sin((e.beta||0)*Math.PI/180)))});
 document.getElementById('sensor').textContent='GYRO ON';
 }catch(e){status.textContent='GYRO BLOCKED';}
};
async function poll(){
 try{
  let r=await fetch('/out',{cache:'no-store'});if(!r.ok)throw 0;
  let t=await r.text();connected=true;status.textContent='LINKED';
  if(t.trim())t.trim().split('\n').forEach(line=>{let a=line.split(',').map(Number);if(a.length>=6)add(3,a[0]/135*H,a[1]/240*W,a[2]/240*H,Math.max(3,a[3]/240*W),`rgb(${(((a[4]>>>11)&31)*255/31)|0},${(((a[4]>>>5)&63)*255/63)|0},${((a[4]&31)*255/31)|0})`,a[5]||0)});
 }catch(e){connected=false;status.textContent='NO LINK'}
}
function sendBack(b){let y=(b.y/H)*135,vx=(b.vx/W)*240,vy=(b.vy/H)*135,r=b.r/W*240,col=0xffff;let m=String(b.col).match(/rgb\((\d+),\s*(\d+),\s*(\d+)\)/);if(m)col=(((+m[1]>>3)&31)<<11)|(((+m[2]>>2)&63)<<5)|((+m[3]>>3)&31);fetch('/in',{method:'POST',headers:{'Content-Type':'text/plain'},body:[y,vx,vy,r,col,b.kind].join(',')+'\n'}).catch(()=>{});}
function frame(ts){
 let dt=Math.min(.035,(ts-last)/1000||.016);last=ts;
 ctx.fillStyle='#080b12';ctx.fillRect(0,0,W,H);
 for(let i=balls.length-1;i>=0;i--){let b=balls[i];b.vx+=gx*900*dt;b.vy+=gy*900*dt;b.vx*=.999;b.vy*=.999;b.x+=b.vx*dt;b.y+=b.vy*dt;
 if(b.x<0){sendBack(b);balls.splice(i,1);continue}
 if(b.x>W-b.r){b.x=W-b.r;b.vx=-Math.abs(b.vx)*.72}
 if(b.y<b.r){b.y=b.r;b.vy=Math.abs(b.vy)*.72}if(b.y>H-b.r){b.y=H-b.r;b.vy=-Math.abs(b.vy)*.72}
 ctx.fillStyle=b.col;if(b.kind===2){ctx.fillRect(b.x,b.y,3,3)}else{ctx.beginPath();ctx.arc(b.x,b.y,b.r,0,Math.PI*2);ctx.fill()}
 }
 ctx.strokeStyle='#34445c';ctx.strokeRect(.5,.5,W-1,H-1);
 requestAnimationFrame(frame);
}
setInterval(poll,80);requestAnimationFrame(frame);
})();
</script></body></html>
)MATBOXHTML";

bool queuePour(const Ball& b, uint8_t kind) {
  if (millis() - lastWebPoll > 2500) return false;
  int next = (pourHead + 1) % POUR_Q;
  if (next == pourTail) return false;
  pourQueue[pourHead] = {b.y, b.vx, b.vy, b.r, b.col, kind};
  pourHead = next;
  return true;
}


void handleRoot() {
  web.send_P(200, "text/html; charset=utf-8", MATBOX_HTML);
}

void handleOut() {
  lastWebPoll = millis();
  String body;
  int count = 0;
  while (pourTail != pourHead && count < 12) {
    PourPacket p = pourQueue[pourTail];
    pourTail = (pourTail + 1) % POUR_Q;
    char line[96];
    snprintf(line, sizeof(line), "%.2f,%.2f,%.2f,%.2f,%u,%u\n",
             p.y, p.vx, p.vy, p.r, p.col, p.kind);
    body += line;
    count++;
  }
  web.send(200, "text/plain", body);
}


void handleConfig() {
  if (web.hasArg("scene")) {
    int requested = web.arg("scene").toInt();
    setScene(constrain(requested, 0, 2) == 2 ? S_GLITTER : constrain(requested, 0, 1));
  }
  if (web.hasArg("pal")) {
    pal = constrain(web.arg("pal").toInt(), 0, N_PAL - 1);
    saveSettings();
  }
  web.send(200, "text/plain", "OK");
}

void handleWifiSave() {
  String ssid = web.arg("ssid"), pass = web.arg("pass");
  if (ssid.length() == 0) { web.send(400, "text/plain", "SSID required"); return; }
  prefs.putString("ssid", ssid);
  prefs.putString("pass", pass);
  web.send(200, "text/html", "<meta name='viewport' content='width=device-width'><p>Wi-Fi saved. Restart Cardputer.</p>");
  delay(500);
  ESP.restart();
}

void startNetwork() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP("MatBox-Setup", "matbox123");
  wifiSsid = prefs.getString("ssid", "");
  wifiPass = prefs.getString("pass", "");
  if (wifiSsid.length()) {
    WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
    lastWifiAttempt = millis();
  }
  web.on("/", HTTP_GET, handleRoot);
  web.on("/out", HTTP_GET, handleOut);
  web.on("/in", HTTP_POST, handleIn);
  web.on("/cfg", HTTP_GET, handleConfig);
  web.on("/wifi", HTTP_POST, handleWifiSave);
  web.on("/setup", HTTP_GET, []() {
    web.send(200, "text/html; charset=utf-8",
      "<meta name='viewport' content='width=device-width'><body style='background:#080b12;color:white;font:16px sans-serif;padding:24px'><h2>MatBox Wi-Fi</h2><form method='post' action='/wifi'>Network<br><input name='ssid' required><br><br>Password<br><input name='pass' type='password'><br><br><button>Save & restart</button></form></body>");
  });
  web.begin();
}

void networkTick() {
  web.handleClient();
  if (WiFi.status() == WL_CONNECTED && !wifiReady) {
    wifiReady = true;
    toast("PHONE: " + WiFi.localIP().toString());
  } else if (WiFi.status() != WL_CONNECTED) {
    wifiReady = false;
    if (wifiSsid.length() && millis() - lastWifiAttempt > 15000) {
      lastWifiAttempt = millis();
      WiFi.disconnect();
      WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
    }
  }
}


void ballsStep(float dt) {
  const float G = 900.0f;
  bool bead = (scene == S_BEADS);
  float e0 = bead ? 0.55f : 0.72f;
  const int SUB = 3;
  float h = dt / SUB;
  for (int s = 0; s < SUB; s++) {
    for (int i = 0; i < ballCap; i++) {
      Ball& b = balls[i];
      if (!b.on) continue;
      b.vx += gRawX * G * h;
      b.vy += gRawY * G * h;
      b.vx *= 0.9995f; b.vy *= 0.9995f;
      b.x += b.vx * h; b.y += b.vy * h;
      // стенки
      if (b.x < b.r + 1)      { b.x = b.r + 1;      if (b.vx < -30) playImpact(-b.vx, b.r, bead); b.vx = -b.vx * e0; b.vy *= 0.995f; }
      if (b.x > SW - b.r - 1 && b.vx > 0 && queuePour(b, bead ? 1 : 0)) { b.on = false; continue; }
      if (b.x > SW - b.r - 1) { b.x = SW - b.r - 1; if (b.vx > 30)  playImpact(b.vx, b.r, bead);  b.vx = -b.vx * e0; b.vy *= 0.995f; }
      if (b.y < b.r + 1)      { b.y = b.r + 1;      if (b.vy < -30) playImpact(-b.vy, b.r, bead); b.vy = -b.vy * e0; b.vx *= 0.995f; }
      if (b.y > SH - b.r - 1) { b.y = SH - b.r - 1; if (b.vy > 30)  playImpact(b.vy, b.r, bead);  b.vy = -b.vy * e0; b.vx *= 0.995f; }
    }
    // столкновения
    for (int i = 0; i < ballCap; i++) {
      Ball& a = balls[i];
      if (!a.on) continue;
      for (int j = i + 1; j < ballCap; j++) {
        Ball& b = balls[j];
        if (!b.on) continue;
        float dx = b.x - a.x, dy = b.y - a.y, rs = a.r + b.r;
        if (fabsf(dx) > rs || fabsf(dy) > rs) continue;
        float d2 = dx * dx + dy * dy;
        if (d2 >= rs * rs || d2 < 0.0001f) continue;
        float d = sqrtf(d2), nx = dx / d, ny = dy / d, pen = rs - d;
        float ma = a.r * a.r, mb = b.r * b.r, tot = ma + mb;
        a.x -= nx * pen * mb / tot; a.y -= ny * pen * mb / tot;
        b.x += nx * pen * ma / tot; b.y += ny * pen * ma / tot;
        float vn = (b.vx - a.vx) * nx + (b.vy - a.vy) * ny;
        if (vn < 0) {
          float e = (-vn < 30.0f) ? 0.0f : e0;
          float jimp = -(1.0f + e) * vn / (1.0f / ma + 1.0f / mb);
          a.vx -= jimp * nx / ma; a.vy -= jimp * ny / ma;
          b.vx += jimp * nx / mb; b.vy += jimp * ny / mb;
          if (-vn > 45.0f) playImpact(-vn, (a.r + b.r) * 0.5f, bead);
        }
      }
    }
  }
}

void drawBalls() {
  for (int i = 0; i < ballCap; i++) {
    Ball& b = balls[i];
    if (!b.on) continue;
    int x = (int)b.x, y = (int)b.y, r = (int)(b.r + 0.5f);
    cv.fillCircle(x, y, r, dimc(b.col, 0.65f));
    if (r > 1) cv.fillCircle(x, y, r - 1, b.col);
    if (r > 3) cv.fillCircle(x - r / 3, y - r / 3, max(1, r / 3), lighten(b.col, 0.75f));
    else cv.drawPixel(x - 1, y - 1, lighten(b.col, 0.8f));
  }
}

// ============================================================
//  Песок, вода, масло, камень (клеточный автомат)
// ============================================================
const int GW = 120, GH = 67, GN = GW * GH;
enum Mat : uint8_t { M_EMPTY = 0, M_SAND, M_WATER, M_OIL, M_STONE };
uint8_t  gm[GN];
uint16_t gc[GN];
uint8_t  gmv[GN];
uint8_t  gtick = 1;
int gdx = 0, gdy = 1;                        // направление гравитации (клетки)
const uint8_t DENS[5] = {0, 3, 2, 1, 9};

inline bool inb(int x, int y) { return x >= 0 && x < GW && y >= 0 && y < GH; }
inline bool isLiquid(uint8_t m) { return m == M_WATER || m == M_OIL; }
inline bool canSink(uint8_t a, uint8_t b) {
  if (b == M_EMPTY) return true;
  if (a == M_STONE || b == M_STONE) return false;
  return DENS[a] > DENS[b];
}
inline void swapCell(int i, int j) {
  uint8_t m = gm[i]; gm[i] = gm[j]; gm[j] = m;
  uint16_t c = gc[i]; gc[i] = gc[j]; gc[j] = c;
  gmv[i] = gmv[j] = gtick;
}

void clearGrid() { memset(gm, 0, sizeof(gm)); memset(gmv, 0, sizeof(gmv)); }

void updateGravityDir() {
  float ax = gSlowX, ay = gSlowY;
  if (fmaxf(fabsf(ax), fabsf(ay)) < 0.35f) return;
  if (fabsf(ax) > fabsf(ay) * 1.25f)      { gdx = ax > 0 ? 1 : -1; gdy = 0; }
  else if (fabsf(ay) > fabsf(ax) * 1.25f) { gdy = ay > 0 ? 1 : -1; gdx = 0; }
}

void caStep() {
  gtick++; if (gtick == 0) gtick = 1;
  static bool flip = false; flip = !flip;
  int dx = gdx, dy = gdy, px = -dy, py = dx;
  int x0, x1, xs, y0, y1, ys;
  if (dx > 0)      { x0 = GW - 1; x1 = -1; xs = -1; }
  else if (dx < 0) { x0 = 0; x1 = GW; xs = 1; }
  else if (flip)   { x0 = GW - 1; x1 = -1; xs = -1; }
  else             { x0 = 0; x1 = GW; xs = 1; }
  if (dy > 0)      { y0 = GH - 1; y1 = -1; ys = -1; }
  else if (dy < 0) { y0 = 0; y1 = GH; ys = 1; }
  else if (flip)   { y0 = GH - 1; y1 = -1; ys = -1; }
  else             { y0 = 0; y1 = GH; ys = 1; }

  for (int y = y0; y != y1; y += ys) {
    for (int x = x0; x != x1; x += xs) {
      int i = y * GW + x;
      uint8_t m = gm[i];
      if (m == M_EMPTY || m == M_STONE || gmv[i] == gtick) continue;

      int bx = x + dx, by = y + dy;
      if (inb(bx, by)) {
        int j = by * GW + bx;
        if (canSink(m, gm[j]) && (gm[j] == M_EMPTY || (esp_random() & 255) < 150)) { swapCell(i, j); continue; }
      }
      int s = (esp_random() & 1) ? 1 : -1;
      bool moved = false;
      for (int k = 0; k < 2 && !moved; k++) {
        int sd = k ? -s : s;
        int nx = x + dx + px * sd, ny = y + dy + py * sd;
        if (inb(nx, ny) && gm[ny * GW + nx] == M_EMPTY) { swapCell(i, ny * GW + nx); moved = true; }
      }
      if (moved) continue;
      if (isLiquid(m)) {
        for (int k = 0; k < 2 && !moved; k++) {
          int sd = k ? -s : s, cx = x, cy = y;
          for (int t = 0; t < 3; t++) {
            int nx = cx + px * sd, ny = cy + py * sd;
            if (!inb(nx, ny) || gm[ny * GW + nx] != M_EMPTY) break;
            cx = nx; cy = ny;
          }
          if (cx != x || cy != y) { swapCell(i, cy * GW + cx); moved = true; }
        }
      }
    }
  }
}

void caPour(int gx, int gy, uint8_t mat, int rad, uint16_t base, int prob) {
  for (int oy = -rad; oy <= rad; oy++)
    for (int ox = -rad; ox <= rad; ox++) {
      if (ox * ox + oy * oy > rad * rad + 1) continue;
      if ((int)(esp_random() & 255) > prob) continue;
      int x = gx + ox, y = gy + oy;
      if (!inb(x, y)) continue;
      int i = y * GW + x;
      if (gm[i] == M_EMPTY) { gm[i] = mat; gc[i] = shade(base, mat == M_STONE ? 0.12f : 0.22f); gmv[i] = 0; }
    }
}

void caErase(int gx, int gy, int rad) {
  for (int oy = -rad; oy <= rad; oy++)
    for (int ox = -rad; ox <= rad; ox++) {
      if (ox * ox + oy * oy > rad * rad + 1) continue;
      int x = gx + ox, y = gy + oy;
      if (inb(x, y)) gm[y * GW + x] = M_EMPTY;
    }
}

// встряска: часть частиц подбрасывается против гравитации и перемешивается
void caStir() {
  for (int k = 0; k < 900; k++) {
    int x = random(GW), y = random(GH), i = y * GW + x;
    uint8_t m = gm[i];
    if (m == M_EMPTY || m == M_STONE) continue;
    int dist = random(2, 9);
    int nx = x - gdx * dist + (gdy != 0 ? random(-3, 4) : 0);
    int ny = y - gdy * dist + (gdx != 0 ? random(-3, 4) : 0);
    if (!inb(nx, ny)) continue;
    int j = ny * GW + nx;
    if (gm[j] == M_EMPTY) { gm[j] = m; gc[j] = gc[i]; gm[i] = M_EMPTY; gmv[j] = gtick; }
  }
}

void drawGrid() {
  for (int y = 0; y < GH; y++) {
    int row = y * GW;
    for (int x = 0; x < GW; x++) {
      if (gm[row + x]) cv.fillRect(x * 2, y * 2, 2, 2, gc[row + x]);
    }
  }
}

// ============================================================
//  Блёстки
// ============================================================
const int MAXG = 260;
Glit gl[MAXG];
int glNext = 0;

void clearGlitter() { for (auto& g : gl) g.on = false; glNext = 0; }

void spawnGlitter(float x, float y) {
  Glit& g = gl[glNext]; glNext = (glNext + 1) % MAXG;
  g.x = x + frand() * 5; g.y = y + frand() * 5;
  g.vx = frand() * 70; g.vy = frand() * 70;
  g.ph = rrange(0, 6.28f);
  g.col = palColor(pal, rrange(0, 1));
  g.on = true;
}

bool queueGlitter(const Glit& g) {
  if (millis() - lastWebPoll > 2500) return false;
  int next = (pourHead + 1) % POUR_Q;
  if (next == pourTail) return false;
  pourQueue[pourHead] = {g.y, g.vx, g.vy, 2.0f, g.col, 2};
  pourHead = next;
  return true;
}

void glitterStep(float dt) {
  while (incomingTail != incomingHead) {
    PourPacket p = incomingQueue[incomingTail];
    incomingTail = (incomingTail + 1) % POUR_Q;
    for (int i = 0; i < MAXG; i++) {
      if (!gl[i].on) {
        gl[i].x = 4; gl[i].y = constrain(p.y, 2.0f, (float)SH - 2);
        gl[i].vx = fabsf(p.vx); gl[i].vy = p.vy;
        gl[i].ph = rrange(0, 6.28f); gl[i].col = p.col; gl[i].on = true;
        break;
      }
    }
  }
  for (auto& g : gl) {
    if (!g.on) continue;
    g.vx += gRawX * 260.0f * dt + frand() * 25.0f * dt * 60.0f * 0.2f;
    g.vy += gRawY * 260.0f * dt + frand() * 25.0f * dt * 60.0f * 0.2f;
    float drag = powf(0.12f, dt);               // сильное сопротивление воздуха
    g.vx *= drag; g.vy *= drag;
    g.x += g.vx * dt; g.y += g.vy * dt;
    g.ph += dt * 9.0f;
    if (g.x > SW - 2 && g.vx > 0 && queueGlitter(g)) { g.on = false; continue; }
    if (g.x < 1)      { g.x = 1;      g.vx = -g.vx * 0.5f; }
    if (g.x > SW - 2) { g.x = SW - 2; g.vx = -g.vx * 0.5f; }
    if (g.y < 1)      { g.y = 1;      g.vy = -g.vy * 0.5f; }
    if (g.y > SH - 2) { g.y = SH - 2; g.vy = -g.vy * 0.5f; }
  }
}

void drawGlitter() {
  for (auto& g : gl) {
    if (!g.on) continue;
    float b = 0.5f + 0.5f * sinf(g.ph);
    uint16_t c = lighten(g.col, b * 0.55f);
    int x = (int)g.x, y = (int)g.y;
    cv.fillRect(x, y, 2, 2, c);
    if (b > 0.93f) {
      uint16_t w = lighten(g.col, 0.9f);
      cv.drawFastHLine(x - 2, y, 6, w);
      cv.drawFastVLine(x, y - 2, 6, w);
    }
  }
}

// ============================================================
//  Сохранение, сцены
// ============================================================
void loadSettings() {
  prefs.begin("matbox", false);
  // Совместимость со старыми настройками: GLITTER раньше имел индекс 5.
  int savedScene = prefs.getInt("scene", 0);
  scene = (savedScene >= 5) ? S_GLITTER : constrain(savedScene, 0, S_BEADS);
  pal = constrain(prefs.getInt("pal", 0), 0, N_PAL - 1);
  volLvl = constrain(prefs.getInt("vol", 6), 0, 10);
  brush = constrain(prefs.getInt("brush", 2), 1, 3);
  tiltMap = constrain(prefs.getInt("tilt", 0), 0, 7);
  flipped = prefs.getBool("flip", false);
}
void saveSettings() {
  prefs.putInt("scene", scene);
  prefs.putInt("pal", pal);
  prefs.putInt("vol", volLvl);
  prefs.putInt("brush", brush);
  prefs.putInt("tilt", tiltMap);
  prefs.putBool("flip", flipped);
}
void applyRotation() { M5Cardputer.Display.setRotation(0); }
void toast(const String& s) { toastText = s; toastUntil = millis() + 1400; }

void clearAll() { clearBalls(); clearGrid(); clearGlitter(); }

void setScene(int s) {
  scene = (s + N_SCENES) % N_SCENES;
  ballCap = (scene == S_BEADS) ? MAXB : 48;
  clearAll();
  saveSettings();
  toast(String(SCENE_NAMES[scene]));
}

void changeVolume(int d) {
  volLvl = constrain(volLvl + d, 0, 10);
  applyVolume(); saveSettings();
  toast("VOLUME " + String(volLvl));
  playBuf(tokBuf[0], TOK_LEN, SR);
}
void changePalette(int d) {
  pal = (pal + d + N_PAL) % N_PAL;
  saveSettings();
  toast(String("COLORS: ") + PAL_NAMES[pal]);
}

// ============================================================
//  Высыпание по клавишам
// ============================================================
uint32_t lastSpawnMs = 0;

void pourSound(uint32_t now) {
  if (volLvl <= 0) return;
  if (scene == S_GLITTER && now - lastPourSnd > 130) {
    lastPourSnd = now;
    playBuf(chimeBuf[random(NV_CHIME)], CHIME_LEN, SR + random(-2000, 4000), 110);
  }
}

void pourAt(int r, int c, bool fresh, uint32_t now) {
  int x = cellX(c), y = cellY(r), gx = x / 2, gy = y / 2;
  float t = fmodf(now / 9000.0f, 1.0f);
  switch (scene) {
    case S_BALLS:
      if (fresh || now - lastSpawnMs > 170) { lastSpawnMs = now; spawnBall(x, y, rrange(4.0f, 9.5f)); }
      break;
    case S_BEADS:
      if (fresh || now - lastSpawnMs > 28) { lastSpawnMs = now; spawnBall(x, y, rrange(2.0f, 3.4f)); }
      break;
    case S_GLITTER:
      for (int k = 0; k < 4; k++) spawnGlitter(x, y);
      pourSound(now);
      break;
  }
}

void onShake(uint32_t now) {
  switch (scene) {
    case S_GLITTER:
      for (auto& g : gl) if (g.on) { g.vx += frand() * 160; g.vy += frand() * 160; }
      playBuf(chimeBuf[random(NV_CHIME)], CHIME_LEN, SR + random(-1500, 3000), 160);
      break;
    default: break;   // шарики и так летают от реального ускорения
  }
}

// ============================================================
//  Ввод
// ============================================================
void menuAdjust(int dir, bool enter) {
  switch (menuSel) {
    case 0: if (dir) setScene(scene + dir); else if (enter) setScene(scene + 1); break;
    case 1: if (dir) changePalette(dir); else if (enter) changePalette(1); break;
    case 2: if (dir) changeVolume(dir); break;
    case 3: if (dir) { brush = constrain(brush + dir, 1, 3); saveSettings(); } break;
    case 4: if (dir || enter) { tiltMap = (tiltMap + (dir ? dir : 1) + 8) % 8; saveSettings(); } break;
    case 5: if (dir || enter) { flipped = !flipped; applyRotation(); saveSettings(); } break;
    case 6: if (dir || enter) { clearAll(); toast("CLEARED"); } break;
  }
}

void menuKey(int r, int c) {
  if ((r == 2 && c == 11) || (r == 1 && c == 2)) menuSel = (menuSel + MENU_N - 1) % MENU_N;
  else if ((r == 3 && c == 11) || (r == 2 && c == 3)) menuSel = (menuSel + 1) % MENU_N;
  else if ((r == 3 && c == 10) || (r == 2 && c == 2)) menuAdjust(-1, false);
  else if ((r == 3 && c == 12) || (r == 2 && c == 4)) menuAdjust(+1, false);
  else if ((r == 2 && c == 13) || (r == 3 && c == 13)) menuAdjust(0, true);
}

void onKeyDown(int r, int c) {
  if (menuOpen) { menuKey(r, c); return; }
  if (r == 2 && c == 0) { fnDown = true; fnUsed = false; return; }
  if (fnDown) {
    fnUsed = true;
    if (r == 2 && c == 11) changeVolume(+1);
    else if (r == 3 && c == 11) changeVolume(-1);
    else if (r == 3 && c == 10) setScene(scene - 1);
    else if (r == 3 && c == 12) setScene(scene + 1);
    else if (r == 1 && c == 0) changePalette(+1);
    else if (r == 0 && c == 13) { clearAll(); toast("CLEARED"); }
    return;
  }
  pourAt(r, c, true, millis());
}

void onKeyUp(int r, int c) {
  if (r == 2 && c == 0) fnDown = false;
}

void handleInput(uint32_t now) {
  memset(curDown, 0, sizeof(curDown));
  for (auto& p : M5Cardputer.Keyboard.keyList())
    if (p.x >= 0 && p.x < COLS && p.y >= 0 && p.y < ROWS) curDown[p.y][p.x] = true;

  for (int r = 0; r < ROWS; r++)
    for (int c = 0; c < COLS; c++) {
      if (curDown[r][c] && !prevDown[r][c]) onKeyDown(r, c);
      else if (!curDown[r][c] && prevDown[r][c]) onKeyUp(r, c);
      else if (curDown[r][c] && prevDown[r][c] && !menuOpen && !fnDown && !(r == 2 && c == 0)) pourAt(r, c, false, now);
      prevDown[r][c] = curDown[r][c];
    }

  if (M5.BtnA.wasPressed()) {
    menuOpen = !menuOpen;
    fnDown = false;
    if (!menuOpen) saveSettings();
  }
}

// ============================================================
//  Отрисовка
// ============================================================
void drawArrow(int cx, int cy, float gx, float gy, uint16_t col) {
  float m = sqrtf(gx * gx + gy * gy);
  if (m < 0.05f) { cv.drawCircle(cx, cy, 2, col); return; }
  float nx = gx / m, ny = gy / m;
  int x2 = cx + (int)(nx * 9), y2 = cy + (int)(ny * 9);
  cv.drawLine(cx - (int)(nx * 6), cy - (int)(ny * 6), x2, y2, col);
  cv.drawLine(x2, y2, x2 - (int)(nx * 4 - ny * 3), y2 - (int)(ny * 4 + nx * 3), col);
  cv.drawLine(x2, y2, x2 - (int)(nx * 4 + ny * 3), y2 - (int)(ny * 4 - nx * 3), col);
}

void drawMenu() {
  uint16_t accent = lighten(palColor(pal, 0.35f), 0.15f);
  cv.fillRoundRect(8, 1, 224, 133, 8, 0x0000);
  cv.drawRoundRect(8, 1, 224, 133, 8, accent);

  cv.setFont(&fonts::Font2);
  cv.setTextDatum(top_left);
  cv.setTextColor(accent);
  cv.drawString("SETTINGS", 18, 4);
  cv.setTextDatum(top_right);
  cv.setTextColor(0x4A69);
  cv.drawString("G0 close", 190, 4);
  drawArrow(212, 11, gRawX, gRawY, accent);       // куда сейчас тянет гравитация

  const char* names[MENU_N] = {"MATERIAL", "COLORS", "VOLUME", "BRUSH", "TILT MAP", "FLIP SCREEN", "CLEAR"};
  for (int i = 0; i < MENU_N; i++) {
    int y = 22 + i * 15;
    bool sel = (i == menuSel);
    if (sel) cv.fillRoundRect(14, y, 212, 14, 4, accent);
    uint16_t tc = sel ? 0x0000 : 0xDEFB;
    cv.setTextDatum(top_left);
    cv.setTextColor(tc);
    cv.drawString(names[i], 20, y - 1);
    cv.setTextDatum(top_right);
    char buf[16];
    switch (i) {
      case 0: cv.drawString(SCENE_NAMES[scene], 220, y - 1); break;
      case 1: cv.drawString(PAL_NAMES[pal], 220, y - 1); break;
      case 2:
        for (int k = 0; k < 10; k++) {
          int h = 3 + k;
          uint16_t c = (k < volLvl) ? (sel ? 0x0000 : accent) : (sel ? dimc(accent, 0.5f) : 0x2104);
          cv.fillRect(148 + k * 7, y + 13 - h, 5, h, c);
        }
        break;
      case 3: snprintf(buf, sizeof(buf), "%d", brush); cv.drawString(buf, 220, y - 1); break;
      case 4: snprintf(buf, sizeof(buf), "%d / 8", tiltMap + 1); cv.drawString(buf, 220, y - 1); break;
      case 5: cv.drawString(flipped ? "180" : "0", 220, y - 1); break;
      case 6: cv.drawString("ENTER", 220, y - 1); break;
    }
  }
}

void render(uint32_t now) {
  uint16_t bg = mk(6, 7, 12);
  if (pal == 4) bg = mk(0, 9, 20);
  else if (pal == 3) bg = mk(18, 11, 6);
  cv.fillSprite(bg);

  switch (scene) {
    case S_BALLS: case S_BEADS: drawBalls(); break;
    case S_GLITTER: drawGlitter(); break;
  }
  cv.drawRect(0, 0, SW, SH, dimc(palColor(pal, 0.35f), 0.4f));

  if (now < toastUntil) {
    cv.setFont(&fonts::Font2);
    cv.setTextDatum(top_center);
    int w = cv.textWidth(toastText) + 14;
    cv.fillRoundRect(120 - w / 2, 4, w, 20, 6, 0x0000);
    cv.drawRoundRect(120 - w / 2, 4, w, 20, 6, lighten(palColor(pal, 0.35f), 0.15f));
    cv.setTextColor(0xFFFF);
    cv.drawString(toastText, 120, 6);
  }
  if (menuOpen) drawMenu();
  cv.pushSprite(0, 0);
}

// ============================================================
//  setup / loop
// ============================================================
void setup() {
  auto cfg = M5.config();
  M5Cardputer.begin(cfg, true);

  loadSettings();
  startNetwork();
  M5Cardputer.Display.setRotation(0);
  baseRot = 0;
  applyRotation();

  cv.setColorDepth(16);
  cv.createSprite(SW, SH);

  randomSeed(esp_random());
  genAllSounds();
  applyVolume();
  ballCap = (scene == S_BEADS) ? MAXB : 48;
  clearAll();
  memset(prevDown, 0, sizeof(prevDown));
  toast("WiFi: MatBox-Setup / matbox123");
}

uint32_t lastFrame = 0;

void loop() {
  M5Cardputer.update();
  uint32_t now = millis();
  float dt = (now - lastFrame) / 1000.0f;
  if (dt > 0.033f) dt = 0.033f;
  if (dt < 0.001f) dt = 0.001f;
  lastFrame = now;
  clicksThisFrame = 0;

  networkTick();
  readImu(now);
  handleInput(now);

  // Обновление физики активной сцены и обязательная отрисовка дисплея.
  if (scene == S_BALLS || scene == S_BEADS) {
    ballsStep(dt);
  } else if (scene == S_GLITTER) {
    glitterStep(dt);
  }
  render(now);
}
