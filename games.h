// ---------- games: tilt = move, tap = action, hold = exit ----------
static int gScore, gBest, gLives, gLevel, gBombs, gKills;
static bool gOver, gWait;
static float gX, gTilt, bx_, by_, vx_, vy_, gDist, gCurve, gCurveTo;
static uint32_t gHitAt, gNitroAt, gFrame, gStartAt;
static struct { float x, y, vx, vy; int life; } fx[24];
static struct { float x, y, v; int r; bool on; } rock[5], shot[6];
static struct { float e; int lane; bool on; } car[3];
static uint8_t brick[4];                                  // one bit per brick, 8 per row

static void boom(float x, float y, int n) {
  for (auto& p : fx) if (p.life <= 0 && n > 0) { p = {x, y, random(-30, 31) / 12.0f, random(-30, 31) / 12.0f, (int)random(6, 16)}; n--; }
}
static void fxDraw() {
  for (auto& p : fx) if (p.life > 0) { p.x += p.vx; p.y += p.vy; p.life--; if (p.x >= 0 && p.x < 128 && p.y >= 0 && p.y < 64) u8g2.drawPixel((int)p.x, (int)p.y); }
}
static void newWall() { for (auto& r : brick) r = 0xFF; }
static void hurt() { gHitAt = millis(); if (--gLives <= 0) gOver = true; }

void startGame() {
  tiltLoad();
  if (mpuOk && !tcalOk) tiltCalibrate();                  // once; Re-Zero asks again
  scr = PLAY; gScore = 0; gLives = 3; gLevel = 1; gBombs = 1; gKills = 0; gOver = false; gWait = true;
  gX = gameSel == 1 ? 0 : 64; gTilt = 0; gDist = gCurve = gCurveTo = 0; gHitAt = gNitroAt = gFrame = 0;
  for (auto& p : fx) p.life = 0;
  for (auto& r : rock) r.on = false;
  for (auto& s : shot) s.on = false;
  for (auto& c : car) c.on = false;
  newWall();
  gBest = prefs.getInt(("hs" + String(gameSel)).c_str(), 0);
  gStartAt = millis();
}

static void shooter(bool tap) {
  gX = constrain(gX + gTilt * 9, 6.0f, 121.0f);
  for (int i = 0; i < 18; i++) {                          // three layers of stars
    int sp = 1 + i % 3, y = (i * 23 + gFrame * sp) % 64;
    u8g2.drawPixel((i * 47) % 128, y); if (sp == 3 && y < 63) u8g2.drawPixel((i * 47) % 128, y + 1);
  }
  if (gFrame % 7 == 0) for (auto& s : shot) if (!s.on) { s = {gX, 50, 4, 0, true}; break; }
  int rate = max(8, 24 - gScore / 10);
  if (gFrame % rate == 0) for (auto& r : rock) if (!r.on) { r = {(float)random(8, 120), 0, 0.7f + min(gScore, 150) / 100.0f, (int)random(3, 7), true}; break; }
  if (tap && gBombs > 0) { gBombs--; for (auto& r : rock) if (r.on) { r.on = false; boom(r.x, r.y, 6); gScore++; } u8g2.drawCircle((int)gX, 56, 20); u8g2.drawCircle((int)gX, 56, 40); }
  for (auto& s : shot) if (s.on) { s.y -= s.v; if (s.y < 2) s.on = false; else u8g2.drawVLine((int)s.x, (int)s.y, 4); }
  for (auto& r : rock) if (r.on) {
    r.y += r.v;
    for (auto& s : shot) if (s.on && fabsf(s.x - r.x) <= r.r + 1 && fabsf(s.y - r.y) <= r.r + 2) {
      s.on = r.on = false; boom(r.x, r.y, 8); gScore++; if (++gKills % 15 == 0 && gBombs < 3) gBombs++; break;
    }
    if (!r.on) continue;
    if (r.y > 50 && r.y < 64 && fabsf(r.x - gX) < r.r + 5) { r.on = false; boom(r.x, r.y, 14); hurt(); continue; }
    if (r.y > 62) { r.on = false; continue; }
    int x = r.x, y = max((int)r.y, r.r);
    u8g2.drawCircle(x, y, r.r); u8g2.drawPixel(x - r.r / 2, y); u8g2.drawPixel(x + 1, y - r.r / 2);
  }
  if (millis() - gHitAt > 800 || gFrame % 4 < 2) {       // ship blinks after a hit
    int x = gX;
    u8g2.drawTriangle(x, 50, x - 3, 60, x + 4, 60); u8g2.drawTriangle(x - 2, 55, x - 6, 62, x, 60); u8g2.drawTriangle(x + 2, 55, x + 7, 62, x + 1, 60);
    if (gFrame % 2) u8g2.drawVLine(x, 61, 3);
  }
  for (int i = 0; i < gBombs; i++) u8g2.drawDisc(124 - i * 6, 13, 2);
}

static int roadX(float p) { return 64 + (int)(gCurve * (1 - p) * (1 - p)); }
static void drawCar(int x, int y, int w, bool me) {
  int h = max(3, w / 2), l = constrain(x - w / 2, 0, 127 - w);
  u8g2.drawRBox(l, y - h, w, h, w > 8 ? 2 : 0);
  if (w >= 8) { u8g2.drawFrame(l + w / 4, y - h - h / 2, w / 2, h / 2 + 1); u8g2.setDrawColor(0); u8g2.drawBox(l + 1, y - h + 2, 2, 2); u8g2.drawBox(l + w - 3, y - h + 2, 2, 2); u8g2.setDrawColor(1); }
  if (me) { u8g2.drawBox(l, y, 4, 2); u8g2.drawBox(l + w - 4, y, 4, 2); }
}
static void racer(bool tap) {
  if (tap) gNitroAt = millis();
  bool nitro = gNitroAt && millis() - gNitroAt < 1200, off = fabsf(gX) > 0.85f;
  float speed = (off ? 0.12f : 0.25f + min(gScore, 300) / 1500.0f) * (nitro ? 1.8f : 1.0f);
  gDist += speed; gScore = gDist / 4;
  if (gFrame % 90 == 0) gCurveTo = random(-45, 46);
  gCurve += (gCurveTo - gCurve) * 0.03f;
  gX = constrain(gX + gTilt * 0.14f - gCurve * speed * 0.0015f, -1.15f, 1.15f);
  u8g2.drawHLine(0, 18, 128);
  int m = 30 - (int)(gCurve / 3);                         // mountains move against the bend
  u8g2.drawLine(m - 20, 18, m, 9); u8g2.drawLine(m, 9, m + 18, 18);
  u8g2.drawLine(m + 62, 18, m + 80, 12); u8g2.drawLine(m + 80, 12, m + 94, 18);
  for (int y = 19; y < 64; y++) {
    float p = (y - 18) / 45.0f; int half = 4 + 52 * p, c = roadX(p);
    bool band = ((int)(4.0f / (p + 0.08f) + gDist * 3)) & 1;
    int w = band ? 1 + (int)(4 * p) : 1;
    u8g2.drawHLine(max(0, c - half - w), y, w); u8g2.drawHLine(min(127 - w, c + half), y, w);
    if (band) u8g2.drawHLine(c, y, 1 + (int)(2 * p));
  }
  if (gFrame % 28 == 0) for (auto& c : car) if (!c.on) { c = {0.05f, (int)random(-1, 2), true}; break; }
  for (auto& c : car) if (c.on) {
    c.e += speed * 0.07f * (0.4f + c.e);
    float p = c.e * c.e, lane = c.lane * 0.6f;
    if (c.e >= 1.0f) { c.on = false; continue; }
    int x = roadX(p) + (int)(lane * (4 + 52 * p)), y = 18 + (int)(45 * p);
    if (c.e > 0.9f && fabsf(lane - gX) < 0.4f && millis() - gHitAt > 1200) { c.on = false; boom(x, y - 4, 20); hurt(); continue; }
    drawCar(x, y, 4 + (int)(18 * p), false);
  }
  if (millis() - gHitAt > 1200 || gFrame % 4 < 2) drawCar(64 + (int)(gX * 52), 61, 22, true);
  if (nitro) for (int i = 0; i < 6; i++) u8g2.drawVLine((i < 3 ? 2 + i * 6 : 112 + (i - 3) * 6), (gFrame * 9 + i * 13) % 34 + 22, 7);
}

static void breaker(bool tap) {
  gX = constrain(gX + gTilt * 11, 13.0f, 114.0f);
  if (gWait) { bx_ = gX; by_ = 57; if (tap) { gWait = false; vx_ = random(2) ? 1.4f : -1.4f; vy_ = -(2.0f + min(gLevel, 5) * 0.25f); } }
  else {
    bx_ += vx_; by_ += vy_;
    if (bx_ < 2 || bx_ > 125) { vx_ = -vx_; bx_ = constrain(bx_, 2.0f, 125.0f); }
    if (by_ < 13) { vy_ = -vy_; by_ = 13; }
    int row = ((int)by_ - 14) / 6, col = (int)bx_ / 16;
    if (by_ >= 14 && row < 4 && (brick[row] & (1 << col))) { brick[row] &= ~(1 << col); vy_ = -vy_; gScore++; boom(bx_, by_, 6); }
    if (vy_ > 0 && by_ >= 57 && by_ <= 61 && fabsf(bx_ - gX) <= 14) { vy_ = -vy_; vx_ = (bx_ - gX) / 5.0f; by_ = 57; }
    if (by_ > 63) { gWait = true; hurt(); }
    if (!(brick[0] | brick[1] | brick[2] | brick[3])) { gLevel++; gWait = true; newWall(); }
  }
  for (int r = 0; r < 4; r++) for (int c = 0; c < 8; c++) if (brick[r] & (1 << c)) {
    if (r % 2) u8g2.drawFrame(c * 16 + 1, 14 + r * 6, 14, 5); else u8g2.drawRBox(c * 16 + 1, 14 + r * 6, 14, 5, 1);
  }
  u8g2.drawRBox((int)gX - 12, 60, 25, 4, 1);
  u8g2.drawDisc((int)bx_, (int)by_, 2);
}

void playGame() {
  static uint32_t t = 0, pressAt = 0; static bool was = true, tapped = false;
  bool now = touched(), press = now && !was; was = now;
  if (press) { pressAt = millis(); tapped = true; }
  if (now && pressAt && millis() - pressAt > 750) { scr = GAMES; pressAt = 0; tapped = false; return; }
  if (millis() - t < 33) return;
  t = millis();
  bool tap = tapped; tapped = false;
  float raw = 0;
  if (mpuOk) raw = tiltRight();
  if (fabsf(raw) < 0.04f) raw = 0;                        // small hand shake is ignored
  gTilt = gTilt * 0.5f + constrain(raw, -0.6f, 0.6f) * 0.5f;
  if (gOver) { if (tap && millis() - gHitAt > 700) startGame(); return; }
  if (millis() - gStartAt < 2100) {                       // 3 - 2 - 1
    char cb[2] = {(char)('3' - (millis() - gStartAt) / 700), 0};
    u8g2.clearBuffer(); u8g2.setFont(u8g2_font_logisoso24_tn); center(cb, 42);
    u8g2.setFont(u8g2_font_6x10_tf); center(gameSel == 0 ? "tilt: move  tap: bomb" : gameSel == 1 ? "tilt: steer  tap: nitro" : "tilt: move  tap: launch", 62);
    u8g2.sendBuffer(); return;
  }
  u8g2.clearBuffer(); u8g2.setFont(u8g2_font_6x10_tf);
  gFrame++;
  if (gameSel == 0) shooter(tap); else if (gameSel == 1) racer(tap); else breaker(tap);
  fxDraw();
  char b[32]; snprintf(b, sizeof(b), "%d  HI %d", gScore, max(gScore, gBest)); u8g2.drawStr(2, 8, b);
  for (int i = 0; i < gLives; i++) { int x = 122 - i * 9; u8g2.drawDisc(x, 3, 1); u8g2.drawDisc(x + 3, 3, 1); u8g2.drawTriangle(x - 1, 4, x + 5, 4, x + 2, 8); }
  if (gameSel == 2 && gWait && !gOver) center("tap: launch", 48);
  if (gOver) {
    if (gScore > gBest) prefs.putInt(("hs" + String(gameSel)).c_str(), gScore);
    u8g2.setDrawColor(0); u8g2.drawBox(18, 18, 92, 34); u8g2.setDrawColor(1); u8g2.drawRFrame(18, 18, 92, 34, 4);
    center(gScore > gBest ? "NEW RECORD!" : "GAME OVER", 32); center("tap: again", 46);
  }
  if (millis() - gHitAt < 250 && gHitAt) bufShift((gFrame & 1) ? 2 : -2, 0);   // screen shake after a hit
  u8g2.sendBuffer();
}
