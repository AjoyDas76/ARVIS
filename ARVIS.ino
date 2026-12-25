// ARVIS - ESP32-C3 AI desktop robot
#include <Wire.h>
#include <U8g2lib.h>
#include <WiFi.h>
#include <DNSServer.h>
#include "mini_http.h"
#include <ESPmDNS.h>
#include <NetBIOS.h>                 // lets Windows open http://arvis even when .local names do not resolve
#include <Preferences.h>
#include <time.h>
#include <mbedtls/sha256.h>
#include "config.h"
#include "face.h"
#include "screens.h"
#include "audio.h"
#include "ai.h"
#include "sfx.h"
#include "web.h"

#if OLED_SH1106
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(OLED_ROT, U8X8_PIN_NONE, PIN_SCL, PIN_SDA);
#else
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(OLED_ROT, U8X8_PIN_NONE, PIN_SCL, PIN_SDA);
#endif
MiniServer server(80);
DNSServer dns;
Preferences prefs;
#include "bn.h"
#include "radio.h"

enum Screen { FACE, CLOCK, WEATHER, MENU, TASKS, POMO, GAMES, PLAY, TEST, STOPW, SETUP, CREDS, RADIO };
const char* const MENU_ITEMS[] = {"Tasks", "Pomodoro", "Games", "Stopwatch", "Self-test", "Re-Zero", "Exit"};
const char* const GAME_NAMES[] = {"Star Fighter", "Turbo Race", "Brick Breaker"};

// ---------- dashboard login (set once on the Wi-Fi setup page; the password is stored only as a salted SHA-256 hash) ----------
String authUser; uint8_t authSalt[16], authHash[32]; bool authSet = false;
String pendUser, pendPass;                       // chosen on the setup page, saved once the Wi-Fi is joined
String credUser, credPass; uint32_t credEnd = 0; // shown once on the OLED, then wiped from RAM
uint8_t authFails = 0; uint32_t authLockUntil = 0;
Screen scr = FACE;
Mood mood = HAPPY;
String caption, apiKey, city, alarmAt;
String tasks[8]; int nTasks = 0, taskSel = 0, menuSel = 0, gameSel = 0;
uint32_t lastActive = 0, moodUntil = 0;
bool asleep = false, oledOff = false, mpuOk = false, oledDim = false;
WxInfo wx; bool h24 = false;
float temp = NAN, aqi = NAN; uint32_t weatherAt = 0;
uint32_t pomoEnd = 0, pomoTotal = 25 * 60000UL, pomoLeft = 25 * 60000UL;
String pomoName = "POMODORO";
// settings (editable from the web control center)
String botName = "ARVIS", tzStr = "<+06>-6", latS = "22.3569", lonS = "91.7832";
int brightPct = 75, sleepMin = 2;
bool touchOn = true;
// animation manager: 0 = natural life, 1 = loop one expression, 2 = play all
int animMode = 0, heldMood = -1, playIdx = 0;
uint32_t nextLife = 0, playNext = 0;
// speaker volume, reminders
int volPct = 50; bool pendingBeep = false;
struct Rem { uint32_t at = 0; String msg; bool on = false; };
Rem rems[4];
// stopwatch
bool swRun = false; uint32_t swStart = 0, swAcc = 0;
// wallpapers (3 slots of 128x64 1-bit)
uint8_t wpData[3][1024]; bool wpHas[3] = {false, false, false};
bool wpOn = false; int wpActive = 0; uint32_t wpIv = 0, wpNextAt = 0;
// Wi-Fi provisioning
bool apMode = false, netStarted = false, savedCreds = false;
uint8_t connState = 0;                      // 0 idle, 1 connecting, 2 connected, 3 failed
String stSsid, stPass, connMsg;
uint32_t connT = 0, apOffAt = 0;
String wifiSsid, wifiPass; volatile bool mdnsRestart = false;

// ---------- motion ----------
float ax, ay, az, bx = 0, by = 0, bz = 16384, lastMag = 16384, px, py, pz;
bool airborne = false;
uint32_t airSince = 0, stableSince = 0, shakeAt[3];
int shakes = 0;

void mpuWrite(uint8_t reg, uint8_t v) { Wire.beginTransmission(0x68); Wire.write(reg); Wire.write(v); Wire.endTransmission(); }
bool mpuRead() {
  Wire.beginTransmission(0x68); Wire.write(0x3B);
  if (Wire.endTransmission(false) || Wire.requestFrom(0x68, 6) != 6) return false;
  int16_t v[3];
  for (int i = 0; i < 3; i++) { int h = Wire.read(); v[i] = (h << 8) | Wire.read(); }
  ax = v[0]; ay = v[1]; az = v[2];
  return true;
}
void reZero() {
  float sx = 0, sy = 0, sz = 0; int n = 0;
  for (int i = 0; i < 30; i++) { if (mpuRead()) { sx += ax; sy += ay; sz += az; n++; } delay(10); }
  if (n) { bx = sx / n; by = sy / n; bz = sz / n; px = bx; py = by; pz = bz; }
}
void setMood(Mood m, uint32_t ms, const char* cap = "") { mood = m; moodUntil = ms ? millis() + ms : 0; caption = cap; }
void reactMood(Mood m, uint32_t ms, const char* cap = "") { setMood(m, ms, cap); sfxPlay(m); }

void wake() {
  lastActive = millis(); asleep = false;
  if (oledOff) { u8g2.setPowerSave(0); oledOff = false; }
}

void motion() {
  static uint32_t t = 0;
  if (!mpuOk || millis() - t < 20) return;
  t = millis();
  if (!mpuRead()) return;
  if (sfxBusy || millis() < sfxQuiet) { px = ax; py = ay; pz = az; return; }   // the speaker shakes the board: ignore motion while a reaction sound plays
  float base = sqrtf(bx * bx + by * by + bz * bz);
  float mag = sqrtf(ax * ax + ay * ay + az * az);
  float vert = (ax * bx + ay * by + az * bz) / base;      // acceleration along "up"
  float jerk = fabsf(ax - px) + fabsf(ay - py) + fabsf(az - pz);
  px = ax; py = ay; pz = az;
  if (scr == PLAY) return;                               // tilting controls the game
  if (scr != FACE) {                                     // motion reactions only on the face screen, so moving ARVIS never leaves a menu
    if (airborne) { airborne = false; if (mood == SCARED) setMood(HAPPY, 0); }
    shakes = 0; return;
  }

  if (jerk > 14000) {
    if (!shakes || millis() - shakeAt[0] > 700) shakes = 0;
    shakeAt[shakes++] = millis();
    if (shakes >= 3) { shakes = 0; airborne = false; wake(); scr = FACE; reactMood(DIZZY, 2000, "@_@"); return; }
  }
  if (vert < -0.7f * base && jerk < 2000) {              // upside down
    if (!asleep) { asleep = true; airborne = false; reactMood(SLEEPY, 0, "Zzz"); scr = FACE; }
    return;
  }
  if (asleep && vert > 0.7f * base) { wake(); setMood(HAPPY, 0); }
  if (!airborne) {
    if (vert - base > 1500 || mag - base > 1350) {
      airborne = true; airSince = millis(); stableSince = 0;
      wake(); scr = FACE; reactMood(SCARED, 0, "! ! !");
    }
  } else {
    lastActive = millis();
    bool still = vert > 0.9f * base && fabsf(mag - base) < 900 && jerk < 500;
    if (!still || millis() - airSince < 1000) stableSince = 0;
    else if (!stableSince) stableSince = millis();
    else if (millis() - stableSince > 700) { airborne = false; reactMood(RELAXED, 2000, "~ ahh ~"); }
  }
}

// ---------- touch ----------
bool idleLevel = LOW;
bool touchCal = false;
bool touched() { return (touchOn && digitalRead(PIN_TOUCH) != idleLevel) || digitalRead(PIN_BOOT) == LOW; }

// ---------- display ----------
void center(const char* s, int y) { u8g2.drawStr((128 - u8g2.getStrWidth(s)) / 2, y, s); }
void row(int y, const String& s, bool sel) { if (sel) u8g2.drawStr(0, y, ">"); u8g2.drawUTF8(10, y, s.c_str()); }
int battery() {
  float v = analogReadMilliVolts(PIN_BAT) * BAT_DIVIDER / 1000.0f;
  return v < 2.5f ? -1 : constrain((int)((v - 3.3f) / 0.9f * 100), 0, 100);
}

int wpCountVal() { return (int)wpHas[0] + (int)wpHas[1] + (int)wpHas[2]; }
void wpNext() {
  for (int k = 1; k <= 3; k++) { int j = (wpActive + k) % 3; if (wpHas[j]) { wpActive = j; break; } }
  wpNextAt = millis() + wpIv * 1000UL;
}
bool wallpaperShowing() { return scr == FACE && wpOn && wpCountVal() > 0 && mood == HAPPY && !caption.length() && !asleep; }
void drawWallpaper() {
  if (!wpHas[wpActive]) wpNext();
  const uint8_t* b = wpData[wpActive];
  for (int p = 0; p < 1024; p++) {
    uint8_t v = b[p]; if (!v) continue;
    int x = p & 127, y0 = (p >> 7) * 8;
    for (int k = 0; k < 8; k++) if (v & (1 << k)) u8g2.drawPixel(x, y0 + k);
  }
}
void logicalFrame(uint8_t* out) {                    // what the viewer sees, independent of OLED rotation
  const uint8_t* b = u8g2.getBufferPtr();
#if OLED_ROTATE == 2
  for (int p = 0; p < 8; p++) for (int x = 0; x < 128; x++) {
    uint8_t v = b[(7 - p) * 128 + (127 - x)];
    v = (v >> 4) | (v << 4); v = ((v & 0xCC) >> 2) | ((v & 0x33) << 2); v = ((v & 0xAA) >> 1) | ((v & 0x55) << 1);
    out[p * 128 + x] = v;
  }
#else
  memcpy(out, b, 1024);
#endif
}

int wifiBars() { if (WiFi.status() != WL_CONNECTED) return 0; int r = WiFi.RSSI(); return r > -55 ? 4 : r > -65 ? 3 : r > -75 ? 2 : r > -85 ? 1 : 0; }
int batCached() { static uint32_t t = 0; static int v = -1; if (!t || millis() - t > 5000) { v = battery(); t = millis() | 1; } return v; }
void fillClock(ClockInfo& ci) {
  struct timeval tv; gettimeofday(&tv, nullptr); time_t tt = tv.tv_sec; struct tm tm; localtime_r(&tt, &tm);
  ci.synced = tm.tm_year > 120; ci.h24 = h24; ci.bat = batCached(); ci.wifi = wifiBars();
  ci.h = tm.tm_hour; ci.m = tm.tm_min; ci.s = tm.tm_sec; ci.pm = tm.tm_hour >= 12; ci.secf = tm.tm_sec + tv.tv_usec / 1e6f;
  strftime(ci.date, sizeof(ci.date), "%a %d %b", &tm); for (char* p = ci.date; *p; p++) *p = toupper(*p);
  ci.alarm = alarmAt.length() == 5; if (ci.alarm) snprintf(ci.alarmAt, sizeof(ci.alarmAt), "%s", alarmAt.c_str());
  if (pomoEnd && scr != POMO) {
    uint32_t l = pomoEnd > millis() ? (pomoEnd - millis()) / 1000 : 0;
    if (l >= 3600) snprintf(ci.extra, sizeof(ci.extra), "TMR %uh%02u", (unsigned)(l / 3600), (unsigned)(l / 60 % 60));
    else snprintf(ci.extra, sizeof(ci.extra), "TMR %02u:%02u", (unsigned)(l / 60), (unsigned)(l % 60));
  } else if (swRun && scr != STOPW) {
    uint32_t e = (swAcc + millis() - swStart) / 1000; snprintf(ci.extra, sizeof(ci.extra), "SW %02u:%02u", (unsigned)(e / 60), (unsigned)(e % 60));
  }
}

// Tasks screen when at least one task is Bengali: four 15-pixel rows, the selected one highlighted (and scrolling if it is long)
static int tkOffset(int tw, int W, bool sel, uint32_t since) {
  if (!sel || tw <= W) return 0;
  int range = tw - W; uint32_t s = ((millis() - since) * 30UL / 1000UL) % (uint32_t)(range * 2 + 60);
  if (s < 30) return 0; if (s < 30 + (uint32_t)range) return s - 30; if (s < 60 + (uint32_t)range) return range; return range - (s - 60 - range);
}
static void drawTasksBn(bool useBn) {
  static int lastSel = -1; static uint32_t selT = 0;
  if (taskSel != lastSel) { lastSel = taskSel; selT = millis(); }
  const int first = taskSel < TK_ROWS ? 0 : taskSel - (TK_ROWS - 1), X0 = 14, W = 112;
  for (int r = 0; r < TK_ROWS; r++) {
    int i = first + r; if (i >= nTasks) break;
    int y = r * 15; bool sel = i == taskSel;
    u8g2.setDrawColor(1); if (sel) u8g2.drawBox(0, y, 128, 15);
    u8g2.setDrawColor(sel ? 0 : 1); u8g2.setFont(u8g2_font_6x10_tf);
    char nb[6]; snprintf(nb, sizeof(nb), "%d", i + 1); u8g2.drawStr(2, y + 11, nb);
    if (useBn && bnHas(tasks[i])) {
      int rg = i % TK_ROWS; tkSet(rg, tasks[i]);
      int tw = tkW(rg), off = tkOffset(tw, W, sel, selT);
      for (int x = 0; x < W && off + x < tw; x++) {
        uint16_t col = bnStrip[rg * TK_W + off + x]; if (!col) continue;
        for (int dy = 0; dy < 15; dy++) if ((col >> dy) & 1) u8g2.drawPixel(X0 + x, y + dy);
      }
    } else {
      u8g2.setClipWindow(X0, y, 127, y + 14);
      int off = tkOffset(u8g2.getStrWidth(tasks[i].c_str()), W, sel, selT);
      u8g2.drawStr(X0 - off, y + 11, tasks[i].c_str());
      u8g2.setMaxClipWindow();
    }
  }
  u8g2.setDrawColor(1);
  if (nTasks > TK_ROWS) {                                         // scroll bar on the right edge
    int th = max(6, 60 * TK_ROWS / nTasks), ty = (60 - th) * taskSel / (nTasks - 1);
    u8g2.setDrawColor(2); for (int y = 0; y < 60; y += 2) u8g2.drawPixel(127, y); u8g2.drawBox(126, ty, 2, th); u8g2.setDrawColor(1);
  }
  if (useBn) tkPump(8);
}
// task text: ASCII + Bengali only, no line breaks, at most 120 bytes (about 40 Bengali letters), cut on a character boundary
String taskClean(const String& in) {
  String t = bnClean(in.c_str()); t.trim();
  if (t.length() > 120) { int c = 120; while (c > 0 && ((uint8_t)t[c] & 0xC0) == 0x80) c--; t = t.substring(0, c); t.trim(); }
  return t;
}
// ---------- smartwatch-style menu: one big icon at a time, tap = next (slides in from the right), 2 taps = open ----------
static void menuIcon(int i, int cx, int cy) {
  u8g2.setDrawColor(1);
  switch (i) {
    case 0:                                                      // Tasks: clipboard with ticked lines
      u8g2.drawRFrame(cx - 8, cy - 10, 16, 21, 2); u8g2.drawBox(cx - 3, cy - 12, 7, 4);
      for (int k = 0; k < 3; k++) { int y = cy - 3 + k * 5; u8g2.drawLine(cx - 5, y, cx - 4, y + 1); u8g2.drawLine(cx - 4, y + 1, cx - 2, y - 1); u8g2.drawHLine(cx, y, 5); }
      break;
    case 1:                                                      // Pomodoro: tomato timer
      u8g2.drawCircle(cx, cy + 2, 10); u8g2.drawBox(cx - 1, cy - 11, 3, 3); u8g2.drawTriangle(cx + 1, cy - 9, cx + 7, cy - 11, cx + 4, cy - 6);
      u8g2.drawLine(cx, cy + 2, cx, cy - 4); u8g2.drawLine(cx, cy + 2, cx + 4, cy + 4); u8g2.drawDisc(cx, cy + 2, 1);
      break;
    case 2:                                                      // Games: gamepad
      u8g2.drawRFrame(cx - 12, cy - 6, 25, 15, 6);
      u8g2.drawHLine(cx - 8, cy + 1, 7); u8g2.drawVLine(cx - 5, cy - 3, 7);
      u8g2.drawDisc(cx + 4, cy - 1, 2); u8g2.drawDisc(cx + 8, cy + 3, 2);
      break;
    case 3:                                                      // Stopwatch
      u8g2.drawCircle(cx, cy + 2, 10); u8g2.drawBox(cx - 2, cy - 11, 5, 2); u8g2.drawLine(cx + 8, cy - 4, cx + 10, cy - 6);
      u8g2.drawVLine(cx, cy - 6, 2); u8g2.drawLine(cx, cy + 2, cx + 5, cy - 2); u8g2.drawDisc(cx, cy + 2, 1);
      break;
    case 4:                                                      // Self-test: heartbeat line in a frame
      u8g2.drawRFrame(cx - 12, cy - 9, 25, 19, 3);
      u8g2.drawLine(cx - 9, cy + 1, cx - 5, cy + 1); u8g2.drawLine(cx - 5, cy + 1, cx - 3, cy - 5); u8g2.drawLine(cx - 3, cy - 5, cx, cy + 6);
      u8g2.drawLine(cx, cy + 6, cx + 3, cy - 2); u8g2.drawLine(cx + 3, cy - 2, cx + 5, cy + 1); u8g2.drawLine(cx + 5, cy + 1, cx + 9, cy + 1);
      break;
    case 5:                                                      // Re-Zero: target
      u8g2.drawCircle(cx, cy, 9); u8g2.drawCircle(cx, cy, 4);
      u8g2.drawHLine(cx - 13, cy, 6); u8g2.drawHLine(cx + 8, cy, 6); u8g2.drawVLine(cx, cy - 13, 6); u8g2.drawVLine(cx, cy + 8, 6);
      u8g2.drawDisc(cx, cy, 1);
      break;
    default:                                                     // Exit: house
      u8g2.drawTriangle(cx - 12, cy - 1, cx, cy - 11, cx + 12, cy - 1);
      u8g2.drawFrame(cx - 8, cy - 1, 17, 11); u8g2.drawBox(cx - 2, cy + 4, 5, 6);
  }
}
static void menuItem(int i, int dx) {                            // ring + icon + name, shifted sideways by dx
  const int cx = 64 + dx, cy = 29;
  u8g2.setDrawColor(1); u8g2.drawCircle(cx, cy, 18 + (dx == 0 && (millis() / 700) % 2 ? 1 : 0));
  menuIcon(i, cx, cy);
  u8g2.setFont(u8g2_font_helvB10_tr);
  u8g2.drawStr(cx - u8g2.getStrWidth(MENU_ITEMS[i]) / 2, 61, MENU_ITEMS[i]);
  u8g2.setFont(u8g2_font_6x10_tf);
}
static void drawMenu() {
  static int shown = -1, from = -1; static uint32_t t0 = 0, lastDraw = 0, enterT = 0;
  uint32_t now = millis();
  if (now - lastDraw > 400) { shown = -1; from = -1; enterT = now; }   // menu was just opened
  lastDraw = now;
  if (menuSel != shown) { from = shown; shown = menuSel; t0 = now; }
  float p = (now - t0) / 260.0f; if (p > 1) p = 1;
  float e = 1 - (1 - p) * (1 - p);                                // ease-out
  int in = (int)((1 - e) * 128), out = (int)(e * 128);
  if (p < 1 && from >= 0 && from != shown) menuItem(from, -out);
  menuItem(shown, p < 1 ? in : 0);
  u8g2.setDrawColor(1);
  if (now - enterT < 2500) { u8g2.setFont(u8g2_font_6x10_tf); center("tap: next   2x: open", 9); }    // hint right after opening
  else for (int i = 0; i < 7; i++) { int x = 64 + (i - 3) * 8; if (i == shown) u8g2.drawDisc(x, 4, 2); else u8g2.drawPixel(x, 4); }   // page dots
  u8g2.drawTriangle(6, 25, 6, 33, 2, 29); u8g2.drawTriangle(121, 25, 121, 33, 125, 29);                 // chevrons
}
void applyBrightness();
// ---------- screen polish: transitions, burn-in protection, status icons ----------
static uint8_t prevFrame[1024]; static bool prevOk = false; static Screen lastScr = FACE; static uint32_t transAt = 0;
static void bufShift(int dx, int dy) {                         // moves everything on the screen; empty edges stay black
  uint8_t* b = u8g2.getBufferPtr();
  if (OLED_ROTATE == 2) { dx = -dx; dy = -dy; }
  if (dy) for (int x = 0; x < 128; x++) {
    uint64_t v = 0; for (int p = 0; p < 8; p++) v |= (uint64_t)b[p * 128 + x] << (8 * p);
    v = dy > 0 ? v << dy : v >> -dy;
    for (int p = 0; p < 8; p++) b[p * 128 + x] = (uint8_t)(v >> (8 * p));
  }
  for (int p = 0; p < 8; p++) {
    uint8_t* r = b + p * 128;
    if (dx > 0) { memmove(r + dx, r, 128 - dx); memset(r, 0, dx); }
    else if (dx < 0) { memmove(r, r - dx, 128 + dx); memset(r + 128 + dx, 0, -dx); }
  }
}
static void statusIcons() {                                    // top-left corner of the face: only shown when something is wrong
  bool blink = (millis() / 600) % 2; int x = 1;
  if (WiFi.status() != WL_CONNECTED) {
    if (blink) { for (int i = 0; i < 3; i++) u8g2.drawBox(x + i * 3, 7 - (2 + i * 2), 2, 2 + i * 2); u8g2.drawLine(x - 1, 8, x + 9, 0); }
    x += 14;
  }
  int b = batCached();
  if (b >= 0 && b < 15 && blink) { u8g2.drawFrame(x, 1, 12, 7); u8g2.drawBox(x + 12, 3, 2, 3); if (b > 5) u8g2.drawBox(x + 2, 3, 2, 3); }
}
void draw() {
  if (oledOff) return;
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);
  char b[32]; struct tm tm; bool haveTime = getLocalTime(&tm, 0);
  switch (scr) {
    case FACE:
      if (wallpaperShowing()) drawWallpaper();
      else {
        bool bn = caption.length() && bnHas(caption) && bnInit();       // Bengali caption: one scrolling line at the bottom, face stays on top
        drawFace(u8g2, mood, "");                                       // captions are drawn here, over the face
        if (bn) { enStop(); bnUpdate(caption); bnDraw(); }
        else {
          bnIdle();
          if (!enDraw(caption, mood == SPEAKING) && caption.length()) {  // short status text: centred
            String s = bnClean(caption.c_str());
            u8g2.setFont(u8g2_font_6x10_tf);
            u8g2.drawStr((128 - (int)s.length() * EN_CW) / 2, 63, s.c_str());
          }
        }
        if (!asleep) statusIcons();
      } break;
    case CLOCK: { ClockInfo ci; fillClock(ci); drawClock(u8g2, ci, wx, millis()); } break;
    case WEATHER: drawWeather(u8g2, wx, (int)((millis() / 5500) % 2), millis()); break;
    case MENU: drawMenu(); break;
    case RADIO: radioDraw(); break;
    case TASKS: {
      if (!nTasks) {                                             // empty state: clipboard + hint
        u8g2.drawRFrame(54, 6, 20, 26, 3); u8g2.drawBox(60, 3, 8, 5);
        for (int k = 0; k < 3; k++) { u8g2.drawHLine(59, 15 + k * 6, 10); u8g2.drawPixel(57, 15 + k * 6); }
        center("No tasks yet", 46); center("add them on the web page", 58);
        break;
      }
      bool anyBn = false; for (int i = 0; i < nTasks; i++) if (bnHas(tasks[i])) { anyBn = true; break; }
      drawTasksBn(anyBn && bnInit());
    } break;
    case POMO: {
      uint32_t left = pomoEnd ? (pomoEnd > millis() ? pomoEnd - millis() : 0) : pomoLeft;
      snprintf(b, sizeof(b), "%02u:%02u", (unsigned)(left / 60000), (unsigned)(left / 1000 % 60));
      center(pomoName.c_str(), 10); u8g2.setFont(u8g2_font_logisoso24_tn); center(b, 44);
      float done = pomoTotal ? 1.0f - (float)left / pomoTotal : 0; done = constrain(done, 0.0f, 1.0f);
      u8g2.drawRFrame(2, 48, 124, 6, 2); if (done > 0) u8g2.drawRBox(4, 50, max(1, (int)(done * 120)), 2, 1);   // progress bar
      if (pomoEnd && (millis() / 500) % 2) u8g2.drawDisc(6, 6, 2);                                           // running dot
      u8g2.setFont(u8g2_font_6x10_tf); center(pomoEnd ? "tap: pause" : "tap: start", 63);
    } break;
    case GAMES:
    {
      static int hi[3]; static uint32_t hiAt = 0;
      if (!hiAt || millis() - hiAt > 3000) { hiAt = millis() | 1; for (int i = 0; i < 3; i++) hi[i] = prefs.getInt(("hs" + String(i)).c_str(), 0); }
      for (int i = 0; i < 3; i++) {
        int y = 1 + i * 18; bool sel = i == gameSel;
        if (sel) u8g2.drawRBox(2, y, 124, 16, 4); else u8g2.drawRFrame(2, y, 124, 16, 4);
        u8g2.setDrawColor(sel ? 0 : 1);
        switch (i) {
          case 0: u8g2.drawTriangle(14, y + 2, 9, y + 13, 19, y + 13); u8g2.drawHLine(11, y + 11, 7); break;
          case 1: u8g2.drawRBox(8, y + 7, 13, 6, 2); u8g2.drawBox(11, y + 3, 7, 4); u8g2.drawBox(8, y + 12, 3, 2); u8g2.drawBox(18, y + 12, 3, 2); break;
          default: u8g2.drawFrame(8, y + 2, 6, 3); u8g2.drawFrame(15, y + 2, 6, 3); u8g2.drawDisc(14, y + 9, 1); u8g2.drawBox(9, y + 12, 11, 2);
        }
        u8g2.setFont(u8g2_font_6x10_tf); u8g2.drawStr(26, y + 12, GAME_NAMES[i]);
        if (hi[i] > 0) { char hb[8]; snprintf(hb, sizeof(hb), "%d", hi[i]); u8g2.setFont(u8g2_font_5x7_tf); u8g2.drawStr(121 - u8g2.getStrWidth(hb), y + 11, hb); u8g2.setFont(u8g2_font_6x10_tf); }
        u8g2.setDrawColor(1);
      }
      center("tilt/tap  2x: play", 63);
    }
      break;
    case STOPW: {
      uint32_t e = swAcc + (swRun ? millis() - swStart : 0);
      snprintf(b, sizeof(b), "%02u:%02u", (unsigned)(e / 60000), (unsigned)(e / 1000 % 60));
      center("STOPWATCH", 10); u8g2.setFont(u8g2_font_logisoso24_tn);
      int tw = u8g2.getStrWidth(b), x0 = (128 - (tw + 14)) / 2;
      bool hide = !swRun && e > 0 && (millis() / 500) % 2;                          // paused: the time blinks
      if (!hide) u8g2.drawStr(x0, 44, b);
      u8g2.setFont(u8g2_font_6x10_tf); snprintf(b, sizeof(b), ".%u", (unsigned)(e / 100 % 10)); if (!hide) u8g2.drawStr(x0 + tw + 2, 44, b);
      u8g2.drawRFrame(2, 48, 124, 6, 2); u8g2.drawBox(4, 50, max(1, (int)((e % 60000) * 120UL / 60000UL)), 2);   // one lap of the bar = one minute
      if (swRun && (millis() / 500) % 2) u8g2.drawDisc(6, 6, 2);
      center(swRun ? "tap: stop" : "tap: start  3x: reset", 63);
    } break;
    case CREDS: {                                           // dashboard login, shown once right after the first setup
      center("DASHBOARD LOGIN", 10);
      char cb[40]; snprintf(cb, sizeof(cb), "User: %s", credUser.c_str()); u8g2.drawStr(1, 27, cb);
      snprintf(cb, sizeof(cb), "Pass: %s", credPass.c_str()); u8g2.drawStr(1, 41, cb);
      center("Shown once. Touch=OK", 58);
    } break;
    case SETUP:
      center("Wi-Fi setup", 11);
      { int ph = (millis() / 350) % 4; u8g2.drawDisc(112, 14, 1);
        for (int k = 0; k < 3; k++) if (ph > k) u8g2.drawCircle(112, 14, 3 + k * 3, U8G2_DRAW_UPPER_RIGHT | U8G2_DRAW_UPPER_LEFT); }
      if (connState == 1) { center("Connecting...", 32); center(stSsid.c_str(), 46); }
      else { center("Join Wi-Fi network", 27); center("ARVIS-Setup", 40); center("then open 192.168.4.1", 56); }
      break;
    default: break;
  }
  if (scr == CLOCK && haveTime) { static const int8_t sx[4] = {0, 1, 0, -1}, sy[4] = {1, 0, -1, 0}; bufShift(sx[tm.tm_min & 3], sy[tm.tm_min & 3]); }   // slow drift: no pixel stays lit for hours
  bool wantDim = scr == CLOCK && millis() - lastActive > 40000UL;                                                                                          // dim the clock when nobody touches it
  if (wantDim != oledDim) { oledDim = wantDim; applyBrightness(); }
  if (scr != lastScr) { if (prevOk && scr != PLAY && lastScr != PLAY && scr != MENU) transAt = millis(); lastScr = scr; }
  uint8_t* fb = u8g2.getBufferPtr();
  float tp = transAt ? (millis() - transAt) / 260.0f : 2.0f;
  if (tp < 1.0f) {                                                                                                                                         // new screen slides in from the right
    static uint8_t cur[1024]; memcpy(cur, fb, 1024);
    int off = (int)((1 - tp) * (1 - tp) * 128);
    for (int c = 0; c < 128; c++) {
      int lx = OLED_ROTATE == 2 ? 127 - c : c, sc; const uint8_t* src;
      if (lx >= off) { src = cur; sc = lx - off; } else { src = prevFrame; sc = lx + 128 - off; }
      if (OLED_ROTATE == 2) sc = 127 - sc;
      for (int pg = 0; pg < 8; pg++) fb[pg * 128 + c] = src[pg * 128 + sc];
    }
  } else { transAt = 0; memcpy(prevFrame, fb, 1024); prevOk = true; }
  u8g2.sendBuffer();
}

void message(const char* a, const char* b = "") {
  u8g2.clearBuffer(); u8g2.setFont(u8g2_font_6x10_tf); center(a, 28); center(b, 44); u8g2.sendBuffer();
}

// ---------- boot splash ----------
// 1) the ARVIS logo fills the whole screen: big hand-drawn letters spring up one by one, then a light beam sweeps across
// 2) the logo shrinks to the top, an underline sweeps out and "Welcome to ARVIS" types itself in
// Wi-Fi connects in the background the whole time.
#define SPLASH_MIN_MS 4800
static float easeOutBack(float p) { float c1 = 1.70158f, c3 = c1 + 1, q = p - 1; return 1 + c3 * q * q * q + c1 * q * q; }
static void bq(int x0, int y0, int x1, int y1, int t) {          // thick slanted bar (t pixels wide)
  u8g2.drawTriangle(x0, y0, x0 + t, y0, x1 + t, y1);
  u8g2.drawTriangle(x0, y0, x1 + t, y1, x1, y1);
}
static void rb(int x, int y, int w, int h, int r) { if (w <= 0 || h <= 0) return; int m = (w < h ? w : h) / 2; if (r > m) r = m; if (r < 1) u8g2.drawBox(x, y, w, h); else u8g2.drawRBox(x, y, w, h, r); }
// one letter in a 22 x 40 cell, scaled by k, top-left at (ox, oy)
static void logoLetter(int i, int ox, int oy, float k) {
#define KX(v) (ox + (int)((v) * k + 0.5f))
#define KY(v) (oy + (int)((v) * k + 0.5f))
#define KS(v) max(1, (int)((v) * k + 0.5f))
  int t = KS(5);
  u8g2.setDrawColor(1);
  switch (i) {
    case 0:                                                         // A
      bq(KX(8), KY(0), KX(0), KY(40), t); bq(KX(9), KY(0), KX(17), KY(40), t);
      u8g2.drawBox(KX(5), KY(26), KS(12), t); break;
    case 1:                                                         // R
      rb(KX(0), KY(0), KS(22), KS(24), KS(10));
      u8g2.setDrawColor(0); rb(KX(5), KY(5), KS(12), KS(14), KS(5)); u8g2.setDrawColor(1);
      u8g2.drawBox(KX(0), KY(0), t, KS(40)); bq(KX(9), KY(24), KX(17), KY(40), t); break;
    case 2:                                                         // V
      bq(KX(0), KY(0), KX(8), KY(40), t); bq(KX(17), KY(0), KX(9), KY(40), t); break;
    case 3:                                                         // I
      u8g2.drawBox(KX(8), KY(0), KS(6), KS(40)); break;
    case 4:                                                         // S
      rb(KX(0), KY(0), KS(22), t, 2); rb(KX(0), KY(0), t, KS(22), 2); rb(KX(0), KY(17), KS(22), t, 2);
      rb(KX(17), KY(17), t, KS(23), 2); rb(KX(0), KY(35), KS(22), t, 2); break;
  }
#undef KX
#undef KY
#undef KS
}
void splashFrame(uint32_t t, uint32_t minMs) {
  u8g2.clearBuffer(); u8g2.setMaxClipWindow(); u8g2.setDrawColor(1);
  // logo size / position: full screen first, then it shrinks to the top
  float sp = ((int32_t)t - 2500) / 550.0f; if (sp < 0) sp = 0; if (sp > 1) sp = 1;
  float e = sp * sp * (3 - 2 * sp), k = 1.0f - 0.45f * e;
  int oy = 12 - (int)(8 * e + 0.5f), total = (int)(126 * k), x0 = (128 - total) / 2, H = (int)(40 * k + 0.5f);
  for (int i = 0; i < 5; i++) {
    int32_t lt = (int32_t)t - 150 - i * 170;
    if (lt <= 0) continue;
    float p = lt / 520.0f; if (p > 1) p = 1;
    int ox = x0 + (int)(i * 26 * k + 0.5f), yo = 0;
    if (p < 1) {                                                    // springs up from below and is wiped in
      yo = (int)((1 - easeOutBack(p)) * 16);
      float f = p * 1.4f; if (f > 1) f = 1;
      int top = oy + (int)(H * (1 - f)); if (top > 63) top = 63;
      u8g2.setClipWindow(ox - 2, top, ox + (int)(22 * k) + 2, 63);
    }
    logoLetter(i, ox, oy + yo, k);
    u8g2.setMaxClipWindow();
  }
  // light beam sweeping over the full-size logo
  int64_t bt = (int64_t)t - 1500;
  if (bt > 0 && bt < 650) {
    int bx = -30 + (int)(bt * 190 / 650);
    u8g2.setClipWindow(0, oy, 127, oy + H); u8g2.setDrawColor(2);
    u8g2.drawTriangle(bx, oy, bx + 16, oy, bx - 12 + 16, oy + H); u8g2.drawTriangle(bx, oy, bx - 12 + 16, oy + H, bx - 12, oy + H);
    u8g2.setDrawColor(1); u8g2.setMaxClipWindow();
  }
  if (t < 2900) return;
  // underline sweeps out, then a spark runs along it
  int ly = oy + H + 4;
  float up = (t - 2900) / 400.0f; if (up > 1) up = 1;
  int half = (int)(total / 2 * up);
  u8g2.drawHLine(64 - half, ly, half * 2);
  if (up >= 1) { int sx = x0 + (int)((t / 6) % (uint32_t)(total + 12)) - 6; sx = constrain(sx, x0, x0 + total - 8); u8g2.drawBox(sx, ly - 1, 8, 3); }
  // "Welcome to ARVIS" types in after the logo has settled
  const char* wl = "Welcome to ARVIS";
  u8g2.setFont(u8g2_font_6x10_tf);
  int n = t < 3150 ? 0 : (int)((t - 3150) / 55); if (n > 16) n = 16;
  char wb[20]; memcpy(wb, wl, n); wb[n] = 0;
  u8g2.drawStr(16, 46, wb);
  if (n < 16 && ((t / 250) & 1)) u8g2.drawBox(16 + n * 6, 38, 5, 9);
  // boot progress bar (then a travelling block while Wi-Fi is still being waited for)
  if (t >= 3150) {
    u8g2.drawFrame(34, 58, 60, 6);
    if (t < minMs) u8g2.drawBox(36, 60, (int)(56.0f * (t - 3150) / (minMs - 3150)), 2);
    else { int bx = 36 + (int)((t / 8) % 48); u8g2.drawBox(bx, 60, 8, 2); }
  }
}
// Runs at least minMs; keeps going (up to maxMs) until Wi-Fi is up when saved credentials exist.
void authWipe();
void bootSplash(uint32_t minMs, uint32_t maxMs, bool waitWifi) {
  uint32_t t0 = millis(), hold = 0;
  for (;;) {
    uint32_t t = millis() - t0;
    if (digitalRead(PIN_BOOT) == LOW) { if (!hold) hold = millis(); } else hold = 0;
    bool wifiDone = !waitWifi || WiFi.status() == WL_CONNECTED || t >= maxMs;
    if (t >= minMs && wifiDone && !hold) break;
    splashFrame(t, minMs);
    if (hold && millis() - hold > 700) {                          // forgot the login? keep BOOT pressed to reset it
      uint32_t h = millis() - hold - 700; if (h > 3300) h = 3300;
      u8g2.setDrawColor(0); u8g2.drawBox(0, 16, 128, 48); u8g2.setDrawColor(1); u8g2.setFont(u8g2_font_6x10_tf);
      center("Hold BOOT to reset", 30); center("login and Wi-Fi", 42);
      u8g2.drawFrame(14, 50, 100, 8); u8g2.drawBox(16, 52, (int)(96UL * h / 3300), 4);
      if (h >= 3300) {
        authWipe(); prefs.remove("ssid"); prefs.remove("pass");
        message("Login reset", "Release BOOT");
        while (digitalRead(PIN_BOOT) == LOW) delay(20);         // restarting while BOOT is held would enter the flash mode
        message("Restarting..."); delay(300); ESP.restart();
      }
    }
    u8g2.sendBuffer();
  }
}

#include "tilt.h"
#include "games.h"

// ---------- AI ----------
void speakFrame();
#include "live.h"
String contextNow() {
  struct tm tm; char b[40] = "unknown";
  if (getLocalTime(&tm, 0)) strftime(b, sizeof(b), "%A %d %B %Y, %H:%M", &tm);
  String s = String(" Current local time: ") + b + ".";
  if (wx.ok) {
    s += " Weather in " + city + " now: " + String(wx.t, 1) + " C, " + wxText(wx.code) + ", feels like " + String(wx.feels, 0) + " C, humidity " + String(wx.hum) + "%.";
    if (!isnan(aqi)) s += " US AQI " + String(aqi, 0) + " (" + aqiText(aqi) + ").";
    s += " Forecast:";
    for (int i = 1; i < 4; i++) s += String(" ") + wx.dow[i] + " " + wxText(wx.dcode[i]) + " " + String(wx.lo[i], 0) + "-" + String(wx.hi[i], 0) + " C rain " + String(wx.rain[i]) + "%;";
  }
  return s;
}
void startGame(); void saveTasks(); void tiltForget();
bool getJson(const String& url, JsonDocument& d); String urlEncode(const String& s); void applyBrightness(); void fireReminder(const String& msg);
void applyVolume() { audioGain = 256 * volPct * 3 / 100; }
bool setCity(const String& name) {
  JsonDocument g;
  if (!getJson("https://geocoding-api.open-meteo.com/v1/search?count=1&name=" + urlEncode(name), g) || g["results"][0].isNull()) return false;
  JsonObject r = g["results"][0];
  latS = String(r["latitude"].as<float>(), 4); lonS = String(r["longitude"].as<float>(), 4);
  city = String(r["name"] | name.c_str());
  prefs.putString("lat", latS); prefs.putString("lon", lonS); prefs.putString("city", city);
  temp = aqi = NAN; wx.ok = false; weatherAt = 0;
  return true;
}
void applyAct(const Act& a) {
  const String& n = a.name;
  JsonDocument g; if (a.args.length()) deserializeJson(g, a.args);
  String v;
  for (const char* k : {"time", "mood", "task", "screen", "game", "action", "mode", "city"}) if (g[k].is<const char*>()) { v = g[k].as<const char*>(); break; }
  if (!v.length()) v = a.val;
  float mins = (g["minutes"] | a.num) + (g["seconds"] | 0.0f) / 60.0f;
  wake();
  if (n == "set_timer") {
    String lb = g["label"] | ""; lb.trim(); lb.toUpperCase();
    bool ascii = true; for (char ch : lb) if (ch & 0x80) ascii = false;
    pomoName = lb.length() && ascii ? lb.substring(0, 12) : String("TIMER");
    pomoLeft = (uint32_t)(constrain(mins, 1.0f / 60.0f, 600.0f) * 60000.0f); pomoTotal = pomoLeft;
    pomoEnd = millis() + pomoLeft; scr = POMO;
  } else if (n == "cancel_timer") { pomoEnd = 0; pomoLeft = pomoTotal = 25 * 60000UL; pomoName = "POMODORO"; scr = FACE; }
  else if (n == "stopwatch") {
    scr = STOPW;
    if (v == "start") { if (!swRun) { swStart = millis(); swRun = true; } }
    else if (v == "stop") { if (swRun) { swAcc += millis() - swStart; swRun = false; } }
    else if (v == "reset") { swAcc = 0; swRun = false; }
  } else if (n == "set_reminder") {
    int slot = 0;
    for (int i = 0; i < 4; i++) if (!rems[i].on) { slot = i; break; } else if (rems[i].at < rems[slot].at) slot = i;
    rems[slot].on = true; rems[slot].at = millis() + (uint32_t)(constrain(mins, 1.0f / 60.0f, 1440.0f) * 60000.0f);
    rems[slot].msg = String(g["message"] | ""); scr = FACE; setMood(HAPPY, 3000, "Reminder set");
  } else if (n == "cancel_reminders") { for (int i = 0; i < 4; i++) rems[i].on = false; }
  else if (n == "set_alarm") {
    String t = v; if (t.length() == 4) t = "0" + t;
    if (t.length() == 5 && t[2] == ':') { alarmAt = t; prefs.putString("alarm", t); scr = CLOCK; }
  } else if (n == "clear_alarm") { alarmAt = ""; prefs.putString("alarm", ""); }
  else if (n == "set_mood") {
    for (int i = 0; i < MOOD_COUNT; i++) if (v == MOOD_IDS[i]) { scr = FACE; reactMood((Mood)i, 10000, MOOD_NAMES[i]); }
  } else if (n == "add_task") {
    v = taskClean(v);
    if (nTasks < 8 && v.length()) { tasks[nTasks++] = v; saveTasks(); scr = TASKS; taskSel = nTasks - 1; }
  } else if (n == "clear_tasks") { nTasks = taskSel = 0; saveTasks(); }
  else if (n == "show_screen") {
    const char* names[] = {"face","clock","weather","tasks","timer","stopwatch","games","menu"};
    const Screen ss[] = {FACE, CLOCK, WEATHER, TASKS, POMO, STOPW, GAMES, MENU};
    for (int i = 0; i < 8; i++) if (v == names[i]) scr = ss[i];
    if (scr == MENU) menuSel = 0;
  } else if (n == "start_game") {
    gameSel = v == "racer" ? 1 : v == "breaker" ? 2 : 0; startGame();
  } else if (n == "set_volume" && radio.want) {              // while the radio is on, "volume" means the radio
    String dir = g["direction"] | "";
    if (!g["percent"].isNull()) radioVolume((int)(constrain(g["percent"].as<float>(), 5.0f, 100.0f) * 0.15f + 0.5f));
    else if (dir == "up") radioVolume(radio.vol + 3); else if (dir == "down") radioVolume(radio.vol - 3);
  } else if (n == "set_volume" || n == "set_brightness") {
    int& cur = n == "set_volume" ? volPct : brightPct;
    String dir = g["direction"] | "";
    if (!g["percent"].isNull()) cur = constrain((int)(g["percent"].as<float>() + 0.5f), 5, 100);
    else if (dir == "up") cur = min(100, cur + 20); else if (dir == "down") cur = max(5, cur - 20);
    if (n == "set_volume") { prefs.putInt("vol", volPct); applyVolume(); pendingBeep = true; }
    else { prefs.putInt("bright", brightPct); applyBrightness(); }
  } else if (n == "set_city") {
    if (v.length() && !setCity(v)) setMood(SAD, 4000, "City not found");
  } else if (n == "wallpaper") {
    if (v == "on") { wpOn = true; prefs.putBool("wpon", true); } else if (v == "off") { wpOn = false; prefs.putBool("wpon", false); }
    else if (v == "next") wpNext();
    scr = FACE;
  } else if (n == "set_animation") { animMode = v == "all" ? 2 : 0; playNext = 0; heldMood = -1; scr = FACE; }
  else if (n == "radio") {
    if (v == "on") { radioPower(true); scr = RADIO; }          // starts as soon as the voice chat has ended
    else if (v == "off") radioPower(false);
  }
  else if (n == "display_off") { u8g2.setPowerSave(1); oledOff = true; }
}

void speakFrame() { draw(); }
String speakCap;
void onSpeakStart() { bnConst = bnHas(speakCap); setMood(SPEAKING, 0, speakCap.c_str()); draw(); }   // first sound is about to play
void converse(const char* text) {
  RadioPause pause;
  sfxStop();
  if (!apiKey.length()) { recFree(); setMood(SAD, 4000, "Set API key on web"); return; }
  if (WiFi.status() != WL_CONNECTED) { recFree(); setMood(SAD, 4000, "No Wi-Fi"); return; }
  scr = FACE; setMood(THINKING, 0, "THINKING..."); draw();
  String reply = askGemini(apiKey, text);
  if (!reply.length()) { setMood(SAD, 4000, aiError.c_str()); return; }
  Serial.println("ARVIS: " + reply);
  bool bn = bnHas(reply);                          // Bengali replies are shown as a scrolling line at the bottom
  auto hold = [&](uint32_t base) -> uint32_t { return bn ? (uint32_t)constrain(2800 + (int)(reply.length() / 3) * 180, (int)base, 60000) : base; };
  uint32_t enMs = (uint32_t)(128 + reply.length() * EN_CW) * 1000UL / EN_PACE + 600;   // one full pass of an English reply
  bool voice = !ttsBlocked && (nActs == 0 || SPEAK_ON_COMMANDS);
  if (voice) {
    speakCap = reply; speakStart = onSpeakStart;      // the speaking face and the text appear when the voice starts
    bool spoke = speak(apiKey, reply, speakFrame);
    speakStart = nullptr;
    if (spoke) { if (bn) setMood(HAPPY, constrain(bnRemainMs() + 600, 1500, 30000), reply.c_str()); else setMood(HAPPY, constrain(enRemainMs() + 600, 1500, 60000), reply.c_str()); }
    else { bnConst = bn; setMood(HAPPY, bn ? hold(6000) : constrain(enMs, 4000UL, 60000UL), reply.c_str()); beep(1000, 100); }
  } else {
    beep(1200, 100);
    bnConst = bn;
    if (nActs == 0) setMood(HAPPY, bn ? hold(8000) : constrain(enMs, 4000UL, 60000UL), reply.c_str());
    else setMood(HAPPY, 0);
  }
  wake();
  for (int i = 0; i < nActs; i++) applyAct(acts[i]);
  nActs = 0;
}

// The Live model asked for a search: the first session is closed, so search, reconnect and let it answer.
void answerFromSearch() {
  String question = searchQuestion, query = searchQuery; searchQuery = "";
  setMood(THINKING, 0, "SEARCHING..."); draw();
  String res = webSearch(query);
  if (!res.length()) { setMood(SAD, 4000, aiError.c_str()); return; }
  String p = searchPrompt(question, res);
  res = String();
  delay(800);                                 // let the closed connections give their RAM back
  bool ok = liveOpen(true);
  if (!ok) { delay(2000); ok = liveOpen(true); }
  Serial.printf("answer session: %d, free heap %u, largest block %u\n", (int)ok, (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
  if (!ok) { setMood(SAD, 4000, "Low memory, retry"); return; }
  setMood(THINKING, 0, "THINKING..."); draw();
  liveSendText(p);
  liveReceive();
  searchQuery = ""; wake();
  if (!moodUntil) {
    if (bnHas(caption)) { String s = caption; setMood(HAPPY, constrain(bnRemainMs() + 600, 1500, 30000), s.c_str()); }
    else if (caption.length()) { String s = caption; setMood(HAPPY, constrain(enRemainMs() + 600, 2500, 60000), s.c_str()); }
    else setMood(HAPPY, 0);
  }
}

void fireReminder(const String& msg) {
  RadioPause pause;
  sfxStop(); wake(); scr = FACE;
  bool ascii = true; for (char ch : msg) if (ch & 0x80) ascii = false;
  const char* cap = ascii && msg.length() ? msg.c_str() : "Reminder!";
  setMood(EXCITED, 20000, cap);
  for (int i = 0; i < 3 && !touched(); i++) { draw(); beep(1500, 200); delay(150); }
  if (msg.length() && apiKey.length() && !ttsBlocked && WiFi.status() == WL_CONNECTED) {
    setMood(SPEAKING, 0, ascii ? msg.c_str() : ""); draw();
    speak(apiKey, msg, speakFrame);
    setMood(EXCITED, 10000, cap);
  }
}

// ---------- self test ----------
bool i2cHas(uint8_t a) { Wire.beginTransmission(a); return Wire.endTransmission() == 0; }
void selfTest() {
  RadioPause pause;
  sfxStop();
  message("SELF TEST", "Speaker...");
  beep(880, 250); beep(1320, 250);
  message("SELF TEST", "Speak into mic");
  audioRate(16000);
  int16_t s[64]; int peak = 0; uint32_t t = millis();
  while (millis() - t < 2000) { size_t n = audioRead(s, 64); for (size_t i = 0; i < n; i++) peak = max(peak, abs(s[i])); }
  message("SELF TEST", "Touch the sensor");
  bool tp = false; t = millis(); while (millis() - t < 4000 && !tp) { tp = touched(); delay(10); }
  u8g2.clearBuffer(); u8g2.setFont(u8g2_font_6x10_tf);
  row(10, String("OLED  ") + (i2cHas(0x3C) ? "OK" : "FAIL"), false);
  row(20, String("MPU   ") + (i2cHas(0x68) ? "OK" : "FAIL"), false);
  row(30, String("Mic   ") + (peak > 300 && peak < 32767 ? "OK " : "CHECK ") + peak, false);
  row(40, "Spk   heard 2 beeps?", false);
  row(50, String("Touch ") + (tp ? "OK" : "FAIL"), false);
  row(60, String("WiFi  ") + (WiFi.status() == WL_CONNECTED ? "OK" : "FAIL"), false);
  u8g2.sendBuffer(); delay(5000);
  wake(); scr = FACE;
}

// ---------- taps ----------
void tapCycleMood() {
  static int i = 0;
  do { i = (i + 1) % MOOD_COUNT; } while (i == LISTENING || i == SPEAKING);
  reactMood((Mood)i, 6000, MOOD_NAMES[i]);
}
void taps(int n) {
  if (oledOff) { wake(); return; }
  wake();
  if (n >= 4) { selfTest(); return; }
  if (n == 3) {
    if (scr == STOPW) { swAcc = 0; swRun = false; } else scr = scr == GAMES ? TASKS : GAMES;
    return;
  }
  if (n == 1) {
    switch (scr) {
      case FACE: if (wallpaperShowing()) wpNext(); else scr = CLOCK; break;
      case CLOCK: scr = WEATHER; break;
      case WEATHER: scr = RADIO; break;
      case RADIO: scr = MENU; menuSel = 0; break;
      case MENU: menuSel = (menuSel + 1) % 7; break;    // tap moves, 2x selects, Exit returns
      case TASKS: if (nTasks) taskSel = (taskSel + 1) % nTasks; break;
      case POMO:
        if (pomoEnd) { pomoLeft = pomoEnd - millis(); pomoEnd = 0; } else pomoEnd = millis() + pomoLeft;
        break;
      case STOPW: if (swRun) { swAcc += millis() - swStart; swRun = false; } else { swStart = millis(); swRun = true; } break;
      case GAMES: gameSel = (gameSel + 1) % 3; break;
      default: scr = FACE;
    }
    return;
  }
  if (scr == FACE) {
    if (wallpaperShowing()) scr = CLOCK; else tapCycleMood();
  } else if (scr == MENU) {
    if (menuSel == 0) scr = TASKS;
    else if (menuSel == 1) { if (!pomoEnd) { pomoName = "POMODORO"; pomoLeft = pomoTotal = 25 * 60000UL; } scr = POMO; }
    else if (menuSel == 2) scr = GAMES;
    else if (menuSel == 3) scr = STOPW;
    else if (menuSel == 4) selfTest();
    else if (menuSel == 5) { reZero(); tiltForget(); scr = FACE; }
    else scr = FACE;
  } else if (scr == GAMES) startGame();
  else if (scr == RADIO) radioPower(!radio.want);
  else scr = FACE;
}

void touchInput() {
  static bool was = false, held = false; static uint32_t downAt = 0, upAt = 0; static int count = 0;
  bool now = touched();
  if (now && !was) { downAt = millis(); held = false; Serial.println("touch: down"); }
  if (now) lastActive = millis();
  if (now && !held && millis() - downAt > 450) {       // long press = push to talk
    held = true; count = 0; sfxStop(); Serial.println("touch: long press -> voice");
    if (oledOff) { wake(); }
    else {
      wake(); scr = FACE; liveFrame = speakFrame;
      RadioPause pause;                                       // radio stops while ARVIS listens and replies
      bool live = false;
      if (USE_LIVE) { setMood(THINKING, 0, "Connecting..."); draw(); live = liveOpen() && touched(); }
      if (live) {
        setMood(LISTENING, 0, "Listening..."); draw(); beep(1500, 60);
        liveTalk(touched);
        wake();
        for (int i = 0; i < nActs; i++) applyAct(acts[i]);
        nActs = 0;
        if (searchQuery.length()) answerFromSearch();
        else if (!moodUntil) {                                // let the last words finish scrolling
          if (bnHas(caption)) { String c = caption; setMood(HAPPY, constrain(bnRemainMs() + 600, 1500, 30000), c.c_str()); }
          else if (caption.length()) { String c = caption; setMood(HAPPY, constrain(enRemainMs() + 600, 2500, 60000), c.c_str()); }
          else setMood(HAPPY, 0);
        }
      } else if (USE_LIVE && ESP.getMaxAllocHeap() < 45000) {   // too little RAM for the backup path too
          bool busy = pomoEnd || swRun; for (auto& r : rems) busy = busy || r.on;
          if (!busy) { message("Low memory", "restarting..."); delay(1500); ESP.restart(); }
          setMood(SAD, 4000, "Low memory"); return;
      } else if (!touched()) { if (USE_LIVE) liveClose(); Serial.println("live: released before ready"); setMood(HAPPY, 3000, "Hold until beep"); }
      else {
        if (USE_LIVE && ws.up) liveClose();
        setMood(LISTENING, 0, "Listening..."); draw();
        record(touched);
        if (recBytes > 6400) converse(nullptr); else { recFree(); setMood(HAPPY, 0); }
      }
    }
    now = touched();
  }
  if (!now && was && !held && millis() - downAt > 30) { count++; upAt = millis(); Serial.println("touch: tap"); }
  if (count && !now && millis() - upAt > 300) { int n = count; count = 0; taps(n); }
  was = now;
}

// ---------- network ----------
String urlEncode(const String& s) {
  String o; char h[4];
  for (uint8_t c : s) { if (isalnum(c)) o += (char)c; else { snprintf(h, sizeof(h), "%%%02X", c); o += h; } }
  return o;
}
bool getJson(const String& url, JsonDocument& d) {
  NetworkClientSecure c; secure(c); HTTPClient h; h.useHTTP10(true); h.begin(c, url);
  bool ok = h.GET() == 200 && !deserializeJson(d, h.getStream());
  h.end(); return ok;
}
void fetchWeather() {
  weatherAt = millis();
  if (!latS.length() || !lonS.length()) return;
  String ll = "latitude=" + latS + "&longitude=" + lonS;
  JsonDocument w, a;
  if (getJson("https://api.open-meteo.com/v1/forecast?current=temperature_2m,apparent_temperature,relative_humidity_2m,weather_code,wind_speed_10m,is_day"
              "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max&forecast_days=4&timezone=auto&" + ll, w)) {
    JsonObject c = w["current"];
    wx.t = c["temperature_2m"] | NAN; wx.feels = c["apparent_temperature"] | NAN; wx.hum = c["relative_humidity_2m"] | -1;
    wx.code = c["weather_code"] | 0; wx.wind = c["wind_speed_10m"] | NAN; wx.day = (c["is_day"] | 1) == 1;
    JsonObject dl = w["daily"];
    for (int i = 0; i < 4; i++) {
      wx.hi[i] = dl["temperature_2m_max"][i] | 0.0f; wx.lo[i] = dl["temperature_2m_min"][i] | 0.0f;
      wx.dcode[i] = dl["weather_code"][i] | 0; wx.rain[i] = dl["precipitation_probability_max"][i] | 0;
      int y, m, d; const char* ds = dl["time"][i] | "";
      if (sscanf(ds, "%d-%d-%d", &y, &m, &d) == 3) { struct tm t = {}; t.tm_year = y - 1900; t.tm_mon = m - 1; t.tm_mday = d; t.tm_hour = 12; mktime(&t); strftime(wx.dow[i], sizeof(wx.dow[i]), "%a", &t); }
    }
    wx.ok = !isnan(wx.t); temp = wx.t;
  }
  if (getJson("https://air-quality-api.open-meteo.com/v1/air-quality?current=us_aqi&" + ll, a)) { aqi = a["current"]["us_aqi"] | NAN; wx.aqi = aqi; }
  int n = 0; for (char ch : city) if (!(ch & 0x80) && n < (int)sizeof(wx.city) - 1) wx.city[n++] = ch;
  wx.city[n] = 0;
}

void saveTasks() { String s; for (int i = 0; i < nTasks; i++) s += tasks[i] + "\n"; prefs.putString("tasks", s); }
void loadTasks() {
  String s = prefs.getString("tasks", ""); int p = 0, e;
  while (nTasks < 8 && (e = s.indexOf('\n', p)) >= 0) { tasks[nTasks++] = s.substring(p, e); p = e + 1; }
}
void applyBrightness() { int c = constrain(brightPct, 5, 100) * 255 / 100; if (oledDim) c = c / 4 + 2; u8g2.setContrast(c); }
void wpLoad() {
  for (int i = 0; i < 3; i++) wpHas[i] = prefs.getBytes(("wp" + String(i)).c_str(), wpData[i], 1024) == 1024;
  if (!wpHas[wpActive]) wpNext();
}

// ---------- life: idle reactions, loop one, play all ----------
const uint32_t PLAY_MS[3] = {7000, 4500, 2500};
const float SPEED_X[3] = {0.6f, 1.0f, 1.7f};
int speedIdx = 1;
void lifeTick() {
  if (scr != FACE || asleep || airborne || oledOff || caption.length() || moodUntil) return;
  uint32_t n = millis();
  if (animMode == 2) {
    if (n > playNext) {
      do { playIdx = (playIdx + 1) % MOOD_COUNT; } while (playIdx == LISTENING || playIdx == SPEAKING);
      reactMood((Mood)playIdx, 0); playNext = n + PLAY_MS[speedIdx];
    }
    return;
  }
  if (animMode == 1) { if (heldMood >= 0 && mood != (Mood)heldMood) setMood((Mood)heldMood, 0); return; }
  if (mood != HAPPY || (wpOn && wpCountVal() > 0)) return;
  if (n > nextLife) {
    const Mood life[] = {WINK, CURIOUS, FLY, YAWN, SNEAKY, THINKING, SHY, STAR, COOL, SNEEZE, PEEK, LAUGH, WAKE, DANCE, CONFUSED};
    reactMood(life[random(15)], 4500 + random(2500));
    nextLife = n + 9000 + random(12000);
  }
}

// ---------- Wi-Fi: setup mode + captive portal ----------
void startMdns() { MDNS.end(); MDNS.begin("arvis"); MDNS.addService("http", "tcp", 80); }
void netUp() {
  if (netStarted) return;
  netStarted = true;
  configTzTime(tzStr.c_str(), "pool.ntp.org", "time.google.com");
  startMdns(); NBNS.begin("ARVIS"); WiFi.setSleep(false); WiFi.setTxPower(WIFI_TX_POWER);
  Serial.println("Open http://arvis.local or http://" + WiFi.localIP().toString());
}
void startAP() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP("ARVIS-Setup");
  dns.start(53, "*", WiFi.softAPIP());
  apMode = true; connState = 0; scr = SETUP;
  Serial.println("Setup mode: join Wi-Fi ARVIS-Setup, open http://192.168.4.1");
}
void stopAP() { dns.stop(); WiFi.softAPdisconnect(true); WiFi.mode(WIFI_STA); apMode = false; mdnsRestart = true; }   // the mode change silences mDNS, so announce arvis.local again
void wifiTick() {
  if (apMode) dns.processNextRequest();
  if (connState == 1) {
    if (WiFi.status() == WL_CONNECTED) {
      connState = 2; connMsg = ""; wifiSsid = stSsid; wifiPass = stPass; prefs.putString("ssid", stSsid); prefs.putString("pass", stPass); savedCreds = true;
      netUp(); apOffAt = millis() + 9000;
      if (pendUser.length()) {                                    // first setup done: save the login and show it once on the OLED
        authSave(pendUser, pendPass); credUser = pendUser; credPass = pendPass; pendUser = ""; pendPass = "";
        credEnd = millis() + 120000; scr = CREDS; wake();
      } else { scr = FACE; setMood(HAPPY, 5000, "Wi-Fi connected!"); }
    } else if (millis() - connT > 20000) {
      connState = 3; connMsg = "Could not join. Check the password."; WiFi.disconnect(false, true);
    }
  }
  if (apMode && authSet && connState == 0 && savedCreds && WiFi.status() == WL_CONNECTED && !apOffAt) { netUp(); apOffAt = millis() + 3000; scr = FACE; }
  if (apOffAt && millis() > apOffAt) { apOffAt = 0; stopAP(); }
  if (mdnsRestart && netStarted) { mdnsRestart = false; startMdns(); Serial.println("mDNS restarted"); }   // mDNS goes silent after a Wi-Fi reconnect
  static uint32_t downSince = 0, lastRetry = 0;                       // if the router connection is lost for 20 s, join again
  if (!apMode && netStarted && wifiSsid.length()) {
    if (WiFi.status() == WL_CONNECTED) downSince = 0;
    else if (!downSince) downSince = millis();
    else if (millis() - downSince > 20000 && millis() - lastRetry > 20000) { lastRetry = millis(); Serial.println("wifi: rejoining"); WiFi.disconnect(); WiFi.begin(wifiSsid.c_str(), wifiPass.c_str()); WiFi.setTxPower(WIFI_TX_POWER); }
  }
}

// ---------- web API ----------
int webTaps = 0; bool webZero = false;
bool auth() { if (server.header("X-ARVIS") == "1") return true; server.send(403, "text/plain", "forbidden"); return false; }
void sendJson(JsonDocument& d) { String o; serializeJson(d, o); server.sendHeader("Cache-Control", "no-store"); server.send(200, "application/json", o); }
const char* scrId() {
  switch (scr) { case CLOCK: return "clock"; case WEATHER: return "weather"; case TASKS: return "tasks"; case POMO: return "timer";
    case STOPW: return "stopwatch"; case GAMES: case PLAY: return "games"; case MENU: return "menu"; case RADIO: return "fm"; default: return "face"; }
}
String healthText() {
  uint32_t s = millis() / 1000; char b[160];
  const char* rr[] = {"unknown", "power-on", "ext", "software", "panic", "int-wdt", "task-wdt", "wdt", "deep-sleep", "brownout", "sdio"};
  int r = (int)esp_reset_reason();
  snprintf(b, sizeof(b), "Uptime %uh %02um \xC2\xB7 Free heap %u KB \xC2\xB7 Wi-Fi %d dBm \xC2\xB7 Last reset %s",
           (unsigned)(s / 3600), (unsigned)(s / 60 % 60), (unsigned)(ESP.getFreeHeap() / 1024), WiFi.RSSI(), r >= 0 && r < 11 ? rr[r] : "?");
  return String(b);
}
static bool ctEq(const uint8_t* a, const uint8_t* b, size_t n) { uint8_t d = 0; for (size_t i = 0; i < n; i++) d |= a[i] ^ b[i]; return d == 0; }
static void authHashOf(const char* pw, const uint8_t* salt, uint8_t* out) {
  uint8_t buf[16 + 48]; size_t pl = strlen(pw); if (pl > 48) pl = 48;
  memcpy(buf, salt, 16); memcpy(buf + 16, pw, pl); mbedtls_sha256(buf, 16 + pl, out, 0);
}
void authLoad() {
  authUser = prefs.getString("au", "");
  size_t a = prefs.getBytes("as", authSalt, 16), h = prefs.getBytes("ah", authHash, 32);
  authSet = authUser.length() > 0 && a == 16 && h == 32;
}
void authSave(const String& u, const String& p) {
  for (int i = 0; i < 16; i++) authSalt[i] = (uint8_t)(esp_random() & 0xFF);
  authHashOf(p.c_str(), authSalt, authHash);
  prefs.putString("au", u); prefs.putBytes("as", authSalt, 16); prefs.putBytes("ah", authHash, 32);
  authUser = u; authSet = true;
}
void authWipe() { prefs.remove("au"); prefs.remove("as"); prefs.remove("ah"); authSet = false; authUser = ""; }
bool loginOk(const String& u, const String& p) {                // rules for the login created on the setup page
  if (u.length() < 3 || u.length() > 15 || p.length() < 6 || p.length() > 15) return false;
  for (unsigned i = 0; i < u.length(); i++) { char c = u[i]; if (!(isalnum((unsigned char)c) || c == '_' || c == '.' || c == '-')) return false; }
  for (unsigned i = 0; i < p.length(); i++) if ((unsigned char)p[i] < 33 || (unsigned char)p[i] > 126) return false;
  return true;
}
bool authValid(const String& hdr) {                              // HTTP Basic: "Basic base64(user:password)"
  if (!hdr.startsWith("Basic ")) return false;
  String b = hdr.substring(6); b.trim(); if (b.length() > 120 || !b.length()) return false;
  uint8_t dec[100]; size_t ol = 0;
  if (mbedtls_base64_decode(dec, sizeof(dec) - 1, &ol, (const uint8_t*)b.c_str(), b.length()) != 0) return false;
  dec[ol] = 0; char* col = strchr((char*)dec, ':'); if (!col) return false; *col = 0;
  const char* u = (const char*)dec; const char* p = col + 1;
  if (strlen(p) > 40) return false;
  uint8_t h[32]; authHashOf(p, authSalt, h);
  bool uok = authUser.length() == strlen(u) && ctEq((const uint8_t*)authUser.c_str(), (const uint8_t*)u, authUser.length());
  bool pok = ctEq(h, authHash, 32);
  return uok && pok;
}
// Runs before every request. Nothing except the first-time setup pages is reachable without the login.
bool gate(const String& path) {
  if (!authSet) {                                                // first-time setup: only the Wi-Fi + login setup page works
    if (apMode && (path == "/" || path == "/api/scan" || path == "/api/connect" || path == "/api/connect_status")) return true;
    if (apMode) { server.sendHeader("Location", "http://192.168.4.1/"); server.send(302, "text/plain", ""); return false; }
    server.send(403, "text/plain", "Set up ARVIS first"); return false;
  }
  if (path == "/api/connect_status") return true;                // only reports the Wi-Fi join progress, needed while the page switches over
  if ((int32_t)(authLockUntil - millis()) > 0) { server.sendHeader("Retry-After", "60"); server.send(429, "text/plain", "Too many wrong attempts. Wait a minute."); return false; }
  String h = server.header("Authorization");
  if (authValid(h)) { authFails = 0; return true; }
  if (h.length() && ++authFails >= 5) { authFails = 0; authLockUntil = millis() + 60000; }
  server.sendHeader("WWW-Authenticate", "Basic realm=\"ARVIS\", charset=\"UTF-8\"");
  server.send(401, "text/plain", "Login required"); return false;
}
void hRoot() { server.send_P(200, "text/html", apMode ? SETUP_PAGE : CONTROL_PAGE); }
void hNotFound() {
  if (apMode) { server.sendHeader("Location", "http://192.168.4.1/"); server.send(302, "text/plain", ""); }
  else server.send(404, "text/plain", "Not found");
}
void hScan() {
  int n = WiFi.scanNetworks(false, false);
  JsonDocument d; JsonArray a = d.to<JsonArray>();
  for (int i = 0; i < n && a.size() < 20; i++) {
    String s = WiFi.SSID(i); if (!s.length()) continue;
    bool dup = false; for (JsonObject o : a) if (s == o["s"].as<String>()) dup = true;
    if (dup) continue;
    JsonObject o = a.add<JsonObject>(); o["s"] = s; o["e"] = WiFi.encryptionType(i) != WIFI_AUTH_OPEN ? 1 : 0; o["p"] = constrain(2 * (WiFi.RSSI(i) + 100), 0, 100);
  }
  WiFi.scanDelete(); sendJson(d);
}
void hConnect() {
  if (!auth()) return;
  if (!authSet) {                                                // first-time setup also creates the dashboard login
    String u = server.arg("user"), p = server.arg("upass");
    if (!loginOk(u, p)) { server.send(400, "text/plain", "login"); return; }
    pendUser = u; pendPass = p;
  }
  if (server.arg("keep") == "1" && WiFi.status() == WL_CONNECTED && wifiSsid.length()) {     // keep the Wi-Fi ARVIS is already on
    stSsid = wifiSsid; stPass = wifiPass; connState = 1; connT = millis(); apOffAt = 0;
    server.send(200, "text/plain", "ok"); return;
  }
  stSsid = server.arg("ssid"); stPass = server.arg("pass");
  if (!stSsid.length()) { server.send(400, "text/plain", "ssid"); return; }
  WiFi.begin(stSsid.c_str(), stPass.c_str()); connState = 1; connT = millis(); apOffAt = 0;
  server.send(200, "text/plain", "ok");
}
void hConnectStatus() {
  JsonDocument d;
  d["state"] = connState == 1 ? "connecting" : connState == 2 ? "connected" : connState == 3 ? "failed" : "idle";
  d["ssid"] = stSsid; d["ip"] = WiFi.localIP().toString(); d["message"] = connMsg; d["ap"] = apMode;
  d["needLogin"] = !authSet;
  if (!authSet && WiFi.status() == WL_CONNECTED && wifiSsid.length()) d["cur"] = wifiSsid;   // lets the setup page offer "keep current Wi-Fi"
  sendJson(d);
}
void hTouch() {
  JsonDocument d;
  bool raw = digitalRead(PIN_TOUCH);
  d["raw"] = raw ? 1 : 0; d["idle"] = idleLevel ? 1 : 0; d["pad"] = raw != idleLevel; d["boot"] = digitalRead(PIN_BOOT) == LOW; d["on"] = touchOn;
  sendJson(d);
}
void hSetupMode() { if (!auth()) return; prefs.remove("ssid"); prefs.remove("pass"); server.send(200, "text/plain", "ok"); delay(400); ESP.restart(); }
// Erases every stored value (Wi-Fi, login, API keys, settings, tasks, reminders, wallpapers, calibration) and restarts into first-time setup
void hFactoryReset() {
  if (!auth()) return;
  if (!prefs.clear()) { server.send(500, "text/plain", "erase failed"); return; }
  server.send(200, "text/plain", "ok");
  message("Factory reset", "Restarting...");
  delay(800); ESP.restart();
}
void hState() {
  JsonDocument d;
  d["mood"] = MOOD_IDS[mood]; d["screen"] = scrId(); d["name"] = botName; d["ip"] = WiFi.localIP().toString(); d["ssid"] = WiFi.SSID();
  d["mode"] = animMode == 1 ? "loop" : animMode == 2 ? "all" : "none"; d["speed"] = speedIdx; d["key"] = apiKey.length() > 0; d["skey"] = searchKey.length() > 0;
  d["bat"] = battery(); d["health"] = healthText();
  JsonObject w = d["wp"].to<JsonObject>(); w["on"] = wpOn; w["active"] = wpActive; w["count"] = wpCountVal(); w["iv"] = wpIv;
  JsonArray sl = w["slots"].to<JsonArray>(); for (int i = 0; i < 3; i++) sl.add(wpHas[i] ? 1 : 0);
  JsonArray t = d["tasks"].to<JsonArray>(); for (int i = 0; i < nTasks; i++) t.add(tasks[i]);
  sendJson(d);
}
void hLiveFrame() {
  static uint8_t f[1024]; logicalFrame(f);
  server.sendHeader("Cache-Control", "no-store"); server.setContentLength(1024);
  server.send(200, "application/octet-stream", ""); server.sendContent((const char*)f, 1024);
}
void hFrame() {                                      // one face drawn at a fixed time, for the thumbnails on the web page
  int id = constrain((int)server.arg("id").toInt(), 0, (int)MOOD_COUNT - 1);
  faceTimeOverride = (int64_t)server.arg("t").toInt();
  static uint8_t bak[1024], f[1024];
  memcpy(bak, u8g2.getBufferPtr(), 1024);
  u8g2.clearBuffer(); u8g2.setFont(u8g2_font_6x10_tf);
  drawFace(u8g2, (Mood)id, "");
  faceTimeOverride = -1;
  logicalFrame(f);
  memcpy(u8g2.getBufferPtr(), bak, 1024);
  server.sendHeader("Cache-Control", "no-store"); server.setContentLength(1024);
  server.send(200, "application/octet-stream", ""); server.sendContent((const char*)f, 1024);
}
void hMood() {
  if (!auth()) return;
  String id = server.arg("id"); bool hold = server.arg("hold") == "1";
  for (int i = 0; i < MOOD_COUNT; i++) if (id == MOOD_IDS[i] && i != LISTENING && i != SPEAKING) {
    wake(); if (scr != PLAY) scr = FACE;
    if (hold) { animMode = 1; heldMood = i; reactMood((Mood)i, 0); } else reactMood((Mood)i, 8000);
    server.send(200, "text/plain", "ok"); return;
  }
  server.send(400, "text/plain", "unknown mood");
}
void hScreen() {
  if (!auth()) return;
  String id = server.arg("id"); wake();
  if (id == "face") scr = FACE; else if (id == "clock") scr = CLOCK; else if (id == "weather") scr = WEATHER; else if (id == "tasks") scr = TASKS;
  else if (id == "timer") { if (!pomoEnd) { pomoName = "POMODORO"; pomoLeft = pomoTotal = 25 * 60000UL; } scr = POMO; }
  else if (id == "fm") scr = RADIO;
  else if (id == "stopwatch") scr = STOPW; else if (id == "games") scr = GAMES; else if (id == "menu") { scr = MENU; menuSel = 0; }
  server.send(200, "text/plain", "ok");
}
void hAction() {
  if (!auth()) return;
  String id = server.arg("id"), v = server.arg("v");
  if (id == "tap") webTaps = constrain((int)v.toInt(), 1, 4);
  else if (id == "zero") webZero = true;
  else if (id == "touch_cal") touchCal = true;
  else if (id == "mode") {
    animMode = v == "loop" ? 1 : v == "all" ? 2 : 0; playNext = 0;
    if (animMode == 1) heldMood = (mood == LISTENING || mood == SPEAKING) ? HAPPY : (int)mood;
    if (animMode == 0) heldMood = -1;
  } else if (id == "speed") { speedIdx = constrain((int)v.toInt(), 0, 2); animSpeed = SPEED_X[speedIdx]; prefs.putInt("speed", speedIdx); }
  else if (id == "wallpaper_on") { wpOn = true; prefs.putBool("wpon", true); wpNextAt = millis() + wpIv * 1000UL; }
  else if (id == "wallpaper_off") { wpOn = false; prefs.putBool("wpon", false); }
  else if (id == "wp_iv") { wpIv = constrain((int)v.toInt(), 0, 3600); prefs.putInt("wpiv", wpIv); wpNextAt = millis() + wpIv * 1000UL; }
  server.send(200, "text/plain", "ok");
}
void hSettingsGet() {
  JsonDocument d;
  d["name"] = botName; d["tz"] = tzStr; d["lat"] = latS; d["lon"] = lonS; d["city"] = city;
  d["touch"] = touchOn; d["sfx"] = sfxOn; d["h24"] = h24; d["volume"] = volPct; d["brightness"] = brightPct; d["sleep"] = sleepMin; d["alarm"] = alarmAt;
  sendJson(d);
}
void hSettingsPost() {
  if (!auth()) return;
  JsonDocument d;
  if (deserializeJson(d, server.arg("plain"))) { server.send(400, "text/plain", "bad json"); return; }
  if (!d["name"].isNull()) { botName = d["name"].as<String>().substring(0, 16); if (!botName.length()) botName = "ARVIS"; prefs.putString("name", botName); }
  if (!d["tz"].isNull()) { String t = d["tz"].as<String>(); if (t.length() && t != tzStr) { tzStr = t; prefs.putString("tz", tzStr); configTzTime(tzStr.c_str(), "pool.ntp.org", "time.google.com"); } }
  bool moved = false;
  if (!d["lat"].isNull()) { String t = d["lat"].as<String>(); if (t != latS) { latS = t; moved = true; } }
  if (!d["lon"].isNull()) { String t = d["lon"].as<String>(); if (t != lonS) { lonS = t; moved = true; } }
  if (!d["city"].isNull() && d["city"].as<String>().length()) { String t = d["city"].as<String>(); if (t != city) { city = t; moved = true; } }
  if (moved) { prefs.putString("lat", latS); prefs.putString("lon", lonS); prefs.putString("city", city); temp = aqi = NAN; wx.ok = false; weatherAt = 0; }
  if (!d["touch"].isNull()) { touchOn = d["touch"].as<bool>(); }
  if (!d["brightness"].isNull()) { brightPct = constrain(d["brightness"].as<int>(), 5, 100); prefs.putInt("bright", brightPct); applyBrightness(); }
  if (!d["sfx"].isNull()) { sfxOn = d["sfx"].as<bool>(); prefs.putBool("sfx", sfxOn); if (sfxOn) sfxPlay(HAPPY); else sfxStop(); }
  if (!d["h24"].isNull()) { h24 = d["h24"].as<bool>(); prefs.putBool("h24", h24); }
  if (!d["volume"].isNull()) { volPct = constrain(d["volume"].as<int>(), 5, 100); prefs.putInt("vol", volPct); applyVolume(); pendingBeep = true; }
  if (!d["sleep"].isNull()) { sleepMin = constrain(d["sleep"].as<int>(), 0, 120); prefs.putInt("sleep", sleepMin); }
  if (!d["alarm"].isNull()) { String t = d["alarm"].as<String>(); if (t.length() == 0 || t.length() == 5) { alarmAt = t; prefs.putString("alarm", t); } }
  if (!d["key"].isNull() && d["key"].as<String>().length()) { apiKey = d["key"].as<String>(); prefs.putString("key", apiKey); liveBlockedUntil = 0; }
  if (!d["skey"].isNull() && d["skey"].as<String>().length()) { searchKey = d["skey"].as<String>(); searchKey.trim(); prefs.putString("skey", searchKey); }
  server.send(200, "text/plain", "ok");
}
void hTask() {
  if (!auth()) return;
  JsonDocument d;
  if (deserializeJson(d, server.arg("plain"))) { server.send(400, "text/plain", "bad json"); return; }
  if (!d["clear"].isNull()) { nTasks = taskSel = 0; saveTasks(); }
  if (!d["del"].isNull()) {                                      // delete one task: its position, plus its text as a safety check
    int k = d["del"] | -1; String tx = d["text"] | "";
    if (k >= 0 && k < nTasks && (!tx.length() || tasks[k] == tx)) {
      for (int i = k; i < nTasks - 1; i++) tasks[i] = tasks[i + 1];
      tasks[--nTasks] = "";
      if (taskSel >= nTasks) taskSel = nTasks ? nTasks - 1 : 0;
      saveTasks();
    }
  }
  String t = taskClean(String((const char*)(d["add"] | "")));
  if (t.length() && nTasks < 8) { tasks[nTasks++] = t; saveTasks(); }
  server.send(200, "text/plain", "ok");
}
void hWallpaper() {
  int slot = constrain((int)server.arg("slot").toInt(), 0, 2);
  if (server.method() == HM_GET) {
    if (!wpHas[slot]) { server.send(404, "text/plain", "empty"); return; }
    server.sendHeader("Cache-Control", "no-store"); server.setContentLength(1024);
    server.send(200, "application/octet-stream", ""); server.sendContent((const char*)wpData[slot], 1024); return;
  }
  if (!auth()) return;
  if (server.arg("del") == "1") { wpHas[slot] = false; prefs.remove(("wp" + String(slot)).c_str()); server.send(200, "application/json", "{}"); return; }
  static uint8_t tmp[1100]; size_t ol = 0; String b = server.arg("plain");
  if (mbedtls_base64_decode(tmp, sizeof(tmp), &ol, (const uint8_t*)b.c_str(), b.length()) != 0 || ol != 1024) { server.send(400, "text/plain", "bad image"); return; }
  memcpy(wpData[slot], tmp, 1024); wpHas[slot] = true; prefs.putBytes(("wp" + String(slot)).c_str(), tmp, 1024);
  server.send(200, "application/json", "{}");
}

// ---------- internet radio (web) ----------
void hRadioGet() {
  JsonDocument d;
  d["on"] = radio.want; d["state"] = radioStateText(); d["error"] = radio.state == RS_ERROR ? radio.err : "";
  d["station"] = radio.station; d["name"] = radioName(); d["vol"] = (int)radio.vol; d["custom"] = radio.custom;
  JsonArray a = d["list"].to<JsonArray>();
  for (int i = 0; i < RADIO_COUNT; i++) { JsonObject o = a.add<JsonObject>(); o["n"] = RADIO_LIST[i].name; o["f"] = RADIO_LIST[i].freq; }
  sendJson(d);
}
void hRadioPost() {
  if (!auth()) return;
  String id = server.arg("id"); int v = server.arg("v").toInt();
  if (id == "on") radioPower(true);
  else if (id == "off") radioPower(false);
  else if (id == "play") radioSelect(v);
  else if (id == "next") radioSelect(radio.station + (v < 0 ? -1 : 1));
  else if (id == "vol") radioVolume(v);
  else if (id == "url") { String u = server.arg("plain"); u.trim(); if (!radioSetCustom(u)) { server.send(400, "text/plain", "bad address"); return; } }
  else { server.send(400, "text/plain", "bad command"); return; }
  if (radio.want && !oledOff && id != "vol") { wake(); if (scr != PLAY) scr = RADIO; }
  server.send(200, "text/plain", "ok");
}

// ---------- main ----------
void setup() {
  Serial.begin(115200);
  pinMode(PIN_TOUCH, INPUT); pinMode(PIN_BOOT, INPUT_PULLUP);
  delay(300);
  idleLevel = digitalRead(PIN_TOUCH);          // auto polarity: do not touch at boot
  Wire.begin(PIN_SDA, PIN_SCL);
  u8g2.setBusClock(OLED_I2C_HZ); u8g2.begin();
  prefs.begin("arvis");
  authLoad();
  brightPct = prefs.getInt("bright", 75); applyBrightness();
  volPct = prefs.getInt("vol", 50); applyVolume(); h24 = prefs.getBool("h24", false); sfxOn = prefs.getBool("sfx", true);
  splashFrame(0, SPLASH_MIN_MS); u8g2.sendBuffer();          // first splash frame while the sensors start
  mpuOk = i2cHas(0x68);
  if (mpuOk) { mpuWrite(0x6B, 0); mpuWrite(0x1C, 0); delay(100); reZero(); }
  audioBegin();
  radioBegin(); sfxBlocked = radioActive;
  apiKey = prefs.getString("key", ""); searchKey = prefs.getString("skey", ""); city = prefs.getString("city", "Chattogram");
  botName = prefs.getString("name", "ARVIS"); tzStr = prefs.getString("tz", "<+06>-6");
  latS = prefs.getString("lat", "22.3569"); lonS = prefs.getString("lon", "91.7832");
  sleepMin = prefs.getInt("sleep", 2); touchOn = true;                                // pad input always starts enabled after a restart
  speedIdx = constrain(prefs.getInt("speed", 1), 0, 2); animSpeed = SPEED_X[speedIdx];
  wpOn = prefs.getBool("wpon", false); wpIv = prefs.getInt("wpiv", 0);
  alarmAt = prefs.getString("alarm", ""); loadTasks(); wpLoad();
  nextLife = millis() + 8000;
  String ssid = prefs.getString("ssid", ""), pass = prefs.getString("pass", "");
  savedCreds = ssid.length() > 0;
  WiFi.persistent(false); WiFi.mode(WIFI_STA); WiFi.setHostname("arvis"); WiFi.setSleep(false); WiFi.setAutoReconnect(true);
  WiFi.onEvent([](arduino_event_id_t e, arduino_event_info_t) { if (e == ARDUINO_EVENT_WIFI_STA_GOT_IP) mdnsRestart = true; });
  wifiSsid = ssid; wifiPass = pass;
  if (savedCreds) { WiFi.begin(ssid.c_str(), pass.c_str()); WiFi.setTxPower(WIFI_TX_POWER); }   // connects in the background during the splash
  const char* hk[] = {"X-ARVIS"}; server.collectHeaders(hk, 1);
  server.on("/", hRoot);
  server.on("/api/scan", hScan);
  server.on("/api/connect", HM_POST, hConnect);
  server.on("/api/connect_status", hConnectStatus);
  server.on("/api/setup_mode", HM_POST, hSetupMode);
  server.on("/api/factory_reset", HM_POST, hFactoryReset);
  server.on("/api/state", hState);
  server.on("/api/touch", hTouch);
  server.on("/api/liveframe", hLiveFrame);
  server.on("/api/frame", hFrame);
  server.on("/api/mood", HM_POST, hMood);
  server.on("/api/screen", HM_POST, hScreen);
  server.on("/api/action", HM_POST, hAction);
  server.on("/api/settings", HM_GET, hSettingsGet);
  server.on("/api/settings", HM_POST, hSettingsPost);
  server.on("/api/task", HM_POST, hTask);
  server.on("/api/wallpaper", hWallpaper);
  server.on("/api/radio", HM_GET, hRadioGet);
  server.on("/api/radio", HM_POST, hRadioPost);
  server.onNotFound(hNotFound);
  server.setGate(gate);                                        // every page and API call needs the dashboard login
  server.begin();
  bootSplash(SPLASH_MIN_MS, 15000, savedCreds);                          // animated welcome; waits for Wi-Fi (max 15 s) when credentials are saved
  if (!authSet) { startAP(); beep(1000, 120); wake(); }         // no dashboard login yet: run the first-time setup (Wi-Fi + login)
  else if (WiFi.status() == WL_CONNECTED) {
    netUp();                                                    // Wi-Fi ok: straight to the face
    scr = FACE; beep(1000, 120); wake();
    { String ip = WiFi.localIP().toString(); reactMood(WAKE, 8000, ip.c_str()); }   // the IP address is the fallback when arvis.local does not open
  } else { startAP(); beep(1000, 120); wake(); }                // no Wi-Fi: show the Wi-Fi setup instructions

}

void loop() {
  server.handleClient();
  wifiTick();
  if (scr == CREDS) {                                            // login shown once; any touch (after 1.5 s) or 2 min closes it and wipes it from RAM
    lastActive = millis(); draw();
    if (((int32_t)(millis() - (credEnd - 120000 + 1500)) > 0 && touched()) || (int32_t)(millis() - credEnd) >= 0) {
      credUser = ""; credPass = ""; while (touched()) delay(10); scr = FACE;
      { String ip = WiFi.localIP().toString(); reactMood(WAKE, 10000, ip.c_str()); }
    }
    delay(20); return;
  }
  if (webTaps) { int n = webTaps; webTaps = 0; taps(n); }
  if (webZero) { webZero = false; reZero(); tiltForget(); }
  if (touchCal) { touchCal = false; delay(300); idleLevel = digitalRead(PIN_TOUCH); Serial.printf("touch: recalibrated, idle level %d\n", (int)idleLevel); }
  if (scr == PLAY) { lastActive = millis(); playGame(); return; }
  touchInput();
  motion();

  if (moodUntil && millis() > moodUntil) {
    if (mood == DIZZY) reactMood(ANGRY, 3000, "Grr!");
    else setMood(asleep ? SLEEPY : HAPPY, 0);
  }
  lifeTick();
  sfxPump();
  radioTick();
  if (pendingBeep) { pendingBeep = false; if (!radioActive()) beep(1000, 150); }
  for (int i = 0; i < 4; i++) if (rems[i].on && (int32_t)(millis() - rems[i].at) >= 0) { rems[i].on = false; String m = rems[i].msg; fireReminder(m); }
  if (wpOn && wpIv && wpCountVal() > 1 && millis() > wpNextAt) wpNext();
  if (scr == GAMES && mpuOk) {                  // tilt menu
    static uint32_t tiltAt = 0;
    float tilt = tiltRight();
    if (fabsf(tilt) > 0.35f && millis() - tiltAt > 500) { gameSel = (gameSel + (tilt > 0 ? 1 : 2)) % 3; tiltAt = millis(); wake(); }
  }
  if (pomoEnd && scr == POMO) lastActive = millis();
  if (swRun && scr == STOPW) lastActive = millis();
  if (pomoEnd && millis() >= pomoEnd) {
    RadioPause pause;
    sfxStop(); pomoEnd = 0; pomoLeft = pomoTotal = 25 * 60000UL; pomoName = "POMODORO"; wake(); scr = FACE; setMood(EXCITED, 8000, "Time is up!");
    for (int i = 0; i < 3; i++) beep(1200, 200), beep(800, 200);
  }
  static int rang = -1; struct tm tm;
  if (alarmAt.length() == 5 && getLocalTime(&tm, 0)) {
    char b[6]; strftime(b, sizeof(b), "%H:%M", &tm);
    if (alarmAt == b && rang != tm.tm_min) {
      rang = tm.tm_min; RadioPause pause; sfxStop(); wake(); scr = FACE; setMood(EXCITED, 30000, "ALARM!");
      for (int i = 0; i < 20 && !touched(); i++) { draw(); beep(1500, 250); delay(250); }
    }
  }
  if ((scr == FACE || scr == WEATHER || scr == CLOCK) && !airborne && WiFi.status() == WL_CONNECTED && !radioActive() &&      // not enough memory for two connections
      (!weatherAt || millis() - weatherAt > 900000UL) && !touched()) fetchWeather();
  if (sleepMin > 0 && !oledOff && !airborne && millis() - lastActive > sleepMin * 60000UL) { u8g2.setPowerSave(1); oledOff = true; }

  static uint32_t frame = 0;
  if (millis() - frame > 50) { frame = millis(); draw(); }
}
