// ============================================================================
//  TILT ALL  —  tilt-ball game for M5Stack Cardputer ADV (portrait, IMU control)
//  Libraries: M5Cardputer (>=1.1.x), M5Unified, M5GFX.  Board: M5Stack-StampS3 / Cardputer
//
//  Goal: roll ALL balls into the glowing holes. Dark pits send a ball back to start.
//
//  Menu keys : ;  up    .  down    ,  left (-)    /  right (+)    ENTER ok    ` back
//  In game   : c ball colour | t theme | e effects | - = volume | [ ] brightness
//              r restart     | z quick zero (current pose = flat) | ` menu
// ============================================================================
#include <M5Cardputer.h>
#include <Preferences.h>

#define W 135
#define H 240
#define CS 15            // tile size
#define GW 9
#define GH 14
#define HUDH 30
#define NLV 6
#define NTH 8
#define NBC 10

static const float BALL_RADIUS   = 5.5f;   // ball radius, px
static const float GMAX = 330.f;  // gravity at full tilt, px/s^2
static const float MAXV = 170.f;  // speed limit, px/s
static const float REST = 0.35f;  // wall restitution

M5Canvas cv(&M5Cardputer.Display);
Preferences prefs;

// ------------------------------------------------------------------ colours
static inline uint16_t C(uint32_t x) { return ((x >> 8) & 0xF800) | ((x >> 5) & 0x07E0) | ((x >> 3) & 0x1F); }
static uint32_t mixc(uint32_t a, uint32_t b, float t) {
  int r = ((a >> 16) & 255) * (1 - t) + ((b >> 16) & 255) * t;
  int g = ((a >> 8) & 255) * (1 - t) + ((b >> 8) & 255) * t;
  int bl = (a & 255) * (1 - t) + (b & 255) * t;
  return (r << 16) | (g << 8) | bl;
}

struct Theme { const char* n; uint32_t bg, floor, wall, edge, goal, pit, hud; };
const Theme TH[NTH] = {
  {"MONO",   0x000000, 0x151515, 0x2C2C2C, 0x8C8C8C, 0xFFFFFF, 0x602020, 0xBBBBBB},
  {"NEON",   0x04020C, 0x0A0618, 0x180F3C, 0x7A5CFF, 0x00FFD0, 0xFF2060, 0xA890FF},
  {"AMBER",  0x080400, 0x140A02, 0x2E1A06, 0xFFA020, 0xFFE070, 0xAA2000, 0xFFB040},
  {"OCEAN",  0x020A12, 0x061826, 0x0E3350, 0x30B8FF, 0x80FFEE, 0xFF4060, 0x70C8FF},
  {"FOREST", 0x030804, 0x0A160C, 0x16341C, 0x50E070, 0xE0FF80, 0xE03030, 0x80E090},
  {"LAVA",   0x0A0202, 0x1A0808, 0x3A1010, 0xFF5030, 0xFFD060, 0x802010, 0xFF8060},
  {"CANDY",  0x120816, 0x201028, 0x4A2860, 0xFF70C8, 0x70FFE0, 0xFFE040, 0xFFA0E0},
  {"PAPER",  0xE8E4DC, 0xF6F3EC, 0xB8B2A6, 0x3A3630, 0x1E7A3C, 0xC03030, 0x403C34},
};
struct BCol { const char* n; uint8_t r, g, b; };
const BCol BC[NBC] = {
  {"CHROME", 222, 228, 238}, {"GOLD", 255, 196, 72}, {"COPPER", 238, 130, 84}, {"STEEL", 150, 170, 196},
  {"CYAN", 80, 224, 255},    {"MAGENTA", 255, 84, 206}, {"LIME", 150, 255, 90}, {"RED", 255, 72, 72},
  {"VIOLET", 156, 112, 255}, {"ONYX", 96, 100, 112}};

// ------------------------------------------------------------------ settings
struct Cfg {
  uint32_t magic;
  uint8_t vol, bright, ball, theme, rot;          // rot: 0 or 2 (portrait / flipped)
  uint8_t trail, sparks, ripple, autoCol, roll;
  uint8_t swapXY, invX, invY, fusion;             // fusion: 0 off, 1 on, 2 on inverted gyro sign
  uint8_t sens, dead, smooth, maxAng;             // sens 5..20 (x0.1), dead 0..20 (x0.5 deg), smooth 0..90 %, maxAng deg
  int8_t xAxis, yAxis, xSign, ySign;              // canonical axis map (set by wizard)
  uint8_t wizDone;
  float offX, offY;                               // zero offsets, degrees (canonical)
  float gb[3];                                    // gyro bias, deg/s
  float calA[3];                                  // accel vector at calibration
} cfg;
const uint32_t MAGIC = 0x7A110003;
uint16_t best[NLV];
uint8_t unlocked = 1;

void gyroDefaults() {
  cfg.swapXY = cfg.invX = cfg.invY = 0; cfg.fusion = 1;
  cfg.sens = 10; cfg.dead = 2; cfg.smooth = 30; cfg.maxAng = 30;
  cfg.xAxis = 0; cfg.yAxis = 1; cfg.xSign = 1; cfg.ySign = -1;
  cfg.wizDone = 0; cfg.offX = cfg.offY = 0;
  cfg.gb[0] = cfg.gb[1] = cfg.gb[2] = 0;
  cfg.calA[0] = 0; cfg.calA[1] = 0; cfg.calA[2] = 1;
}
void defaults() {
  memset(&cfg, 0, sizeof(cfg));
  cfg.magic = MAGIC; cfg.vol = 6; cfg.bright = 150; cfg.ball = 0; cfg.theme = 1; cfg.rot = 0;
  cfg.trail = 1; cfg.sparks = 1; cfg.ripple = 1; cfg.autoCol = 0; cfg.roll = 0;
  gyroDefaults();
}
void saveAll() {
  prefs.putBytes("cfg", &cfg, sizeof(cfg));
  prefs.putBytes("best", best, sizeof(best));
  prefs.putUChar("unl", unlocked);
}
void loadAll() {
  defaults();
  if (prefs.getBytesLength("cfg") == sizeof(cfg)) {
    Cfg t; prefs.getBytes("cfg", &t, sizeof(t));
    if (t.magic == MAGIC) cfg = t;
  }
  if (prefs.getBytesLength("best") == sizeof(best)) prefs.getBytes("best", best, sizeof(best));
  unlocked = prefs.getUChar("unl", 1);
  if (unlocked < 1) unlocked = 1;
  if (unlocked > NLV) unlocked = NLV;
}

// ------------------------------------------------------------------ levels
// # wall  . floor  S ball start  O goal hole  x pit
const char* const LV[NLV][GH] = {
  {"#########","#S......#","#.......#","#.#####.#","#.......#","#.......#","#.#####.#",
   "#.......#","#.......#","#.#####.#","#.......#","#.......#","#......O#","#########"},
  {"#########","#S...x..#","#.##.##.#","#....x..#","#.####.##","#..x....#","##.####.#",
   "#.......#","#.####.##","#...x...#","#.#####.#","#.......#","#xx...xO#","#########"},
  {"#########","#S.....S#","#.#...#.#","#.#.#.#.#","#...#...#","###.#.###","#.......#",
   "#.#####.#","#.......#","#..###..#","#.#...#.#","#.......#","#O.....O#","#########"},
  {"#########","#S..S..S#","#.#...#.#","#.#.#.#.#","#...x...#","#.##.##.#","#.......#",
   "#.#.#.#.#","#.x...x.#","#.#####.#","#.......#","#.##.##.#","#O..O..O#","#########"},
  {"#########","#S..x...#","#.#.#.#.#","#.#...#.#","#.#####.#","#...x...#","###.#.###",
   "#...x...#","#.#####.#","#.x...x.#","#.###.###","#.......#","#x.###xO#","#########"},
  {"#########","#S.....S#","#.#####.#","#...S...#","#.##.##.#","#.......#","#.#x#x#.#",
   "#.#.#.#.#","#...#...#","###.#.###","#.......#","#.##.##.#","#O..O..O#","#########"},
};

struct Ball { float x, y, vx, vy, sx, sy, t; float R[9]; uint8_t st; int8_t hole; float tx[8], ty[8]; uint8_t tn; };
Ball B[3];
bool wall[GH][GW];
int nBall, nHole, nPit;
float holeX[4], holeY[4]; bool holeFull[4];
float pitX[16], pitY[16];
int lvl = 0, falls = 0;
float levelT = 0; bool started = false, gameActive = false;
float gX = 0, gY = 0;

struct Pt { float x, y, vx, vy, l; uint16_t c; } P[40];
struct Rp { float x, y, t; } RP[4];

// ------------------------------------------------------------------ state
enum { ST_MENU, ST_GAME, ST_WIN, ST_TEST, ST_ERR };
enum { M_MAIN, M_LEVELS, M_GYRO, M_LOOK, M_SND };
int state = ST_MENU, menuId = M_MAIN, sel = 0;
bool imuOk = false;
String toastS; uint32_t toastT = 0;
Ball deco;

// ------------------------------------------------------------------ sound
struct Nt { uint16_t f, ms; };
const Nt JING[] = {{660, 90}, {880, 90}, {1100, 90}, {1320, 220}};
const Nt GOALS[] = {{900, 70}, {1250, 120}};
const Nt FALLS[] = {{320, 90}, {230, 90}, {150, 170}};
const Nt* seqP = nullptr; int seqN = 0, seqI = 0; uint32_t seqT = 0, lastSnd = 0;
void applyVol() { M5Cardputer.Speaker.setVolume(cfg.vol * 25); }
void applyBright() { M5Cardputer.Display.setBrightness(cfg.bright); }
void play(const Nt* s, int n) { seqP = s; seqN = n; seqI = 0; seqT = 0; }
void seqTick() {
  if (!seqP) return;
  if (millis() >= seqT) {
    if (seqI >= seqN) { seqP = nullptr; return; }
    if (cfg.vol) M5Cardputer.Speaker.tone(seqP[seqI].f, seqP[seqI].ms);
    seqT = millis() + seqP[seqI].ms + 8; seqI++;
  }
}
void tick(int f, int ms) {
  if (!cfg.vol || seqP) return;
  if (millis() - lastSnd < 45) return;
  lastSnd = millis(); M5Cardputer.Speaker.tone(f, ms);
}
void toast(String s) { toastS = s; toastT = millis(); }

// ------------------------------------------------------------------ text
void txt(const char* s, int x, int y, uint16_t col, int sz = 1, int al = 0) {
  cv.setTextSize(sz); cv.setTextColor(col);
  if (al == 0) cv.setTextDatum(top_left);
  else if (al == 1) cv.setTextDatum(top_center);
  else if (al == 2) cv.setTextDatum(top_right);
  else cv.setTextDatum(middle_center);
  cv.drawString(s, x, y);
}

// ------------------------------------------------------------------ keys
struct Keys { bool up = 0, down = 0, left = 0, right = 0, enter = 0, esc = 0; char c = 0; };

// Explicit prototypes for functions using sketch-defined types.
// This prevents Arduino's automatic prototype generator from placing
// incomplete custom types before their declarations.
void play(const Nt* s, int n);
Keys readKeys();
void ballIdent(Ball& b);
void rollBall(Ball& b, float dx, float dy);
void impact(Ball& b, float s, float nx, float ny);
void collideWalls(Ball& b);
void stepBall(Ball& b, float h);
Keys readKeys() {
  Keys k;
  if (M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed()) {
    auto st = M5Cardputer.Keyboard.keysState();
    if (st.enter) k.enter = 1;
    for (char ch : st.word) {
      switch (ch) {
        case ';': k.up = 1; break;
        case '.': k.down = 1; break;
        case ',': k.left = 1; break;
        case '/': k.right = 1; break;
        case '`': k.esc = 1; break;
        default: k.c = ch;
      }
    }
  }
  return k;
}

// ------------------------------------------------------------------ ball rendering
void ballIdent(Ball& b) { for (int i = 0; i < 9; i++) b.R[i] = (i % 4 == 0) ? 1.f : 0.f; }
int rollCnt = 0;
void rollBall(Ball& b, float dx, float dy) {
  float dist = sqrtf(dx * dx + dy * dy); if (dist < 0.001f) return;
  float ang = dist / BALL_RADIUS, ux = -dy / dist, uy = dx / dist;
  float c = cosf(ang), s = sinf(ang), t = 1 - c;
  float M[9] = {1 - t * uy * uy, t * ux * uy, s * uy,
                t * ux * uy, 1 - t * ux * ux, -s * ux,
                -s * uy, s * ux, c};
  float N[9];
  for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++)
    N[i * 3 + j] = M[i * 3] * b.R[j] + M[i * 3 + 1] * b.R[3 + j] + M[i * 3 + 2] * b.R[6 + j];
  memcpy(b.R, N, sizeof(N));
  if (++rollCnt % 90 == 0) {   // re-orthonormalise
    for (int r = 0; r < 2; r++) {
      float* v = &b.R[r * 3]; float l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
      v[0] /= l; v[1] /= l; v[2] /= l;
      if (r == 0) { float d = b.R[0] * b.R[3] + b.R[1] * b.R[4] + b.R[2] * b.R[5];
        b.R[3] -= d * b.R[0]; b.R[4] -= d * b.R[1]; b.R[5] -= d * b.R[2]; }
    }
    b.R[6] = b.R[1] * b.R[5] - b.R[2] * b.R[4];
    b.R[7] = b.R[2] * b.R[3] - b.R[0] * b.R[5];
    b.R[8] = b.R[0] * b.R[4] - b.R[1] * b.R[3];
  }
}

// Per-pixel shaded metal sphere: chrome-like horizon reflection + softbox + specular + rotating grooves
void drawBall(float cx, float cy, float sc, const float* R, int ci, float dark = 1.f) {
  const BCol& bc = BC[ci]; float r = BALL_RADIUS * sc; if (r < 0.6f) return;
  int x0 = (int)floorf(cx - r - 1), x1 = (int)ceilf(cx + r + 1), y0 = (int)floorf(cy - r - 1), y1 = (int)ceilf(cy + r + 1);
  const float Lx = -0.42f, Ly = -0.52f, Lz = 0.74f;
  for (int py = y0; py <= y1; py++) {
    if (py < 0 || py >= H) continue;
    for (int px = x0; px <= x1; px++) {
      if (px < 0 || px >= W) continue;
      float dx = px + 0.5f - cx, dy = py + 0.5f - cy;
      if (dx * dx + dy * dy > r * r) continue;
      float nx = dx / r, ny = dy / r, nz = sqrtf(fmaxf(0.f, 1.f - nx * nx - ny * ny));
      float rx = 2 * nz * nx, ry = 2 * nz * ny, e;
      if (ry < -0.08f) e = 0.55f - 0.5f * ry;
      else if (ry > 0.08f) e = 0.30f - 0.28f * ry;
      else e = 0.59f + (ry + 0.08f) / 0.16f * (0.278f - 0.59f);
      if (ry < -0.45f && rx > -0.75f && rx < -0.1f) e += 0.28f;   // softbox
      if (rx > 0.6f && rx < 0.78f && ry < 0.25f) e += 0.12f;      // strip light
      e *= 0.55f + 0.45f * nz;
      float ndl = nx * Lx + ny * Ly + nz * Lz, s = 0;
      if (ndl > 0) { s = ndl * ndl; s *= s; s *= s; s *= s; s *= s; }
      float mx = R[0] * nx + R[3] * ny + R[6] * nz, my = R[1] * nx + R[4] * ny + R[7] * nz;
      if (fabsf(my) < 0.07f || fabsf(mx) < 0.07f) e *= 0.5f;
      float v = e * dark;
      int rr = bc.r * v + 230 * s * dark, gg = bc.g * v + 230 * s * dark, bb = bc.b * v + 230 * s * dark;
      if (rr > 255) rr = 255; if (gg > 255) gg = 255; if (bb > 255) bb = 255;
      cv.drawPixel(px, py, C((rr << 16) | (gg << 8) | bb));
    }
  }
}

// ------------------------------------------------------------------ IMU / gyro processing
float rawA[3] = {0, 0, 1}, rawG[3] = {0, 0, 0}, fv[3] = {0, 0, 1};
bool fInit = false;
float angX = 0, angY = 0, tiltX = 0, tiltY = 0, rateHz = 0;

void mapVec(const float* a, float& gx, float& gy) {
  int ix = cfg.swapXY ? cfg.yAxis : cfg.xAxis, iy = cfg.swapXY ? cfg.xAxis : cfg.yAxis;
  float sx = (cfg.swapXY ? cfg.ySign : cfg.xSign) * (cfg.invX ? -1.f : 1.f);
  float sy = (cfg.swapXY ? cfg.xSign : cfg.ySign) * (cfg.invY ? -1.f : 1.f);
  gx = sx * a[ix]; gy = sy * a[iy];
}
static float angOf(float g) { return asinf(constrain(g, -1.f, 1.f)) * 57.29578f; }
void recalcOffsets() { float gx, gy; mapVec(cfg.calA, gx, gy); cfg.offX = angOf(gx); cfg.offY = angOf(gy); }

static float applyDead(float a, float dz) { if (fabsf(a) <= dz) return 0; return a > 0 ? a - dz : a + dz; }

void updateImu(float dt) {
  float a[3], g[3];
  if (!M5.Imu.getAccel(&a[0], &a[1], &a[2])) return;
  M5.Imu.getGyro(&g[0], &g[1], &g[2]);
  for (int i = 0; i < 3; i++) { rawA[i] = a[i]; rawG[i] = g[i]; }
  if (!fInit) { for (int i = 0; i < 3; i++) fv[i] = a[i]; fInit = true; }
  if (cfg.fusion) {   // vector complementary filter: f' = -w x f
    float s = (cfg.fusion == 2) ? -1.f : 1.f;
    float w0 = (g[0] - cfg.gb[0]) * 0.0174533f * s, w1 = (g[1] - cfg.gb[1]) * 0.0174533f * s, w2 = (g[2] - cfg.gb[2]) * 0.0174533f * s;
    float d0 = -(w1 * fv[2] - w2 * fv[1]), d1 = -(w2 * fv[0] - w0 * fv[2]), d2 = -(w0 * fv[1] - w1 * fv[0]);
    float al = 0.35f / (0.35f + dt);
    fv[0] = al * (fv[0] + d0 * dt) + (1 - al) * a[0];
    fv[1] = al * (fv[1] + d1 * dt) + (1 - al) * a[1];
    fv[2] = al * (fv[2] + d2 * dt) + (1 - al) * a[2];
  } else { for (int i = 0; i < 3; i++) fv[i] = a[i]; }
  float gx, gy; mapVec(fv, gx, gy);
  float ax = angOf(gx) - cfg.offX, ay = angOf(gy) - cfg.offY;
  if (cfg.rot == 2) { ax = -ax; ay = -ay; }
  float tau = cfg.smooth * 0.003f, k = dt / (tau + dt);
  angX += k * (ax - angX); angY += k * (ay - angY);
  float dz = cfg.dead * 0.5f, sc = cfg.sens * 0.1f / (float)cfg.maxAng;
  tiltX = constrain(applyDead(angX, dz) * sc, -1.f, 1.f);
  tiltY = constrain(applyDead(angY, dz) * sc, -1.f, 1.f);
}

// ------------------------------------------------------------------ calibration helpers
void msgScreen(const char* l1, const char* l2, const char* l3, float prog) {
  const Theme& t = TH[cfg.theme];
  cv.fillSprite(C(t.bg));
  txt(l1, W / 2, 40, C(t.edge), 2, 1);
  txt(l2, W / 2, 100, C(t.hud), 1, 1);
  txt(l3, W / 2, 116, C(t.hud), 1, 1);
  if (prog >= 0) {
    cv.drawRect(15, 150, W - 30, 10, C(t.edge));
    cv.fillRect(17, 152, (int)((W - 34) * constrain(prog, 0.f, 1.f)), 6, C(t.goal));
  }
  cv.pushSprite(0, 0);
}

bool doCalib(const char* title) {   // hold still ~1.6 s: zero offsets + gyro bias
  float sa[3] = {0, 0, 0}, sg[3] = {0, 0, 0}, mn[3] = {1e9, 1e9, 1e9}, mx[3] = {-1e9, -1e9, -1e9};
  int n = 0; uint32_t t0 = millis();
  while (millis() - t0 < 1600) {
    M5Cardputer.update();
    float a[3], g[3];
    if (M5.Imu.getAccel(&a[0], &a[1], &a[2])) {
      M5.Imu.getGyro(&g[0], &g[1], &g[2]); n++;
      for (int i = 0; i < 3; i++) { sa[i] += a[i]; sg[i] += g[i]; if (g[i] < mn[i]) mn[i] = g[i]; if (g[i] > mx[i]) mx[i] = g[i]; }
    }
    msgScreen(title, "HOLD STILL...", "", (millis() - t0) / 1600.f);
    delay(4);
  }
  bool ok = n > 20;
  if (ok) for (int i = 0; i < 3; i++) if (mx[i] - mn[i] > 25.f) ok = false;   // moved
  if (!ok) { msgScreen(title, "MOVED! TRY AGAIN", "", -1); delay(900); return false; }
  for (int i = 0; i < 3; i++) { cfg.calA[i] = sa[i] / n; cfg.gb[i] = sg[i] / n; }
  recalcOffsets(); fInit = false; angX = angY = 0;
  msgScreen(title, "ZERO + GYRO BIAS SET", "", -1); delay(700);
  return true;
}

void captureAvg(float out[3], int ms) {
  float s[3] = {0, 0, 0}; int n = 0; uint32_t t0 = millis();
  while (millis() - t0 < (uint32_t)ms) {
    M5Cardputer.update(); float a[3];
    if (M5.Imu.getAccel(&a[0], &a[1], &a[2])) { n++; for (int i = 0; i < 3; i++) s[i] += a[i]; }
    msgScreen("CAPTURING", "HOLD THE TILT", "", (millis() - t0) / (float)ms); delay(4);
  }
  for (int i = 0; i < 3; i++) out[i] = n ? s[i] / n : 0;
}

int waitEnter(const char* l1, const char* l2, const char* l3) {   // 1 = enter, 0 = esc
  const Theme& t = TH[cfg.theme];
  while (true) {
    M5Cardputer.update(); Keys k = readKeys();
    float a[3] = {0, 0, 1}; M5.Imu.getAccel(&a[0], &a[1], &a[2]);
    cv.fillSprite(C(t.bg));
    txt(l1, W / 2, 24, C(t.edge), 2, 1); txt(l2, W / 2, 70, C(t.hud), 1, 1); txt(l3, W / 2, 86, C(t.hud), 1, 1);
    const char* nm[3] = {"X", "Y", "Z"};
    for (int i = 0; i < 3; i++) {
      int y = 130 + i * 20; txt(nm[i], 6, y, C(t.hud));
      cv.drawRect(20, y - 1, 100, 10, C(t.wall));
      cv.fillRect(70, y + 1, (int)(constrain(a[i], -1.f, 1.f) * 48), 6, C(t.goal));
    }
    txt("ENTER = OK    ` = EXIT", W / 2, 218, C(t.hud), 1, 1);
    cv.pushSprite(0, 0);
    if (k.enter) return 1; if (k.esc) return 0;
    delay(10);
  }
}

void wizard() {
  float flip = (cfg.rot == 2) ? -1.f : 1.f;
  float a0[3], a1[3], a2[3];
  while (true) {
    if (!waitEnter("GYRO 1/3", "HOLD DEVICE IN YOUR", "NORMAL PLAY POSE")) return;
    if (doCalib("GYRO 1/3")) break;
  }
  for (int i = 0; i < 3; i++) a0[i] = cfg.calA[i];
  int xa = 0, ya = 1, xs = 1, ys = 1;
  while (true) {
    if (!waitEnter("GYRO 2/3", "TILT RIGHT EDGE DOWN", "THEN PRESS ENTER")) return;
    captureAvg(a1, 500);
    float best_ = 0; xa = -1;
    for (int i = 0; i < 3; i++) { float d = a1[i] - a0[i]; if (fabsf(d) > best_) { best_ = fabsf(d); xa = i; xs = d > 0 ? 1 : -1; } }
    if (xa >= 0 && best_ > 0.25f) break;
    msgScreen("TILT MORE!", "NEED > 15 DEG", "", -1); delay(900);
  }
  while (true) {
    if (!waitEnter("GYRO 3/3", "TILT BOTTOM EDGE DOWN", "THEN PRESS ENTER")) return;
    captureAvg(a2, 500);
    float best_ = 0; ya = -1;
    for (int i = 0; i < 3; i++) { if (i == xa) continue; float d = a2[i] - a0[i]; if (fabsf(d) > best_) { best_ = fabsf(d); ya = i; ys = d > 0 ? 1 : -1; } }
    if (ya >= 0 && best_ > 0.25f) break;
    msgScreen("TILT MORE!", "NEED > 15 DEG", "", -1); delay(900);
  }
  cfg.xAxis = xa; cfg.yAxis = ya; cfg.xSign = (int8_t)(xs * flip); cfg.ySign = (int8_t)(ys * flip);
  cfg.swapXY = cfg.invX = cfg.invY = 0; cfg.wizDone = 1;
  recalcOffsets(); fInit = false; saveAll();
  msgScreen("GYRO READY", "AXES MAPPED + SAVED", "CHECK IN LIVE TEST", -1); delay(1200);
}

void quickZero() {
  for (int i = 0; i < 3; i++) cfg.calA[i] = fv[i];
  recalcOffsets(); angX = angY = 0; saveAll(); toast("ZERO SET");
}

// ------------------------------------------------------------------ game
void spawn(float x, float y, int n, uint16_t c, float sp) {
  for (int i = 0; i < 40 && n > 0; i++) if (P[i].l <= 0) {
    float a = random(0, 628) / 100.f, s = sp * (0.3f + random(0, 100) / 150.f);
    P[i] = {x, y, cosf(a) * s, sinf(a) * s, 0.35f + random(0, 20) / 100.f, c}; n--;
  }
}
void addRipple(float x, float y) { for (int i = 0; i < 4; i++) if (RP[i].t <= 0 || RP[i].t > 0.6f) { RP[i] = {x, y, 0.001f}; return; } }

void applyAutoCol(int n) { if (cfg.autoCol) { cfg.theme = n % NTH; cfg.ball = (n * 3 + 1) % NBC; } }

void loadLevel(int n) {
  lvl = n; nBall = nHole = nPit = 0; falls = 0; levelT = 0; started = false;
  for (int i = 0; i < 40; i++) P[i].l = 0;
  for (int i = 0; i < 4; i++) RP[i].t = 0;
  for (int r = 0; r < GH; r++) for (int c = 0; c < GW; c++) {
    char ch = LV[n][r][c]; wall[r][c] = (ch == '#');
    float cx = c * CS + CS / 2.f, cy = HUDH + r * CS + CS / 2.f;
    if (ch == 'S' && nBall < 3) { Ball& b = B[nBall++]; memset(&b, 0, sizeof(b)); b.x = b.sx = cx; b.y = b.sy = cy; ballIdent(b); for (int k = 0; k < 6; k++) rollBall(b, random(-8, 9), random(-8, 9)); }
    if (ch == 'O' && nHole < 4) { holeX[nHole] = cx; holeY[nHole] = cy; holeFull[nHole] = false; nHole++; }
    if (ch == 'x' && nPit < 16) { pitX[nPit] = cx; pitY[nPit] = cy; nPit++; }
  }
}
void startLevel(int n) { applyAutoCol(n); loadLevel(n); gameActive = true; state = ST_GAME; }

void impact(Ball& b, float s, float nx, float ny) {
  if (s > 70) tick(200 + (int)(s * 2), 12);
  if (cfg.sparks && s > 110) spawn(b.x - nx * BALL_RADIUS, b.y - ny * BALL_RADIUS, 4, C(TH[cfg.theme].edge), s * 0.6f);
}

void collideWalls(Ball& b) {
  int c0 = (int)(b.x / CS), r0 = (int)((b.y - HUDH) / CS);
  for (int rr = r0 - 1; rr <= r0 + 1; rr++) for (int cc = c0 - 1; cc <= c0 + 1; cc++) {
    if (rr < 0 || rr >= GH || cc < 0 || cc >= GW || !wall[rr][cc]) continue;
    float rx0 = cc * CS, ry0 = HUDH + rr * CS, rx1 = rx0 + CS, ry1 = ry0 + CS;
    float px = constrain(b.x, rx0, rx1), py = constrain(b.y, ry0, ry1);
    float dx = b.x - px, dy = b.y - py, d2 = dx * dx + dy * dy;
    if (d2 < BALL_RADIUS * BALL_RADIUS) {
      float d = sqrtf(d2), nx, ny;
      if (d < 0.0001f) {
        float l = b.x - rx0, rg = rx1 - b.x, t = b.y - ry0, bt = ry1 - b.y, m = fminf(fminf(l, rg), fminf(t, bt));
        if (m == l) { nx = -1; ny = 0; } else if (m == rg) { nx = 1; ny = 0; } else if (m == t) { nx = 0; ny = -1; } else { nx = 0; ny = 1; }
        d = -m;
      } else { nx = dx / d; ny = dy / d; }
      float pen = BALL_RADIUS - d; b.x += nx * pen; b.y += ny * pen;
      float vn = b.vx * nx + b.vy * ny;
      if (vn < 0) { b.vx -= (1 + REST) * vn * nx; b.vy -= (1 + REST) * vn * ny; impact(b, -vn, nx, ny); }
    }
  }
}

void stepBall(Ball& b, float h) {
  b.vx += gX * h; b.vy += gY * h;
  float damp = 1.f - 1.2f * h; b.vx *= damp; b.vy *= damp;
  float sp = sqrtf(b.vx * b.vx + b.vy * b.vy);
  if (sp > MAXV) { b.vx *= MAXV / sp; b.vy *= MAXV / sp; }
  float ox = b.x, oy = b.y;
  b.x += b.vx * h; b.y += b.vy * h;
  collideWalls(b);
  rollBall(b, b.x - ox, b.y - oy);
}

void updateGame(float dt) {
  if (!started && (fabsf(tiltX) > 0.04f || fabsf(tiltY) > 0.04f)) started = true;
  if (started && state == ST_GAME) levelT += dt;
  gX = tiltX * GMAX; gY = tiltY * GMAX;
  const int sub = 3; float h = dt / sub;
  for (int s = 0; s < sub; s++) {
    for (int i = 0; i < nBall; i++) if (B[i].st == 0) stepBall(B[i], h);
    for (int i = 0; i < nBall; i++) for (int j = i + 1; j < nBall; j++) {
      if (B[i].st || B[j].st) continue;
      float dx = B[j].x - B[i].x, dy = B[j].y - B[i].y, d2 = dx * dx + dy * dy;
      if (d2 < 4 * BALL_RADIUS * BALL_RADIUS && d2 > 0.0001f) {
        float d = sqrtf(d2), nx = dx / d, ny = dy / d, pen = (2 * BALL_RADIUS - d) * 0.5f;
        B[i].x -= nx * pen; B[i].y -= ny * pen; B[j].x += nx * pen; B[j].y += ny * pen;
        float vn = (B[j].vx - B[i].vx) * nx + (B[j].vy - B[i].vy) * ny;
        if (vn < 0) { float m = -(1 + 0.5f) * vn * 0.5f;
          B[i].vx -= m * nx; B[i].vy -= m * ny; B[j].vx += m * nx; B[j].vy += m * ny;
          if (-vn > 40) tick(520, 10); }
      }
    }
  }
  bool all = true;
  for (int i = 0; i < nBall; i++) {
    Ball& b = B[i];
    if (b.st == 0) {
      all = false; float sp = sqrtf(b.vx * b.vx + b.vy * b.vy);
      if (cfg.roll && sp > 30) tick(70 + (int)(sp * 1.2f), 18);
      for (int k = 0; k < nHole; k++) if (!holeFull[k]) {
        float dx = holeX[k] - b.x, dy = holeY[k] - b.y, d = sqrtf(dx * dx + dy * dy);
        if (d < 9) { b.vx += dx * 40 * dt; b.vy += dy * 40 * dt; }
        if (d < 4.2f && sp < 190) { b.st = 1; b.t = 0; b.hole = k; holeFull[k] = true; break; }
      }
      if (b.st == 0) for (int k = 0; k < nPit; k++) {
        float dx = pitX[k] - b.x, dy = pitY[k] - b.y, d = sqrtf(dx * dx + dy * dy);
        if (d < 9) { b.vx += dx * 25 * dt; b.vy += dy * 25 * dt; }
        if (d < 4.5f) { b.st = 3; b.t = 0; b.hole = k; play(FALLS, 3); break; }
      }
      if (cfg.trail && b.st == 0) {
        if (b.tn < 8) { b.tx[b.tn] = b.x; b.ty[b.tn] = b.y; b.tn++; }
        else { memmove(b.tx, b.tx + 1, 7 * sizeof(float)); memmove(b.ty, b.ty + 1, 7 * sizeof(float)); b.tx[7] = b.x; b.ty[7] = b.y; }
      }
    } else if (b.st == 1) {
      all = false; b.t += dt;
      b.x += (holeX[b.hole] - b.x) * 12 * dt; b.y += (holeY[b.hole] - b.y) * 12 * dt;
      if (b.t >= 0.25f) { b.st = 2; play(GOALS, 2); if (cfg.ripple) addRipple(holeX[b.hole], holeY[b.hole]);
        if (cfg.sparks) spawn(holeX[b.hole], holeY[b.hole], 10, C(TH[cfg.theme].goal), 70); }
    } else if (b.st == 3) {
      all = false; b.t += dt;
      b.x += (pitX[b.hole] - b.x) * 12 * dt; b.y += (pitY[b.hole] - b.y) * 12 * dt;
      if (b.t >= 0.3f) { b.x = b.sx; b.y = b.sy; b.vx = b.vy = 0; b.st = 0; b.tn = 0; falls++; levelT += 3.0f;
        toast("+3s PIT"); if (cfg.sparks) spawn(b.sx, b.sy, 8, C(TH[cfg.theme].pit), 60); }
    }
  }
  for (int i = 0; i < 40; i++) if (P[i].l > 0) { P[i].l -= dt; P[i].x += P[i].vx * dt; P[i].y += P[i].vy * dt; P[i].vx *= 0.94f; P[i].vy *= 0.94f; }
  for (int i = 0; i < 4; i++) if (RP[i].t > 0) RP[i].t += dt;
  if (all && state == ST_GAME) {
    state = ST_WIN; play(JING, 4);
    uint16_t t10 = (uint16_t)(levelT * 10);
    if (best[lvl] == 0 || t10 < best[lvl]) best[lvl] = t10;
    if (lvl + 1 < NLV && unlocked < lvl + 2) unlocked = lvl + 2;
    saveAll();
  }
}

void drawField() {
  const Theme& t = TH[cfg.theme];
  cv.fillSprite(C(t.bg));
  cv.fillRect(0, HUDH, W, GH * CS, C(t.floor));
  uint16_t wc = C(t.wall), ec = C(t.edge);
  for (int r = 0; r < GH; r++) for (int c = 0; c < GW; c++) if (wall[r][c]) {
    int x = c * CS, y = HUDH + r * CS;
    cv.fillRect(x, y, CS, CS, wc);
    if (r > 0 && !wall[r - 1][c]) cv.drawFastHLine(x, y, CS, ec);
    if (r < GH - 1 && !wall[r + 1][c]) cv.drawFastHLine(x, y + CS - 1, CS, ec);
    if (c > 0 && !wall[r][c - 1]) cv.drawFastVLine(x, y, CS, ec);
    if (c < GW - 1 && !wall[r][c + 1]) cv.drawFastVLine(x + CS - 1, y, CS, ec);
  }
  float pulse = 0.5f + 0.5f * sinf(millis() * 0.006f);
  for (int k = 0; k < nPit; k++) {
    cv.fillCircle(pitX[k], pitY[k], 6, C(0x000000));
    cv.drawCircle(pitX[k], pitY[k], 6, C(t.pit));
  }
  for (int k = 0; k < nHole; k++) {
    uint16_t g = C(mixc(t.floor, t.goal, 0.4f + 0.6f * pulse));
    cv.fillCircle(holeX[k], holeY[k], 7, C(0x000000));
    cv.drawCircle(holeX[k], holeY[k], 7, g);
    if (holeFull[k]) cv.fillCircle(holeX[k], holeY[k], 3, C(t.goal));
    else cv.drawCircle(holeX[k], holeY[k], 4, C(mixc(0x000000, t.goal, 0.35f)));
  }
  for (int i = 0; i < 4; i++) if (RP[i].t > 0 && RP[i].t < 0.6f)
    cv.drawCircle(RP[i].x, RP[i].y, 7 + RP[i].t * 40, C(mixc(t.floor, t.goal, 1.f - RP[i].t / 0.6f)));
}

void drawHUD() {
  const Theme& t = TH[cfg.theme];
  cv.fillRect(0, 0, W, HUDH, C(mixc(t.bg, t.wall, 0.6f)));
  cv.drawFastHLine(0, HUDH - 1, W, C(t.edge));
  char b[24]; snprintf(b, 24, "LV %d/%d", lvl + 1, NLV); txt(b, 4, 4, C(t.hud));
  snprintf(b, 24, "%d.%d", (int)levelT, (int)(levelT * 10) % 10); txt(b, W - 4, 4, C(t.hud), 1, 2);
  for (int i = 0; i < nBall; i++) {
    if (B[i].st == 2) cv.fillCircle(9 + i * 13, 21, 4, C(t.goal)); else cv.drawCircle(9 + i * 13, 21, 4, C(t.hud));
  }
  if (millis() - toastT < 1400) txt(toastS.c_str(), W - 4, 17, C(t.goal), 1, 2);
  else { snprintf(b, 24, "PITS %d", falls); txt(b, W - 4, 17, C(t.hud), 1, 2); }
}

void drawGame() {
  const Theme& t = TH[cfg.theme];
  drawField();
  for (int i = 0; i < nBall; i++) {
    Ball& b = B[i];
    if (b.st == 2) continue;
    float sc = 1.f, dark = 1.f;
    if (b.st == 1) sc = fmaxf(0.f, 1.f - b.t / 0.25f);
    if (b.st == 3) { sc = fmaxf(0.f, 1.f - b.t / 0.3f); dark = 0.5f; }
    if (cfg.trail && b.st == 0) for (int k = 0; k < b.tn; k++) {
      float f = (k + 1) / 9.f;
      cv.fillCircle(b.tx[k], b.ty[k], 1 + (int)(f * 3), C(mixc(t.floor, ((uint32_t)BC[cfg.ball].r << 16) | (BC[cfg.ball].g << 8) | BC[cfg.ball].b, f * 0.45f)));
    }
    cv.fillCircle(b.x + 2, b.y + 3, (int)(BALL_RADIUS * sc), C(mixc(t.floor, 0x000000, 0.55f)));
    drawBall(b.x, b.y, sc, b.R, cfg.ball, dark);
  }
  for (int i = 0; i < 40; i++) if (P[i].l > 0) cv.fillRect((int)P[i].x, (int)P[i].y, 2, 2, P[i].c);
  drawHUD();
}

void drawWin() {
  const Theme& t = TH[cfg.theme];
  cv.fillRect(10, 70, W - 20, 100, C(t.bg)); cv.drawRect(10, 70, W - 20, 100, C(t.goal));
  txt("CLEAR!", W / 2, 80, C(t.goal), 2, 1);
  char b[28];
  snprintf(b, 28, "TIME %d.%ds", (int)levelT, (int)(levelT * 10) % 10); txt(b, W / 2, 108, C(t.hud), 1, 1);
  snprintf(b, 28, "BEST %d.%ds", best[lvl] / 10, best[lvl] % 10); txt(b, W / 2, 122, C(t.hud), 1, 1);
  snprintf(b, 28, "PITS %d", falls); txt(b, W / 2, 136, C(t.hud), 1, 1);
  txt(lvl + 1 < NLV ? "ENTER: NEXT" : "ENTER: MENU", W / 2, 154, C(t.edge), 1, 1);
}

// ------------------------------------------------------------------ menus
int menuCount(int m) { switch (m) { case M_MAIN: return 5; case M_LEVELS: return NLV; case M_GYRO: return 12; case M_LOOK: return 7; default: return 4; } }
const char* onoff(int v) { return v ? "ON" : "OFF"; }

void itemLine(int m, int i, String& n, String& v) {
  char b[24]; v = "";
  if (m == M_MAIN) { const char* t[] = {gameActive ? "RESUME" : "PLAY", "LEVELS", "GYRO SETUP", "COLORS & FX", "SOUND & SCREEN"}; n = t[i]; }
  else if (m == M_LEVELS) { snprintf(b, 24, "LEVEL %d", i + 1); n = b;
    if (i >= unlocked) v = "LOCKED"; else if (best[i]) { snprintf(b, 24, "%d.%ds", best[i] / 10, best[i] % 10); v = b; } else v = "--"; }
  else if (m == M_GYRO) {
    switch (i) {
      case 0: n = "CALIBRATE ZERO"; v = "ENTER"; break;
      case 1: n = "AXIS WIZARD"; v = cfg.wizDone ? "ENTER" : "! RUN"; break;
      case 2: n = "SWAP X/Y"; v = onoff(cfg.swapXY); break;
      case 3: n = "INVERT X"; v = onoff(cfg.invX); break;
      case 4: n = "INVERT Y"; v = onoff(cfg.invY); break;
      case 5: n = "SENSITIVITY"; snprintf(b, 24, "%d.%dx", cfg.sens / 10, cfg.sens % 10); v = b; break;
      case 6: n = "DEAD ZONE"; snprintf(b, 24, "%.1f deg", cfg.dead * 0.5f); v = b; break;
      case 7: n = "SMOOTHING"; snprintf(b, 24, "%d%%", cfg.smooth); v = b; break;
      case 8: n = "MAX ANGLE"; snprintf(b, 24, "%d deg", cfg.maxAng); v = b; break;
      case 9: n = "GYRO FUSION"; v = cfg.fusion == 0 ? "OFF" : (cfg.fusion == 1 ? "ON" : "ON-INV"); break;
      case 10: n = "LIVE TEST"; v = "ENTER"; break;
      default: n = "RESET GYRO"; v = "ENTER";
    }
  } else if (m == M_LOOK) {
    switch (i) {
      case 0: n = "BALL"; v = BC[cfg.ball].n; break;
      case 1: n = "THEME"; v = TH[cfg.theme].n; break;
      case 2: n = "TRAIL"; v = onoff(cfg.trail); break;
      case 3: n = "SPARKS"; v = onoff(cfg.sparks); break;
      case 4: n = "RIPPLES"; v = onoff(cfg.ripple); break;
      case 5: n = "AUTO COLORS"; v = onoff(cfg.autoCol); break;
      default: n = "RANDOMIZE"; v = "ENTER";
    }
  } else {
    switch (i) {
      case 0: n = "VOLUME"; snprintf(b, 24, "%d/10", cfg.vol); v = b; break;
      case 1: n = "BRIGHTNESS"; snprintf(b, 24, "%d%%", cfg.bright * 100 / 255); v = b; break;
      case 2: n = "FLIP SCREEN"; v = cfg.rot ? "180" : "0"; break;
      default: n = "ROLL SOUND"; v = onoff(cfg.roll);
    }
  }
}

void remap() { recalcOffsets(); }
void flipScreen() { cfg.rot = 0; M5Cardputer.Display.setRotation(0); toast("ROTATION LOCKED: 0"); }

void itemChange(int m, int i, int d) {
  if (m == M_GYRO) {
    switch (i) {
      case 2: cfg.swapXY ^= 1; remap(); break;
      case 3: cfg.invX ^= 1; remap(); break;
      case 4: cfg.invY ^= 1; remap(); break;
      case 5: cfg.sens = constrain(cfg.sens + d, 5, 20); break;
      case 6: cfg.dead = constrain(cfg.dead + d, 0, 20); break;
      case 7: cfg.smooth = constrain(cfg.smooth + d * 5, 0, 90); break;
      case 8: cfg.maxAng = constrain(cfg.maxAng + d * 5, 15, 60); break;
      case 9: cfg.fusion = (cfg.fusion + d + 3) % 3; fInit = false; break;
      default: return;
    }
  } else if (m == M_LOOK) {
    switch (i) {
      case 0: cfg.ball = (cfg.ball + d + NBC) % NBC; break;
      case 1: cfg.theme = (cfg.theme + d + NTH) % NTH; break;
      case 2: cfg.trail ^= 1; break;
      case 3: cfg.sparks ^= 1; break;
      case 4: cfg.ripple ^= 1; break;
      case 5: cfg.autoCol ^= 1; break;
      default: return;
    }
  } else if (m == M_SND) {
    switch (i) {
      case 0: cfg.vol = constrain(cfg.vol + d, 0, 10); applyVol(); tick(1000, 30); break;
      case 1: cfg.bright = constrain(cfg.bright + d * 15, 10, 255); applyBright(); break;
      case 2: flipScreen(); break;
      case 3: cfg.roll ^= 1; break;
    }
  } else return;
  saveAll();
}

void itemEnter(int m, int i) {
  if (m == M_MAIN) {
    if (i == 0) { if (gameActive) state = ST_GAME; else startLevel(0); }
    else { menuId = i == 1 ? M_LEVELS : i == 2 ? M_GYRO : i == 3 ? M_LOOK : M_SND; sel = 0; }
  } else if (m == M_LEVELS) { if (i < unlocked) startLevel(i); else toast("LOCKED"); }
  else if (m == M_GYRO) {
    if (i == 0) { doCalib("CALIBRATE"); saveAll(); }
    else if (i == 1) wizard();
    else if (i == 10) state = ST_TEST;
    else if (i == 11) { gyroDefaults(); fInit = false; saveAll(); toast("GYRO RESET"); }
    else itemChange(m, i, 1);
  } else if (m == M_LOOK) {
    if (i == 6) { cfg.ball = random(NBC); cfg.theme = random(NTH); saveAll(); }
    else itemChange(m, i, 1);
  } else itemChange(m, i, 1);
}

void drawMenu() {
  const Theme& t = TH[cfg.theme];
  cv.fillSprite(C(t.bg));
  const char* titles[] = {"TILT ALL", "LEVELS", "GYRO SETUP", "COLORS & FX", "SOUND & SCREEN"};
  cv.fillRect(0, 0, W, 22, C(mixc(t.bg, t.wall, 0.8f)));
  cv.drawFastHLine(0, 22, W, C(t.edge));
  txt(titles[menuId], 6, 7, C(t.hud));
  rollBall(deco, 1.2f, 0.4f);
  drawBall(W - 14, 11, 1.f, deco.R, cfg.ball);
  int n = menuCount(menuId), rh = n > 9 ? 16 : 20;
  for (int i = 0; i < n; i++) {
    int y = 28 + i * rh; String nm, val; itemLine(menuId, i, nm, val);
    if (i == sel) cv.fillRect(0, y - 3, W, rh - 1, C(mixc(t.bg, t.edge, 0.35f)));
    txt(nm.c_str(), 6, y, C(i == sel ? t.goal : t.hud));
    txt(val.c_str(), W - 5, y, C(i == sel ? t.goal : t.hud), 1, 2);
  }
  if (millis() - toastT < 1400) txt(toastS.c_str(), W / 2, 214, C(t.goal), 1, 1);
  txt("; . MOVE  , / SET  OK", W / 2, 228, C(mixc(t.bg, t.hud, 0.6f)), 1, 1);
}

void drawTest() {
  const Theme& t = TH[cfg.theme];
  cv.fillSprite(C(t.bg));
  txt("LIVE TEST", 6, 4, C(t.hud));
  int cx = W / 2, cy = 76;
  cv.drawRect(cx - 52, cy - 52, 104, 104, C(t.edge));
  cv.drawFastHLine(cx - 52, cy, 104, C(t.wall)); cv.drawFastVLine(cx, cy - 52, 104, C(t.wall));
  cv.drawCircle(cx, cy, 17, C(t.wall));
  float bx = cx + tiltX * 44, by = cy + tiltY * 44;
  drawBall(bx, by, 1.4f, deco.R, cfg.ball);
  rollBall(deco, tiltX * 2, tiltY * 2);
  char b[32]; int y = 136;
  snprintf(b, 32, "ACC %5.2f %5.2f %5.2f", rawA[0], rawA[1], rawA[2]); txt(b, 4, y, C(t.hud)); y += 11;
  snprintf(b, 32, "GYR %5.1f %5.1f %5.1f", rawG[0] - cfg.gb[0], rawG[1] - cfg.gb[1], rawG[2] - cfg.gb[2]); txt(b, 4, y, C(t.hud)); y += 11;
  snprintf(b, 32, "ANG X %5.1f  Y %5.1f", angX, angY); txt(b, 4, y, C(t.hud)); y += 11;
  snprintf(b, 32, "G   X %4d%% Y %4d%%", (int)(tiltX * 100), (int)(tiltY * 100)); txt(b, 4, y, C(t.hud)); y += 11;
  snprintf(b, 32, "MAP X:%d%+d Y:%d%+d", cfg.xAxis, cfg.xSign, cfg.yAxis, cfg.ySign); txt(b, 4, y, C(t.hud)); y += 11;
  snprintf(b, 32, "OFF %4.1f %4.1f  %dHz", cfg.offX, cfg.offY, (int)rateHz); txt(b, 4, y, C(t.hud));
  txt("ENTER: ZERO   `: BACK", W / 2, 228, C(mixc(t.bg, t.hud, 0.6f)), 1, 1);
}

void hotkey(char c) {
  char b[24];
  switch (c) {
    case 'c': cfg.ball = (cfg.ball + 1) % NBC; toast(BC[cfg.ball].n); break;
    case 't': cfg.theme = (cfg.theme + 1) % NTH; toast(TH[cfg.theme].n); break;
    case 'e': { int m = (cfg.trail | (cfg.sparks << 1) | (cfg.ripple << 2)); m = (m + 1) & 7;
      cfg.trail = m & 1; cfg.sparks = (m >> 1) & 1; cfg.ripple = (m >> 2) & 1; snprintf(b, 24, "FX %d", m); toast(b); break; }
    case '-': case '_': cfg.vol = constrain(cfg.vol - 1, 0, 10); applyVol(); snprintf(b, 24, "VOL %d", cfg.vol); toast(b); tick(1000, 30); break;
    case '=': case '+': cfg.vol = constrain(cfg.vol + 1, 0, 10); applyVol(); snprintf(b, 24, "VOL %d", cfg.vol); toast(b); tick(1000, 30); break;
    case '[': cfg.bright = constrain(cfg.bright - 20, 10, 255); applyBright(); snprintf(b, 24, "BRIGHT %d%%", cfg.bright * 100 / 255); toast(b); break;
    case ']': cfg.bright = constrain(cfg.bright + 20, 10, 255); applyBright(); snprintf(b, 24, "BRIGHT %d%%", cfg.bright * 100 / 255); toast(b); break;
    case 'r': loadLevel(lvl); break;
    case 'z': quickZero(); break;
    default: return;
  }
  saveAll();
}

// ------------------------------------------------------------------ setup / loop
uint32_t lastU = 0, lastR = 0; int frames = 0;

void setup() {
  auto c = M5.config();
  M5Cardputer.begin(c, true);
  prefs.begin("tiltall", false);
  loadAll();
  cfg.rot = 0;  // Cardputer ADV display orientation is fixed at rotation 0.
  M5Cardputer.Display.setRotation(0);
  applyBright(); applyVol();
  cv.setColorDepth(16);
  if (!cv.createSprite(W, H)) { M5Cardputer.Display.fillScreen(TFT_RED); while (true) delay(1000); }
  cv.setFont(&fonts::Font0);
  randomSeed(micros());
  memset(&deco, 0, sizeof(deco)); ballIdent(deco);
  for (int i = 0; i < 40; i++) P[i].l = 0;
  imuOk = M5.Imu.isEnabled();
  lastU = micros(); lastR = millis();
  if (!imuOk) state = ST_ERR;
  else {
    for (int i = 0; i < 20; i++) { M5Cardputer.update(); delay(10); }   // let IMU warm up
    if (!cfg.wizDone) wizard();
  }
}

void loop() {
  M5Cardputer.update();
  uint32_t now = micros(); float dt = (now - lastU) * 1e-6f; lastU = now;
  dt = constrain(dt, 0.001f, 0.04f);
  if (++frames >= 30) { rateHz = frames * 1000.f / (millis() - lastR); frames = 0; lastR = millis(); }
  Keys k = readKeys();
  if (imuOk) updateImu(dt);
  seqTick();

  switch (state) {
    case ST_ERR:
      msgScreen("NO IMU", "BMI270 NOT FOUND", "UPDATE M5 LIBRARIES", -1);
      break;
    case ST_MENU: {
      int n = menuCount(menuId);
      if (k.up) { sel = (sel + n - 1) % n; tick(1800, 6); }
      if (k.down) { sel = (sel + 1) % n; tick(1800, 6); }
      if (k.left) itemChange(menuId, sel, -1);
      if (k.right) itemChange(menuId, sel, 1);
      if (k.enter) { int m = menuId; itemEnter(menuId, sel); tick(1400, 10); (void)m; }
      if (k.esc) { if (menuId != M_MAIN) { menuId = M_MAIN; sel = 0; } else if (gameActive) state = ST_GAME; }
      if (state == ST_MENU) drawMenu();
      cv.pushSprite(0, 0);
      break;
    }
    case ST_GAME:
      if (k.c) hotkey(k.c);
      if (k.esc) { state = ST_MENU; menuId = M_MAIN; sel = 0; break; }
      updateGame(dt);
      drawGame();
      cv.pushSprite(0, 0);
      break;
    case ST_WIN:
      if (k.enter) {
        if (lvl + 1 < NLV) startLevel(lvl + 1); else { gameActive = false; state = ST_MENU; menuId = M_LEVELS; sel = 0; }
      }
      if (k.esc) { gameActive = false; state = ST_MENU; menuId = M_MAIN; sel = 0; }
      updateGame(dt);
      drawGame(); drawWin();
      cv.pushSprite(0, 0);
      break;
    case ST_TEST:
      if (k.enter) doCalib("TEST ZERO");
      if (k.esc) { state = ST_MENU; menuId = M_GYRO; sel = 10; }
      drawTest();
      cv.pushSprite(0, 0);
      break;
  }
  delay(1);
}