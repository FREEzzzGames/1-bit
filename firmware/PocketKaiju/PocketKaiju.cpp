#include <Arduino.h>
#include <initializer_list>
// ============================================================
//  POCKET KAIJU  -  тамагочи-монстр для M5Stack Cardputer ADV
//  Портрет 135x240, клавиатура слева. Время идёт по RTC (BM8563),
//  монстр живёт и пока устройство выключено. Сохранение в NVS.
//  Библиотеки: M5Cardputer, M5Unified, M5GFX, Preferences,
//              WiFi, esp_now (ядро ESP32 Arduino)
//
//  КЛАВИШИ (главный экран)
//   1 FEED  2 GAME  3 CLEAN  4 LIGHT  5 MED  6 SHOP  7 ALBUM  8 LINK
//   SPACE (держать) = гладить     X = отругать (когда капризничает)
//   I = характеристики   M = микрофон вкл/выкл   9 = настройки
//   ENTER = взаимодействие с событием (гость, подарок, редкая птица)
//   В списках:  ;  вверх   .  вниз   ENTER выбрать   DEL назад
//   В играх:    ,  влево   /  вправо (или наклон)
// ============================================================
#include <M5Cardputer.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <time.h>

// ---------- НАСТРОЙКИ ----------
#define ROT          1        // portrait 135x240; keyboard on the left
#define TILT_AXIS    1        // 0=x 1=y 2=z
#define TILT_SIGN    1.0f     // бур/монстр едет не туда -> -1.0f
#define TILT_SENS    260.0f
#define WIFI_SSID    ""       // для синхронизации времени (пункт 8 LINK)
#define WIFI_PASS    ""
#define TZ_OFFSET_SEC (3 * 3600)   // часовой пояс (МСК = +3)
#define TIME_SCALE   1.0f     // для теста поставь 60 (1 мин = 1 час жизни)
#define MIC_LOUD     5000     // порог громкого звука (RMS)
#define MIC_WHISTLE  1800     // порог свиста (RMS)
#define PETVER       3

#define SW 135
#define SH 240
#define GROUND 160

#define COL(r,g,b) ((uint16_t)((((r)&0xF8)<<8)|(((g)&0xFC)<<3)|((b)>>3)))
static uint16_t scaleCol(uint16_t c, int k) {
  int r = ((c >> 11) & 31) * k >> 8, g = ((c >> 5) & 63) * k >> 8, b = (c & 31) * k >> 8;
  if (r > 31) r = 31; if (g > 63) g = 63; if (b > 31) b = 31;
  return (r << 11) | (g << 5) | b;
}
static uint16_t blendCol(uint16_t a, uint16_t b, int t) {   // t 0..256 = доля b
  int r = (((a >> 11) & 31) * (256 - t) + ((b >> 11) & 31) * t) >> 8;
  int g = (((a >> 5) & 63) * (256 - t) + ((b >> 5) & 63) * t) >> 8;
  int bl = ((a & 31) * (256 - t) + (b & 31) * t) >> 8;
  return (r << 11) | (g << 5) | bl;
}
const uint16_t cBg = COL(14, 12, 24), cHud = COL(24, 22, 38), cWhite = 0xFFFF, cBlack = 0;
const uint16_t cYel = COL(255, 215, 70), cRed = COL(240, 70, 70), cGrn = COL(90, 220, 110);
const uint16_t cBlue = COL(110, 170, 255), cPink = COL(255, 130, 190), cGray = COL(120, 120, 140);

M5Canvas canvas(&M5Cardputer.Display);
Preferences prefs;
static float frand() { return random(10000) / 10000.0f; }

// ---------- Виды монстров ----------
enum { F_EARS = 1, F_HORN = 2, F_TAIL = 4, F_WING = 8, F_SPIKE = 16, F_ANT = 32, F_FANG = 64, F_LEAF = 128, F_SPARK = 256 };
struct Sp { const char* n; uint16_t c1, c2; uint8_t shape; uint16_t feat; };
const Sp SP[15] = {
  {"MOCHI", 0, 0, 0, 0},
  {"CHUBBY", COL(255,215,90), COL(255,240,170), 3, F_EARS},
  {"SPROUT", COL(110,200,90), COL(190,235,150), 1, F_LEAF},
  {"SPARK", COL(255,200,40), COL(255,235,140), 1, F_ANT | F_TAIL},
  {"FANG", COL(190,70,90), COL(235,150,160), 2, F_FANG | F_HORN},
  {"GORGO", COL(240,130,50), COL(255,200,140), 3, F_HORN | F_TAIL},
  {"SLUMPUS", COL(150,115,90), COL(200,175,150), 0, F_EARS},
  {"SAGEBUD", COL(50,170,160), COL(150,225,215), 1, F_LEAF | F_EARS},
  {"WEEDLING", COL(110,130,60), COL(170,185,110), 1, F_LEAF | F_SPIKE},
  {"ZAPPY", COL(255,225,40), COL(255,245,160), 1, F_ANT | F_TAIL | F_WING},
  {"CHAOS", COL(220,60,200), COL(245,150,235), 4, F_ANT | F_SPIKE},
  {"DRAKON", COL(210,50,40), COL(250,150,110), 2, F_HORN | F_WING | F_TAIL | F_FANG},
  {"GREMLIN", COL(120,140,50), COL(185,200,110), 2, F_EARS | F_FANG | F_SPIKE},
  {"AURUM", COL(255,210,60), COL(255,245,190), 3, F_HORN | F_WING | F_SPARK},
  {"WRAITH", COL(170,200,235), COL(220,235,255), 1, F_WING | F_SPIKE | F_SPARK}
};
const uint16_t EGGC[3] = {COL(255,150,190), COL(140,230,190), COL(140,190,255)};
const char* STAGE_N[5] = {"EGG", "BABY", "TEEN", "ADULT", "ELDER"};
const int STAGE_S[5] = {0, 10, 13, 17, 16};

// ---------- Питомец (сохраняется целиком) ----------
struct Pet {
  uint8_t ver, stage, species, eggCol, alive, lightOff, sick, poops;
  uint8_t eqHat, eqDeco, legacy, sicks, pushy;
  uint8_t inv[4];            // 0 мясо, 1 конфеты, 2 овощи, 3 таблетки
  uint8_t pad[3];
  float hunger, mood, energy, hyg, health, ageH;
  float glut, disc, play, brave, sta, neglect, sugar, poopT;
  uint32_t lastEpoch, coins, own, album;
};
Pet P;

// ---------- Магазин ----------
struct Item { const char* n; uint8_t type, slot, val; uint16_t price; };   // type: 0 еда,1 игрушка,2 одежда,3 декор
const Item IT[13] = {
  {"MEAT", 0, 0, 0, 5}, {"CANDY", 0, 1, 0, 3}, {"VEGGIE", 0, 2, 0, 2}, {"PILL", 0, 3, 0, 12},
  {"BALL", 1, 0, 0, 40}, {"PARTY HAT", 2, 1, 1, 50}, {"GLASSES", 2, 2, 2, 45}, {"BOW", 2, 3, 3, 40}, {"CROWN", 2, 4, 4, 150},
  {"GRASS", 3, 0, 0, 0}, {"BEACH", 3, 5, 1, 80}, {"SPACE", 3, 6, 2, 120}, {"CAVE", 3, 7, 3, 100}
};

// ---------- Экраны и общее состояние ----------
enum { S_MAIN, S_FEED, S_GAME, S_SHOP, S_ALBUM, S_LINK, S_INFO, S_CATCH, S_RPS, S_RUN, S_DEAD, S_RESULT, S_SETTINGS, S_TIMESET };
int scr = S_MAIN, listCur = 0;
uint32_t frame = 0, lastUs = 0;
bool rtcOk = false; uint32_t bootMs = 0, fallbackBase = 0, curEpoch = 0;
bool curNight = false;
float acc = 0, saveT = 30;
float ax = 0, ay = 0, az = 1, tilt = 0, tiltBias = 0;
bool cur[128], prv[128];
bool micOn = true;
bool soundOn = true;
uint8_t displayBrightness = 180;
uint16_t editYear = 2026;
uint8_t editMonth = 1, editDay = 1, editHour = 12, editMinute = 0, editSecond = 0;
int timeField = 0;
char bub[24]; float bubT = 0; char toastTxt[32]; float toastT = 0;
char resT[4][34];

// главный экран
float mx = 67, mvx = 0, targetX = 67, wanderT = 2; int dirv = 1;
float bx = 100, bvx = 0, ballCd = 0;
float scared = 0, comeT = 0, eatT = 0, sulk = 0, tantrum = 0, shakeCd = 0, shakeWinT = 0, wobble = 0, evoFlash = 0;
int shakeBurst = 0; float petT = 0, purrT = 0; bool petHeld = false;
float micT = 1, evNextT = 1200;
int whistleN = 0;
enum { EV_NONE, EV_STORM, EV_VISIT, EV_GIFT, EV_RARE };
int ev = 0, visSp = 2; float evT = 0, flashT = 0, comfort = 0;

struct Pt { float x, y, vx, vy, life; uint8_t t; uint16_t col; };
Pt pts[40];
void addPt(float x, float y, float vx, float vy, float life, uint8_t t, uint16_t col) {
  for (auto& p : pts) if (p.life <= 0) { p = {x, y, vx, vy, life, t, col}; return; }
}

// ---------- Звук (очередь нот) ----------
struct Note { uint16_t f, ms; };
Note nq[12]; int nqh = 0, nqt = 0; uint32_t noteEnd = 0;
void seq(std::initializer_list<Note> l) {
  if (!soundOn) return;
  for (auto n : l) { if (nqt - nqh >= 12) break; nq[nqt % 12] = n; nqt++; }
}
void applySoundSetting() {
  M5Cardputer.Speaker.setVolume(soundOn ? 140 : 0);
  if (!soundOn) { nqh = nqt; noteEnd = millis(); }
}
void pumpAudio() {
  if (!soundOn) { nqh = nqt; return; }
  if (millis() < noteEnd) return;
  if (nqh < nqt) {
    Note n = nq[nqh % 12]; nqh++;
    if (n.f) M5Cardputer.Speaker.tone(n.f, n.ms, 0, true);
    noteEnd = millis() + n.ms + 8;
  }
}
void blip(int f, int ms) { seq({{(uint16_t)f, (uint16_t)ms}}); }
void voice(int kind) {
  int b = 260 + P.species * 30;
  if (kind == 0) seq({{(uint16_t)b, 60}, {(uint16_t)(b * 5 / 4), 80}});
  else if (kind == 1) seq({{(uint16_t)b, 110}, {(uint16_t)(b * 4 / 5), 160}});
  else if (kind == 2) seq({{(uint16_t)(b * 5 / 4), 50}, {(uint16_t)(b * 3 / 2), 50}, {(uint16_t)(b * 5 / 4), 60}});
  else seq({{(uint16_t)(b / 2), 180}, {(uint16_t)(b / 3), 200}});
}

void say(const char* s, float t = 2.0f) { strncpy(bub, s, 23); bub[23] = 0; bubT = t; }
void toast(const char* s, float t = 2.5f) { strncpy(toastTxt, s, 31); toastTxt[31] = 0; toastT = t; }

// ---------- Ввод ----------
void readKeys() {
  memcpy(prv, cur, sizeof(cur)); memset(cur, 0, sizeof(cur));
  auto ks = M5Cardputer.Keyboard.keysState();
  for (char c : ks.word) { uint8_t u = (uint8_t)c; if (u < 128) { if (u >= 'A' && u <= 'Z') u += 32; cur[u] = 1; } }
  if (ks.enter) cur[13] = 1;
  if (ks.del) cur[8] = 1;
}
inline bool hit(int c) { return cur[c] && !prv[c]; }
inline bool held(int c) { return cur[c]; }

float rawTilt() {
  M5.Imu.update(); float a, b, c;
  M5.Imu.getAccel(&a, &b, &c); ax = a; ay = b; az = c;
  float v = (TILT_AXIS == 0) ? ax : (TILT_AXIS == 1) ? ay : az;
  return v * TILT_SIGN;
}
void readImu() { float r = rawTilt() - tiltBias; tilt += (r - tilt) * 0.3f; }
void calibrate() {
  float s = 0; int n = 0; uint32_t t = millis();
  while (millis() - t < 250) { s += rawTilt(); n++; delay(5); }
  tiltBias = s / max(n, 1); tilt = 0;
}

// ---------- Время ----------
uint32_t epochNow() {
  if (rtcOk) {
    auto d = M5.Rtc.getDateTime();
    struct tm t = {};
    t.tm_year = d.date.year - 1900; t.tm_mon = d.date.month - 1; t.tm_mday = d.date.date;
    t.tm_hour = d.time.hours; t.tm_min = d.time.minutes; t.tm_sec = d.time.seconds;
    return (uint32_t)mktime(&t);
  }
  return fallbackBase + (millis() - bootMs) / 1000;
}
void initTime() {
  rtcOk = false;
  if (M5.Rtc.isEnabled()) { auto d = M5.Rtc.getDateTime(); if (d.date.year >= 2024) rtcOk = true; }
  bootMs = millis();
  fallbackBase = P.lastEpoch ? P.lastEpoch : 12 * 3600;
}
int daysInMonth(int year, int month) {
  static const uint8_t md[] = {31,28,31,30,31,30,31,31,30,31,30,31};
  if (month == 2 && ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0)) return 29;
  return md[constrain(month, 1, 12) - 1];
}
void beginTimeEdit() {
  uint32_t e = epochNow(); time_t stamp = (time_t)e; struct tm t = {};
  if (e >= 1704067200UL) localtime_r(&stamp, &t);
  else { t.tm_year = 126; t.tm_mon = 0; t.tm_mday = 1; t.tm_hour = 12; }
  editYear = constrain(t.tm_year + 1900, 2024, 2099);
  editMonth = constrain(t.tm_mon + 1, 1, 12);
  editDay = constrain(t.tm_mday, 1, daysInMonth(editYear, editMonth));
  editHour = constrain(t.tm_hour, 0, 23); editMinute = constrain(t.tm_min, 0, 59); editSecond = constrain(t.tm_sec, 0, 59);
  timeField = 0; scr = S_TIMESET;
}
void adjustTimeField(int delta) {
  switch (timeField) {
    case 0: editDay = (editDay - 1 + delta + daysInMonth(editYear, editMonth)) % daysInMonth(editYear, editMonth) + 1; break;
    case 1: editMonth = (editMonth - 1 + delta + 12) % 12 + 1; editDay = min((int)editDay, daysInMonth(editYear, editMonth)); break;
    case 2: editYear = constrain((int)editYear + delta, 2024, 2099); editDay = min((int)editDay, daysInMonth(editYear, editMonth)); break;
    case 3: editHour = (editHour + 24 + delta) % 24; break;
    case 4: editMinute = (editMinute + 60 + delta) % 60; break;
    case 5: editSecond = (editSecond + 60 + delta) % 60; break;
  }
}
void saveManualTime() {
  struct tm t = {}; t.tm_year = editYear - 1900; t.tm_mon = editMonth - 1; t.tm_mday = editDay;
  t.tm_hour = editHour; t.tm_min = editMinute; t.tm_sec = editSecond; t.tm_isdst = -1;
  time_t stamp = mktime(&t);
  if (stamp <= 0) { toast("INVALID DATE"); return; }
  m5::rtc_datetime_t d = {};
  d.date.year = editYear; d.date.month = editMonth; d.date.date = editDay; d.date.weekDay = t.tm_wday;
  d.time.hours = editHour; d.time.minutes = editMinute; d.time.seconds = editSecond;
  if (M5.Rtc.isEnabled()) { M5.Rtc.setDateTime(d); rtcOk = true; }
  else { rtcOk = false; fallbackBase = (uint32_t)stamp; bootMs = millis(); }
  curEpoch = epochNow(); curNight = ((curEpoch / 3600) % 24 >= 22) || ((curEpoch / 3600) % 24 < 7);
  P.lastEpoch = curEpoch; prefs.putBytes("pet", &P, sizeof(P));
  scr = S_SETTINGS; listCur = 0;
}

// ---------- Сохранение / новая игра ----------
void savePet() { P.lastEpoch = epochNow(); prefs.putBytes("pet", &P, sizeof(P)); }
bool loadPet() { size_t n = prefs.getBytes("pet", &P, sizeof(P)); return n == sizeof(P) && P.ver == PETVER; }
void setEggStats() { P.hunger = P.mood = P.energy = P.hyg = P.health = 90; }
void newGame() {
  memset(&P, 0, sizeof(P)); P.ver = PETVER; P.alive = 1; P.eggCol = random(3);
  P.coins = 20; P.inv[0] = P.inv[1] = P.inv[2] = P.inv[3] = 1; setEggStats();
}
void newEgg() {
  Pet o = P; memset(&P, 0, sizeof(P)); P.ver = PETVER; P.alive = 1; P.eggCol = random(3);
  P.coins = o.coins; memcpy(P.inv, o.inv, 4); P.own = o.own; P.album = o.album;
  P.legacy = o.legacy; P.eqDeco = o.eqDeco; P.eqHat = o.eqHat; setEggStats();
}

// ---------- Симуляция жизни ----------
bool sleepingNow() { return P.alive && P.stage > 0 && P.lightOff && (curNight || P.energy < 60); }
int power() {
  int p = (int)(P.brave * 1.2f + P.sta + P.play * 0.5f + P.disc * 0.5f) + (P.stage == 3 ? 90 : P.stage == 4 ? 70 : P.stage == 2 ? 40 : 10) + (int)(P.health / 5);
  return constrain(p, 1, 500);
}
void die() {
  P.alive = 0; scr = S_DEAD;
  float t[4] = {P.glut, P.disc, P.play, P.brave}; int b = 0;
  for (int i = 1; i < 4; i++) if (t[i] > t[b]) b = i;
  P.legacy = b + 1;
  seq({{300, 250}, {240, 250}, {180, 500}});
  savePet();
}
void tickSim(float s, uint32_t e) {
  if (!P.alive) return;
  float h = s / 3600.0f;
  P.ageH += h;
  if (P.stage == 0) return;
  int hr = (e / 3600) % 24; bool night = (hr >= 22 || hr < 7);
  bool slp = P.lightOff && (night || P.energy < 60);
  P.hunger -= (slp ? 3 : 8) * h;
  P.hyg -= (2.5f + P.poops * 2.0f) * h;
  if (slp) P.energy += 22 * h; else P.energy -= (6.0f - P.sta * 0.03f) * h;
  float md = -4 * h;
  if (P.hunger < 25) md -= 6 * h;
  if (P.hyg < 25) md -= 5 * h;
  if (P.poops >= 2) md -= 6 * h;
  if (P.energy < 20) md -= 5 * h;
  if (night && !P.lightOff) md -= 6 * h;
  if (slp) md += 3 * h;
  P.mood += md;
  P.poopT += h * (1.0f + P.glut * 0.01f);
  if (P.poopT >= 1.5f) { P.poopT = 0; if (P.poops < 4 && P.hunger > 10) P.poops++; }
  P.sugar = fmaxf(0, P.sugar - h);
  if (!P.sick) {
    float risk = 0;
    if (P.poops >= 3) risk += 0.12f;
    if (P.hyg < 20) risk += 0.12f;
    if (P.sugar > 4) risk += 0.3f;
    if (P.hunger <= 0) risk += 0.1f;
    if (frand() < risk * h) { P.sick = 1; P.sicks++; }
  }
  if (P.sick) P.health -= 4 * h;
  if (P.hunger <= 0) P.health -= 8 * h;
  if (P.hyg <= 0) P.health -= 2 * h;
  if (!P.sick && P.hunger > 30 && P.hyg > 30) P.health += 3 * h;
  if (P.hunger < 15 || P.hyg < 15 || P.poops >= 3 || P.energy < 10) P.neglect += h;
  if (P.ageH > 480) P.health -= 3 * h;
  P.hunger = constrain(P.hunger, 0, 100); P.mood = constrain(P.mood, 0, 100);
  P.energy = constrain(P.energy, 0, 100); P.hyg = constrain(P.hyg, 0, 100); P.health = constrain(P.health, 0, 100);
  if (P.health <= 0) die();
}
void catchUp(uint32_t sec) {
  if (sec > 72UL * 3600) sec = 72UL * 3600;
  uint32_t e = P.lastEpoch, rem = sec;
  while (rem > 0 && P.alive) { uint32_t st = rem > 300 ? 300 : rem; tickSim(st, e + st / 2); e += st; rem -= st; }
}
void checkEvolve() {
  if (!P.alive) return;
  if (P.stage == 0 && P.ageH >= 0.1f) {
    P.stage = 1; P.species = 0; P.album |= 1u; setEggStats();
    if (P.legacy) { float* t[4] = {&P.glut, &P.disc, &P.play, &P.brave}; *t[P.legacy - 1] += 12; P.legacy = 0; }
    evoFlash = 2.5f; say("HELLO!", 3); seq({{600, 100}, {800, 100}, {1000, 200}});
  } else if (P.stage == 1 && P.ageH >= 12) {
    float t[4] = {P.glut, P.disc, P.play, P.brave}; int b = 0;
    for (int i = 1; i < 4; i++) if (t[i] > t[b] || (t[i] == t[b] && random(2))) b = i;
    P.species = 1 + b; P.stage = 2; P.album |= 1u << P.species;
    evoFlash = 2.5f; say("EVOLVED!", 3); seq({{500, 100}, {700, 100}, {900, 100}, {1200, 250}});
  } else if (P.stage == 2 && P.ageH >= 48) {
    int tn = P.species - 1, sp;
    if (P.neglect < 5 && P.sicks == 0) sp = 13;
    else if (P.neglect > 40) sp = 14;
    else sp = 5 + tn * 2 + (P.neglect < 20 ? 0 : 1);
    P.species = sp; P.stage = 3; P.album |= 1u << sp;
    evoFlash = 3.0f; say("EVOLVED!", 3); seq({{500, 100}, {700, 100}, {900, 100}, {1200, 100}, {1500, 300}});
  } else if (P.stage == 3 && P.ageH >= 288) {
    P.stage = 4; say("Getting old...", 3);
  }
}

// ---------- Рисование монстра ----------
void drawMonster(int cx, int by, int sp, int s, int expr, uint32_t fr, bool elder, bool sick, int dir, bool cosm) {
  const Sp& S = SP[sp];
  uint16_t c1 = S.c1, c2 = S.c2;
  if (sp == 0) { c1 = EGGC[P.eggCol]; c2 = blendCol(c1, 0xFFFF, 120); }
  if (elder) { c1 = blendCol(c1, COL(150,150,150), 110); c2 = blendCol(c2, COL(190,190,190), 110); }
  if (sick) c1 = blendCol(c1, COL(110,200,70), 100);
  int w, h;
  switch (S.shape) {
    case 0: w = s * 20 / 10; h = s * 16 / 10; break;
    case 1: w = s * 16 / 10; h = s * 22 / 10; break;
    case 2: w = s * 23 / 10; h = s * 15 / 10; break;
    case 3: w = s * 20 / 10; h = s * 20 / 10; break;
    default: w = s * 19 / 10; h = s * 19 / 10;
  }
  int bob = (int)(sinf(fr * 0.15f) * 1.6f);
  int cy = by - h / 2 - bob, rx = w / 2, ry = h / 2;
  uint16_t dk = scaleCol(c1, 150), dkE = COL(25, 20, 35);
  if (sp == 14) { c1 = blendCol(c1, 0xFFFF, 40); }
  // позади тела
  if (S.feat & F_TAIL) {
    int sw = (int)(sinf(fr * 0.2f) * 3), tx = cx - rx;
    canvas.fillTriangle(tx + 3, cy + ry / 2, tx - s / 2 - 4, cy + ry / 4 + sw, tx - s / 3, cy + ry - 2 + sw, dk);
  }
  if (S.feat & F_WING) {
    int wy = (int)(sinf(fr * 0.3f) * 3);
    canvas.fillTriangle(cx - rx + 2, cy - ry / 3, cx - rx - s, cy - ry / 2 + wy - 2, cx - rx + 2, cy + ry / 6, c2);
    canvas.fillTriangle(cx + rx - 2, cy - ry / 3, cx + rx + s, cy - ry / 2 + wy - 2, cx + rx - 2, cy + ry / 6, c2);
  }
  if (S.feat & F_EARS) {
    canvas.fillTriangle(cx - rx * 6 / 10, cy - ry * 7 / 10, cx - rx * 9 / 10, cy - ry - s / 3, cx - rx / 5, cy - ry * 9 / 10, dk);
    canvas.fillTriangle(cx + rx * 6 / 10, cy - ry * 7 / 10, cx + rx * 9 / 10, cy - ry - s / 3, cx + rx / 5, cy - ry * 9 / 10, dk);
  }
  if (S.feat & F_HORN) {
    uint16_t hc = COL(240, 230, 200);
    canvas.fillTriangle(cx - rx / 3, cy - ry + 2, cx - rx / 2 - 1, cy - ry - s / 2, cx - rx / 6, cy - ry + 1, hc);
    canvas.fillTriangle(cx + rx / 3, cy - ry + 2, cx + rx / 2 + 1, cy - ry - s / 2, cx + rx / 6, cy - ry + 1, hc);
  }
  if (S.feat & F_SPIKE) {
    for (int i = -1; i <= 1; i++) { int x = cx + i * rx / 2; canvas.fillTriangle(x - 3, cy - ry + 3, x, cy - ry - s / 3, x + 3, cy - ry + 3, dk); }
  }
  if (S.feat & F_LEAF) {
    canvas.drawLine(cx, cy - ry + 2, cx, cy - ry - 3, COL(60,140,60));
    canvas.fillEllipse(cx - 4, cy - ry - 4, 5, 3, COL(80,200,80));
    canvas.fillEllipse(cx + 4, cy - ry - 6, 5, 3, COL(120,220,100));
  }
  if (S.feat & F_ANT) {
    canvas.drawLine(cx, cy - ry + 1, cx + 3, cy - ry - s / 2, dk);
    canvas.fillCircle(cx + 3, cy - ry - s / 2, 2, ((fr >> 3) & 1) ? cYel : cRed);
  }
  // тело
  canvas.fillEllipse(cx - rx / 2, by - 1, s / 3 + 1, 2, dk);
  canvas.fillEllipse(cx + rx / 2, by - 1, s / 3 + 1, 2, dk);
  canvas.fillEllipse(cx, cy, rx, ry, c1);
  canvas.drawEllipse(cx, cy, rx, ry, dk);
  canvas.fillEllipse(cx, cy + ry / 3, rx * 6 / 10, ry * 5 / 10, c2);
  // глаза
  int ex = rx * 4 / 10, ey = cy - ry / 6, er = max(2, s / 5);
  bool blink = (fr % 150) < 5;
  uint16_t eyeC = (sp == 14) ? cRed : dkE;
  for (int k = -1; k <= 1; k += 2) {
    int x = cx + k * ex;
    if (expr == 3 || blink) canvas.drawFastHLine(x - er, ey, 2 * er + 1, dkE);
    else if (expr == 1 || expr == 5) {
      canvas.drawLine(x - er, ey + er / 2, x, ey - er / 2, dkE); canvas.drawLine(x, ey - er / 2, x + er, ey + er / 2, dkE);
    } else if (expr == 4) {
      canvas.drawLine(x - er, ey - er, x + er, ey + er, dkE); canvas.drawLine(x - er, ey + er, x + er, ey - er, dkE);
    } else {
      int r = (expr == 6) ? er + 1 : er;
      canvas.fillCircle(x, ey, r, 0xFFFF);
      canvas.fillCircle(x + dir, ey + 1, (expr == 6) ? 1 : max(1, er / 2 + 1), eyeC);
      if (expr == 2 || expr == 7) {
        int inner = (expr == 2) ? ey - er - 4 : ey - er, outer = (expr == 2) ? ey - er - 1 : ey - er - 3;
        if (k == -1) canvas.drawLine(x - er, outer, x + er, inner, dkE); else canvas.drawLine(x - er, inner, x + er, outer, dkE);
      }
    }
  }
  // рот
  int my = cy + ry / 3;
  if (expr == 1) { canvas.drawLine(cx - 4, my, cx - 2, my + 2, dkE); canvas.drawLine(cx - 2, my + 2, cx + 2, my + 2, dkE); canvas.drawLine(cx + 2, my + 2, cx + 4, my, dkE); canvas.fillCircle(cx - ex - 2, my - 1, 2, cPink); canvas.fillCircle(cx + ex + 2, my - 1, 2, cPink); }
  else if (expr == 2 || expr == 7) { canvas.drawLine(cx - 4, my + 2, cx - 2, my, dkE); canvas.drawLine(cx - 2, my, cx + 2, my, dkE); canvas.drawLine(cx + 2, my, cx + 4, my + 2, dkE); }
  else if (expr == 5) canvas.fillEllipse(cx, my + 1, 3, 2 + ((fr >> 2) & 1) * 2, COL(120, 30, 40));
  else if (expr == 6) canvas.drawCircle(cx, my + 1, 2, dkE);
  else if (expr == 4) { canvas.drawLine(cx - 4, my + 1, cx - 2, my - 1, dkE); canvas.drawLine(cx - 2, my - 1, cx, my + 1, dkE); canvas.drawLine(cx, my + 1, cx + 2, my - 1, dkE); canvas.drawLine(cx + 2, my - 1, cx + 4, my + 1, dkE); }
  else if (expr == 3) canvas.drawFastHLine(cx - 2, my, 5, dkE);
  else { canvas.drawLine(cx - 3, my, cx, my + 1, dkE); canvas.drawLine(cx, my + 1, cx + 3, my, dkE); }
  if ((S.feat & F_FANG) && expr != 3) {
    canvas.fillTriangle(cx - 4, my + 2, cx - 2, my + 2, cx - 3, my + 5, 0xFFFF);
    canvas.fillTriangle(cx + 2, my + 2, cx + 4, my + 2, cx + 3, my + 5, 0xFFFF);
  }
  if (S.feat & F_SPARK) {
    for (int i = 0; i < 3; i++) {
      int px = cx + (int)(sinf(fr * 0.07f + i * 2.1f) * (rx + 6)), py = cy + (int)(cosf(fr * 0.09f + i * 1.7f) * (ry + 2));
      canvas.drawPixel(px, py, 0xFFFF); canvas.drawPixel(px + 1, py, cYel); canvas.drawPixel(px, py - 1, cYel);
    }
  }
  if (sick) canvas.fillCircle(cx + rx - 2, cy - ry + 4 + ((fr >> 3) & 3), 2, COL(120, 220, 90));
  // одежда
  if (cosm && P.eqHat) {
    int top = cy - ry;
    if (P.eqHat == 1) { canvas.fillTriangle(cx - 6, top + 2, cx + 6, top + 2, cx, top - 14, cRed); canvas.fillCircle(cx, top - 14, 2, cYel); }
    else if (P.eqHat == 2) { canvas.drawCircle(cx - ex, ey, er + 2, cBlack); canvas.drawCircle(cx + ex, ey, er + 2, cBlack); canvas.drawFastHLine(cx - ex + er + 2, ey, 2 * ex - 2 * er - 4, cBlack); }
    else if (P.eqHat == 3) { canvas.fillTriangle(cx + rx / 2, top + 4, cx + rx / 2 + 8, top - 2, cx + rx / 2 + 8, top + 8, cPink); canvas.fillTriangle(cx + rx / 2, top + 4, cx + rx / 2 - 8, top - 2, cx + rx / 2 - 8, top + 8, cPink); canvas.fillCircle(cx + rx / 2, top + 4, 2, cRed); }
    else if (P.eqHat == 4) { canvas.fillRect(cx - 7, top - 4, 15, 6, cYel); canvas.fillTriangle(cx - 7, top - 4, cx - 4, top - 4, cx - 7, top - 9, cYel); canvas.fillTriangle(cx - 2, top - 4, cx + 2, top - 4, cx, top - 10, cYel); canvas.fillTriangle(cx + 4, top - 4, cx + 8, top - 4, cx + 8, top - 9, cYel); }
  }
}
void drawEgg(int cx, int by, uint16_t col, uint32_t fr, bool crack) {
  int wob = (int)(sinf(fr * 0.2f) * (crack ? 3 : 1.5f)) + (int)(wobble * sinf(fr * 0.8f));
  canvas.fillEllipse(cx + wob, by - 18, 13, 17, col);
  canvas.drawEllipse(cx + wob, by - 18, 13, 17, scaleCol(col, 150));
  canvas.fillCircle(cx + wob - 4, by - 22, 3, blendCol(col, 0xFFFF, 120));
  canvas.fillCircle(cx + wob + 4, by - 12, 2, blendCol(col, 0xFFFF, 120));
  if (crack) {
    int x = cx + wob - 6, y = by - 20;
    canvas.drawLine(x, y, x + 4, y + 4, cBlack); canvas.drawLine(x + 4, y + 4, x + 8, y, cBlack); canvas.drawLine(x + 8, y, x + 12, y + 4, cBlack);
  }
}
void drawPoop(int x, int y) {
  uint16_t b = COL(120, 75, 35);
  canvas.fillCircle(x, y, 5, b); canvas.fillCircle(x, y - 4, 4, b); canvas.fillCircle(x, y - 7, 3, b);
  canvas.drawPixel(x - 1, y - 4, 0xFFFF); canvas.drawPixel(x + 1, y - 4, 0xFFFF);
}

// ---------- Общие виджеты ----------
void drawBar(int x, int y, int w, int h, float v, uint16_t col) {
  canvas.drawRect(x, y, w, h, COL(80, 80, 90));
  int f = (int)((w - 2) * constrain(v, 0, 100) / 100);
  if (f > 0) canvas.fillRect(x + 1, y + 1, f, h - 2, col);
}
uint16_t barCol(float v) { return v > 50 ? cGrn : (v > 25 ? cYel : cRed); }
void showResult(const char* a, const char* b = "", const char* c = "", const char* d = "") {
  strncpy(resT[0], a, 33); strncpy(resT[1], b, 33); strncpy(resT[2], c, 33); strncpy(resT[3], d, 33);
  for (int i = 0; i < 4; i++) resT[i][33] = 0;
  scr = S_RESULT;
}
void drawResult() {
  canvas.fillScreen(cBg); canvas.setTextSize(1);
  canvas.setTextColor(cYel); canvas.drawCenterString(resT[0], SW / 2, 40);
  canvas.setTextColor(cWhite);
  for (int i = 1; i < 4; i++) canvas.drawCenterString(resT[i], SW / 2, 70 + i * 16);
  canvas.setTextColor(((frame >> 4) & 1) ? cWhite : cGray);
  canvas.drawCenterString("ENTER", SW / 2, 200);
}
void drawList(const char* title, char L[][28], int n, const char* hint) {
  canvas.fillScreen(cBg); canvas.setTextSize(1);
  canvas.setTextColor(cYel); canvas.drawCenterString(title, SW / 2, 4);
  int vis = 12, top = constrain(listCur - vis / 2, 0, max(0, n - vis));
  for (int i = 0; i < vis && top + i < n; i++) {
    int y = 20 + i * 16; bool sel = (top + i == listCur);
    if (sel) canvas.fillRect(2, y - 2, SW - 4, 14, COL(60, 60, 110));
    canvas.setTextColor(sel ? cWhite : COL(170, 170, 190)); canvas.drawString(L[top + i], 6, y);
  }
  canvas.setTextColor(cGray); canvas.drawCenterString(hint, SW / 2, 228);
  char b[16]; snprintf(b, sizeof(b), "$%u", (unsigned)P.coins); canvas.setTextColor(cYel); canvas.drawString(b, 2, 4);
}
void navList(int n) {
  if (hit(';')) listCur = (listCur + n - 1) % n;
  if (hit('.')) listCur = (listCur + 1) % n;
}
void msgScreen(const char* a, const char* b = "") {
  canvas.fillScreen(cBg); canvas.setTextSize(1); canvas.setTextColor(cWhite);
  canvas.drawCenterString(a, SW / 2, 100); canvas.drawCenterString(b, SW / 2, 120);
  canvas.pushSprite(0, 0);
}

// ---------- Взаимодействия ----------
void doFeed(int it) {
  if (P.hunger > 88) {
    say("No!"); voice(3); P.disc = fmaxf(0, P.disc - 2);
    if (++P.pushy >= 3) { P.mood -= 6; P.pushy = 0; say("Not hungry!"); }
    return;
  }
  P.pushy = 0;
  if (it == 1 && P.inv[0] == 0) { toast("NO MEAT - SHOP"); return; }
  if (it == 2 && P.inv[1] == 0) { toast("NO CANDY - SHOP"); return; }
  if (it == 3 && P.inv[2] == 0) { toast("NO VEGGIES - SHOP"); return; }
  if (it == 0) { P.hunger += 25; P.glut += 0.3f; }
  if (it == 1) { P.inv[0]--; P.hunger += 40; P.mood += 5; P.glut += 1; }
  if (it == 2) { P.inv[1]--; P.hunger += 10; P.mood += 22; P.glut += 3; P.sugar += 1.5f; }
  if (it == 3) { P.inv[2]--; P.hunger += 20; P.disc += 1; P.mood -= 2; }
  P.hunger = fminf(100, P.hunger); P.mood = constrain(P.mood, 0, 100);
  eatT = 1.3f; say(it == 3 ? "Ugh... ok" : "Yum!"); voice(2);
  for (int i = 0; i < 4; i++) addPt(mx + (frand() - 0.5f) * 20, GROUND - 10, (frand() - 0.5f) * 20, -20 - frand() * 20, 0.8f, 3, cYel);
}
void doClean() {
  if (P.poops == 0 && P.hyg > 90) { say("Already clean"); return; }
  P.poops = 0; P.hyg = fminf(100, P.hyg + 40);
  for (int i = 0; i < 14; i++) addPt(random(SW), 40 + random(40), 0, 60 + random(40), 1.0f, 2, cBlue);
  seq({{1200, 40}, {1500, 40}, {1800, 40}, {2100, 60}});
  say("Sparkly!");
}
void doMed() {
  if (!P.sick) { toast("NOT SICK"); return; }
  if (P.inv[3] == 0) { toast("NO PILLS - SHOP"); return; }
  P.inv[3]--; P.sick = 0; P.health = fminf(100, P.health + 15);
  say("Better!"); seq({{800, 80}, {1000, 80}, {1300, 150}});
}
void onShake() {
  if (P.stage == 0) { P.ageH += 0.004f; wobble = 3; blip(400, 30); return; }
  if (sleepingNow()) { P.lightOff = 0; P.mood -= 6; say("Zzz?!"); voice(1); return; }
  if (sulk > 0) return;
  shakeBurst++; shakeWinT = 4;
  if (shakeBurst <= 8) { P.mood = fminf(100, P.mood + 2.5f); say("Wheee!", 1.0f); for (int i = 0; i < 3; i++) addPt(mx, GROUND - 25, (frand() - 0.5f) * 60, -30 - frand() * 30, 0.7f, 3, cYel); blip(700 + shakeBurst * 60, 40); }
  else { P.mood = fmaxf(0, P.mood - 12); sulk = 45; shakeBurst = 0; say("Dizzy..."); voice(1); }
}
void startle() {
  if (P.brave > 60) { P.brave = fminf(100, P.brave + 0.5f); say("Pfft."); return; }
  scared = 2.0f; P.mood = fmaxf(0, P.mood - 4); say("!!!"); voice(1);
  for (int i = 0; i < 3; i++) addPt(mx + 8, GROUND - 40, 10, -10, 0.8f, 2, cBlue);
}
void listenMic(float dt) {
  micT -= dt;
  if (micT > 0 || !micOn) return;
  micT = 0.35f;
  if (M5.Speaker.isPlaying() || nqh < nqt) return;
  static int16_t buf[256];
  M5.Speaker.end(); M5.Mic.begin();
  if (M5.Mic.record(buf, 256, 16000)) { uint32_t t = millis(); while (M5.Mic.isRecording() && millis() - t < 80) delay(1); }
  M5.Mic.end(); M5.Speaker.begin(); M5.Speaker.setVolume(soundOn ? 140 : 0);
  long sum = 0; for (int i = 0; i < 256; i++) sum += buf[i];
  int mean = sum / 256; long sq = 0; int zc = 0, prev = buf[0] - mean;
  for (int i = 0; i < 256; i++) { int v = buf[i] - mean; sq += (long)v * v; if ((v > 0) != (prev > 0)) zc++; prev = v; }
  float rms = sqrtf(sq / 256.0f), freq = zc * 16000.0f / 256 / 2;
  bool whistle = rms > MIC_WHISTLE && freq > 900 && freq < 3800;
  if (whistle) { if (++whistleN >= 3) { whistleN = 0; comeT = 3; targetX = 67; say("?", 1.5f); P.mood = fminf(100, P.mood + 3); P.disc = fminf(100, P.disc + 0.3f); voice(0); } }
  else { whistleN = 0; if (rms > MIC_LOUD) startle(); }
}

// ---------- События ----------
void spawnEvent() {
  int r = random(4);
  ev = (r == 0) ? EV_STORM : (r == 1) ? EV_VISIT : (r == 2) ? EV_GIFT : EV_RARE;
  comfort = 0;
  if (ev == EV_STORM) { evT = 15; toast("STORM! PET HIM"); }
  else if (ev == EV_VISIT) { evT = 20; visSp = 1 + random(4); toast("VISITOR! ENTER"); blip(1200, 80); }
  else if (ev == EV_GIFT) { evT = 25; toast("A GIFT! ENTER"); blip(1400, 80); }
  else { evT = 7; toast("RARE BIRD! ENTER"); blip(1800, 80); }
}
void updateEvents(float dt) {
  evNextT -= dt;
  if (evNextT <= 0) { evNextT = 1200; if (ev == 0 && P.stage >= 1 && !sleepingNow() && random(100) < 45) spawnEvent(); }
  flashT = fmaxf(0, flashT - dt);
  if (ev == 0) return;
  evT -= dt;
  if (ev == EV_STORM) {
    if (random(100) < 2) { flashT = 0.08f; seq({{90, 220}}); if (P.brave < 50) { scared = 1.0f; } }
    if (held(' ') && !sulk) { comfort += dt; P.mood = fminf(100, P.mood + 3 * dt); }
    else if (P.brave < 50) P.mood = fmaxf(0, P.mood - 1.5f * dt);
    if (evT <= 0) { if (comfort < 3 && P.brave < 50) { P.mood = fmaxf(0, P.mood - 8); say("Scary..."); } else say("Phew!"); ev = 0; }
  } else if (ev == EV_VISIT) {
    if (hit(13)) {
      if (P.mood > 45) { P.coins += 8; P.mood = fminf(100, P.mood + 8); P.play += 2; say("Fun!"); voice(0); for (int i = 0; i < 4; i++) addPt(mx + random(30) - 15, GROUND - 30, 0, -25, 1.2f, 0, cRed); }
      else say("Not now"); ev = 0;
    } else if (evT <= 0) ev = 0;
  } else if (ev == EV_GIFT) {
    if (hit(13)) {
      int r = random(100);
      if (r < 55) { int c = 10 + random(21); P.coins += c; char b[32]; snprintf(b, sizeof(b), "+%d COINS!", c); toast(b); }
      else if (r < 70) { P.inv[1] = min(9, P.inv[1] + 2); toast("+2 CANDY"); }
      else if (r < 85) { P.inv[0] = min(9, P.inv[0] + 2); toast("+2 MEAT"); }
      else { P.inv[3] = min(9, P.inv[3] + 1); toast("+1 PILL"); }
      seq({{1000, 60}, {1300, 60}, {1700, 120}}); ev = 0;
    } else if (evT <= 0) ev = 0;
  } else if (ev == EV_RARE) {
    float p = 1.0f - evT / 7.0f; int bxp = (int)(-12 + p * (SW + 24));
    if (hit(13)) { if (bxp > 40 && bxp < 95) { P.coins += 30; P.mood = fminf(100, P.mood + 10); toast("CAUGHT! +30"); seq({{1500, 80}, {1900, 80}, {2400, 150}}); } else toast("MISSED!"); ev = 0; }
    else if (evT <= 0) ev = 0;
  }
}

// ---------- Фон и главный экран ----------
void drawBg() {
  int d = P.eqDeco; bool night = curNight;
  uint16_t top, bot, gr, gr2;
  if (d == 0) { top = COL(100,185,255); bot = COL(190,232,255); gr = COL(70,165,75); gr2 = COL(50,135,60); }
  else if (d == 1) { top = COL(120,200,255); bot = COL(200,235,255); gr = COL(235,215,150); gr2 = COL(215,190,120); }
  else if (d == 2) { top = COL(5,5,20); bot = COL(25,15,50); gr = COL(110,110,125); gr2 = COL(85,85,100); }
  else { top = COL(40,28,24); bot = COL(70,50,42); gr = COL(95,72,58); gr2 = COL(75,55,45); }
  if (night) { top = scaleCol(top, 110); bot = scaleCol(bot, 110); gr = scaleCol(gr, 130); gr2 = scaleCol(gr2, 130); }
  for (int i = 0; i < 6; i++) {
    int y0 = 28 + i * (GROUND - 28) / 6, y1 = 28 + (i + 1) * (GROUND - 28) / 6;
    canvas.fillRect(0, y0, SW, y1 - y0, blendCol(top, bot, i * 256 / 5));
  }
  if (d == 1) canvas.fillRect(0, GROUND - 14, SW, 14, night ? COL(15,50,90) : COL(40,120,200));
  canvas.fillRect(0, GROUND, SW, 186 - GROUND, gr);
  for (int x = 0; x < SW; x += 9) canvas.drawFastHLine(x, GROUND + 6 + (x % 3) * 5, 4, gr2);
  if (d == 2 || night) for (int i = 0; i < 14; i++) canvas.drawPixel((i * 53 + 7) % SW, 30 + (i * 29) % 90, 0xFFFF);
  if (d == 0 || d == 1) {
    if (night) { canvas.fillCircle(112, 48, 9, COL(235,235,215)); canvas.fillCircle(116, 45, 8, scaleCol(top, 256)); }
    else canvas.fillCircle(112, 48, 9, COL(255,230,90));
  }
  if (d == 3) for (int i = 0; i < 6; i++) canvas.fillTriangle(i * 24 + 4, 28, i * 24 + 16, 28, i * 24 + 10, 38 + (i * 7) % 14, COL(55,40,35));
}
int curExpr() {
  if (sleepingNow()) return 3;
  if (P.sick) return 4;
  if (scared > 0) return 6;
  if (tantrum > 0) return 7;
  if (eatT > 0) return 5;
  if (sulk > 0) return 2;
  if (petHeld || P.mood > 70) return 1;
  if (P.mood < 30 || P.hunger < 20) return 2;
  return 0;
}
void drawHud() {
  canvas.fillRect(0, 0, SW, 28, cHud);
  canvas.setTextSize(1);
  const char* lb[4] = {"FOOD", "JOY", "NRG", "CLN"};
  float vv[4] = {P.hunger, P.mood, P.energy, P.hyg};
  for (int i = 0; i < 4; i++) { canvas.setTextColor(cGray); canvas.drawString(lb[i], i * 34 + 2, 1); drawBar(i * 34 + 1, 10, 32, 6, vv[i], barCol(vv[i])); }
  char b[40];
  snprintf(b, sizeof(b), "$%u HP%d %s %dd", (unsigned)P.coins, (int)P.health, STAGE_N[P.stage], (int)(P.ageH / 24));
  canvas.setTextColor(P.health < 30 ? cRed : cWhite); canvas.drawString(b, 2, 19);
  // нижнее меню
  canvas.fillRect(0, 186, SW, 54, cHud);
  const char* mn[8] = {"1FED", "2PLY", "3CLN", "4LGT", "5MED", "6SHP", "7ALB", "8LNK"};
  for (int i = 0; i < 8; i++) {
    int x = (i % 4) * 34 + 1, y = 196 + (i / 4) * 22;
    uint16_t bg = COL(50, 50, 90);
    if (i == 3 && P.lightOff) bg = COL(110, 90, 30);
    if (i == 4 && P.sick) bg = ((frame >> 3) & 1) ? COL(150, 30, 30) : COL(90, 20, 20);
    canvas.fillRoundRect(x, y, 32, 19, 3, bg);
    canvas.setTextColor(cWhite); canvas.drawCenterString(mn[i], x + 16, y + 6);
  }
  canvas.setTextColor(toastT > 0 ? cYel : cGray);
  canvas.drawCenterString(toastT > 0 ? toastTxt : "SPC pet X scold I info", SW / 2, 187);
}
void drawEventsBack() {
  if (ev == EV_VISIT) {
    drawMonster(108, GROUND + 8, visSp, 8, 1, frame, false, false, -1, false);
    canvas.fillRoundRect(86, GROUND - 40, 30, 12, 3, 0xFFFF); canvas.setTextColor(cBlack); canvas.drawString("hi!", 94, GROUND - 38);
  } else if (ev == EV_GIFT) {
    int by = GROUND + 4 + (int)(sinf(frame * 0.2f) * 2);
    canvas.fillRect(92, by - 14, 18, 14, cRed); canvas.fillRect(99, by - 14, 4, 14, cYel); canvas.fillRect(92, by - 8, 18, 3, cYel);
    canvas.fillTriangle(101, by - 14, 95, by - 20, 101, by - 17, cYel); canvas.fillTriangle(101, by - 14, 107, by - 20, 101, by - 17, cYel);
  }
}
void drawEventsFront() {
  if (ev == EV_STORM) {
    for (int y = 28; y < 186; y += 2) canvas.drawFastHLine(0, y, SW, COL(0, 0, 30));
    for (int i = 0; i < 26; i++) { int x = random(SW), y = 28 + random(150); canvas.drawLine(x, y, x - 2, y + 6, COL(150, 170, 255)); }
    if (flashT > 0) canvas.fillRect(0, 28, SW, 158, 0xFFFF);
  } else if (ev == EV_RARE) {
    float p = 1.0f - evT / 7.0f; int bxp = (int)(-12 + p * (SW + 24)), byp = 70 + (int)(sinf(p * 9) * 12);
    int wy = (int)(sinf(frame * 0.5f) * 5);
    canvas.fillTriangle(bxp - 2, byp, bxp - 9, byp - 8 + wy, bxp + 3, byp - 2, COL(255, 240, 120));
    canvas.fillEllipse(bxp, byp, 7, 4, cYel); canvas.fillTriangle(bxp + 6, byp - 1, bxp + 11, byp + 1, bxp + 6, byp + 2, cRed); canvas.drawPixel(bxp + 3, byp - 1, cBlack);
    for (int i = 0; i < 3; i++) canvas.drawPixel(bxp - 10 - i * 4, byp + (i % 2) * 2, 0xFFFF);
  }
}
void drawMain() {
  drawBg();
  for (int i = 0; i < P.poops; i++) drawPoop(16 + i * 30 + (i & 1) * 6, GROUND + 16);
  drawEventsBack();
  if (P.stage == 0) drawEgg((int)mx, GROUND + 8, EGGC[P.eggCol], frame, P.ageH > 0.06f);
  else drawMonster((int)mx, GROUND + 8, P.species, STAGE_S[P.stage], curExpr(), frame, P.stage == 4, P.sick, dirv, true);
  if (P.own & 1) { canvas.fillCircle((int)bx, GROUND + 12, 5, cRed); canvas.fillRect((int)bx - 5, GROUND + 11, 10, 2, 0xFFFF); }
  for (auto& p : pts) {
    if (p.life <= 0) continue;
    int x = (int)p.x, y = (int)p.y;
    if (p.t == 0) { canvas.fillCircle(x - 2, y, 2, cRed); canvas.fillCircle(x + 2, y, 2, cRed); canvas.fillTriangle(x - 4, y + 1, x + 4, y + 1, x, y + 6, cRed); }
    else if (p.t == 1) { canvas.setTextColor(0xFFFF); canvas.drawString("z", x, y); }
    else if (p.t == 2) { canvas.fillCircle(x, y, 2, p.col); canvas.drawPixel(x, y - 3, p.col); }
    else { canvas.drawPixel(x, y, p.col); canvas.drawPixel(x + 1, y, p.col); canvas.drawPixel(x, y + 1, p.col); }
  }
  drawEventsFront();
  if (sleepingNow() || P.lightOff) for (int y = 28; y < 186; y += 2) canvas.drawFastHLine(0, y, SW, 0);
  if (evoFlash > 0 && ((frame >> 1) & 1)) canvas.fillRect(0, 28, SW, 158, COL(255, 255, 220));
  if (bubT > 0) {
    int w = strlen(bub) * 6 + 8, bxx = constrain((int)mx - w / 2, 2, SW - w - 2);
    canvas.fillRoundRect(bxx, 34, w, 14, 4, 0xFFFF); canvas.setTextColor(cBlack); canvas.drawString(bub, bxx + 4, 38);
  }
  if ((frame >> 5) & 1) { canvas.setTextColor(rtcOk ? cGray : cRed); canvas.drawString(rtcOk ? "9 SETTINGS" : "TIME NOT SET - 9", 4, 50); }
  drawHud();
}

void updateMain(float dt) {
  readImu();
  petHeld = false;
  float mag = sqrtf(ax * ax + ay * ay + az * az);
  shakeCd = fmaxf(0, shakeCd - dt);
  if (fabsf(mag - 1.0f) > 0.7f && shakeCd <= 0) { shakeCd = 0.2f; onShake(); }
  shakeWinT -= dt; if (shakeWinT <= 0) shakeBurst = 0;
  bubT = fmaxf(0, bubT - dt); toastT = fmaxf(0, toastT - dt);
  scared = fmaxf(0, scared - dt); comeT = fmaxf(0, comeT - dt); eatT = fmaxf(0, eatT - dt);
  sulk = fmaxf(0, sulk - dt); wobble = fmaxf(0, wobble - dt * 3); evoFlash = fmaxf(0, evoFlash - dt);
  ballCd = fmaxf(0, ballCd - dt);
  bool alive = P.alive && P.stage >= 1, slp = sleepingNow();

  // гладить
  if (held(' ') && alive && !slp) {
    petHeld = true;
    if (sulk > 0) sulk = fmaxf(0, sulk - 3 * dt); else P.mood = fminf(100, P.mood + 6 * dt);
    petT -= dt; purrT -= dt;
    if (petT <= 0) { petT = 0.45f; addPt(mx + random(20) - 10, GROUND - 40, 0, -18, 1.2f, 0, cRed); }
    if (purrT <= 0) { purrT = 0.16f; if (soundOn) M5Cardputer.Speaker.tone(70 + random(30), 140, 1, true); }
  }
  // кнопки
  if (hit('9')) { scr = S_SETTINGS; listCur = 0; return; }
  if (hit('c')) { calibrate(); toast("TILT ZEROED"); }
  if (hit('m')) { micOn = !micOn; toast(micOn ? "MIC ON" : "MIC OFF"); }
  if (hit('i')) { scr = S_INFO; return; }
  if (hit('7')) { scr = S_ALBUM; return; }
  if (hit('6')) { scr = S_SHOP; listCur = 0; return; }
  if (hit('8')) { scr = S_LINK; listCur = 0; return; }
  if (alive) {
    if (hit('1')) { if (slp) toast("HE IS SLEEPING"); else { scr = S_FEED; listCur = 0; return; } }
    if (hit('2')) {
      if (slp) toast("HE IS SLEEPING"); else if (P.sick) toast("HE IS SICK"); else if (P.energy < 15) toast("TOO TIRED");
      else { scr = S_GAME; listCur = 0; return; }
    }
    if (hit('3')) doClean();
    if (hit('4')) { P.lightOff = !P.lightOff; toast(P.lightOff ? "LIGHTS OFF" : "LIGHTS ON"); blip(500, 40); }
    if (hit('5')) doMed();
    if (hit('x')) {
      if (tantrum > 0) { tantrum = 0; P.disc = fminf(100, P.disc + 6); P.mood = fmaxf(0, P.mood - 3); say("Sorry..."); voice(1); }
      else { say("Why?!"); P.mood = fmaxf(0, P.mood - 4); P.disc = fmaxf(0, P.disc - 1); }
    }
    // каприз
    if (tantrum > 0) { tantrum -= dt; if (tantrum <= 0) { P.neglect += 1; P.mood = fmaxf(0, P.mood - 3); } }
    else if (!slp && P.mood < 35 && random(1000) < 12) { tantrum = 12; say("!!!"); voice(3); }
  }
  // движение
  if (alive && !slp) {
    wanderT -= dt;
    if (wanderT <= 0) { wanderT = 2 + frand() * 4; targetX = 20 + random(95); }
    if ((P.own & 1) && P.energy > 20 && comeT <= 0) targetX = bx;
    float spd = constrain((targetX - mx) * 1.2f, -30, 30) * (P.stage == 1 ? 0.7f : 1.0f);
    if (scared > 0) spd = (mx < 67 ? -50 : 50);
    mvx = spd + tilt * 220;
    if (fabsf(mvx) > 4) dirv = mvx > 0 ? 1 : -1;
    mx = constrain(mx + mvx * dt, 20, 115);
    // мяч
    if (P.own & 1) {
      bvx += tilt * 300 * dt; bvx *= (1.0f - 0.6f * dt);
      bx += bvx * dt;
      if (bx < 8) { bx = 8; bvx = -bvx * 0.7f; } if (bx > 127) { bx = 127; bvx = -bvx * 0.7f; }
      if (fabsf(mx - bx) < 14 && ballCd <= 0) {
        ballCd = 1.5f; bvx += dirv * 90; P.mood = fminf(100, P.mood + 1.5f); P.play = fminf(100, P.play + 0.5f);
        if (random(3) == 0) addPt(mx, GROUND - 30, 0, -20, 1.0f, 0, cRed);
        blip(900, 30);
      }
    }
  }
  if (slp && (frame % 45) == 0) addPt(mx + 10, GROUND - 25, 6, -12, 2.2f, 1, 0);
  // каждую секунду реального времени
  for (auto& p : pts) { if (p.life > 0) { p.life -= dt; p.x += p.vx * dt; p.y += p.vy * dt; } }
  updateEvents(dt);
  if (alive && !slp) listenMic(dt);
}

// ---------- Меню: еда / игры / магазин ----------
void screenFeed() {
  char L[4][28];
  snprintf(L[0], 28, "RICE      free +25");
  snprintf(L[1], 28, "MEAT   x%d +40", P.inv[0]);
  snprintf(L[2], 28, "CANDY  x%d joy+", P.inv[1]);
  snprintf(L[3], 28, "VEGGIE x%d +20", P.inv[2]);
  navList(4); drawList("FEED", L, 4, "ENTER eat  DEL back");
  if (hit(13)) { doFeed(listCur); scr = S_MAIN; }
  if (hit(8)) scr = S_MAIN;
}

// ---- мини-игра CATCH ----
struct Fall { float x, y, vy; uint8_t t; bool on; };
Fall fl[12]; float gx, gT, gSp; int gScore, gHP; uint8_t gFace; float gFaceT;
void finishGame(int coins, float play, float brave, float sta, int score, const char* name) {
  P.coins += coins; P.play = fminf(100, P.play + play); P.brave = fminf(100, P.brave + brave); P.sta = fminf(100, P.sta + sta);
  P.energy = fmaxf(0, P.energy - 10); P.hunger = fmaxf(0, P.hunger - 8); P.mood = fminf(100, P.mood + 8);
  char a[34], b[34]; snprintf(a, 34, "SCORE %d", score); snprintf(b, 34, "+%d COINS", coins);
  showResult(name, a, b, "GREAT WORK!");
  seq({{900, 80}, {1200, 80}, {1600, 150}}); savePet();
}
void catchStart() { memset(fl, 0, sizeof(fl)); gx = SW / 2; gT = 30; gSp = 0.5f; gScore = 0; gHP = 3; gFace = 0; gFaceT = 0; scr = S_CATCH; calibrate(); }
void screenCatch(float dt) {
  readImu();
  float v = tilt * TILT_SENS * 1.2f;
  if (held(',')) v -= 130; if (held('/')) v += 130;
  gx = constrain(gx + v * dt, 12, 123);
  gT -= dt; gSp -= dt; gFaceT = fmaxf(0, gFaceT - dt);
  if (gSp <= 0) {
    gSp = fmaxf(0.22f, 0.55f - (30 - gT) * 0.012f);
    for (auto& f : fl) if (!f.on) { int r = random(100); f = {(float)random(8, 127), -6, 60 + (30 - gT) * 2.5f, (uint8_t)(r < 62 ? 0 : (r < 75 ? 1 : 2)), true}; break; }
  }
  for (auto& f : fl) {
    if (!f.on) continue;
    f.y += f.vy * dt;
    if (f.y > 196 && f.y < 218 && fabsf(f.x - gx) < 13) {
      f.on = false;
      if (f.t == 0) { gScore++; blip(900, 40); gFace = 1; } else if (f.t == 1) { gScore += 3; blip(1500, 50); gFace = 1; } else { gHP--; blip(150, 150); gFace = 6; }
      gFaceT = 0.4f;
    } else if (f.y > 240) f.on = false;
  }
  // рисуем
  for (int i = 0; i < 8; i++) canvas.fillRect(0, i * 30, SW, 30, blendCol(COL(20, 20, 60), COL(80, 40, 90), i * 36));
  for (auto& f : fl) {
    if (!f.on) continue;
    int x = (int)f.x, y = (int)f.y;
    if (f.t == 0) { canvas.fillCircle(x, y, 5, cRed); canvas.drawLine(x, y - 5, x + 2, y - 8, cGrn); }
    else if (f.t == 1) { canvas.fillTriangle(x, y - 6, x - 5, y + 4, x + 5, y + 4, cYel); canvas.fillTriangle(x, y + 6, x - 5, y - 2, x + 5, y - 2, cYel); }
    else { canvas.fillCircle(x, y, 5, 0x2104); canvas.drawCircle(x, y, 5, cGray); canvas.drawLine(x + 2, y - 4, x + 4, y - 8, cYel); }
  }
  drawMonster((int)gx, 232, P.species, STAGE_S[P.stage] * 7 / 10, gFaceT > 0 ? gFace : 0, frame, false, false, v > 0 ? 1 : -1, true);
  canvas.setTextSize(1); canvas.setTextColor(cWhite);
  char b[32]; snprintf(b, 32, "SCORE %d  T %d", gScore, (int)gT + 1); canvas.drawString(b, 3, 3);
  for (int i = 0; i < gHP; i++) canvas.fillCircle(SW - 10 - i * 12, 8, 4, cRed);
  if (gT <= 0 || gHP <= 0) finishGame(gScore / 2 + 1, 3, 0, 0, gScore, "CATCH");
}

// ---- мини-игра RPS ----
int rMy, rEn, rW, rL, rRound, rPhase, rLast, rRes; float rT;
void rpsStart() { rW = rL = rRound = 0; rPhase = 0; rLast = -1; rMy = rEn = 0; rRes = 0; scr = S_RPS; }
int rpsAI() {
  int r = random(100);
  if (P.brave > P.disc && r < 35) return 0;
  if (P.disc > 40 && rLast >= 0 && r < 45) return (rLast + 1) % 3;
  return random(3);
}
void screenRps(float dt) {
  if (rPhase == 0) {
    int c = -1;
    if (hit('1')) c = 0; if (hit('2')) c = 1; if (hit('3')) c = 2;
    if (c >= 0) {
      rMy = c; rEn = rpsAI(); rLast = c; rRound++;
      rRes = (rMy == rEn) ? 0 : (((rMy - rEn + 3) % 3 == 1) ? 1 : -1);
      if (rRes == 1) { rW++; blip(1400, 100); } else if (rRes == -1) { rL++; blip(250, 150); } else blip(700, 60);
      rPhase = 1; rT = 1.4f;
    }
  } else if (rPhase == 1) {
    rT -= dt;
    if (rT <= 0) rPhase = (rW >= 3 || rL >= 3 || rRound >= 5) ? 2 : 0;
  } else if (hit(13)) {
    int coins = rW * 5 + (rW > rL ? 10 : 0);
    P.mood = fminf(100, P.mood + (rW > rL ? 4 : -8));   // finishGame добавит +8
    finishGame(coins, 2, rW, 0, rW, rW > rL ? "YOU WIN!" : "YOU LOSE");
    return;
  }
  const char* nm[3] = {"ROCK", "PAPER", "SCISSORS"};
  canvas.fillScreen(COL(30, 20, 50)); canvas.setTextSize(1);
  int ex = (rPhase >= 1) ? (rRes == -1 ? 1 : (rRes == 1 ? 2 : 0)) : 0;
  drawMonster(67, 90, P.species, STAGE_S[P.stage], ex, frame, false, false, 1, true);
  canvas.setTextColor(cYel);
  char b[32]; snprintf(b, 32, "YOU %d - %d MONSTER  R%d", rW, rL, rRound); canvas.drawCenterString(b, SW / 2, 6);
  canvas.setTextSize(2);
  if (rPhase >= 1) {
    canvas.setTextColor(cRed); canvas.drawCenterString(nm[rEn], SW / 2, 110);
    canvas.setTextColor(cBlue); canvas.drawCenterString(nm[rMy], SW / 2, 140);
    canvas.setTextColor(rRes == 1 ? cGrn : (rRes == -1 ? cRed : cYel)); canvas.drawCenterString(rRes == 1 ? "WIN" : (rRes == -1 ? "LOSE" : "DRAW"), SW / 2, 170);
  } else { canvas.setTextColor(cWhite); canvas.drawCenterString("CHOOSE!", SW / 2, 120); }
  canvas.setTextSize(1); canvas.setTextColor(cWhite);
  canvas.drawCenterString("1 ROCK  2 PAPER  3 SCISSORS", SW / 2, 215);
  if (rPhase == 2) { canvas.setTextColor(cYel); canvas.drawCenterString("ENTER", SW / 2, 228); }
}

// ---- мини-игра RUN ----
struct Obs { float y; int lane; bool on; };
Obs ob[8]; int rl; float rlx, rTm, rSpawn, laneCd; int rScore, rHP;
const int LANEX[3] = {23, 67, 112};
void runStart() { memset(ob, 0, sizeof(ob)); rl = 1; rlx = LANEX[1]; rTm = 30; rSpawn = 0.5f; rScore = 0; rHP = 3; laneCd = 0; scr = S_RUN; calibrate(); }
void screenRun(float dt) {
  readImu();
  laneCd -= dt;
  if (hit(',') && rl > 0) rl--; if (hit('/') && rl < 2) rl++;
  if (laneCd <= 0) { if (tilt > 0.28f && rl < 2) { rl++; laneCd = 0.3f; } else if (tilt < -0.28f && rl > 0) { rl--; laneCd = 0.3f; } }
  rlx += (LANEX[rl] - rlx) * fminf(1.0f, dt * 14);
  rTm -= dt; rSpawn -= dt;
  float spd = 100 + (30 - rTm) * 4;
  if (rSpawn <= 0) {
    rSpawn = fmaxf(0.35f, 0.9f - (30 - rTm) * 0.02f);
    for (auto& o : ob) if (!o.on) { o = {-10, (int)random(3), true}; break; }
  }
  for (auto& o : ob) {
    if (!o.on) continue;
    o.y += spd * dt;
    if (o.y > 196 && o.y < 232 && o.lane == rl) { o.on = false; rHP--; blip(150, 150); }
    else if (o.y > 245) { o.on = false; rScore += 2; }
  }
  rScore += 0; 
  for (int i = 0; i < 8; i++) canvas.fillRect(0, i * 30, SW, 30, blendCol(COL(30, 90, 60), COL(10, 40, 30), i * 36));
  canvas.drawFastVLine(45, 0, SH, COL(60, 130, 90)); canvas.drawFastVLine(90, 0, SH, COL(60, 130, 90));
  for (auto& o : ob) { if (!o.on) continue; int x = LANEX[o.lane], y = (int)o.y; canvas.fillRoundRect(x - 10, y - 8, 20, 16, 3, COL(120, 90, 60)); canvas.drawRoundRect(x - 10, y - 8, 20, 16, 3, COL(70, 50, 30)); canvas.drawLine(x - 7, y - 4, x + 7, y + 4, COL(70, 50, 30)); }
  drawMonster((int)rlx, 232, P.species, STAGE_S[P.stage] * 7 / 10, 1, frame, false, false, 1, true);
  canvas.setTextSize(1); canvas.setTextColor(cWhite);
  char b[32]; snprintf(b, 32, "SCORE %d  T %d", rScore, (int)rTm + 1); canvas.drawString(b, 3, 3);
  for (int i = 0; i < rHP; i++) canvas.fillCircle(SW - 10 - i * 12, 8, 4, cRed);
  if (rTm <= 0 || rHP <= 0) { finishGame(rScore / 6 + 1, 1, 1, 4, rScore, "RUN"); P.energy = fmaxf(0, P.energy - 4); }
}

void screenGame() {
  char L[3][28]; snprintf(L[0], 28, "CATCH  (play)"); snprintf(L[1], 28, "RPS    (brave)"); snprintf(L[2], 28, "RUN    (stamina)");
  navList(3); drawList("GAMES", L, 3, "ENTER play  DEL back");
  if (hit(13)) { if (listCur == 0) catchStart(); else if (listCur == 1) rpsStart(); else runStart(); }
  if (hit(8)) scr = S_MAIN;
}

void screenShop() {
  char L[13][28];
  for (int i = 0; i < 13; i++) {
    const Item& it = IT[i];
    if (it.type == 0) snprintf(L[i], 28, "%-8s $%-3d x%d", it.n, it.price, P.inv[it.slot]);
    else {
      bool own = (it.type == 3 && it.val == 0) || ((P.own >> it.slot) & 1);
      bool worn = (it.type == 2 && P.eqHat == it.val) || (it.type == 3 && P.eqDeco == it.val);
      if (it.type == 1) snprintf(L[i], 28, own ? "%-9s OWN" : "%-9s $%d", it.n, it.price);
      else if (own) snprintf(L[i], 28, "%-9s %s", it.n, worn ? "WORN" : "OWN");
      else snprintf(L[i], 28, "%-9s $%d", it.n, it.price);
    }
  }
  navList(13); drawList("SHOP", L, 13, "ENTER buy/wear DEL back");
  if (hit(13)) {
    const Item& it = IT[listCur];
    if (it.type == 0) {
      if (P.coins >= it.price && P.inv[it.slot] < 9) { P.coins -= it.price; P.inv[it.slot]++; blip(1200, 50); } else blip(200, 100);
    } else {
      bool own = (it.type == 3 && it.val == 0) || ((P.own >> it.slot) & 1);
      if (!own) { if (P.coins >= it.price) { P.coins -= it.price; P.own |= 1u << it.slot; blip(1500, 80); own = true; } else blip(200, 100); }
      else if (it.type == 2) P.eqHat = (P.eqHat == it.val) ? 0 : it.val;
      else if (it.type == 3) P.eqDeco = it.val;
      if (own && it.type == 2 && !((P.own >> it.slot) & 1)) {}
    }
    savePet();
  }
  if (hit(8)) scr = S_MAIN;
}

void screenAlbum() {
  canvas.fillScreen(cBg); canvas.setTextSize(1);
  int cnt = 0; for (int i = 0; i < 15; i++) if ((P.album >> i) & 1) cnt++;
  char b[24]; snprintf(b, 24, "ALBUM %d/15", cnt); canvas.setTextColor(cYel); canvas.drawCenterString(b, SW / 2, 4);
  for (int i = 0; i < 15; i++) {
    int x = (i % 3) * 45, y = 18 + (i / 3) * 44;
    canvas.drawRect(x + 1, y, 43, 42, COL(50, 50, 80));
    if ((P.album >> i) & 1) {
      drawMonster(x + 22, y + 30, i, 7, 1, frame, false, false, 1, false);
      canvas.setTextColor(cWhite); canvas.drawCenterString(SP[i].n, x + 22, y + 32);
    } else { canvas.setTextColor(cGray); canvas.drawCenterString("?", x + 22, y + 16); }
  }
  if (hit(8) || hit(13)) scr = S_MAIN;
}

void screenInfo() {
  canvas.fillScreen(cBg); canvas.setTextSize(1);
  char b[40];
  canvas.setTextColor(cYel);
  snprintf(b, 40, "%s  %s", P.stage == 0 ? "EGG" : SP[P.species].n, STAGE_N[P.stage]); canvas.drawCenterString(b, SW / 2, 4);
  canvas.setTextColor(cWhite);
  snprintf(b, 40, "AGE %dd %dh  HP %d", (int)(P.ageH / 24), (int)P.ageH % 24, (int)P.health); canvas.drawCenterString(b, SW / 2, 18);
  const char* nm[5] = {"GLUTTON", "DISCIPL", "PLAYFUL", "BRAVERY", "STAMINA"};
  float v[5] = {P.glut, P.disc, P.play, P.brave, P.sta};
  for (int i = 0; i < 5; i++) { canvas.setTextColor(cGray); canvas.drawString(nm[i], 4, 40 + i * 16); drawBar(56, 40 + i * 16, 74, 8, v[i], cBlue); }
  canvas.setTextColor(cWhite);
  const char* care = P.neglect < 5 ? "PERFECT" : (P.neglect < 20 ? "GOOD" : (P.neglect < 40 ? "POOR" : "AWFUL"));
  snprintf(b, 40, "CARE: %s (%.0f)", care, P.neglect); canvas.drawString(b, 4, 126);
  snprintf(b, 40, "SICK TIMES: %d  COINS: %u", P.sicks, (unsigned)P.coins); canvas.drawString(b, 4, 142);
  snprintf(b, 40, "POWER: %d", power()); canvas.drawString(b, 4, 158);
  snprintf(b, 40, "TIME %s  MIC %s", rtcOk ? "RTC" : "NOT SET", micOn ? "ON" : "OFF"); canvas.drawString(b, 4, 174);
  uint32_t e = epochNow(); snprintf(b, 40, "CLOCK %02d:%02d", (int)((e / 3600) % 24), (int)((e / 60) % 60)); canvas.drawString(b, 4, 190);
  canvas.setTextColor(cGray); canvas.drawCenterString("DEL back", SW / 2, 224);
  if (hit(8) || hit(13)) scr = S_MAIN;
}

void screenDead() {
  if (hit('9')) { scr = S_SETTINGS; listCur = 0; return; }
  canvas.fillScreen(COL(20, 20, 40));
  canvas.fillRoundRect(37, 70, 62, 90, 20, COL(140, 140, 150)); canvas.fillRect(37, 100, 62, 60, COL(140, 140, 150));
  canvas.setTextSize(2); canvas.setTextColor(cBlack); canvas.drawCenterString("R.I.P", SW / 2, 90);
  canvas.setTextSize(1); canvas.drawCenterString(P.stage == 0 ? "EGG" : SP[P.species].n, SW / 2, 120);
  char b[32]; snprintf(b, 32, "%d DAYS", (int)(P.ageH / 24)); canvas.drawCenterString(b, SW / 2, 134);
  canvas.setTextColor(cYel); canvas.drawCenterString("LEGACY EGG READY", SW / 2, 175);
  canvas.setTextColor(((frame >> 4) & 1) ? cWhite : cGray); canvas.drawCenterString("ENTER = NEW EGG", SW / 2, 200);
  if (hit(13)) { newEgg(); savePet(); scr = S_MAIN; mx = 67; }
}

// ---------- Wi-Fi: время и дуэль ----------
bool syncTime() {
  if (strlen(WIFI_SSID) == 0) { showResult("WIFI NOT SET", "Edit WIFI_SSID and", "WIFI_PASS in the code"); return false; }
  msgScreen("CONNECTING...", WIFI_SSID);
  WiFi.mode(WIFI_STA); WiFi.begin(WIFI_SSID, WIFI_PASS);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 12000) delay(100);
  if (WiFi.status() != WL_CONNECTED) { WiFi.mode(WIFI_OFF); showResult("WIFI FAILED"); return false; }
  msgScreen("GETTING TIME...");
  configTime(TZ_OFFSET_SEC, 0, "pool.ntp.org", "time.google.com");
  struct tm ti;
  if (!getLocalTime(&ti, 10000)) { WiFi.disconnect(true); WiFi.mode(WIFI_OFF); showResult("NTP FAILED"); return false; }
  m5::rtc_datetime_t d;
  d.date.year = ti.tm_year + 1900; d.date.month = ti.tm_mon + 1; d.date.date = ti.tm_mday; d.date.weekDay = ti.tm_wday;
  d.time.hours = ti.tm_hour; d.time.minutes = ti.tm_min; d.time.seconds = ti.tm_sec;
  M5.Rtc.setDateTime(d);
  WiFi.disconnect(true); WiFi.mode(WIFI_OFF);
  rtcOk = M5.Rtc.isEnabled();
  char b[32]; snprintf(b, 32, "%02d:%02d  %02d.%02d.%d", ti.tm_hour, ti.tm_min, ti.tm_mday, ti.tm_mon + 1, ti.tm_year + 1900);
  showResult(rtcOk ? "TIME SYNCED" : "NO RTC CHIP", b);
  return true;
}

struct Pkt { uint8_t magic, sp; uint16_t power; uint32_t nonce; } __attribute__((packed));
volatile bool gotPeer = false; Pkt peerPkt;
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
void onRecv(const esp_now_recv_info_t*, const uint8_t* d, int n) { if (n == (int)sizeof(Pkt) && d[0] == 0x4B) { memcpy(&peerPkt, d, n); gotPeer = true; } }
#else
void onRecv(const uint8_t*, const uint8_t* d, int n) { if (n == (int)sizeof(Pkt) && d[0] == 0x4B) { memcpy(&peerPkt, d, n); gotPeer = true; } }
#endif

void duel() {
  if (P.stage < 2) { showResult("TOO YOUNG", "Need TEEN stage or more"); return; }
  gotPeer = false;
  WiFi.mode(WIFI_STA); WiFi.disconnect();
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
  if (esp_now_init() != ESP_OK) { WiFi.mode(WIFI_OFF); showResult("ESP-NOW FAILED"); return; }
  esp_now_register_recv_cb(onRecv);
  esp_now_peer_info_t pi = {}; memset(pi.peer_addr, 0xFF, 6); pi.channel = 1; pi.encrypt = false;
  esp_now_add_peer(&pi);
  Pkt me = {0x4B, (uint8_t)P.species, (uint16_t)power(), esp_random()};
  uint8_t bc[6]; memset(bc, 0xFF, 6);
  uint32_t t0 = millis(), ts = 0; bool cancel = false;
  while (!gotPeer && millis() - t0 < 15000) {
    M5Cardputer.update(); readKeys();
    if (hit(8)) { cancel = true; break; }
    if (millis() - ts > 200) { esp_now_send(bc, (uint8_t*)&me, sizeof(me)); ts = millis(); }
    canvas.fillScreen(cBg); canvas.setTextSize(1); canvas.setTextColor(cYel);
    canvas.drawCenterString("DUEL", SW / 2, 30);
    canvas.setTextColor(cWhite); canvas.drawCenterString("Searching for a friend...", SW / 2, 60);
    canvas.drawCenterString("Both press DUEL now", SW / 2, 76);
    char b[24]; snprintf(b, 24, "%d s   DEL cancel", 15 - (int)((millis() - t0) / 1000)); canvas.drawCenterString(b, SW / 2, 100);
    drawMonster(67, 190, P.species, STAGE_S[P.stage], 7, frame, false, false, 1, true);
    canvas.pushSprite(0, 0); delay(20);
  }
  if (gotPeer) for (int i = 0; i < 5; i++) { esp_now_send(bc, (uint8_t*)&me, sizeof(me)); delay(60); }
  esp_now_deinit(); WiFi.mode(WIFI_OFF);
  if (!gotPeer) { showResult(cancel ? "CANCELLED" : "NO OPPONENT FOUND"); return; }
  Pkt pe = peerPkt;
  bool iAmA = me.nonce > pe.nonce;
  int pA = iAmA ? me.power : pe.power, pB = iAmA ? pe.power : me.power;
  uint32_t s = (me.nonce ^ pe.nonce); if (!s) s = 1;
  int a = 0, b2 = 0; bool win[3] = {0, 0, 0}; int rounds = 0;
  for (int r = 0; r < 3; r++) {
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    bool aw = (s % 1000) < (uint32_t)(1000 * pA / (pA + pB));
    win[r] = (aw == iAmA); if (aw) a++; else b2++; rounds = r + 1;
    if (a == 2 || b2 == 2) break;
  }
  int myW = 0, enW = 0;
  for (int r = 0; r < rounds; r++) {
    if (win[r]) myW++; else enW++;
    canvas.fillScreen(COL(30, 20, 50)); canvas.setTextSize(1); canvas.setTextColor(cYel);
    char bb[32]; snprintf(bb, 32, "ROUND %d", r + 1); canvas.drawCenterString(bb, SW / 2, 6);
    drawMonster(67, 95, pe.sp, 14, win[r] ? 2 : 1, frame, false, false, 1, false);
    drawMonster(67, 200, P.species, STAGE_S[P.stage], win[r] ? 1 : 2, frame, false, false, 1, true);
    canvas.setTextSize(2); canvas.setTextColor(win[r] ? cGrn : cRed); canvas.drawCenterString(win[r] ? "HIT!" : "OUCH", SW / 2, 120);
    canvas.setTextSize(1); canvas.setTextColor(cWhite); snprintf(bb, 32, "YOU %d - %d FRIEND", myW, enW); canvas.drawCenterString(bb, SW / 2, 222);
    canvas.pushSprite(0, 0); blip(win[r] ? 1200 : 250, 150); delay(1300);
  }
  bool iWin = myW > enW;
  P.coins += iWin ? 25 : 5; P.mood = constrain(P.mood + (iWin ? 15 : -5), 0, 100);
  P.brave = fminf(100, P.brave + (iWin ? 5 : 1)); P.play = fminf(100, P.play + 2); P.energy = fmaxf(0, P.energy - 10);
  char l1[34], l2[34]; snprintf(l1, 34, "%s vs %s", SP[P.species].n, SP[pe.sp].n); snprintf(l2, 34, "%d - %d  POWER %d/%d", myW, enW, me.power, pe.power);
  showResult(iWin ? "VICTORY!" : "DEFEAT", l1, l2, iWin ? "+25 COINS" : "+5 COINS");
  seq({{iWin ? 1200 : 300, 120}, {iWin ? 1600 : 220, 200}}); savePet();
}

void screenSettings() {
  char L[3][28];
  snprintf(L[0], 28, "MANUAL TIME");
  snprintf(L[1], 28, "BRIGHTNESS %3d%%", (int)displayBrightness * 100 / 255);
  snprintf(L[2], 28, "SOUND %s", soundOn ? "ON" : "OFF");
  navList(3); drawList("SETTINGS", L, 3, "ENTER select  , / adjust");
  if (listCur == 1) {
    if (hit(',')) displayBrightness = (displayBrightness > 25) ? displayBrightness - 16 : 10;
    if (hit('/')) displayBrightness = (displayBrightness < 239) ? displayBrightness + 16 : 255;
    M5Cardputer.Display.setBrightness(displayBrightness);
    prefs.putUChar("bright", displayBrightness);
  }
  if (hit(13)) {
    if (listCur == 0) beginTimeEdit();
    else if (listCur == 2) { soundOn = !soundOn; applySoundSetting(); prefs.putBool("sound", soundOn); }
  }
  if (hit(8)) scr = S_MAIN;
}
void drawEditField(int x, int y, const char* value, int width, bool selected) {
  if (selected) canvas.fillRoundRect(x - 2, y - 2, width + 4, 14, 2, COL(65, 65, 125));
  canvas.setTextColor(selected ? cYel : cWhite); canvas.drawString(value, x, y);
}
void screenTimeEdit() {
  if (hit(';')) timeField = (timeField + 5) % 6;
  if (hit('.')) timeField = (timeField + 1) % 6;
  if (hit(',')) adjustTimeField(-1);
  if (hit('/')) adjustTimeField(1);
  if (hit(13)) { saveManualTime(); return; }
  if (hit(8)) { scr = S_SETTINGS; return; }
  canvas.fillScreen(cBg); canvas.setTextSize(1);
  canvas.setTextColor(cYel); canvas.drawCenterString("MANUAL CLOCK", SW / 2, 8);
  canvas.setTextColor(cGray); canvas.drawString("DATE  DD.MM.YYYY", 8, 48);
  char b[12];
  snprintf(b, sizeof(b), "%02u", editDay); drawEditField(12, 72, b, 12, timeField == 0);
  canvas.setTextColor(cGray); canvas.drawString(".", 27, 72);
  snprintf(b, sizeof(b), "%02u", editMonth); drawEditField(36, 72, b, 12, timeField == 1);
  canvas.setTextColor(cGray); canvas.drawString(".", 51, 72);
  snprintf(b, sizeof(b), "%04u", editYear); drawEditField(60, 72, b, 24, timeField == 2);
  canvas.setTextColor(cGray); canvas.drawString("TIME  HH:MM:SS", 8, 98);
  snprintf(b, sizeof(b), "%02u", editHour); drawEditField(24, 122, b, 12, timeField == 3);
  canvas.setTextColor(cGray); canvas.drawString(":", 39, 122);
  snprintf(b, sizeof(b), "%02u", editMinute); drawEditField(49, 122, b, 12, timeField == 4);
  canvas.setTextColor(cGray); canvas.drawString(":", 64, 122);
  snprintf(b, sizeof(b), "%02u", editSecond); drawEditField(74, 122, b, 12, timeField == 5);
  canvas.setTextColor(cGray); canvas.drawCenterString("; .  SELECT FIELD", SW / 2, 170);
  canvas.drawCenterString(", /  CHANGE VALUE", SW / 2, 186);
  canvas.setTextColor(cYel); canvas.drawCenterString("ENTER SAVE", SW / 2, 210);
  canvas.setTextColor(cGray); canvas.drawCenterString("DEL BACK", SW / 2, 226);
}
void screenLink() {
  char L[2][28]; snprintf(L[0], 28, "SYNC TIME (WIFI)"); snprintf(L[1], 28, "DUEL (ESP-NOW)");
  navList(2); drawList("LINK", L, 2, "ENTER go  DEL back");
  canvas.setTextColor(rtcOk ? cGrn : cRed); canvas.setTextSize(1);
  canvas.drawString(rtcOk ? "TIME: OK" : "TIME: NOT SET", 6, 70);
  if (hit(13)) { if (listCur == 0) syncTime(); else duel(); }
  if (hit(8)) scr = S_MAIN;
}

// ---------- Setup / loop ----------
void setup() {
  auto cfg = M5.config();
  M5Cardputer.begin(cfg, true);
  M5Cardputer.Display.setRotation(ROT);
  randomSeed(esp_random());
  canvas.setColorDepth(16); canvas.createSprite(SW, SH); canvas.setTextWrap(false);
  prefs.begin("kaiju", false);
  displayBrightness = prefs.getUChar("bright", 180);
  soundOn = prefs.getBool("sound", true);
  M5Cardputer.Display.setBrightness(displayBrightness);
  applySoundSetting();
  if (!loadPet()) newGame();
  initTime();
  calibrate();
  if (rtcOk && P.lastEpoch > 0 && P.alive) {
    uint32_t now = epochNow();
    if (now > P.lastEpoch) { catchUp(now - P.lastEpoch); checkEvolve(); }
  }
  curEpoch = epochNow(); curNight = ((curEpoch / 3600) % 24 >= 22) || ((curEpoch / 3600) % 24 < 7);
  if (!P.alive) scr = S_DEAD;
  lastUs = micros();
}

void loop() {
  uint32_t t0 = micros();
  M5Cardputer.update(); readKeys();
  float dt = (t0 - lastUs) / 1e6f; lastUs = t0;
  if (dt > 0.05f) dt = 0.05f;
  frame++;
  pumpAudio();

  // время жизни идёт всегда
  acc += dt * TIME_SCALE;
  static float clockT = 0; clockT += dt;
  if (clockT >= 1.0f) {
    clockT = 0; curEpoch = epochNow(); int hr = (curEpoch / 3600) % 24; curNight = (hr >= 22 || hr < 7);
    tickSim(acc, curEpoch); acc = 0; checkEvolve();
  }
  saveT -= dt; if (saveT <= 0) { saveT = 30; savePet(); }
  if (!P.alive && scr != S_DEAD && scr != S_RESULT) scr = S_DEAD;

  switch (scr) {
    case S_MAIN: updateMain(dt); drawMain(); break;
    case S_FEED: screenFeed(); break;
    case S_GAME: screenGame(); break;
    case S_SHOP: screenShop(); break;
    case S_ALBUM: screenAlbum(); break;
    case S_LINK: screenLink(); break;
    case S_INFO: screenInfo(); break;
    case S_SETTINGS: screenSettings(); break;
    case S_TIMESET: screenTimeEdit(); break;
    case S_CATCH: screenCatch(dt); break;
    case S_RPS: screenRps(dt); break;
    case S_RUN: screenRun(dt); break;
    case S_DEAD: screenDead(); break;
    case S_RESULT: drawResult(); if (hit(13)) { scr = P.alive ? S_MAIN : S_DEAD; } break;
  }
  canvas.pushSprite(0, 0);
  uint32_t el = micros() - t0;
  if (el < 16000) delayMicroseconds(16000 - el);
}