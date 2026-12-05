// ============================================================================
//  ASTARTES ARENA v3  -  M5Stack Cardputer ADV
//  v3: режим Deathmatch (респавн, лимит 25 фрагов), Haste, Battle Suit,
//      таблица на TAB, звук по расстоянию, шаги, сохранение настроек.
//  1-бит рейкастер с упорядоченным дизерингом Байера (Mac 1-bit / Doom / Quake).
//  Warhammer 40K, 3 арены, командный дезматч 5x5, до 10 выигранных раундов.
//
//  Установка: папка AstartesArena/ , файл AstartesArena.ino
//  Библиотека: M5Cardputer (+ M5Unified, M5GFX)
//
//  УПРАВЛЕНИЕ
//   S  вперёд          Z  назад
//   A  влево           D  вправо        (в меню [T]: A/D = поворот или шаг)
//   Q / E              шаг влево / вправо  (или поворот, если A/D = шаг)
//   ; . , /            стрелки: вперёд, назад, поворот влево, поворот вправо
//   SPACE / ENTER / G0 огонь
//   1..8               оружие   ( [ ] - предыдущее / следующее )
//   M мини-карта   P палитра   ` пауза
// ============================================================================
#include <M5Cardputer.h>
#include <math.h>
#include <string.h>
#include <Preferences.h>

#define VW 240
#define VH 108
#define NC 120
#define STRIDE 30
#define MW 24
#define MH 24
#define NE 10
#define MAXIT 48
#define MAXPR 24
#define MAXFX 32
#define PI_F 3.14159265f

// ----------------------------------------------------------------------------
//  КАРТЫ (верхняя половина 24x12, нижняя - поворот на 180 градусов)
//  '#' кирпич, '%' панель с черепом, '.' пол
// ----------------------------------------------------------------------------
static const char* const HALF[3][12] = {
  { // 0  CATHEDRAL
    "########" "########" "########",
    "#......#" "........" "#......#",
    "#......#" "........" "#......#",
    "#..%%..." "........" "...%%..#",
    "#..%...." "..##...." "....%..#",
    "#......." "..#....." ".......#",
    "###.####" "........" "####.###",
    "#......." "........" ".......#",
    "#......." "...%%..." ".......#",
    "#..##..." "........" "...##..#",
    "#..#...." "........" "....#..#",
    "#......." "..#....." ".......#"
  },
  { // 1  FORGE
    "########" "########" "########",
    "#......." "........" ".......#",
    "#.%%%..." "........" "...%%%.#",
    "#.%....." "........" ".....%.#",
    "#.%....." "..####.." ".....%.#",
    "#......." "........" ".......#",
    "####.###" "........" "###.####",
    "#......." "...##..." ".......#",
    "#.%%...." "........" "....%%.#",
    "#......." "........" ".......#",
    "#...%%.." "..#....." "..%%...#",
    "#......." "...##..." ".......#"
  },
  { // 2  VOID LOCK
    "########" "########" "########",
    "#......." "........" ".......#",
    "#.######" "........" "######.#",
    "#......." "........" ".......#",
    "#.%....." "...%%..." ".....%.#",
    "#.%....." "........" ".....%.#",
    "#......." "..%..%.." ".......#",
    "#.###.##" "........" "##.###.#",
    "#......." "........" ".......#",
    "#.%.%..." ".%....%." "...%.%.#",
    "#......." "........" ".......#",
    "#..%%..." "...%%..." "...%%..#"
  }
};

enum { T_HP = 0, T_MEGA, T_SHARD, T_AR50, T_AR100, T_AMMO, T_QUAD, T_HASTE, T_SUIT, T_W = 10 };
struct IDef { int8_t x, y, t, m; };   // m=1 -> зеркально (поворот на 180)

static const IDef ID0[] = {
  {11,11,T_MEGA,0},{12,12,T_AR100,0},{11,12,T_QUAD,0},{12,1,T_HASTE,1},{9,8,T_SUIT,1},
  {14,5,T_W+4,1},{4,7,T_W+6,1},{5,5,T_W+2,1},{2,9,T_W+7,1},{21,3,T_W+5,1},{18,10,T_W+3,1},
  {7,3,T_AR50,1},{3,6,T_HP,1},{1,8,T_HP,1},{1,4,T_SHARD,1},{6,1,T_SHARD,1},{9,3,T_AMMO,1},{8,6,T_AMMO,1}
};
static const IDef ID1[] = {
  {9,11,T_MEGA,0},{14,12,T_AR100,0},{10,12,T_QUAD,0},{12,1,T_HASTE,1},{9,9,T_SUIT,1},
  {5,5,T_W+4,1},{20,9,T_W+6,1},{6,8,T_W+2,1},{14,4,T_W+7,1},{1,10,T_W+5,1},{20,10,T_W+3,1},
  {1,1,T_AR50,1},{4,6,T_HP,1},{10,5,T_HP,1},{1,3,T_SHARD,1},{6,10,T_SHARD,1},{8,2,T_SHARD,1},{9,7,T_AMMO,1}
};
static const IDef ID2[] = {
  {9,11,T_MEGA,0},{14,12,T_AR100,0},{10,12,T_QUAD,0},{12,1,T_HASTE,1},{10,10,T_SUIT,1},
  {20,4,T_W+4,1},{1,8,T_W+6,1},{12,5,T_W+2,1},{6,6,T_W+7,1},{10,9,T_W+5,1},{6,3,T_W+3,1},
  {1,5,T_AR50,1},{4,8,T_HP,1},{9,5,T_HP,1},{3,1,T_SHARD,1},{1,10,T_SHARD,1},{12,8,T_SHARD,1},
  {8,3,T_AMMO,1},{5,10,T_AMMO,1}
};

// ----------------------------------------------------------------------------
//  ТАБЛИЦЫ
// ----------------------------------------------------------------------------
static const char* const WN[8] = {"CHAINSWORD","BOLTER","COMBI-SHOTGUN","KRAK LAUNCHER","MISSILE LAUNCHER","LASCANNON","RAIL LANCE","PLASMA GUN"};
static const char* const WS[8] = {"CHN","BLT","SHG","GRN","MSL","LAS","RAIL","PLS"};
static const float WRATE[8]    = {0.40f,0.10f,1.00f,0.80f,0.80f,0.05f,1.50f,0.10f};
static const int   WPICK[8]    = {0,0,10,10,10,100,10,50};
static const int   CRATE[8]    = {0,50,5,5,5,50,5,30};
static const uint8_t WORDER[8] = {6,4,7,5,2,3,1,0};
static const float AIMERR[3]   = {0.20f,0.10f,0.04f};
static const float REACT[3]    = {0.55f,0.32f,0.15f};
static const char* const DIFFN[3] = {"NEOPHYTE","VETERAN","CAPTAIN"};
static const char* const PALN[5]  = {"AMBER","PHOSPHOR","ICE","BONE","BLOOD"};
static const char* const BN[NE]   = {"YOU","TITUS","CATO","SICARIUS","CASSIUS","KHARN","LUCIUS","TYPHUS","EREBUS","ZARAKH"};
static const char* const ITN[9]   = {"+25 HEALTH","IMPERIAL SKULL +100","BONE SHARD +5","ARMOR +50","POWER ARMOR +100","AMMO CRATE","QUAD DAMAGE!","HASTE!","BATTLE SUIT!"};

static const uint8_t BAY[4][4] = {{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
static const uint8_t SKULL[8]  = {0x3C,0x7E,0xDB,0xFF,0xE7,0x7E,0x5A,0x3C};

// иконки предметов 8x8 (0-6 предметы, 8-13 оружие 2..7)
static const uint8_t ICON[18][8] = {
  {0x18,0x18,0x18,0xFF,0xFF,0x18,0x18,0x18},
  {0x3C,0x7E,0xDB,0xFF,0x66,0x7E,0x3C,0x18},
  {0x18,0x3C,0x7E,0xFF,0x7E,0x3C,0x18,0x00},
  {0xFF,0xFF,0xFF,0x7E,0x7E,0x3C,0x18,0x00},
  {0xFF,0xC3,0xDB,0xDB,0x66,0x66,0x3C,0x18},
  {0xFF,0x81,0xBD,0xA5,0xA5,0xBD,0x81,0xFF},
  {0x10,0x92,0x54,0x38,0xFE,0x38,0x54,0x92},   // QUAD
  {0x18,0x3C,0x66,0xC3,0x18,0x3C,0x66,0xC3},   // HASTE
  {0x3C,0x7E,0xFF,0xFF,0x7E,0x7E,0x3C,0x18},   // SUIT
  {0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},
  {0x00,0x00,0x7F,0xFF,0x7F,0x38,0x30,0x00},
  {0x00,0x0E,0x1F,0xFF,0xFF,0x1F,0x0E,0x00},
  {0x18,0x3C,0x3C,0x3C,0x7E,0x7E,0x66,0x00},
  {0x0C,0x18,0x30,0x7E,0x0C,0x18,0x30,0x20},
  {0x00,0x24,0x24,0xFF,0xFF,0x24,0x24,0x00},
  {0x3C,0x7E,0xFF,0xFF,0xFF,0xFF,0x7E,0x3C}
};

// оружие от первого лица: прямоугольники (x от центра, y в кадре)
struct GR { int8_t x0, y0, x1, y1, m; };
static const GR GUNS[8][5] = {
  {{10,52,22,108,1},{22,54,26,104,2},{4,96,30,102,1},{8,102,18,108,2},{0,0,0,0,9}},
  {{-9,84,9,108,1},{-3,66,3,84,1},{-14,90,-9,104,2},{-1,62,1,66,1},{0,0,0,0,9}},
  {{-7,64,-2,90,1},{2,64,7,90,1},{-11,90,11,108,1},{-9,96,9,100,0},{0,0,0,0,9}},
  {{-8,68,8,92,1},{-13,90,13,108,2},{-10,66,10,70,1},{0,0,0,0,9},{0,0,0,0,9}},
  {{-11,56,11,92,1},{-11,70,11,74,0},{-15,92,15,108,2},{-5,52,5,56,1},{0,0,0,0,9}},
  {{-7,76,7,108,1},{-5,64,5,76,2},{-2,56,2,64,1},{-11,86,-7,104,2},{0,0,0,0,9}},
  {{-2,48,2,100,1},{-6,60,6,63,1},{-6,72,6,75,1},{-9,96,9,108,1},{0,0,0,0,9}},
  {{-10,74,10,108,1},{-6,80,6,86,2},{-4,64,4,74,1},{-2,60,2,64,2},{0,0,0,0,9}}
};

// ----------------------------------------------------------------------------
//  ТИПЫ И ГЛОБАЛЬНЫЕ ДАННЫЕ
// ----------------------------------------------------------------------------
enum { ST_MENU = 0, ST_INTRO, ST_PLAY, ST_ROUNDEND, ST_MATCHEND, ST_PAUSE };

struct Ent {
  float x, y, a, vx, vy;
  int hp, ar;
  uint8_t team, wpn, has;
  bool alive;
  int ammo[8];
  float cool, think, sT, seen, react, quad, flash, sw, walk, dodgeT, dvx, dvy, haste, suit, respT;
  float px, py, ex, ey, gx, gy, wx, wy;
  int8_t tgt, sdir;
  bool hasGoal;
  uint8_t stuck;
};
struct Item { int8_t x, y; uint8_t t; bool on; float rt; };
struct Proj { float x, y, vx, vy; uint8_t type, owner; float life, tr; bool on; };
struct Fx   { float x, y, t, dur, sz; uint8_t kind; bool on; };   // kind 0 взрыв, 1 дым, 2 искра
struct SP   { float ty, tx; uint8_t k, i; };
struct Keys {
  bool s, z, a, d, q, e, up, dn, lt, rt, fire, m, p, t, g, tab, esc, enter, del, lb, rb;
  bool n[9];
};

static Ent  E[NE];
static Item IT[MAXIT];
static int  nIt = 0;
static Proj PR[MAXPR];
static Fx   FX[MAXFX];
static SP   sps[120];

static uint8_t mp[MH][MW];
static int spA[5][2];
static uint8_t fb[STRIDE * VH];
static float zbuf[NC];
static float rowD[VH];
static uint16_t PALC[5];

static int mapId = 0, diff = 1, pal = 0, state = ST_MENU;
static int scoreA = 0, scoreB = 0, roundNo = 0, camId = 0, lastWin = -1;
static bool showMap = true, menuDirty = true, adStrafe = false;
static bool dm = false;                 // true = Deathmatch с респавном
static int fragK[NE], fragD[NE];
#define FRAGLIM 25
static float stT = 0, roundT = 120, hurtT = 0, hitT = 0, flashT = 0, recoil = 0, beamT = 0;
static float bobPh = 0, bobAmt = 0, decayT = 1, msgT = 0, tNow = 0, shake = 0, pTurn = 0;
static float hurtDirT = 0, hurtRel = 0;
static int beamKind = 0, gHor = VH / 2, gMX = 0, gMY = 0;
static char msg[40];
static uint32_t lastMs = 0;
static Keys K, KP;

M5Canvas scr(&M5Cardputer.Display);
M5Canvas hud(&M5Cardputer.Display);

#define EDGE(f) (K.f && !KP.f)

// ----------------------------------------------------------------------------
//  УТИЛИТЫ
// ----------------------------------------------------------------------------
static float rndf(float a, float b) { return a + (b - a) * (random(0, 10001) / 10000.0f); }
static float angDiff(float to, float from) {
  float d = to - from;
  while (d > PI_F) d -= 2 * PI_F;
  while (d < -PI_F) d += 2 * PI_F;
  return d;
}
static void say(const char* s, float t) {
  strncpy(msg, s, sizeof(msg) - 1);
  msg[sizeof(msg) - 1] = 0;
  msgT = t;
}
static void snd(int f, int ms) { M5Cardputer.Speaker.tone(f, ms); }
static const int WSND[8] = {300,900,200,260,180,1500,2400,1100};
static const int WDUR[8] = {60,20,90,50,80,25,120,25};
// звук с затуханием по расстоянию (отдельный канал динамика)
static void sndDist(int f, int ms, float dist) {
  if (dist > 12.0f) return;
  int vol = (int)(255.0f * (1.0f - dist / 12.0f) * 0.6f);
  M5Cardputer.Speaker.setChannelVolume(1, vol);
  M5Cardputer.Speaker.tone(f, ms, 1, true);
}

static inline bool solidAt(int cx, int cy) {
  return cx < 0 || cy < 0 || cx >= MW || cy >= MH || mp[cy][cx] != 0;
}
static inline bool blockedP(float x, float y, float r) {
  return solidAt((int)floorf(x - r), (int)floorf(y - r)) || solidAt((int)floorf(x + r), (int)floorf(y - r)) ||
         solidAt((int)floorf(x - r), (int)floorf(y + r)) || solidAt((int)floorf(x + r), (int)floorf(y + r));
}
static void moveEnt(Ent& e, float dx, float dy) {
  const float r = 0.22f;
  float nx = e.x + dx;
  if (!blockedP(nx, e.y, r)) e.x = nx;
  float ny = e.y + dy;
  if (!blockedP(e.x, ny, r)) e.y = ny;
}
// движение по Quake: ускорение к желаемой скорости + трение + инерция
static void applyMove(Ent& e, float wx, float wy, float maxsp, float dt) {
  float sp = sqrtf(e.vx * e.vx + e.vy * e.vy);
  if (sp > 0.01f) {
    float ns = sp - sp * 6.0f * dt;
    if (ns < 0) ns = 0;
    float f = ns / sp;
    e.vx *= f; e.vy *= f;
  } else { e.vx = 0; e.vy = 0; }
  float wl = sqrtf(wx * wx + wy * wy);
  if (wl > 0.01f) {
    float dx = wx / wl, dy = wy / wl;
    float ws = maxsp * fminf(wl, 1.0f);
    float cur = e.vx * dx + e.vy * dy;
    float add = ws - cur;
    if (add > 0) {
      float ac = 10.0f * maxsp * dt;
      if (ac > add) ac = add;
      e.vx += dx * ac; e.vy += dy * ac;
    }
  }
  sp = sqrtf(e.vx * e.vx + e.vy * e.vy);
  if (sp > 9.0f) { e.vx *= 9.0f / sp; e.vy *= 9.0f / sp; }
  float ox = e.x, oy = e.y;
  float mx = e.vx * dt, my = e.vy * dt;
  moveEnt(e, mx, my);
  if (fabsf(e.x - ox) < fabsf(mx) * 0.3f) e.vx *= 0.3f;
  if (fabsf(e.y - oy) < fabsf(my) * 0.3f) e.vy *= 0.3f;
  float s2 = sqrtf(e.vx * e.vx + e.vy * e.vy);
  if (s2 > 0.6f) e.walk += s2 * dt * 1.5f;
}
static void knock(int v, float dx, float dy, float mag) {
  float d = sqrtf(dx * dx + dy * dy);
  if (d < 0.001f) return;
  E[v].vx += dx / d * mag;
  E[v].vy += dy / d * mag;
}

// DDA луч. Для нормированного луча возвращает евклидово расстояние.
static float castRay(float ox, float oy, float rx, float ry, int* typ, int* sd, float* wxo) {
  int mx = (int)floorf(ox), my = (int)floorf(oy);
  float ddx = (rx == 0.0f) ? 1e30f : fabsf(1.0f / rx);
  float ddy = (ry == 0.0f) ? 1e30f : fabsf(1.0f / ry);
  int sx, sy;
  float sdx, sdy;
  if (rx < 0) { sx = -1; sdx = (ox - mx) * ddx; } else { sx = 1; sdx = (mx + 1.0f - ox) * ddx; }
  if (ry < 0) { sy = -1; sdy = (oy - my) * ddy; } else { sy = 1; sdy = (my + 1.0f - oy) * ddy; }
  int side = 0;
  for (int g = 0; g < 64; g++) {
    if (sdx < sdy) { sdx += ddx; mx += sx; side = 0; }
    else           { sdy += ddy; my += sy; side = 1; }
    if (solidAt(mx, my)) break;
  }
  float d = (side == 0) ? (sdx - ddx) : (sdy - ddy);
  gMX = mx; gMY = my;
  if (typ) *typ = (mx >= 0 && my >= 0 && mx < MW && my < MH) ? mp[my][mx] : 1;
  if (sd) *sd = side;
  if (wxo) {
    float w = (side == 0) ? (oy + d * ry) : (ox + d * rx);
    *wxo = w - floorf(w);
  }
  return d;
}
static bool los(float x0, float y0, float x1, float y1) {
  float dx = x1 - x0, dy = y1 - y0;
  float d = sqrtf(dx * dx + dy * dy);
  if (d < 0.01f) return true;
  return castRay(x0, y0, dx / d, dy / d, 0, 0, 0) >= d - 0.05f;
}

// ----------------------------------------------------------------------------
//  КАРТА / СПАВНЫ
// ----------------------------------------------------------------------------
static void addItem(int x, int y, int t) {
  if (nIt >= MAXIT || solidAt(x, y)) return;
  IT[nIt].x = x; IT[nIt].y = y; IT[nIt].t = t; IT[nIt].on = true; IT[nIt].rt = 0;
  nIt++;
}
static void buildMap(int m) {
  for (int y = 0; y < MH; y++)
    for (int x = 0; x < MW; x++) {
      char c = (y < 12) ? HALF[m][y][x] : HALF[m][23 - y][23 - x];
      mp[y][x] = (c == '#') ? 1 : (c == '%') ? 2 : 0;
    }
  nIt = 0;
  const IDef* d = (m == 0) ? ID0 : (m == 1) ? ID1 : ID2;
  int n = (m == 0) ? (int)(sizeof(ID0) / sizeof(IDef)) : (m == 1) ? (int)(sizeof(ID1) / sizeof(IDef)) : (int)(sizeof(ID2) / sizeof(IDef));
  for (int i = 0; i < n; i++) {
    addItem(d[i].x, d[i].y, d[i].t);
    if (d[i].m) addItem(MW - 1 - d[i].x, MH - 1 - d[i].y, d[i].t);
  }
}
static void buildSpawns() {
  int cand[64][2], cnt = 0;
  for (int y = 1; y <= 4; y++)
    for (int x = 1; x <= 8; x++)
      if (!mp[y][x] && cnt < 64) { cand[cnt][0] = x; cand[cnt][1] = y; cnt++; }
  if (cnt < 5) { cand[0][0] = 1; cand[0][1] = 1; cnt = 1; }
  for (int i = 0; i < 5; i++) {
    int k = (i * cnt) / 5;
    spA[i][0] = cand[k][0];
    spA[i][1] = cand[k][1];
  }
}

// ----------------------------------------------------------------------------
//  БОЙ
// ----------------------------------------------------------------------------
static void spawnFx(float x, float y, float dur, float sz, uint8_t kind = 0) {
  for (int i = 0; i < MAXFX; i++)
    if (!FX[i].on) {
      FX[i].x = x; FX[i].y = y; FX[i].t = 0; FX[i].dur = dur; FX[i].sz = sz; FX[i].kind = kind; FX[i].on = true;
      return;
    }
}

static void hurt(int v, int a, int dmg, int wp) {
  Ent& t = E[v];
  if (!t.alive || dmg <= 0) return;
  if (v != a && t.team == E[a].team) return;      // без огня по своим
  if (E[a].quad > 0) dmg *= 4;                    // Quad Damage
  if (t.suit > 0) dmg = (dmg + 1) / 2;            // Battle Suit
  if (v == a) dmg = (dmg + 1) / 2;                // самоурон вдвое меньше
  int save = (dmg * 2 + 2) / 3;                   // броня гасит 2/3
  if (save > t.ar) save = t.ar;
  t.ar -= save;
  t.hp -= dmg - save;
  if (v == 0) {
    hurtT = 0.3f; snd(120, 40);
    if (a != v) { hurtRel = angDiff(atan2f(E[a].y - t.y, E[a].x - t.x), t.a); hurtDirT = 0.6f; }
  }
  if (a == 0 && v != a) { hitT = 0.25f; snd(1800, 30); }
  if (v != 0 && v != a && t.hp > 0 && t.tgt < 0) {       // бот замечает обидчика
    t.ex = E[a].x; t.ey = E[a].y; t.seen = 3.0f; t.think = 0;
    t.a += angDiff(atan2f(E[a].y - t.y, E[a].x - t.x), t.a) * 0.6f;
  }
  if (t.hp <= 0) {
    t.hp = 0;
    t.alive = false;
    t.respT = 2.5f;
    fragD[v]++;
    if (v == a) { fragK[a]--; if (dm) { if (t.team == 0) scoreA--; else scoreB--; } }
    else { fragK[a]++; if (dm) { if (E[a].team == 0) scoreA++; else scoreB++; } }
    spawnFx(t.x, t.y, 0.55f, 1.1f);
    char b[40];
    if (v == a) snprintf(b, sizeof b, "%s SELF-DESTRUCT", BN[v]);
    else        snprintf(b, sizeof b, "%s [%s] %s", BN[a], WS[wp], BN[v]);
    say(b, 3.0f);
    if (v == 0) snd(90, 300);
  }
}

static void explode(float x, float y, float r, int dmg, int owner, int wp, float fxs) {
  spawnFx(x, y, 0.4f, fxs);
  const Ent& cm = E[camId];
  float cd = sqrtf((cm.x - x) * (cm.x - x) + (cm.y - y) * (cm.y - y));
  if (cd < 7.0f) {
    float sh = (1.0f - cd / 7.0f) * (r > 1.5f ? 4.0f : 1.5f);
    if (sh > shake) shake = sh;
    if (r > 1.5f) snd(70, 110);
  }
  for (int i = 0; i < NE; i++) {
    Ent& t = E[i];
    if (!t.alive) continue;
    float dx = t.x - x, dy = t.y - y;
    float d = sqrtf(dx * dx + dy * dy);
    if (d >= r) continue;
    if (t.suit > 0) continue;                     // Battle Suit: без урона от взрывов
    if (d > 0.45f && !los(x, y, t.x, t.y)) continue;
    int dm = (int)(dmg * (1.0f - 0.65f * d / r));
    if (i == owner || E[owner].team != t.team) knock(i, dx, dy, dm * 0.06f);
    hurt(i, owner, dm, wp);
  }
}

static void spawnProj(int owner, int type, float ang) {
  Ent& e = E[owner];
  for (int i = 0; i < MAXPR; i++)
    if (!PR[i].on) {
      float sp = (type == 0) ? 11.0f : (type == 1) ? 8.0f : 17.0f;
      float cs = cosf(ang), sn = sinf(ang);
      PR[i].x = e.x + cs * 0.35f; PR[i].y = e.y + sn * 0.35f;
      PR[i].vx = cs * sp + e.vx * 0.5f; PR[i].vy = sn * sp + e.vy * 0.5f;
      PR[i].type = type; PR[i].owner = owner;
      PR[i].life = (type == 1) ? 2.0f : 3.0f;
      PR[i].tr = 0;
      PR[i].on = true;
      return;
    }
}

static int hitscan(int sh, float ang, float range, int dmg, bool pierce, float rad) {
  Ent& s = E[sh];
  float dx = cosf(ang), dy = sinf(ang);
  float dw = castRay(s.x, s.y, dx, dy, 0, 0, 0);
  float lim = fminf(range, dw);
  int best = -1, hits = 0;
  float bd = 1e9f;
  for (int i = 0; i < NE; i++) {
    if (i == sh || !E[i].alive || E[i].team == s.team) continue;
    float tx = E[i].x - s.x, ty = E[i].y - s.y;
    float pr = tx * dx + ty * dy;
    if (pr < 0 || pr > lim + rad) continue;
    float pp = tx * tx + ty * ty - pr * pr;
    if (pp > rad * rad) continue;
    if (pierce) { knock(i, dx, dy, fminf((float)dmg, 50.0f) * 0.02f); hurt(i, sh, dmg, s.wpn); hits++; }
    else if (pr < bd) { bd = pr; best = i; }
  }
  if (!pierce && best >= 0) {
    knock(best, dx, dy, fminf((float)dmg, 50.0f) * 0.02f);
    hurt(best, sh, dmg, s.wpn);
    hits = 1;
  }
  if (hits == 0 && dw <= range && (sh == camId || random(0, 3) == 0))
    spawnFx(s.x + dx * (dw - 0.06f), s.y + dy * (dw - 0.06f), 0.12f, 0.22f, 2);
  return hits;
}

static int bestWeapon(const Ent& e) {
  for (int k = 0; k < 8; k++) {
    int w = WORDER[k];
    if (!(e.has & (1 << w))) continue;
    if (w > 0 && e.ammo[w] <= 0) continue;
    return w;
  }
  return 0;
}

static void fireWeapon(int id) {
  Ent& e = E[id];
  if (!e.alive || e.cool > 0) return;
  int w = e.wpn;
  if (w > 0 && e.ammo[w] <= 0) { e.wpn = bestWeapon(e); e.sw = 0.28f; e.cool = 0.25f; return; }
  float sp = (id == 0) ? 0.0f : AIMERR[diff];
  e.cool += (e.haste > 0) ? WRATE[w] * 0.75f : WRATE[w];
  if (w > 0) e.ammo[w]--;
  e.flash = 0.1f;
  float a = e.a;
  if (id == camId) { flashT = 0.07f; recoil = (w == 6 || w == 4 || w == 2) ? 9.0f : 3.0f; }
  switch (w) {
    case 0: hitscan(id, a, 1.25f, 50, false, 0.5f); if (id == 0) snd(300, 60); break;
    case 1: hitscan(id, a + rndf(-0.03f - sp, 0.03f + sp), 60, 8, false, 0.3f); if (id == 0) snd(900, 20); break;
    case 2:
      for (int k = 0; k < 10; k++) hitscan(id, a + rndf(-0.13f, 0.13f) + rndf(-sp, sp) * 0.5f, 60, 10, false, 0.3f);
      knock(id, -cosf(a), -sinf(a), 1.2f);
      if (id == 0) snd(200, 90);
      break;
    case 3: spawnProj(id, 1, a + rndf(-sp, sp)); if (id == 0) snd(260, 50); break;
    case 4: spawnProj(id, 0, a + rndf(-sp, sp)); if (id == 0) snd(180, 80); break;
    case 5: hitscan(id, a + rndf(-sp, sp) * 0.5f, 9.0f, 8, false, 0.3f); if (id == 0) snd(1400 + random(0, 300), 25); break;
    case 6: hitscan(id, a + rndf(-sp, sp) * 0.4f, 60, 100, true, 0.3f); if (id == 0) snd(2400, 120); break;
    case 7: spawnProj(id, 2, a + rndf(-sp, sp)); if (id == 0) snd(1100, 25); break;
  }
  if (id == camId && (w == 5 || w == 6)) { beamT = (w == 6) ? 0.3f : 0.08f; beamKind = w; }
  if (id != 0) {
    const Ent& cm = E[camId];
    float cdx = cm.x - e.x, cdy = cm.y - e.y;
    sndDist(WSND[w], WDUR[w], sqrtf(cdx * cdx + cdy * cdy));
  }
}

static void detonate(Proj& p) {
  if (p.type == 0)      explode(p.x, p.y, 2.0f, 100, p.owner, 4, 2.2f);
  else if (p.type == 1) explode(p.x, p.y, 2.3f, 100, p.owner, 3, 2.4f);
  else                  explode(p.x, p.y, 1.0f, 26, p.owner, 7, 0.7f);
  p.on = false;
}

static void updateProj(float dt) {
  for (int i = 0; i < MAXPR; i++) {
    Proj& p = PR[i];
    if (!p.on) continue;
    float spd = sqrtf(p.vx * p.vx + p.vy * p.vy);
    int n = (int)ceilf(spd * dt / 0.2f);
    if (n < 1) n = 1;
    float sdt = dt / n;
    p.life -= dt;
    if (p.type == 0) { p.tr -= dt; if (p.tr <= 0) { p.tr = 0.05f; spawnFx(p.x, p.y, 0.3f, 0.28f, 1); } }
    for (int s = 0; s < n && p.on; s++) {
      float nx = p.x + p.vx * sdt, ny = p.y + p.vy * sdt;
      if (solidAt((int)floorf(nx), (int)floorf(ny))) {
        if (p.type == 1) {
          bool hx = solidAt((int)floorf(nx), (int)floorf(p.y));
          bool hy = solidAt((int)floorf(p.x), (int)floorf(ny));
          if (hx || (!hx && !hy)) { p.vx = -p.vx * 0.6f; nx = p.x; }
          if (hy || (!hx && !hy)) { p.vy = -p.vy * 0.6f; ny = p.y; }
          p.x = nx; p.y = ny;
        } else {
          detonate(p);
          break;
        }
      } else { p.x = nx; p.y = ny; }
      for (int k = 0; k < NE; k++) {
        Ent& t = E[k];
        if (!t.alive || t.team == E[p.owner].team) continue;
        float ex = t.x - p.x, ey = t.y - p.y;
        if (ex * ex + ey * ey < 0.12f) { detonate(p); break; }
      }
    }
    if (p.on && p.type == 1) { float f = 1.0f - 0.35f * dt; p.vx *= f; p.vy *= f; }
    if (p.on && p.life <= 0) { if (p.type == 1) detonate(p); else p.on = false; }
  }
}

static void updateFx(float dt) {
  for (int i = 0; i < MAXFX; i++)
    if (FX[i].on) { FX[i].t += dt; if (FX[i].t >= FX[i].dur) FX[i].on = false; }
}

// ----------------------------------------------------------------------------
//  ПРЕДМЕТЫ
// ----------------------------------------------------------------------------
static bool applyItem(int id, Item& it) {
  Ent& e = E[id];
  const char* nm = "";
  float rt = 15;
  switch (it.t) {
    case T_HP:    if (e.hp >= 100) return false; e.hp = min(100, e.hp + 25); nm = ITN[0]; rt = 15; break;
    case T_MEGA:  if (e.hp >= 200) return false; e.hp = min(200, e.hp + 100); nm = ITN[1]; rt = 30; break;
    case T_SHARD: if (e.ar >= 200) return false; e.ar = min(200, e.ar + 5); nm = ITN[2]; rt = 12; break;
    case T_AR50:  if (e.ar >= 200) return false; e.ar = min(200, e.ar + 50); nm = ITN[3]; rt = 20; break;
    case T_AR100: if (e.ar >= 200) return false; e.ar = min(200, e.ar + 100); nm = ITN[4]; rt = 25; break;
    case T_QUAD:  e.quad = 20.0f; nm = ITN[6]; rt = 90; break;
    case T_HASTE: e.haste = 20.0f; nm = ITN[7]; rt = 60; break;
    case T_SUIT:  e.suit = 20.0f; nm = ITN[8]; rt = 60; break;
    case T_AMMO:
      for (int w = 1; w < 8; w++) if (e.has & (1 << w)) e.ammo[w] = min(200, e.ammo[w] + CRATE[w]);
      nm = ITN[5]; rt = 12;
      break;
    default: {
      int w = it.t - T_W;
      if (w < 0 || w > 7) return false;
      bool had = (e.has & (1 << w)) != 0;
      if (had && e.ammo[w] >= 200) return false;
      e.has |= (1 << w);
      e.ammo[w] = min(200, e.ammo[w] + WPICK[w]);
      if (!had) { e.wpn = (id == 0) ? w : bestWeapon(e); e.sw = 0.28f; }
      nm = WN[w]; rt = 8;
    }
  }
  it.on = false;
  it.rt = rt;
  if (id == 0) { say(nm, 1.5f); snd(it.t == T_QUAD ? 300 : 700, it.t == T_QUAD ? 250 : 40); }
  return true;
}

static void updateItems(float dt) {
  for (int i = 0; i < nIt; i++) {
    Item& it = IT[i];
    if (!it.on) {
      it.rt -= dt;
      if (it.rt <= 0) { it.on = true; if (it.t == T_QUAD) say("QUAD DAMAGE SPAWNED", 2.0f); }
      continue;
    }
    for (int k = 0; k < NE; k++) {
      Ent& e = E[k];
      if (!e.alive) continue;
      if (fabsf(e.x - (it.x + 0.5f)) < 0.55f && fabsf(e.y - (it.y + 0.5f)) < 0.55f) {
        if (applyItem(k, it)) break;
      }
    }
  }
}

// ----------------------------------------------------------------------------
//  ИИ БОТОВ
// ----------------------------------------------------------------------------
static uint8_t bfsD[MH][MW];
static uint16_t bq[MW * MH];
static const int8_t DXs[8] = {1, -1, 0, 0, 1, 1, -1, -1};
static const int8_t DYs[8] = {0, 0, 1, -1, 1, -1, 1, -1};

static void bfs(int gx, int gy) {
  memset(bfsD, 255, sizeof bfsD);
  if (solidAt(gx, gy)) return;
  int h = 0, t = 0;
  bfsD[gy][gx] = 0;
  bq[t++] = gy * MW + gx;
  while (h < t) {
    int c = bq[h++];
    int cx = c % MW, cy = c / MW;
    uint8_t d = bfsD[cy][cx];
    for (int k = 0; k < 8; k++) {
      int nx = cx + DXs[k], ny = cy + DYs[k];
      if (solidAt(nx, ny) || bfsD[ny][nx] != 255) continue;
      if (k >= 4 && (solidAt(cx + DXs[k], cy) || solidAt(cx, cy + DYs[k]))) continue;
      bfsD[ny][nx] = d + 1;
      bq[t++] = ny * MW + nx;
    }
  }
}
static bool stepToward(const Ent& b, float* tx, float* ty) {
  int cx = (int)b.x, cy = (int)b.y;
  if (solidAt(cx, cy)) return false;
  uint8_t best = bfsD[cy][cx];
  if (best == 255 || best == 0) return false;
  int bx = cx, by = cy;
  for (int k = 0; k < 8; k++) {
    int nx = cx + DXs[k], ny = cy + DYs[k];
    if (solidAt(nx, ny)) continue;
    if (k >= 4 && (solidAt(cx + DXs[k], cy) || solidAt(cx, cy + DYs[k]))) continue;
    if (bfsD[ny][nx] < best) { best = bfsD[ny][nx]; bx = nx; by = ny; }
  }
  *tx = bx + 0.5f; *ty = by + 0.5f;
  return bx != cx || by != cy;
}

static int pickWeaponBot(const Ent& e, float d) {
  float best = -1; int bw = 1;
  for (int w = 0; w < 8; w++) {
    if (!(e.has & (1 << w))) continue;
    if (w > 0 && e.ammo[w] <= 0) continue;
    float s = 0;
    switch (w) {
      case 0: s = (d < 1.4f) ? 9 : 0; break;
      case 1: s = 3; break;
      case 2: s = (d < 5) ? 8 : 4; break;
      case 3: s = (d > 4 && d < 9) ? 5 : 2; break;
      case 4: s = (d > 2.5f) ? (d > 6 ? 8 : 7) : 3; break;
      case 5: s = (d < 8) ? 7.5f : 3; break;
      case 6: s = (d > 5) ? 9 : 6; break;
      case 7: s = (d < 7) ? 7 : 4; break;
    }
    if (s > best) { best = s; bw = w; }
  }
  return bw;
}

static void randomGoal(Ent& b) {
  for (int k = 0; k < 30; k++) {
    int cx = random(1, MW - 1), cy = random(1, MH - 1);
    if (!mp[cy][cx]) { b.gx = cx + 0.5f; b.gy = cy + 0.5f; b.hasGoal = true; return; }
  }
}
static void chooseGoal(Ent& b, int self) {
  if (b.seen > 0 && random(0, 100) < 60) { b.gx = b.ex; b.gy = b.ey; b.hasGoal = true; return; }
  if (random(0, 100) < 30) {                      // помочь союзнику, который видит врага
    for (int i = 0; i < NE; i++) {
      if (i == self || !E[i].alive || E[i].team != b.team || E[i].tgt < 0 || !E[E[i].tgt].alive) continue;
      b.gx = E[E[i].tgt].x; b.gy = E[E[i].tgt].y; b.hasGoal = true;
      return;
    }
  }
  float bestS = -1; int bi = -1;
  for (int i = 0; i < nIt; i++) {
    Item& it = IT[i];
    if (!it.on && it.rt > 3.0f) continue;
    float val = 0;
    switch (it.t) {
      case T_HP:    val = (b.hp < 100) ? (100 - b.hp) / 10.0f + 1 : 0; break;
      case T_MEGA:  val = 7 + (b.hp < 100 ? 3 : 0); break;
      case T_SHARD: val = 1; break;
      case T_AR50:  val = (b.ar < 100) ? 5 : 1; break;
      case T_AR100: val = (b.ar < 150) ? 8 : 2; break;
      case T_AMMO:  val = 2; break;
      case T_QUAD:  val = 11; break;
      case T_HASTE: val = 6; break;
      case T_SUIT:  val = 6; break;
      default: {
        int w = it.t - T_W;
        if (w < 0 || w > 7) break;
        val = (b.has & (1 << w)) ? ((b.ammo[w] < 30) ? 2.5f : 0.5f) : (5 + ((w == 4 || w == 6) ? 3 : 0));
      }
    }
    if (val <= 0) continue;
    float dx = it.x + 0.5f - b.x, dy = it.y + 0.5f - b.y;
    float d = sqrtf(dx * dx + dy * dy);
    float s = val / (d * 0.25f + 1.0f) + rndf(0, 0.6f);
    if (s > bestS) { bestS = s; bi = i; }
  }
  if (bi >= 0 && bestS > 0.7f) { b.gx = IT[bi].x + 0.5f; b.gy = IT[bi].y + 0.5f; b.hasGoal = true; }
  else randomGoal(b);
}

static void botAI(int id, float dt) {
  Ent& b = E[id];
  b.think -= dt; b.sT -= dt; b.seen -= dt;
  if (b.react > 0) b.react -= dt;
  if (b.dodgeT > 0) b.dodgeT -= dt;
  if (b.sT <= 0) { b.sdir = random(0, 2) ? 1 : -1; b.sT = rndf(0.5f, 1.4f); }
  if (b.think <= 0) {
    b.think = 0.18f + rndf(0, 0.12f);
    int prev = b.tgt;
    int bt = -1; float bd = 1e9f;
    for (int i = 0; i < NE; i++) {
      Ent& t = E[i];
      if (!t.alive || t.team == b.team) continue;
      float dx = t.x - b.x, dy = t.y - b.y;
      float d = sqrtf(dx * dx + dy * dy);
      if (d < bd && los(b.x, b.y, t.x, t.y)) { bd = d; bt = i; }
    }
    b.tgt = bt;
    if (bt >= 0) {
      if (prev < 0) b.react = REACT[diff] + rndf(0, 0.15f);
      int nw = pickWeaponBot(b, bd);
      if (nw != b.wpn) { b.wpn = nw; b.sw = 0.28f; if (b.cool < 0.2f) b.cool = 0.2f; }
      b.ex = E[bt].x; b.ey = E[bt].y; b.seen = 4.0f;
    } else {
      float mv = fabsf(b.x - b.px) + fabsf(b.y - b.py);
      b.px = b.x; b.py = b.y;
      if (mv < 0.12f) b.stuck++; else b.stuck = 0;
      if (b.stuck >= 3) { b.stuck = 0; b.seen = 0; randomGoal(b); }
      else if (!b.hasGoal || ((int)b.x == (int)b.gx && (int)b.y == (int)b.gy)) chooseGoal(b, id);
      if (b.hasGoal) {
        bfs((int)b.gx, (int)b.gy);
        float tx, ty;
        if (stepToward(b, &tx, &ty)) { b.wx = tx; b.wy = ty; }
        else b.hasGoal = false;
      }
    }
    // уклонение от вражеских снарядов
    if (diff > 0) {
      for (int i = 0; i < MAXPR; i++) {
        Proj& p = PR[i];
        if (!p.on || E[p.owner].team == b.team) continue;
        float dx = b.x - p.x, dy = b.y - p.y;
        if (dx * dx + dy * dy > 12.0f) continue;
        if (p.vx * dx + p.vy * dy <= 0) continue;
        float pl = sqrtf(p.vx * p.vx + p.vy * p.vy) + 0.001f;
        float side = p.vx * dy - p.vy * dx;
        float sg = (side >= 0) ? 1.0f : -1.0f;
        b.dvx = -p.vy / pl * sg; b.dvy = p.vx / pl * sg;
        b.dodgeT = 0.4f;
        break;
      }
    }
  }
  float spd = 3.1f + 0.15f * diff, turn = 3.0f + 1.3f * diff;
  float vx = 0, vy = 0;
  if (b.tgt >= 0 && E[b.tgt].alive) {
    Ent& t = E[b.tgt];
    float dx = t.x - b.x, dy = t.y - b.y;
    float d = sqrtf(dx * dx + dy * dy) + 0.001f;
    float tx = t.x, ty = t.y;
    int w = b.wpn;
    if (diff > 0 && (w == 3 || w == 4 || w == 7)) {        // упреждение для снарядов
      float ps = (w == 4) ? 11.0f : (w == 3 ? 8.0f : 17.0f);
      float tt = d / ps * (diff == 2 ? 1.0f : 0.6f);
      tx += t.vx * tt; ty += t.vy * tt;
    }
    float ang = atan2f(ty - b.y, tx - b.x);
    float da = angDiff(ang, b.a), adv = da, st = turn * dt;
    if (adv > st) adv = st; else if (adv < -st) adv = -st;
    b.a += adv;
    float rem = fabsf(angDiff(ang, b.a));
    float fw = 0;
    if (b.hp < 35 && d < 6.0f) fw = -0.8f;
    else if (w == 0 && d > 1.0f) fw = 1.0f;
    else if (d > 6.0f) fw = 1.0f;
    else if (d < 2.5f) fw = -0.7f;
    float sd = b.sdir * 0.85f;
    float cs = cosf(b.a), sn = sinf(b.a);
    vx = cs * fw - sn * sd; vy = sn * fw + cs * sd;
    if (b.dodgeT > 0) { vx += b.dvx * 1.3f; vy += b.dvy * 1.3f; }
    if (rem < 0.10f + AIMERR[diff] * 0.5f && b.react <= 0) fireWeapon(id);
  } else if (b.hasGoal) {
    float ang = atan2f(b.wy - b.y, b.wx - b.x);
    float da = angDiff(ang, b.a), adv = da, st = turn * dt;
    if (adv > st) adv = st; else if (adv < -st) adv = -st;
    b.a += adv;
    if (fabsf(da) < 1.0f) { vx = cosf(b.a); vy = sinf(b.a); }
    if (b.dodgeT > 0) { vx += b.dvx * 1.3f; vy += b.dvy * 1.3f; }
  }
  applyMove(b, vx, vy, spd * (b.haste > 0 ? 1.4f : 1.0f), dt);
}

// ----------------------------------------------------------------------------
//  ИГРОК
// ----------------------------------------------------------------------------
static void trySwitch(Ent& e, int w) {
  if (w < 0 || w > 7) return;
  if (!(e.has & (1 << w))) return;
  if (w > 0 && e.ammo[w] <= 0) return;
  if (e.wpn == w) return;
  e.wpn = w;
  e.sw = 0.28f;
  if (e.cool < 0.25f) e.cool = 0.25f;
}
static void playerControl(float dt) {
  Ent& p = E[0];
  if (!p.alive) return;
  float fw = ((K.s || K.up) ? 1.0f : 0.0f) - ((K.z || K.dn) ? 1.0f : 0.0f);
  bool tl = K.lt || (adStrafe ? K.q : K.a);
  bool tr = K.rt || (adStrafe ? K.e : K.d);
  bool sl = adStrafe ? K.a : K.q;
  bool sr = adStrafe ? K.d : K.e;
  float st = (sr ? 1.0f : 0.0f) - (sl ? 1.0f : 0.0f);
  float tgt = (tr ? 1.0f : 0.0f) - (tl ? 1.0f : 0.0f);
  pTurn += (tgt - pTurn) * fminf(1.0f, dt * 12.0f);       // плавный разворот
  p.a += pTurn * 2.8f * dt;
  float cs = cosf(p.a), sn = sinf(p.a);
  float vx = cs * fw - sn * st, vy = sn * fw + cs * st;
  applyMove(p, vx, vy, 3.6f * (p.haste > 0 ? 1.4f : 1.0f), dt);
  for (int i = 0; i < 8; i++) if (EDGE(n[i])) trySwitch(p, i);
  if (EDGE(lb)) { int w = p.wpn; for (int k = 0; k < 8; k++) { w = (w + 7) % 8; if ((p.has & (1 << w)) && (w == 0 || p.ammo[w] > 0)) { trySwitch(p, w); break; } } }
  if (EDGE(rb)) { int w = p.wpn; for (int k = 0; k < 8; k++) { w = (w + 1) % 8; if ((p.has & (1 << w)) && (w == 0 || p.ammo[w] > 0)) { trySwitch(p, w); break; } } }
  if (K.fire && p.sw < 0.12f) fireWeapon(0);
}

// ----------------------------------------------------------------------------
//  РАУНДЫ
// ----------------------------------------------------------------------------
static void resetRound() {
  int sa[5] = {0,1,2,3,4}, sb[5] = {0,1,2,3,4};
  for (int i = 4; i > 0; i--) {
    int j = random(0, i + 1); int t = sa[i]; sa[i] = sa[j]; sa[j] = t;
    j = random(0, i + 1); t = sb[i]; sb[i] = sb[j]; sb[j] = t;
  }
  for (int i = 0; i < NE; i++) {
    Ent& e = E[i];
    memset(&e, 0, sizeof e);
    e.team = (i < 5) ? 0 : 1;
    int k = i % 5;
    if (e.team == 0) { e.x = spA[sa[k]][0] + 0.5f; e.y = spA[sa[k]][1] + 0.5f; }
    else { e.x = (MW - 1 - spA[sb[k]][0]) + 0.5f; e.y = (MH - 1 - spA[sb[k]][1]) + 0.5f; }
    e.a = atan2f(11.5f - e.y, 11.5f - e.x);
    e.hp = 100; e.ar = 0; e.alive = true;
    e.has = 3; e.wpn = 1; e.ammo[1] = 100;
    e.tgt = -1; e.sdir = 1; e.think = rndf(0, 0.3f);
    e.px = e.x; e.py = e.y;
  }
  for (int i = 0; i < nIt; i++) {
    bool q = (IT[i].t == T_QUAD || IT[i].t == T_HASTE || IT[i].t == T_SUIT);
    IT[i].on = !q;
    IT[i].rt = (IT[i].t == T_QUAD) ? 45.0f : (q ? 25.0f : 0.0f);
  }
  for (int i = 0; i < MAXPR; i++) PR[i].on = false;
  for (int i = 0; i < MAXFX; i++) FX[i].on = false;
  roundT = 120; decayT = 1; camId = 0; beamT = 0; hurtT = 0; hitT = 0; msgT = 0; recoil = 0;
  shake = 0; pTurn = 0; hurtDirT = 0; bobAmt = 0;
}
// возрождение в Deathmatch: точка, дальше всего от врагов
static void respawnEnt(int i) {
  Ent& e = E[i];
  float bx = e.x, by = e.y, bd = -1;
  for (int k = 0; k < 10; k++) {
    int sx, sy;
    if (k < 5) { sx = spA[k][0]; sy = spA[k][1]; }
    else { sx = MW - 1 - spA[k - 5][0]; sy = MH - 1 - spA[k - 5][1]; }
    float px = sx + 0.5f, py = sy + 0.5f, md = 1e9f;
    for (int j = 0; j < NE; j++) {
      if (j == i || !E[j].alive || E[j].team == e.team) continue;
      float dx = E[j].x - px, dy = E[j].y - py;
      float d = dx * dx + dy * dy;
      if (d < md) md = d;
    }
    md += rndf(0, 6.0f);
    if (md > bd) { bd = md; bx = px; by = py; }
  }
  e.x = bx; e.y = by;
  e.a = atan2f(11.5f - by, 11.5f - bx);
  e.hp = 100; e.ar = 0; e.alive = true;
  e.has = 3; e.wpn = 1;
  for (int w = 0; w < 8; w++) e.ammo[w] = 0;
  e.ammo[1] = 100;
  e.vx = 0; e.vy = 0;
  e.quad = 0; e.haste = 0; e.suit = 0;
  e.tgt = -1; e.hasGoal = false; e.cool = 0.3f; e.sw = 0.28f;
  e.think = rndf(0, 0.3f); e.px = e.x; e.py = e.y;
  e.stuck = 0; e.seen = 0; e.react = 0; e.flash = 0; e.dodgeT = 0;
  spawnFx(e.x, e.y, 0.4f, 0.9f, 1);
  if (i == 0) { pTurn = 0; say("RESPAWN", 1.0f); }
}
static void nextRound() {
  roundNo++;
  resetRound();
  state = ST_INTRO;
  stT = 2.0f;
}
static void startMatch(int m) {
  mapId = m;
  buildMap(m);
  buildSpawns();
  scoreA = scoreB = 0; roundNo = 0;
  memset(fragK, 0, sizeof fragK);
  memset(fragD, 0, sizeof fragD);
  nextRound();
  if (dm) roundT = 600;
}
static void checkRoundEnd() {
  int a = 0, b = 0, ha = 0, hb = 0;
  for (int i = 0; i < NE; i++) {
    if (!E[i].alive) continue;
    if (E[i].team == 0) { a++; ha += E[i].hp + E[i].ar; } else { b++; hb += E[i].hp + E[i].ar; }
  }
  int win = -2;
  if (a == 0 || b == 0) win = (a > 0) ? 0 : (b > 0 ? 1 : -1);
  else if (roundT <= 0) win = (ha > hb) ? 0 : (hb > ha ? 1 : -1);
  if (win == -2) return;
  if (win == 0) scoreA++; else if (win == 1) scoreB++;
  lastWin = win;
  state = ST_ROUNDEND;
  stT = 3.0f;
  snd(win == 0 ? 880 : 220, 300);
}

static void checkDmEnd() {
  if (scoreA >= FRAGLIM || scoreB >= FRAGLIM || roundT <= 0) {
    state = ST_MATCHEND;
    snd(scoreA > scoreB ? 880 : 220, 300);
  }
}
static void selectCam() {
  if (E[0].alive) { camId = 0; return; }
  if (camId != 0 && E[camId].alive && E[camId].team == 0) return;
  for (int i = 1; i < 5; i++) if (E[i].alive) { camId = i; return; }
  camId = 0;
}

static void updateWorld(float dt, bool active) {
  tNow += dt;
  for (int i = 0; i < NE; i++) {
    Ent& e = E[i];
    e.cool -= dt; if (e.cool < -0.07f) e.cool = -0.07f;
    if (e.flash > 0) e.flash -= dt;
    if (e.sw > 0) e.sw -= dt;
    if (e.quad > 0) e.quad -= dt;
    if (e.haste > 0) e.haste -= dt;
    if (e.suit > 0) e.suit -= dt;
  }
  if (active) {
    roundT -= dt;
    if (dm) for (int i = 0; i < NE; i++) if (!E[i].alive) { E[i].respT -= dt; if (E[i].respT <= 0) respawnEnt(i); }
    playerControl(dt);
    for (int i = 1; i < NE; i++) if (E[i].alive) botAI(i, dt);
    for (int i = 0; i < NE; i++)
      for (int j = i + 1; j < NE; j++) {
        if (!E[i].alive || !E[j].alive) continue;
        float dx = E[j].x - E[i].x, dy = E[j].y - E[i].y;
        float d2 = dx * dx + dy * dy;
        if (d2 < 0.2f) {
          float d = sqrtf(d2);
          if (d < 0.01f) { dx = 0.01f; dy = 0; d = 0.01f; }
          float push = (0.45f - d) * 0.5f;
          moveEnt(E[i], -dx / d * push, -dy / d * push);
          moveEnt(E[j], dx / d * push, dy / d * push);
        }
      }
    updateItems(dt);
    decayT -= dt;
    if (decayT <= 0) {
      decayT += 1.0f;
      for (int i = 0; i < NE; i++) if (E[i].alive) { if (E[i].hp > 100) E[i].hp--; if (E[i].ar > 100) E[i].ar--; }
    }  } else {
    for (int i = 0; i < NE; i++) { E[i].vx *= 0.9f; E[i].vy *= 0.9f; }
  }
  updateProj(dt);
  updateFx(dt);
  if (hurtT > 0) hurtT -= dt;
  if (hitT > 0) hitT -= dt;
  if (flashT > 0) flashT -= dt;
  if (beamT > 0) beamT -= dt;
  if (msgT > 0) msgT -= dt;
  if (hurtDirT > 0) hurtDirT -= dt;
  recoil -= dt * 30.0f; if (recoil < 0) recoil = 0;
  shake -= dt * 8.0f; if (shake < 0) shake = 0;
  selectCam();
  const Ent& c = E[camId];
  float sp = sqrtf(c.vx * c.vx + c.vy * c.vy);
  bobAmt += (((sp > 0.8f) ? 1.0f : 0.0f) - bobAmt) * fminf(1.0f, dt * 8.0f);
  bobPh += sp * dt * 2.2f;
  static int lastStep = 0;
  int stp = (int)(bobPh * 0.7f);
  if (stp != lastStep) {
    lastStep = stp;
    if (active && camId == 0 && c.alive && sp > 1.5f) sndDist(55, 14, 9.0f);
  }
}

// ----------------------------------------------------------------------------
//  ОТРИСОВКА (1-бит буфер 240x108)
// ----------------------------------------------------------------------------
static inline void pxSet(int x, int y, bool on) {
  uint8_t* p = &fb[y * STRIDE + (x >> 3)];
  uint8_t m = 0x80 >> (x & 7);
  if (on) *p |= m; else *p &= ~m;
}
static inline void putPair(int c, int y, int mode) {
  int x = c * 2;
  uint8_t* p = &fb[y * STRIDE + (x >> 3)];
  uint8_t m0 = 0x80 >> (x & 7), m1 = m0 >> 1;
  if (mode == 0) *p &= ~(m0 | m1);
  else if (mode == 1) *p |= (m0 | m1);
  else {
    if ((c + y) & 1) { *p |= m0; *p &= ~m1; } else { *p |= m1; *p &= ~m0; }
  }
}
static void rectFill(int x0, int y0, int x1, int y1, int m) {
  if (x0 < 0) x0 = 0;
  if (y0 < 0) y0 = 0;
  if (x1 > VW) x1 = VW;
  if (y1 > VH) y1 = VH;
  for (int y = y0; y < y1; y++)
    for (int x = x0; x < x1; x++) pxSet(x, y, m == 1 || (m == 2 && (((x + y) & 1) == 0)));
}
static void lineFB(int x0, int y0, int x1, int y1, bool on) {
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int err = dx + dy;
  for (int n = 0; n < 400; n++) {
    if (x0 >= 0 && x0 < VW && y0 >= 0 && y0 < VH) pxSet(x0, y0, on);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

static inline float lampPool(float x, float y) {      // решётка ламп каждые 8 клеток
  float lx = x - ((int)(x * 0.125f) * 8 + 4.0f);
  float ly = y - ((int)(y * 0.125f) * 8 + 4.0f);
  float l2 = lx * lx + ly * ly;
  return (l2 < 16.0f) ? (16.0f - l2) * 0.0625f : 0.0f;
}

static void renderView(const Ent& c, int light) {
  const int hor = gHor;
  const float half = VH / 2.0f;
  for (int y = 0; y < VH; y++) {
    if (y > hor) rowD[y] = half / (y - hor);
    else if (y < hor) rowD[y] = half / (hor - y);
    else rowD[y] = 99.0f;
  }
  float dX = cosf(c.a), dY = sinf(c.a);
  float pX = -dY * 0.66f, pY = dX * 0.66f;
  for (int i = 0; i < NC; i++) {
    float cam = 2.0f * (i + 0.5f) / NC - 1.0f;
    float rx = dX + pX * cam, ry = dY + pY * cam;
    int type = 1, side = 0;
    float wx = 0;
    float d = castRay(c.x, c.y, rx, ry, &type, &side, &wx);
    int mx = gMX, my = gMY;
    if (d < 0.05f) d = 0.05f;
    zbuf[i] = d;
    int lh = (int)(VH / d);
    if (lh < 1) lh = 1;
    int y0 = hor - lh / 2, y1 = hor + lh / 2;
    int tx = (int)(wx * 8.0f) & 7;
    float lp = lampPool(c.x + rx * d, c.y + ry * d);
    int bw = 15 - (int)(d * 1.0f) + (int)(lp * 3.0f) + light;
    if (side) bw -= 3;
    if (bw < 3) bw = 3;
    if (bw > 16) bw = 16;
    int step = (8 << 16) / lh;
    int xb = i * 2;
    uint8_t* col = &fb[xb >> 3];
    uint8_t m0 = 0x80 >> (xb & 7), m1 = m0 >> 1;
    for (int y = 0; y < VH; y++) {
      int b;
      if (y < y0) {                                   // потолок: панели света и рёбра
        float rd = rowD[y];
        float fx = c.x + rx * rd, fy = c.y + ry * rd;
        float lx = fx - ((int)(fx * 0.125f) * 8 + 4.0f);
        float ly = fy - ((int)(fy * 0.125f) * 8 + 4.0f);
        float l2 = lx * lx + ly * ly;
        b = 5 - (int)(rd * 0.6f);
        if (b < 0) b = 0;
        if (l2 < 16.0f) b += (int)((16.0f - l2) * 0.12f);
        if (fabsf(lx) < 0.7f && fabsf(ly) < 0.7f) b = 16;
        else if ((((int)fx) & 3) == 0 && (fx - (int)fx) < 0.12f) b >>= 1;
        b += light;
      } else if (y >= y1) {                           // пол: плитка, швы, пятна света
        float rd = rowD[y];
        float fx = c.x + rx * rd, fy = c.y + ry * rd;
        int ix = (int)fx, iy = (int)fy;
        b = 10 - (int)(rd * 1.15f);
        if (b < 1) b = 1;
        if (rd < 9.0f) {
          if ((ix + iy) & 1) b -= 1;
          if ((fx - ix) < 0.07f || (fy - iy) < 0.07f) b >>= 1;
        }
        float lx = fx - ((int)(fx * 0.125f) * 8 + 4.0f);
        float ly = fy - ((int)(fy * 0.125f) * 8 + 4.0f);
        float l2 = lx * lx + ly * ly;
        if (l2 < 16.0f) b += (int)((16.0f - l2) * 0.22f);
        b += light;
      } else {                                        // стена
        int ty = (((y - y0) * step) >> 16) & 7;
        b = bw;
        if (type == 1) {
          int course = ty >> 2;
          int jt = course ? 4 : 0;
          bool mort = (ty == 0 || ty == 4) || tx == jt;
          if (mort) b = bw / 3;
          else {
            int hsh = (mx * 7 + my * 13 + course * 5 + ((tx >= jt) ? 3 : 0)) & 3;
            b += hsh - 1;
            if (ty == 1 || ty == 5) b += 1;
          }
        } else {
          if (ty == 0 || ty == 7) b = bw / 3;
          else b = ((SKULL[ty] >> (7 - tx)) & 1) ? bw : (bw * 2) / 5;
        }
      }
      if (b < 0) b = 0;
      uint8_t* p = col + y * STRIDE;
      uint8_t v = *p & ~(m0 | m1);
      if (b > BAY[y & 3][xb & 3]) v |= m0;
      if (b > BAY[y & 3][(xb + 1) & 3]) v |= m1;
      *p = v;
    }
  }
}

// силуэт десантника 16x24: view 0 спереди, 1 сзади, 2 сбоку (оружие вправо), 3 сбоку (влево)
static int shapeBit(int u, int v, int view, int ph, bool horn) {
  if (u < 0 || u > 15 || v < 0 || v > 23) return 0;
  if (view == 3) { u = 15 - u; view = 2; }
  if (view < 2) {
    if (v <= 4) {
      int a = (v == 0 || v == 4) ? 6 : 5, b = (v == 0 || v == 4) ? 9 : 10;
      if (u >= a && u <= b) {
        if (view == 0 && v == 2 && u >= 6 && u <= 9) return 0;
        if (view == 0 && v == 3 && u >= 7 && u <= 8) return 0;
        return 1;
      }
      if (horn) {
        if (v == 0 && (u == 3 || u == 12)) return 1;
        if ((v == 1 || v == 2) && (u == 4 || u == 11)) return 1;
      }
      return 0;
    }
    if (v <= 7) { int a = (v == 5) ? 2 : 1, b = (v == 5) ? 13 : 14; return (u >= a && u <= b) ? 1 : 0; }
    if (v <= 13) return ((u >= 4 && u <= 11) || (u >= 1 && u <= 2) || (u >= 13 && u <= 14)) ? 1 : 0;
    if (v == 14) return (u >= 5 && u <= 10) ? 1 : 0;
    if (v <= 21) {
      if (u >= 4 && u <= 6) return !(ph == 1 && v >= 20);
      if (u >= 9 && u <= 11) return !(ph == 3 && v >= 20);
      return 0;
    }
    if (u >= 3 && u <= 6) return ph != 1;
    if (u >= 9 && u <= 12) return ph != 3;
    return 0;
  }
  if (v <= 4) {
    int a = (v == 0 || v == 4) ? 7 : 6, b = (v == 0 || v == 4) ? 9 : 10;
    if (u >= a && u <= b) { if (v == 2 && u >= 9 && u <= 10) return 0; return 1; }
    if (horn && ((v == 0 && u == 5) || (v == 1 && (u == 4 || u == 5)))) return 1;
    return 0;
  }
  if (v <= 7) { int a = (v == 5) ? 5 : 4, b = (v == 5) ? 10 : 11; return (u >= a && u <= b) ? 1 : 0; }
  if (v <= 13) {
    if (u >= 5 && u <= 10) return 1;
    if (v == 10 && u >= 11 && u <= 15) return 1;
    if ((v == 9 || v == 11) && u >= 11 && u <= 12) return 1;
    return 0;
  }
  if (v == 14) return (u >= 6 && u <= 9) ? 1 : 0;
  int s = (ph == 1) ? 1 : (ph == 3 ? -1 : 0);
  if (v <= 21) {
    if (u >= 5 + s && u <= 7 + s) return 1;
    if (u >= 8 - s && u <= 10 - s) return 1;
    return 0;
  }
  if (u >= 5 + s && u <= 8 + s) return 1;
  if (u >= 7 - s && u <= 10 - s) return 1;
  return 0;
}
static inline int iconBit(int k, int u, int v) {
  if (u < 0 || u > 7 || v < 0 || v > 7) return 0;
  return (ICON[k][v] >> (7 - u)) & 1;
}

static void drawSprites(const Ent& c) {
  const int hor = gHor;
  float dX = cosf(c.a), dY = sinf(c.a);
  float pX = -dY * 0.66f, pY = dX * 0.66f;
  float invDet = 1.0f / (pX * dY - dX * pY);
  int n = 0;
  auto add = [&](float x, float y, uint8_t k, uint8_t i) {
    float dx = x - c.x, dy = y - c.y;
    float ty = invDet * (-pY * dx + pX * dy);
    if (ty < 0.15f || n >= 120) return;
    float tx = invDet * (dY * dx - dX * dy);
    sps[n].ty = ty; sps[n].tx = tx; sps[n].k = k; sps[n].i = i;
    n++;
  };
  for (int i = 0; i < NE; i++) {
    if (i == camId) continue;
    if (E[i].alive) add(E[i].x, E[i].y, 0, i); else add(E[i].x, E[i].y, 4, i);
  }
  for (int i = 0; i < nIt; i++) if (IT[i].on) add(IT[i].x + 0.5f, IT[i].y + 0.5f, 1, i);
  for (int i = 0; i < MAXPR; i++) if (PR[i].on) add(PR[i].x, PR[i].y, 2, i);
  for (int i = 0; i < MAXFX; i++) if (FX[i].on) add(FX[i].x, FX[i].y, 3, i);
  for (int i = 1; i < n; i++) {           // дальние первыми
    SP t = sps[i]; int j = i - 1;
    while (j >= 0 && sps[j].ty < t.ty) { sps[j + 1] = sps[j]; j--; }
    sps[j + 1] = t;
  }
  for (int q = 0; q < n; q++) {
    SP& s = sps[q];
    int sx = (int)((NC / 2.0f) * (1.0f + s.tx / s.ty));
    int lh = (int)(VH / s.ty);
    if (lh < 1) continue;
    if (s.k == 0) {                                   // живой боец
      const Ent& e = E[s.i];
      int h = (int)(lh * 0.80f); if (h < 4) h = 4;
      int w = (int)(h * 0.667f); if (w < 3) w = 3;
      int bottom = hor + lh / 2, top = bottom - h, left = sx - w / 2;
      float fxv = cosf(e.a), fyv = sinf(e.a);
      float frd = fxv * dX + fyv * dY;
      float frt = fxv * (-dY) + fyv * dX;
      int view = (frd < -0.8f) ? 0 : (frd > 0.8f) ? 1 : ((frt > 0) ? 2 : 3);
      float spd2 = e.vx * e.vx + e.vy * e.vy;
      int ph = (spd2 > 0.36f) ? (((int)e.walk) & 3) : 0;
      bool horn = (e.team == 1), ally = (e.team == c.team), glow = (e.quad > 0);
      int cA = left < 0 ? 0 : left, cB = (left + w > NC) ? NC : left + w;
      int yA = top < 0 ? 0 : top, yB = bottom > VH ? VH : bottom;
      for (int cc = cA; cc < cB; cc++) {
        if (s.ty >= zbuf[cc]) continue;
        int u = (cc - left) * 16 / w;
        for (int y = yA; y < yB; y++) {
          int v = (y - top) * 24 / h;
          if (shapeBit(u, v, view, ph, horn)) putPair(cc, y, ally ? 2 : 1);
          else if (shapeBit(u - 1, v, view, ph, horn) || shapeBit(u + 1, v, view, ph, horn) ||
                   shapeBit(u, v - 1, view, ph, horn) || shapeBit(u, v + 1, view, ph, horn)) putPair(cc, y, glow ? 2 : 0);
        }
      }
      if (e.flash > 0) {                              // вспышка выстрела
        int fcx = sx + ((view == 2) ? w / 2 : (view == 3 ? -w / 2 : 0));
        int fy = top + (h * 10) / 24;
        int fs = h / 8; if (fs < 2) fs = 2;
        for (int cc = fcx - fs / 2; cc <= fcx + fs / 2; cc++) {
          if (cc < 0 || cc >= NC || s.ty >= zbuf[cc]) continue;
          for (int y = fy - fs / 2; y <= fy + fs / 2; y++) if (y >= 0 && y < VH) putPair(cc, y, 1);
        }
      }
    } else if (s.k == 4) {                            // труп
      int w = (int)(lh * 0.55f), h = (int)(lh * 0.14f);
      if (w < 3) w = 3;
      if (h < 2) h = 2;
      int bottom = hor + lh / 2, top = bottom - h, mid = top + h / 2;
      for (int cc = sx - w / 2 - 1; cc <= sx + w / 2 + 1; cc++) {
        if (cc < 0 || cc >= NC || s.ty >= zbuf[cc]) continue;
        float nx = 2.0f * (cc - sx) / w;
        for (int y = top - 1; y <= bottom; y++) {
          if (y < 0 || y >= VH) continue;
          float ny = 2.0f * (y - mid) / h;
          float r2 = nx * nx + ny * ny;
          if (r2 <= 1.0f) putPair(cc, y, ny < -0.3f ? 1 : 2);
          else if (r2 <= 1.5f) putPair(cc, y, 0);
        }
      }
    } else if (s.k == 1) {                            // предмет
      const Item& it = IT[s.i];
      int k = it.t;
      int h = (int)(lh * 0.32f); if (h < 4) h = 4;
      int w = h;
      int bob = (int)(sinf(tNow * 3.0f + s.i) * lh * 0.05f);
      int bottom = hor + lh / 2 - (int)(lh * 0.10f) + bob, top = bottom - h, left = sx - w / 2;
      int cA = left < 0 ? 0 : left, cB = (left + w > NC) ? NC : left + w;
      int yA = top < 0 ? 0 : top, yB = bottom > VH ? VH : bottom;
      for (int cc = cA; cc < cB; cc++) {
        if (s.ty >= zbuf[cc]) continue;
        int u = (cc - left) * 8 / w;
        for (int y = yA; y < yB; y++) {
          int v = (y - top) * 8 / h;
          if (iconBit(k, u, v)) putPair(cc, y, 1);
          else if (iconBit(k, u - 1, v) || iconBit(k, u + 1, v) || iconBit(k, u, v - 1) || iconBit(k, u, v + 1)) putPair(cc, y, 0);
        }
      }
    } else if (s.k == 2) {                            // снаряд
      int sz = (int)(lh * 0.12f); if (sz < 2) sz = 2;
      int cy = hor + lh / 10;
      for (int pass = 0; pass < 2; pass++) {
        int ex = pass == 0 ? 1 : 0;
        int c0 = sx - sz / 2 - ex, c1 = sx + sz / 2 + ex;
        int y0 = cy - sz / 2 - ex, y1 = cy + sz / 2 + ex;
        for (int cc = c0; cc <= c1; cc++) {
          if (cc < 0 || cc >= NC || s.ty >= zbuf[cc]) continue;
          for (int y = y0; y <= y1; y++) {
            if (y < 0 || y >= VH) continue;
            putPair(cc, y, pass == 0 ? 0 : 1);
          }
        }
      }
    } else {                                          // эффекты
      const Fx& f = FX[s.i];
      float p = f.t / f.dur;
      float R = lh * f.sz * 0.5f * (0.4f + 0.6f * p);
      int cy = hor + lh / 8;
      if (f.kind == 2) { R = lh * f.sz * 0.5f; cy = hor + lh / 6; }
      int c0 = sx - (int)(R / 2) - 1, c1 = sx + (int)(R / 2) + 1;
      int y0 = cy - (int)R - 1, y1 = cy + (int)R + 1;
      for (int cc = c0; cc <= c1; cc++) {
        if (cc < 0 || cc >= NC || s.ty >= zbuf[cc]) continue;
        for (int y = y0; y <= y1; y++) {
          if (y < 0 || y >= VH) continue;
          float dx = (cc - sx) * 2.0f, dy = (float)(y - cy);
          float r2 = dx * dx + dy * dy;
          if (r2 > R * R) continue;
          if (f.kind == 2) putPair(cc, y, 1);
          else if (f.kind == 1) { if (p > 0.5f && ((cc * 3 + y) & 1)) continue; putPair(cc, y, 2); }
          else if (p < 0.6f && r2 < R * R * 0.3f) putPair(cc, y, 1);
          else putPair(cc, y, 2);
        }
      }
    }
  }
}

static void drawGun(const Ent& c) {
  int w = c.wpn;
  int by = (int)(fabsf(cosf(bobPh)) * 3.0f * bobAmt + recoil + c.sw * (60.0f / 0.28f));
  int cx = 120 + (int)(sinf(bobPh) * 4.0f * bobAmt);
  for (int k = 0; k < 5; k++) {
    const GR& g = GUNS[w][k];
    if (g.m == 9) break;
    rectFill(cx + g.x0 - 1, g.y0 + by - 1, cx + g.x1 + 1, g.y1 + by + 1, 0);
  }
  int tipY = 200;
  for (int k = 0; k < 5; k++) {
    const GR& g = GUNS[w][k];
    if (g.m == 9) break;
    rectFill(cx + g.x0, g.y0 + by, cx + g.x1, g.y1 + by, g.m);
    if (g.y0 < tipY) tipY = g.y0;
  }
  if (flashT > 0 && w != 0) {
    rectFill(cx - 5, tipY + by - 10, cx + 5, tipY + by - 2, 2);
    rectFill(cx - 2, tipY + by - 13, cx + 2, tipY + by - 1, 1);
  }
  if (beamT > 0 && (beamKind == 5 || beamKind == 6)) {
    int hor = VH / 2;
    if (beamKind == 5) {
      lineFB(cx + 12, VH - 3, 120 + random(-3, 4), hor, true);
      lineFB(cx + 13, VH - 3, 121 + random(-3, 4), hor, true);
    } else {
      for (int o = -1; o <= 1; o++) lineFB(cx + 12 + o, VH - 3, 120 + o, hor, true);
      lineFB(cx + 22, VH - 3, 123, hor - 1, true);
    }
  }
}

static void drawMiniMap(const Ent& c) {
  int ox = VW - MW * 3 - 4, oy = 3;
  rectFill(ox - 2, oy - 2, ox + MW * 3 + 2, oy + MH * 3 + 2, 0);
  for (int y = 0; y < MH; y++)
    for (int x = 0; x < MW; x++)
      if (mp[y][x])
        for (int j = 0; j < 3; j++)
          for (int i = 0; i < 3; i++)
            pxSet(ox + x * 3 + i, oy + y * 3 + j, mp[y][x] == 1 ? (((i + j) & 1) == 0) : (i == 1 && j == 1));
  for (int i = 0; i < nIt; i++)
    if (IT[i].on && (IT[i].t == T_MEGA || IT[i].t == T_AR100 || IT[i].t == T_QUAD || IT[i].t == T_HASTE || IT[i].t == T_SUIT || IT[i].t >= T_W))
      pxSet(ox + IT[i].x * 3 + 1, oy + IT[i].y * 3 + 1, true);
  for (int i = 0; i < NE; i++) {
    if (!E[i].alive || i == camId || E[i].team != c.team) continue;
    int px = ox + (int)(E[i].x * 3), py = oy + (int)(E[i].y * 3);
    rectFill(px - 1, py - 1, px + 1, py + 1, 1);
  }
  int px = ox + (int)(c.x * 3), py = oy + (int)(c.y * 3);
  if (((int)(tNow * 4)) & 1) rectFill(px - 1, py - 1, px + 2, py + 2, 1);
  lineFB(px, py, px + (int)(cosf(c.a) * 6), py + (int)(sinf(c.a) * 6), true);
}

static void presentView() {
  uint16_t fg = PALC[pal];
  scr.fillSprite(0);
  for (int y = 0; y < VH; y++) {
    const uint8_t* row = fb + y * STRIDE;
    int run = -1;
    for (int bx = 0; bx < STRIDE; bx++) {
      uint8_t v = row[bx];
      if (v == 0) { if (run >= 0) { scr.drawFastHLine(run, y, bx * 8 - run, fg); run = -1; } continue; }
      if (v == 0xFF) { if (run < 0) run = bx * 8; continue; }
      for (int k = 0; k < 8; k++) {
        int x = bx * 8 + k;
        if (v & (0x80 >> k)) { if (run < 0) run = x; }
        else if (run >= 0) { scr.drawFastHLine(run, y, x - run, fg); run = -1; }
      }
    }
    if (run >= 0) scr.drawFastHLine(run, y, VW - run, fg);
  }
  scr.pushSprite(0, 0);
}

static void drawFrame() {
  const Ent& c = E[camId];
  // линия горизонта: покачивание при ходьбе и тряска от взрывов
  int hb = (int)(sinf(bobPh * 2.0f) * 1.6f * bobAmt);
  int sk = (shake > 0.05f) ? (int)(sinf(tNow * 70.0f) * shake) : 0;
  gHor = VH / 2 + hb + sk;
  // освещение: вспышки выстрелов и взрывов
  int light = (flashT > 0 && c.wpn != 0) ? 2 : 0;
  for (int i = 0; i < MAXFX; i++) {
    if (!FX[i].on || FX[i].kind != 0 || FX[i].t > 0.2f) continue;
    float dx = FX[i].x - c.x, dy = FX[i].y - c.y;
    if (dx * dx + dy * dy < 36.0f) light += 3;
  }
  if (light > 5) light = 5;
  renderView(c, light);
  drawSprites(c);
  if (c.alive) drawGun(c);
  int hor = VH / 2;
  rectFill(113, hor, 117, hor + 1, 1);
  rectFill(123, hor, 127, hor + 1, 1);
  rectFill(120, hor - 5, 121, hor - 2, 1);
  rectFill(120, hor + 3, 121, hor + 6, 1);
  if (hitT > 0) {
    lineFB(114, hor - 6, 118, hor - 2, true); lineFB(126, hor - 6, 122, hor - 2, true);
    lineFB(114, hor + 7, 118, hor + 3, true); lineFB(126, hor + 7, 122, hor + 3, true);
  }
  if (hurtDirT > 0 && camId == 0) {                  // индикатор направления урона
    if (hurtRel > 0.8f && hurtRel < 2.4f) rectFill(VW - 5, 20, VW, 88, 2);
    else if (hurtRel < -0.8f && hurtRel > -2.4f) rectFill(0, 20, 5, 88, 2);
    else if (fabsf(hurtRel) <= 0.8f) rectFill(70, 0, 170, 4, 2);
    else rectFill(70, VH - 4, 170, VH, 2);
  }
  {                                                  // индикаторы усилений
    int slot = 0;
    float tm[3] = {c.quad, c.haste, c.suit};
    int ik[3] = {6, 7, 8};
    for (int q = 0; q < 3; q++) {
      if (tm[q] <= 0) continue;
      int x0 = 3 + slot * 12;
      slot++;
      for (int v = 0; v < 8; v++)
        for (int u = 0; u < 8; u++) pxSet(x0 + u, 3 + v, (ICON[ik[q]][v] >> (7 - u)) & 1);
      int bl = (int)(tm[q] * 8.0f / 20.0f);
      for (int u = 0; u < 8; u++) pxSet(x0 + u, 12, u < bl);
    }
  }
  if (showMap) drawMiniMap(c);
  if (hurtT > 0.18f) for (int i = 0; i < STRIDE * VH; i++) fb[i] = ~fb[i];
  presentView();
}

// ----------------------------------------------------------------------------
//  HUD И МЕНЮ
// ----------------------------------------------------------------------------
static void drawHUD() {
  uint16_t fg = PALC[pal];
  hud.fillSprite(0);
  hud.setTextColor(fg, (uint16_t)0);
  char b[48], r[24];
  const Ent& c = E[camId];
  hud.setTextSize(2);
  if (state == ST_PLAY || state == ST_INTRO) {
    if (state == ST_INTRO) {
      if (dm) snprintf(b, sizeof b, "DEATHMATCH");
      else snprintf(b, sizeof b, "ROUND %d", roundNo);
      hud.drawString(b, 0, 0);
    } else {
      snprintf(b, sizeof b, "HP%3d AR%3d", c.hp, c.ar);
      hud.drawString(b, 0, 0);
      if (c.wpn == 0) snprintf(r, sizeof r, "%s", WS[0]);
      else snprintf(r, sizeof r, "%s %d", WS[c.wpn], c.ammo[c.wpn]);
      hud.drawString(r, 239 - hud.textWidth(r), 0);
    }
  } else if (state == ST_ROUNDEND) {
    hud.drawString(lastWin == 0 ? "LOYALISTS WIN" : (lastWin == 1 ? "CHAOS WINS" : "DRAW"), 0, 0);
  } else if (state == ST_MATCHEND) {
    hud.drawString(scoreA == scoreB ? "DRAW" : (scoreA > scoreB ? "VICTORY!" : "DEFEAT"), 0, 0);
  } else if (state == ST_PAUSE) {
    hud.drawString("PAUSED", 0, 0);
  }
  hud.setTextSize(1);
  int tl = (int)roundT; if (tl < 0) tl = 0;
  int la = 0, lb = 0;
  for (int i = 0; i < NE; i++) if (E[i].alive) { if (E[i].team == 0) la++; else lb++; }
  bool slots = false;
  if (state == ST_PLAY && msgT > 0) {
    snprintf(b, sizeof b, "%s", msg);
  } else if (state == ST_PLAY) {
    snprintf(b, sizeof b, "LOY %d:%d CHA %d:%02d %dv%d", scoreA, scoreB, tl / 60, tl % 60, la, lb);
    slots = true;
  } else if (state == ST_INTRO) {
    snprintf(b, sizeof b, "FOR THE EMPEROR!  LOY %d:%d CHA", scoreA, scoreB);
  } else if (state == ST_ROUNDEND) {
    snprintf(b, sizeof b, "ROUND %d   LOY %d:%d CHA", roundNo, scoreA, scoreB);
  } else if (state == ST_MATCHEND) {
    snprintf(b, sizeof b, "FINAL %d:%d   ENTER = MENU", scoreA, scoreB);
  } else {
    snprintf(b, sizeof b, "ENTER RESUME   DEL MENU");
  }
  hud.drawString(b, 0, 16);
  if (slots) {                                       // слоты оружия 1..8
    for (int w = 0; w < 8; w++) {
      int x = 142 + w * 12;
      bool own = (c.has & (1 << w)) && (w == 0 || c.ammo[w] > 0);
      bool cur = (w == c.wpn);
      char ch[2] = {(char)('1' + w), 0};
      if (cur) hud.fillRect(x - 1, 15, 10, 10, fg);
      hud.setTextColor(cur ? (uint16_t)0 : fg, cur ? fg : (uint16_t)0);
      if (own) hud.drawString(ch, x + 1, 16);
      else hud.drawPixel(x + 4, 20, fg);
    }
    hud.setTextColor(fg, (uint16_t)0);
  }
  if (state == ST_PLAY) {
    int wa = (c.ar * 238) / 200; if (wa > 238) wa = 238;
    int wh = (c.hp * 238) / 200; if (wh > 238) wh = 238;
    if (wa > 0) hud.drawFastHLine(0, 24, wa, fg);
    if (c.hp > 25 || (((int)(tNow * 4)) & 1)) hud.fillRect(0, 25, wh, 2, fg);
    if (c.quad > 0 && (((int)(tNow * 6)) & 1)) hud.drawRect(0, 0, VW, 27, fg);
  }
  hud.pushSprite(0, VH);
}

static void drawMenu() {
  auto& d = M5Cardputer.Display;
  uint16_t fg = PALC[pal];
  d.fillScreen(0);
  d.setTextColor(fg, (uint16_t)0);
  d.setTextSize(2);
  d.drawString("ASTARTES ARENA", 8, 3);
  d.setTextSize(1);
  d.drawString("IN THE GRIM DARKNESS OF THE FAR FUTURE", 8, 22);
  d.drawString("THERE IS ONLY WAR.", 8, 31);
  d.drawString("5v5 TEAM COMBAT - WARHAMMER 40K", 8, 43);
  char b[48];
  d.drawString("[1] CATHEDRAL  [2] FORGE  [3] VOID LOCK", 8, 56);
  snprintf(b, sizeof b, "[D] DIFFICULTY: %s", DIFFN[diff]);
  d.drawString(b, 8, 65);
  snprintf(b, sizeof b, "[P] PALETTE: %s", PALN[pal]);
  d.drawString(b, 8, 74);
  snprintf(b, sizeof b, "[T] A/D = %s   Q/E = %s", adStrafe ? "STRAFE" : "TURN", adStrafe ? "TURN" : "STRAFE");
  d.drawString(b, 8, 83);
  snprintf(b, sizeof b, "[G] MODE: %s", dm ? "DEATHMATCH 25 FRAGS" : "ROUNDS TO 10");
  d.drawString(b, 8, 92);
  d.drawString("S FWD Z BACK SPACE FIRE 1-8 TAB SCORE", 8, 102);
  d.drawString("[ ] CYCLE  M MAP  ` PAUSE", 8, 111);
  d.drawString("PRESS 1 / 2 / 3 TO DEPLOY", 8, 122);
}

// ----------------------------------------------------------------------------
//  ВВОД
// ----------------------------------------------------------------------------
static void readKeys() {
  KP = K;
  memset(&K, 0, sizeof K);
  auto& ks = M5Cardputer.Keyboard.keysState();
  for (char ch : ks.word) {
    char c = ch;
    if (c >= 'A' && c <= 'Z') c += 32;
    switch (c) {
      case 's': K.s = 1; break;
      case 'z': K.z = 1; break;
      case 'a': K.a = 1; break;
      case 'd': K.d = 1; break;
      case 'q': K.q = 1; break;
      case 'e': K.e = 1; break;
      case ';': K.up = 1; break;
      case '.': K.dn = 1; break;
      case ',': K.lt = 1; break;
      case '/': K.rt = 1; break;
      case ' ': K.fire = 1; break;
      case 'm': K.m = 1; break;
      case 'p': K.p = 1; break;
      case 't': K.t = 1; break;
      case 'g': K.g = 1; break;
      case '[': K.lb = 1; break;
      case ']': K.rb = 1; break;
      case '`': K.esc = 1; break;
      default: if (c >= '1' && c <= '8') K.n[c - '1'] = 1; break;
    }
  }
  if (ks.enter) { K.enter = 1; K.fire = 1; }
  if (ks.del) K.del = 1;
  K.tab = ks.tab;
  if (M5Cardputer.BtnA.isPressed()) K.fire = 1;
}

// ----------------------------------------------------------------------------
//  SETUP / LOOP
// ----------------------------------------------------------------------------
static void saveSettings() {
  Preferences pr;
  pr.begin("astarte", false);
  pr.putUChar("diff", (uint8_t)diff);
  pr.putUChar("pal", (uint8_t)pal);
  pr.putBool("ad", adStrafe);
  pr.putBool("dm", dm);
  pr.end();
}
static void loadSettings() {
  Preferences pr;
  pr.begin("astarte", true);
  diff = pr.getUChar("diff", 1) % 3;
  pal = pr.getUChar("pal", 0) % 5;
  adStrafe = pr.getBool("ad", false);
  dm = pr.getBool("dm", false);
  pr.end();
}
// таблица счёта (удерживать TAB)
static void drawScoreboard() {
  uint16_t fg = PALC[pal];
  scr.fillSprite(0);
  scr.setTextColor(fg, (uint16_t)0);
  scr.setTextSize(1);
  char b[40];
  snprintf(b, sizeof b, "%s   LOY %d : %d CHA", dm ? "DEATHMATCH" : "ROUNDS", scoreA, scoreB);
  scr.drawString(b, 4, 2);
  scr.drawString("LOYALISTS    K  D", 4, 14);
  scr.drawString("CHAOS        K  D", 124, 14);
  scr.drawFastHLine(0, 24, VW, fg);
  scr.drawFastVLine(120, 12, 70, fg);
  for (int i = 0; i < 5; i++) {
    snprintf(b, sizeof b, "%c%-8s%3d%3d", E[i].alive ? ' ' : 'x', BN[i], fragK[i], fragD[i]);
    scr.drawString(b, 4, 28 + i * 10);
    snprintf(b, sizeof b, "%c%-8s%3d%3d", E[5 + i].alive ? ' ' : 'x', BN[5 + i], fragK[5 + i], fragD[5 + i]);
    scr.drawString(b, 124, 28 + i * 10);
  }
  scr.pushSprite(0, 0);
}

void setup() {
  auto cfg = M5.config();
  M5Cardputer.begin(cfg, true);
  M5Cardputer.Display.setRotation(0); // M5GFX 0.3.x: landscape 240x135
  M5Cardputer.Display.fillScreen(0);
  M5Cardputer.Speaker.setVolume(150);
  PALC[0] = (uint16_t)M5Cardputer.Display.color565(255, 176, 0);
  PALC[1] = (uint16_t)M5Cardputer.Display.color565(70, 255, 100);
  PALC[2] = (uint16_t)M5Cardputer.Display.color565(150, 220, 255);
  PALC[3] = (uint16_t)M5Cardputer.Display.color565(235, 225, 200);
  PALC[4] = (uint16_t)M5Cardputer.Display.color565(255, 70, 50);
  scr.setColorDepth(16);
  scr.createSprite(VW, VH);
  hud.setColorDepth(16);
  hud.createSprite(VW, 27);
  randomSeed(esp_random());
  loadSettings();
  memset(&K, 0, sizeof K);
  memset(&KP, 0, sizeof KP);
  msg[0] = 0;
  buildMap(0);
  buildSpawns();
  state = ST_MENU;
  menuDirty = true;
  lastMs = millis();
}

void loop() {
  M5Cardputer.update();
  readKeys();
  uint32_t now = millis();
  float dt = (now - lastMs) * 0.001f;
  lastMs = now;
  if (dt > 0.08f) dt = 0.08f;
  if (dt < 0.001f) dt = 0.001f;

  if (EDGE(p)) { pal = (pal + 1) % 5; menuDirty = true; saveSettings(); }

  switch (state) {
    case ST_MENU:
      if (EDGE(d)) { diff = (diff + 1) % 3; menuDirty = true; saveSettings(); }
      if (EDGE(t)) { adStrafe = !adStrafe; menuDirty = true; saveSettings(); }
      if (EDGE(g)) { dm = !dm; menuDirty = true; saveSettings(); }
      if (K.n[0] && !KP.n[0]) startMatch(0);
      else if (K.n[1] && !KP.n[1]) startMatch(1);
      else if (K.n[2] && !KP.n[2]) startMatch(2);
      if (state == ST_MENU && menuDirty) { drawMenu(); menuDirty = false; }
      return;
    case ST_INTRO:
      updateWorld(dt, false);
      stT -= dt;
      if (stT <= 0) { state = ST_PLAY; say("FIGHT!", 1.5f); snd(500, 120); }
      break;
    case ST_PLAY:
      if (EDGE(esc)) { state = ST_PAUSE; break; }
      if (EDGE(m)) showMap = !showMap;
      updateWorld(dt, true);
      if (dm) checkDmEnd(); else checkRoundEnd();
      break;
    case ST_ROUNDEND:
      updateWorld(dt, false);
      stT -= dt;
      if (stT <= 0) {
        if (scoreA >= 10 || scoreB >= 10) state = ST_MATCHEND;
        else nextRound();
      }
      break;
    case ST_MATCHEND:
      updateWorld(dt, false);
      if (EDGE(enter)) { state = ST_MENU; menuDirty = true; return; }
      break;
    case ST_PAUSE:
      if (EDGE(enter)) { state = ST_PLAY; }
      else if (EDGE(del)) { state = ST_MENU; menuDirty = true; return; }
      drawHUD();
      return;
  }
  if (K.tab) drawScoreboard(); else drawFrame();
  drawHUD();
}