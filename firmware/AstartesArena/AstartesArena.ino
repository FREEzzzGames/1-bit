// ============================================================================
//  ASTARTES ARENA  -  M5Stack Cardputer ADV
//  1-бит рейкастер с упорядоченным дизерингом Байера (стиль Mac 1-bit / Doom).
//  Warhammer 40K, 3 арены, командный дезматч 5x5, до 10 выигранных раундов.
//  Оружие и подбираемые предметы по механике Quake 3.
//
//  Установка: папка AstartesArena/ , файл AstartesArena.ino
//  Библиотека: M5Cardputer (+ M5Unified, M5GFX)
//
//  УПРАВЛЕНИЕ
//   W / S  или  ; / .   вперёд / назад
//   A / D                шаг влево / вправо
//   Q / E  или  , / /    поворот влево / вправо
//   SPACE / ENTER / G0   огонь
//   1..8                 оружие   ( [ ] - предыдущее / следующее )
//   M                    мини-карта
//   P                    смена палитры
//   `  (ESC)             пауза
// ============================================================================
#include <M5Cardputer.h>
#include <math.h>
#include <string.h>

#define VW 240
#define VH 108
#define NC 120
#define STRIDE 30
#define MW 24
#define MH 24
#define NE 10
#define MAXIT 48
#define MAXPR 24
#define MAXFX 16
#define PI_F 3.14159265f

// ----------------------------------------------------------------------------
//  КАРТЫ  (верхняя половина 24x12, нижняя получается поворотом на 180 градусов)
//  '#' стена, '%' панель/колонна (другая текстура), '.' пол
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

// предметы
enum { T_HP = 0, T_MEGA, T_SHARD, T_AR50, T_AR100, T_AMMO, T_W = 10 };
struct IDef { int8_t x, y, t, m; };   // m=1 -> зеркально (поворот на 180)

static const IDef ID0[] = {
  {11,11,T_MEGA,0},{12,12,T_AR100,0},
  {14,5,T_W+4,1},{4,7,T_W+6,1},{5,5,T_W+2,1},{2,9,T_W+7,1},{21,3,T_W+5,1},{18,10,T_W+3,1},
  {7,3,T_AR50,1},{3,6,T_HP,1},{1,8,T_HP,1},{1,4,T_SHARD,1},{6,1,T_SHARD,1},{9,3,T_AMMO,1},{8,6,T_AMMO,1}
};
static const IDef ID1[] = {
  {9,11,T_MEGA,0},{14,12,T_AR100,0},
  {5,5,T_W+4,1},{20,9,T_W+6,1},{6,8,T_W+2,1},{14,4,T_W+7,1},{1,10,T_W+5,1},{20,10,T_W+3,1},
  {1,1,T_AR50,1},{4,6,T_HP,1},{10,5,T_HP,1},{1,3,T_SHARD,1},{6,10,T_SHARD,1},{8,2,T_SHARD,1},{9,7,T_AMMO,1}
};
static const IDef ID2[] = {
  {9,11,T_MEGA,0},{14,12,T_AR100,0},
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
static const uint8_t PW[3]     = {4,3,7};
static const float AIMERR[3]   = {0.20f,0.10f,0.04f};
static const char* const DIFFN[3] = {"NEOPHYTE","VETERAN","CAPTAIN"};
static const char* const MAPN[3]  = {"CATHEDRAL","FORGE","VOID LOCK"};
static const char* const PALN[5]  = {"AMBER","PHOSPHOR","ICE","BONE","BLOOD"};
static const char* const BN[NE]   = {"YOU","TITUS","CATO","SICARIUS","CASSIUS","KHARN","LUCIUS","TYPHUS","EREBUS","ZARAKH"};
static const char* const ITN[6]   = {"+25 HEALTH","IMPERIAL SKULL +100","BONE SHARD +5","ARMOR +50","POWER ARMOR +100","AMMO CRATE"};

static const uint8_t BAY[4][4] = {{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};

// спрайт десантника 16x20
static const uint16_t BODY[20] = {0x07E0,0x0FF0,0x0FF0,0x07E0,0x7FFE,0xFFFF,0xFFFF,0xEFF7,0xEFF7,0xE7E7,
                                  0xE7E7,0x07E0,0x0FF0,0x0FF0,0x0E70,0x0E70,0x0E70,0x0E70,0x1E78,0x1E78};
static const uint16_t HORN[20] = {0x2004,0x1008,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};

// иконки предметов 8x8 (0-5 предметы, 8-13 оружие 2..7)
static const uint8_t ICON[14][8] = {
  {0x18,0x18,0x18,0xFF,0xFF,0x18,0x18,0x18},   // HP
  {0x3C,0x7E,0xDB,0xFF,0x66,0x7E,0x3C,0x18},   // череп
  {0x18,0x3C,0x7E,0xFF,0x7E,0x3C,0x18,0x00},   // осколок
  {0xFF,0xFF,0xFF,0x7E,0x7E,0x3C,0x18,0x00},   // броня 50
  {0xFF,0xC3,0xDB,0xDB,0x66,0x66,0x3C,0x18},   // броня 100
  {0xFF,0x81,0xBD,0xA5,0xA5,0xBD,0x81,0xFF},   // ящик
  {0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},
  {0x00,0x00,0x7F,0xFF,0x7F,0x38,0x30,0x00},   // дробовик
  {0x00,0x0E,0x1F,0xFF,0xFF,0x1F,0x0E,0x00},   // гранатомёт
  {0x18,0x3C,0x3C,0x3C,0x7E,0x7E,0x66,0x00},   // ракетомёт
  {0x0C,0x18,0x30,0x7E,0x0C,0x18,0x30,0x20},   // лазер
  {0x00,0x24,0x24,0xFF,0xFF,0x24,0x24,0x00},   // рельса
  {0x3C,0x7E,0xFF,0xFF,0xFF,0xFF,0x7E,0x3C}    // плазма
};

// оружие от первого лица: прямоугольники (x относительно центра, y в кадре)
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
  float x, y, a;
  int hp, ar;
  uint8_t team, wpn, has;
  bool alive;
  int ammo[8];
  float cool, think, sT, seen;
  float px, py, ex, ey, gx, gy, wx, wy;
  int8_t tgt, sdir;
  bool hasGoal;
  uint8_t stuck;
};
struct Item { int8_t x, y; uint8_t t; bool on; float rt; };
struct Proj { float x, y, vx, vy; uint8_t type, owner; float life; bool on; };
struct Fx   { float x, y, t, dur, sz; bool on; };
struct SP   { float ty, tx; uint8_t k, i; };
struct Keys {
  bool w, s, a, d, q, e, up, dn, lt, rt, fire, m, p, esc, enter, del, lb, rb;
  bool n[9];
};

static Ent  E[NE];
static Item IT[MAXIT];
static int  nIt = 0;
static Proj PR[MAXPR];
static Fx   FX[MAXFX];
static SP   sps[100];

static uint8_t mp[MH][MW];
static int spA[5][2];
static uint8_t fb[STRIDE * VH];
static float zbuf[NC];
static uint8_t floorB[VH], ceilB[VH];
static uint16_t PALC[5];

static int mapId = 0, diff = 1, pal = 0, state = ST_MENU;
static int scoreA = 0, scoreB = 0, roundNo = 0, camId = 0, lastWin = -1;
static bool showMap = true, menuDirty = true;
static float stT = 0, roundT = 120, hurtT = 0, hitT = 0, flashT = 0, recoil = 0, beamT = 0;
static float bobPh = 0, decayT = 1, msgT = 0, tNow = 0;
static int beamKind = 0;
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

// DDA луч. Возвращает расстояние (для нормированного луча - евклидово)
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
static void spawnFx(float x, float y, float dur, float sz) {
  for (int i = 0; i < MAXFX; i++)
    if (!FX[i].on) { FX[i].x = x; FX[i].y = y; FX[i].t = 0; FX[i].dur = dur; FX[i].sz = sz; FX[i].on = true; return; }
}

static void hurt(int v, int a, int dmg, int wp) {
  Ent& t = E[v];
  if (!t.alive || dmg <= 0) return;
  if (v != a && t.team == E[a].team) return;      // без огня по своим
  if (v == a) dmg = (dmg + 1) / 2;                // самоурон вдвое меньше
  int save = (dmg * 2 + 2) / 3;                   // броня гасит 2/3
  if (save > t.ar) save = t.ar;
  t.ar -= save;
  t.hp -= dmg - save;
  if (v == 0) { hurtT = 0.3f; snd(120, 40); }
  if (a == 0 && v != a) { hitT = 0.25f; snd(1800, 30); }
  if (t.hp <= 0) {
    t.hp = 0;
    t.alive = false;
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
  for (int i = 0; i < NE; i++) {
    Ent& t = E[i];
    if (!t.alive) continue;
    float dx = t.x - x, dy = t.y - y;
    float d = sqrtf(dx * dx + dy * dy);
    if (d >= r) continue;
    if (d > 0.45f && !los(x, y, t.x, t.y)) continue;
    int dm = (int)(dmg * (1.0f - 0.65f * d / r));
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
      PR[i].vx = cs * sp; PR[i].vy = sn * sp;
      PR[i].type = type; PR[i].owner = owner;
      PR[i].life = (type == 1) ? 2.0f : 3.0f;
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
    if (pierce) { hurt(i, sh, dmg, s.wpn); hits++; }
    else if (pr < bd) { bd = pr; best = i; }
  }
  if (!pierce && best >= 0) { hurt(best, sh, dmg, s.wpn); hits = 1; }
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
  if (w > 0 && e.ammo[w] <= 0) { e.wpn = bestWeapon(e); e.cool = 0.15f; return; }
  float sp = (id == 0) ? 0.0f : AIMERR[diff];
  e.cool += WRATE[w];
  if (w > 0) e.ammo[w]--;
  float a = e.a;
  if (id == camId) { flashT = 0.07f; recoil = (w == 6 || w == 4 || w == 2) ? 9.0f : 3.0f; }
  switch (w) {
    case 0: hitscan(id, a, 1.25f, 50, false, 0.5f); if (id == 0) snd(300, 60); break;
    case 1: hitscan(id, a + rndf(-0.03f - sp, 0.03f + sp), 60, 8, false, 0.3f); if (id == 0) snd(900, 20); break;
    case 2:
      for (int k = 0; k < 10; k++) hitscan(id, a + rndf(-0.13f, 0.13f) + rndf(-sp, sp) * 0.5f, 60, 10, false, 0.3f);
      if (id == 0) snd(200, 90);
      break;
    case 3: spawnProj(id, 1, a + rndf(-sp, sp)); if (id == 0) snd(260, 50); break;
    case 4: spawnProj(id, 0, a + rndf(-sp, sp)); if (id == 0) snd(180, 80); break;
    case 5: hitscan(id, a + rndf(-sp, sp) * 0.5f, 9.0f, 8, false, 0.3f); if (id == 0) snd(1400 + random(0, 300), 25); break;
    case 6: hitscan(id, a + rndf(-sp, sp) * 0.4f, 60, 100, true, 0.3f); if (id == 0) snd(2400, 120); break;
    case 7: spawnProj(id, 2, a + rndf(-sp, sp)); if (id == 0) snd(1100, 25); break;
  }
  if (id == camId && (w == 5 || w == 6)) { beamT = (w == 6) ? 0.3f : 0.08f; beamKind = w; }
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
      if (!had) e.wpn = (id == 0) ? w : bestWeapon(e);
      nm = WN[w]; rt = 8;
    }
  }
  it.on = false;
  it.rt = rt;
  if (id == 0) { say(nm, 1.5f); snd(700, 40); }
  return true;
}

static void updateItems(float dt) {
  for (int i = 0; i < nIt; i++) {
    Item& it = IT[i];
    if (!it.on) { it.rt -= dt; if (it.rt <= 0) it.on = true; continue; }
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
static void chooseGoal(Ent& b) {
  if (b.seen > 0 && random(0, 100) < 60) { b.gx = b.ex; b.gy = b.ey; b.hasGoal = true; return; }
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
  if (b.sT <= 0) { b.sdir = random(0, 2) ? 1 : -1; b.sT = rndf(0.5f, 1.4f); }
  if (b.think <= 0) {
    b.think = 0.18f + rndf(0, 0.12f);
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
      b.wpn = pickWeaponBot(b, bd);
      b.ex = E[bt].x; b.ey = E[bt].y; b.seen = 4.0f;
    } else {
      float mv = fabsf(b.x - b.px) + fabsf(b.y - b.py);
      b.px = b.x; b.py = b.y;
      if (mv < 0.12f) b.stuck++; else b.stuck = 0;
      if (b.stuck >= 3) { b.stuck = 0; b.seen = 0; randomGoal(b); }
      else if (!b.hasGoal || ((int)b.x == (int)b.gx && (int)b.y == (int)b.gy)) chooseGoal(b);
      if (b.hasGoal) {
        bfs((int)b.gx, (int)b.gy);
        float tx, ty;
        if (stepToward(b, &tx, &ty)) { b.wx = tx; b.wy = ty; }
        else b.hasGoal = false;
      }
    }
  }
  float spd = 2.9f + 0.2f * diff, turn = 3.0f + 1.3f * diff;
  float vx = 0, vy = 0;
  if (b.tgt >= 0 && E[b.tgt].alive) {
    Ent& t = E[b.tgt];
    float dx = t.x - b.x, dy = t.y - b.y;
    float d = sqrtf(dx * dx + dy * dy) + 0.001f;
    float ang = atan2f(dy, dx);
    float da = angDiff(ang, b.a), adv = da, st = turn * dt;
    if (adv > st) adv = st; else if (adv < -st) adv = -st;
    b.a += adv;
    float rem = fabsf(angDiff(ang, b.a));
    float fw = 0;
    if (d > 6.0f) fw = 1.0f; else if (d < 2.5f) fw = -0.7f;
    float sd = b.sdir * 0.85f;
    float cs = cosf(b.a), sn = sinf(b.a);
    vx = cs * fw - sn * sd; vy = sn * fw + cs * sd;
    if (rem < 0.10f + AIMERR[diff] * 0.5f) fireWeapon(id);
  } else if (b.hasGoal) {
    float ang = atan2f(b.wy - b.y, b.wx - b.x);
    float da = angDiff(ang, b.a), adv = da, st = turn * dt;
    if (adv > st) adv = st; else if (adv < -st) adv = -st;
    b.a += adv;
    if (fabsf(da) < 1.0f) { vx = cosf(b.a); vy = sinf(b.a); }
  }
  float l = sqrtf(vx * vx + vy * vy);
  if (l > 1) { vx /= l; vy /= l; }
  moveEnt(b, vx * spd * dt, vy * spd * dt);
}

// ----------------------------------------------------------------------------
//  ИГРОК
// ----------------------------------------------------------------------------
static void trySwitch(Ent& e, int w) {
  if (w < 0 || w > 7) return;
  if (!(e.has & (1 << w))) return;
  if (w > 0 && e.ammo[w] <= 0) return;
  e.wpn = w;
  if (e.cool < 0.2f) e.cool = 0.2f;
}
static void playerControl(float dt) {
  Ent& p = E[0];
  if (!p.alive) return;
  float fw = ((K.w || K.up) ? 1.0f : 0.0f) - ((K.s || K.dn) ? 1.0f : 0.0f);
  float st = (K.d ? 1.0f : 0.0f) - (K.a ? 1.0f : 0.0f);
  float tr = ((K.e || K.rt) ? 1.0f : 0.0f) - ((K.q || K.lt) ? 1.0f : 0.0f);
  p.a += tr * 2.7f * dt;
  float cs = cosf(p.a), sn = sinf(p.a);
  float vx = cs * fw - sn * st, vy = sn * fw + cs * st;
  float l = sqrtf(vx * vx + vy * vy);
  if (l > 1) { vx /= l; vy /= l; }
  moveEnt(p, vx * 3.4f * dt, vy * 3.4f * dt);
  if (l > 0.1f) bobPh += dt * 9.0f;
  for (int i = 0; i < 8; i++) if (EDGE(n[i])) trySwitch(p, i);
  if (EDGE(lb)) { int w = p.wpn; for (int k = 0; k < 8; k++) { w = (w + 7) % 8; if ((p.has & (1 << w)) && (w == 0 || p.ammo[w] > 0)) { trySwitch(p, w); break; } } }
  if (EDGE(rb)) { int w = p.wpn; for (int k = 0; k < 8; k++) { w = (w + 1) % 8; if ((p.has & (1 << w)) && (w == 0 || p.ammo[w] > 0)) { trySwitch(p, w); break; } } }
  if (K.fire) fireWeapon(0);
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
  for (int i = 0; i < nIt; i++) { IT[i].on = true; IT[i].rt = 0; }
  for (int i = 0; i < MAXPR; i++) PR[i].on = false;
  for (int i = 0; i < MAXFX; i++) FX[i].on = false;
  roundT = 120; decayT = 1; camId = 0; beamT = 0; hurtT = 0; hitT = 0; msgT = 0; recoil = 0;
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
  nextRound();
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

static void selectCam() {
  if (E[0].alive) { camId = 0; return; }
  if (camId != 0 && E[camId].alive && E[camId].team == 0) return;
  for (int i = 1; i < 5; i++) if (E[i].alive) { camId = i; return; }
  camId = 0;
}

static void updateWorld(float dt, bool active) {
  tNow += dt;
  for (int i = 0; i < NE; i++) { E[i].cool -= dt; if (E[i].cool < -0.07f) E[i].cool = -0.07f; }
  if (active) {
    roundT -= dt;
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
    }
  }
  updateProj(dt);
  updateFx(dt);
  if (hurtT > 0) hurtT -= dt;
  if (hitT > 0) hitT -= dt;
  if (flashT > 0) flashT -= dt;
  if (beamT > 0) beamT -= dt;
  if (msgT > 0) msgT -= dt;
  recoil -= dt * 30.0f; if (recoil < 0) recoil = 0;
  selectCam();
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

static void initShade() {
  int hor = VH / 2;
  for (int y = 0; y < VH; y++) {
    if (y < hor) { float t = (float)(hor - y) / hor; ceilB[y] = 1 + (int)(t * 5); }
    else         { float t = (float)(y - hor) / (VH - hor); floorB[y] = 1 + (int)(t * 8); }
  }
}

static void renderView(const Ent& c) {
  const int hor = VH / 2;
  float dX = cosf(c.a), dY = sinf(c.a);
  float pX = -dY * 0.66f, pY = dX * 0.66f;
  for (int i = 0; i < NC; i++) {
    float cam = 2.0f * (i + 0.5f) / NC - 1.0f;
    float rx = dX + pX * cam, ry = dY + pY * cam;
    int type = 1, side = 0;
    float wx = 0;
    float d = castRay(c.x, c.y, rx, ry, &type, &side, &wx);
    if (d < 0.05f) d = 0.05f;
    zbuf[i] = d;
    int lh = (int)(VH / d);
    if (lh < 1) lh = 1;
    int y0 = hor - lh / 2, y1 = hor + lh / 2;
    int tx = (int)(wx * 8.0f) & 7;
    int bw = 15 - (int)(d * 1.1f);
    if (side) bw -= 3;
    if (bw < 3) bw = 3;
    int step = (8 << 16) / lh;
    int xb = i * 2;
    uint8_t* col = &fb[xb >> 3];
    uint8_t m0 = 0x80 >> (xb & 7), m1 = m0 >> 1;
    for (int y = 0; y < VH; y++) {
      int b;
      if (y < y0) b = ceilB[y];
      else if (y >= y1) b = floorB[y];
      else {
        int ty = (((y - y0) * step) >> 16) & 7;
        b = bw;
        if (type == 1) {
          bool mort = (ty == 0 || ty == 4) || (ty < 4 ? tx == 0 : tx == 4);
          if (mort) b = bw / 3;
        } else {
          if (tx == 0 || tx == 7 || ty == 0 || ty == 7) b = bw / 3;
          else if (tx >= 3 && tx <= 4 && ty >= 3 && ty <= 4) b = bw / 2;
        }
      }
      uint8_t* p = col + y * STRIDE;
      uint8_t v = *p & ~(m0 | m1);
      if (b > BAY[y & 3][xb & 3]) v |= m0;
      if (b > BAY[y & 3][(xb + 1) & 3]) v |= m1;
      *p = v;
    }
  }
}

static inline int bodyBit(int u, int v, bool horn) {
  if (u < 0 || u > 15 || v < 0 || v > 19) return 0;
  uint16_t m = BODY[v];
  if (horn) m |= HORN[v];
  if (v == 2) m &= ~0x0420;           // прорезь визора
  return (m >> (15 - u)) & 1;
}
static inline int iconBit(int k, int u, int v) {
  if (u < 0 || u > 7 || v < 0 || v > 7) return 0;
  return (ICON[k][v] >> (7 - u)) & 1;
}

static void drawSprites(const Ent& c) {
  const int hor = VH / 2;
  float dX = cosf(c.a), dY = sinf(c.a);
  float pX = -dY * 0.66f, pY = dX * 0.66f;
  float invDet = 1.0f / (pX * dY - dX * pY);
  int n = 0;
  auto add = [&](float x, float y, uint8_t k, uint8_t i) {
    float dx = x - c.x, dy = y - c.y;
    float ty = invDet * (-pY * dx + pX * dy);
    if (ty < 0.15f || n >= 100) return;
    float tx = invDet * (dY * dx - dX * dy);
    sps[n].ty = ty; sps[n].tx = tx; sps[n].k = k; sps[n].i = i;
    n++;
  };
  for (int i = 0; i < NE; i++) if (i != camId && E[i].alive) add(E[i].x, E[i].y, 0, i);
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
    if (s.k == 0) {
      const Ent& e = E[s.i];
      int h = (int)(lh * 0.74f); if (h < 3) h = 3;
      int w = (int)(h * 0.8f); if (w < 2) w = 2;
      int bottom = hor + lh / 2, top = bottom - h, left = sx - w / 2;
      bool horn = (e.team == 1), ally = (e.team == c.team);
      int cA = left < 0 ? 0 : left, cB = (left + w > NC) ? NC : left + w;
      int yA = top < 0 ? 0 : top, yB = bottom > VH ? VH : bottom;
      for (int cc = cA; cc < cB; cc++) {
        if (s.ty >= zbuf[cc]) continue;
        int u = (cc - left) * 16 / w;
        for (int y = yA; y < yB; y++) {
          int v = (y - top) * 20 / h;
          if (bodyBit(u, v, horn)) putPair(cc, y, ally ? 2 : 1);
          else if (bodyBit(u - 1, v, horn) || bodyBit(u + 1, v, horn) || bodyBit(u, v - 1, horn) || bodyBit(u, v + 1, horn)) putPair(cc, y, 0);
        }
      }
    } else if (s.k == 1) {
      const Item& it = IT[s.i];
      int k = (it.t >= T_W) ? (6 + it.t - T_W) : it.t;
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
    } else if (s.k == 2) {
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
    } else {
      const Fx& f = FX[s.i];
      float p = f.t / f.dur;
      float R = lh * f.sz * 0.5f * (0.4f + 0.6f * p);
      int cy = hor + lh / 8;
      int c0 = sx - (int)(R / 2) - 1, c1 = sx + (int)(R / 2) + 1;
      int y0 = cy - (int)R - 1, y1 = cy + (int)R + 1;
      for (int cc = c0; cc <= c1; cc++) {
        if (cc < 0 || cc >= NC || s.ty >= zbuf[cc]) continue;
        for (int y = y0; y <= y1; y++) {
          if (y < 0 || y >= VH) continue;
          float dx = (cc - sx) * 2.0f, dy = (float)(y - cy);
          float r2 = dx * dx + dy * dy;
          if (r2 > R * R) continue;
          if (p < 0.6f && r2 < R * R * 0.3f) putPair(cc, y, 1);
          else putPair(cc, y, 2);
        }
      }
    }
  }
}

static void drawGun(const Ent& c) {
  int w = c.wpn;
  int by = (int)(fabsf(cosf(bobPh)) * 3.0f + recoil);
  int cx = 120 + (int)(sinf(bobPh) * 4.0f);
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
  renderView(c);
  drawSprites(c);
  if (c.alive) drawGun(c);
  int hor = VH / 2;
  // прицел
  rectFill(113, hor, 117, hor + 1, 1);
  rectFill(123, hor, 127, hor + 1, 1);
  rectFill(120, hor - 5, 121, hor - 2, 1);
  rectFill(120, hor + 3, 121, hor + 6, 1);
  if (hitT > 0) {
    lineFB(114, hor - 6, 118, hor - 2, true); lineFB(126, hor - 6, 122, hor - 2, true);
    lineFB(114, hor + 7, 118, hor + 3, true); lineFB(126, hor + 7, 122, hor + 3, true);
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
      snprintf(b, sizeof b, "ROUND %d", roundNo);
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
    hud.drawString(scoreA > scoreB ? "VICTORY!" : "DEFEAT", 0, 0);
  } else if (state == ST_PAUSE) {
    hud.drawString("PAUSED", 0, 0);
  }
  hud.setTextSize(1);
  int tl = (int)roundT; if (tl < 0) tl = 0;
  int la = 0, lb = 0;
  for (int i = 0; i < NE; i++) if (E[i].alive) { if (E[i].team == 0) la++; else lb++; }
  if (state == ST_PLAY && msgT > 0) {
    snprintf(b, sizeof b, "%s", msg);
  } else if (state == ST_PLAY) {
    snprintf(b, sizeof b, "LOY %d:%d CHA   %d:%02d   %dv%d", scoreA, scoreB, tl / 60, tl % 60, la, lb);
  } else if (state == ST_INTRO) {
    snprintf(b, sizeof b, "FOR THE EMPEROR!  LOY %d:%d CHA", scoreA, scoreB);
  } else if (state == ST_ROUNDEND) {
    snprintf(b, sizeof b, "ROUND %d   LOY %d:%d CHA", roundNo, scoreA, scoreB);
  } else if (state == ST_MATCHEND) {
    snprintf(b, sizeof b, "FINAL %d:%d   ENTER = MENU", scoreA, scoreB);
  } else {
    snprintf(b, sizeof b, "ENTER RESUME   DEL MENU");
  }
  hud.drawString(b, 0, 17);
  if (state == ST_PLAY) {
    int w = (c.hp * 238) / 200;
    if (w > 238) w = 238;
    if (c.hp > 25 || (((int)(tNow * 4)) & 1)) hud.fillRect(0, 25, w, 2, fg);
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
  d.drawString("5v5 TEAM DEATHMATCH - FIRST TO 10 ROUNDS", 8, 45);
  char b[48];
  d.drawString("[1] CATHEDRAL  [2] FORGE  [3] VOID LOCK", 8, 58);
  snprintf(b, sizeof b, "[D] DIFFICULTY: %s", DIFFN[diff]);
  d.drawString(b, 8, 70);
  snprintf(b, sizeof b, "[P] PALETTE: %s", PALN[pal]);
  d.drawString(b, 8, 79);
  d.drawString("WS MOVE  AD STRAFE  QE TURN  SPACE FIRE", 8, 93);
  d.drawString("1-8 WEAPON  [ ] CYCLE  M MAP  ` PAUSE", 8, 102);
  d.drawString("PRESS 1 / 2 / 3 TO DEPLOY", 8, 118);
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
      case 'w': K.w = 1; break;
      case 's': K.s = 1; break;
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
      case '[': K.lb = 1; break;
      case ']': K.rb = 1; break;
      case '`': K.esc = 1; break;
      default: if (c >= '1' && c <= '8') K.n[c - '1'] = 1; break;
    }
  }
  if (ks.enter) { K.enter = 1; K.fire = 1; }
  if (ks.del) K.del = 1;
  if (M5Cardputer.BtnA.isPressed()) K.fire = 1;
}

// ----------------------------------------------------------------------------
//  SETUP / LOOP
// ----------------------------------------------------------------------------
void setup() {
  auto cfg = M5.config();
  M5Cardputer.begin(cfg, true);
  M5Cardputer.Display.setRotation(0);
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
  initShade();
  randomSeed(esp_random());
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

  if (EDGE(p)) { pal = (pal + 1) % 5; menuDirty = true; }

  switch (state) {
    case ST_MENU:
      if (EDGE(d)) { diff = (diff + 1) % 3; menuDirty = true; }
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
      checkRoundEnd();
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
  drawFrame();
  drawHUD();
}