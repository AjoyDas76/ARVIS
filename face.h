#pragma once
// ARVIS faces: 38 expressions drawn procedurally for a 128x64 1-bit OLED
#include <math.h>
enum Mood { HAPPY, EXCITED, LOVE, THINKING, SAD, ANGRY, SCARED, RELAXED, DIZZY, SLEEPY, LISTENING, SPEAKING,
  WAKE, WINK, LAUGH, STAR, CURIOUS, COOL, SHY, SURPRISED, CRY, SNEAKY, CONFUSED, YAWN, FLY, PETTED, SQUISH, SNEEZE, PEEK,
  EAT, DANCE, PARTY, BOBA, RAIN, LOVE_LETTER, WORKOUT, GAMER, PHYSICS, MOOD_COUNT };
const char* const MOOD_NAMES[] = {"Happy","Excited","Love","Thinking","Sad","Angry","Scared","Relaxed","Dizzy","Sleepy","Listening","Speaking",
  "Wake Up","Wink & Kiss","Laughing","Star Sparkle","Curious","Cool","Shy","Surprised","Boo-hoo","Sneaky","Confused","Yawn","Fly Watching",
  "Petting Hand","Squish","Sneeze","Edge Peek","Yummy Cookie","Dancing","Party","Boba Sip","Rain","Love Letter","Workout","Pro Gamer","Physics Eyes"};
const char* const MOOD_IDS[] = {"happy","excited","love","thinking","sad","angry","scared","relaxed","dizzy","sleepy","listening","speaking",
  "wake","wink","laugh","star","curious","cool","shy","surprised","cry","sneaky","confused","yawn","fly","petted","squish","sneeze","peek",
  "eat","dance","party","boba","rain","love_letter","workout","gamer","physics"};
static float animSpeed = 1.0f;
static float spkLevel = 0; static uint32_t spkAt = 0;   // loudness of the sound being played (set in audioPlay) -> mouth size
static int64_t faceTimeOverride = -1;   // >= 0: draw the face at this fixed time (used for the web page thumbnails)

template <class D> struct Face {
  D& d; float t;
  Face(D& dd, float tt) : d(dd), t(tt) {}
  static constexpr float PI_ = 3.14159265f;
  void box(int x, int y, int w, int h, int r = 0) {
    if (w <= 0 || h <= 0) return;
    int m = (w < h ? w : h) / 2; if (r > m) r = m;
    if (r <= 0) d.drawBox(x, y, w, h); else d.drawRBox(x, y, w, h, r);
  }
  void disc(int x, int y, int r, uint8_t opt = U8G2_DRAW_ALL) { if (r > 0) d.drawDisc(x, y, r, opt); }
  void ring(int x, int y, int r) { if (r > 0) d.drawCircle(x, y, r); }
  void ln(int x0, int y0, int x1, int y1, int w = 1) {
    d.drawLine(x0, y0, x1, y1);
    if (w >= 2) d.drawLine(x0, y0 + 1, x1, y1 + 1);
    if (w >= 3) { d.drawLine(x0 + 1, y0, x1 + 1, y1); d.drawLine(x0, y0 - 1, x1, y1 - 1); }
  }
  void arch(int cx, int cy, int r, bool up, int w) {          // up = cap shape, !up = smile shape
    int px = 0, py = 0;
    for (int i = 0; i <= 12; i++) {
      float a = (up ? PI_ : 0) + i * PI_ / 12;
      int x = cx + (int)lroundf(cosf(a) * r), y = cy + (int)lroundf(sinf(a) * r);
      if (i) ln(px, py, x, y, w);
      px = x; py = y;
    }
  }
  void heart(int x, int y, int r) {
    disc(x - r, y, r); disc(x + r, y, r);
    d.drawTriangle(x - 2 * r + 1, y + (int)(r * 0.35f), x + 2 * r - 1, y + (int)(r * 0.35f), x, y + (int)(2.6f * r));
  }
  void star(int x, int y, int R, float a) {
    int px[9], py[9];
    for (int i = 0; i < 8; i++) { float q = a + i * PI_ / 4, r = (i & 1) ? R * 0.38f : R; px[i] = x + (int)(cosf(q) * r); py[i] = y + (int)(sinf(q) * r); }
    px[8] = px[0]; py[8] = py[0];
    for (int i = 0; i < 8; i++) d.drawTriangle(x, y, px[i], py[i], px[i + 1], py[i + 1]);
  }
  void blush(int x, int y) {
    for (int dy = -3; dy <= 3; dy++) for (int dx = -7; dx <= 7; dx++)
      if ((dx * dx) / 49.0f + (dy * dy) / 9.0f <= 1.0f && ((dx + dy) & 1) == 0) d.drawPixel(x + dx, y + dy);
  }
  void drop(int x, int y) { disc(x, y, 2); d.drawTriangle(x - 2, y, x + 2, y, x, y - 4); }
  void mw(int x, int y) { ln(x - 4, y, x - 2, y + 2); ln(x - 2, y + 2, x, y); ln(x, y, x + 2, y + 2); ln(x + 2, y + 2, x + 4, y); }
  void txt(const char* s, int x, int y, bool big = false) {
    d.setFont(big ? u8g2_font_9x15B_tf : u8g2_font_6x10_tf);
    d.drawStr(x - d.getStrWidth(s) / 2, y, s);
  }
  void hole(int x, int y, int r) { d.setDrawColor(0); disc(x, y, r); d.setDrawColor(1); }
  float bk() { float p = fmodf(t, 3800.0f); return p < 170 ? 1 - 0.9f * sinf(p / 170 * PI_) : 1; }
  void eyes(int w = 24, int h = 26, int dx = 0, int dy = 0) {
    int hh = (int)(h * bk()); if (hh < 2) hh = 2;
    for (int x : {38, 90}) {
      int e = x + dx; box(e - w / 2, 26 + dy - hh / 2, w, hh, 9);
      if (hh > 10) hole(e + 3, 22 + dy, 3);
    }
  }
  void smile(int x, int y, int r) { disc(x, y, r, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT); }
  void lid(int x, int i, int y0, int y1) {
    d.setDrawColor(0);
    if (!i) d.drawTriangle(x - 14, y0, x + 14, y0, x + 14, y1); else d.drawTriangle(x + 14, y0, x - 14, y0, x - 14, y1);
    d.setDrawColor(1);
  }

  void draw(Mood m) {
    d.setDrawColor(1);
    switch (m) {
      case WAKE: eyes(24, 16 + (int)(8 * sinf(t / 300)), 0, 0); mw(64, 48); break;
      case HAPPY: { int y = -(int)(fabsf(sinf(t / 170)) * 5);
        arch(38, 30 + y, 10, true, 3); arch(90, 30 + y, 10, true, 3);
        blush(32, 40 + y); blush(96, 40 + y); smile(64, 43 + y, 4); } break;
      case EXCITED: { int y = -(int)(fabsf(sinf(t / 110)) * 7);
        arch(38, 30 + y, 12, true, 3); arch(90, 30 + y, 12, true, 3);
        smile(64, 40 + y, 7); star(12, 12, 4 + (int)(2 * sinf(t / 130)), t / 250); star(116, 14, 4 + (int)(2 * cosf(t / 130)), -t / 250); } break;
      case LOVE: { int r = 6 + (int)(powf(fmaxf(0, sinf(t / 110)), 3) * 2);
        heart(38, 16, r); heart(90, 16, r); blush(30, 46); blush(98, 46); mw(64, 50); } break;
      case WINK: { box(26, 13, 24, 26, 9); hole(41, 22, 3); arch(90, 31, 10, true, 3);
        blush(32, 46); blush(96, 46); ring(64, 50, 3);
        float p = fmodf(t, 2400) / 2400; heart(68 + (int)(p * 50), 48 - (int)(p * p * 34), 1 + (int)(p * 2)); } break;
      case LAUGH: { int y = (int)(sinf(t / 38) * 1.4f);
        arch(38, 28 + y, 10, true, 3); arch(90, 28 + y, 10, true, 3);
        smile(64, 36 + y, 10); d.setDrawColor(0); disc(64, 41 + y, 4, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT); d.setDrawColor(1);
        for (int s = 0; s < 2; s++) { float p = fmodf(t / 500 + s * .5f, 1); drop(s ? 106 + (int)(p * 8) : 22 - (int)(p * 8), 28 + (int)(p * 14)); } } break;
      case STAR: for (int i = 0; i < 2; i++) { int x = i ? 90 : 38; disc(x, 26, 14);
          d.setDrawColor(0); star(x, 26, (int)(11 * (1 + .1f * sinf(t / 140))), (i ? -1 : 1) * t / 500); d.setDrawColor(1); }
        smile(64, 47, 5); star(10, 10, 3 + (int)(2 * sinf(t / 130)), t / 250); star(118, 56, 3 + (int)(2 * cosf(t / 130)), -t / 250); break;
      case CURIOUS: eyes(24, 26, (int)(sinf(t / 700) * 9), (int)(cosf(t / 900) * 3)); mw(64, 48); txt("?", 114, 14, true); break;
      case COOL: for (int x : {38, 90}) { box(x - 16, 20, 32, 16, 5); d.setDrawColor(0); ln(x - 9, 33, x - 1, 23); ln(x - 4, 33, x + 4, 23); d.setDrawColor(1); }
        box(54, 23, 20, 3, 1); ln(6, 24, 22, 24, 2); ln(106, 24, 122, 24, 2);
        ln(52, 46, 62, 50); ln(62, 50, 70, 50); ln(70, 50, 76, 45); break;
      case SHY: eyes(20, 22, -6 + (int)(sinf(t / 220) * 1.5f), 3); blush(32, 44); blush(96, 44); mw(64, 50); break;
      case SURPRISED: { float k = fminf(1, fmodf(t, 3000) / 260);
        for (int x : {38, 90}) { box(x - 12 - (int)(4 * k), 12 - (int)(2 * k), 24 + (int)(8 * k), 30 + (int)(8 * k), 11); hole(x, 29 + (int)k, 3); }
        box(62, 1, 4, 7, 2); disc(64, 12, 2); ring(64, 54, 3 + (int)sinf(t / 120)); } break;
      case SCARED: { int s = (int)(sinf(t / 25) * 2);
        for (int x : {38, 90}) { box(x - 10 + s, 16, 20, 24, 6); hole(x + s, 30, 3); }
        mw(64 + s, 48); ln(60 + s, 52, 68 + s, 52); drop(18 + s, 26); drop(110 + s, 26); } break;
      case ANGRY: { int s = (int)(sinf(t / 22) * 1.2f);
        for (int i = 0; i < 2; i++) { int x = (i ? 90 : 38) + s; box(x - 13, 17, 26, 22, 6); hole(x, 33, 3); lid(x, i, 15, 29); }
        arch(64 + s, 57, 5, true, 2);
        for (int i = 0; i < 2; i++) { float p = fmodf(t / 900 + i * .5f, 1); ring(10 + (int)(sinf(p * 7) * 3), 26 - (int)(p * 20), 2 + (int)(p * 3)); } } break;
      case SAD: for (int i = 0; i < 2; i++) { int x = i ? 90 : 38; box(x - 12, 18, 24, 22, 8);
          d.setDrawColor(0); if (!i) d.drawTriangle(x - 13, 16, x + 13, 16, x - 13, 30); else d.drawTriangle(x + 13, 16, x - 13, 16, x + 13, 30); d.setDrawColor(1); }
        arch(64, 54, 5, true, 2); { float p = fmodf(t / 1400, 1); drop(48, 40 + (int)(p * 20)); } break;
      case CRY: { int j = (int)(sinf(t / 45) * 1.1f);
        for (int i = 0; i < 2; i++) { int x = (i ? 90 : 38) + j, px = x + (i ? -2 : 2); disc(x, 26, 12); hole(px, 25, 6); disc(px - 2, 23, 2);
          for (int k = 0; k < 3; k++) { int y = 36 + (int)(fmodf(t / 700 + k * .33f + i * .17f, 1) * 26); if (y < 60) drop(x + (k - 1) * 5, y); } }
        ln(26, 10, 46, 5, 2); ln(82, 5, 102, 10, 2); arch(64, 56, 5 + (int)sinf(t / 110), true, 2); } break;
      case DIZZY: { int o = (int)(sinf(t / 260) * 3);
        for (int i = 0; i < 2; i++) { int x = (i ? 90 : 38) + o; ring(x, 28, 14);
          float ph = (i ? -1 : 1) * t / 180; int px = 0, py = 0;
          for (float a = .3f; a < 18.8f; a += .5f) { float r = 12 * a / 18.85f; int X = x + (int)(cosf(a + ph) * r), Y = 28 + (int)(sinf(a + ph) * r); if (a > .35f) d.drawLine(px, py, X, Y); px = X; py = Y; } }
        for (int i = 0; i < 20; i += 2) d.drawPixel(54 + o + i, 50 + (int)(sinf(i * .7f + t / 80) * 2.5f));
        for (int i = 0; i < 3; i++) { float a = t / 300 + i * 2.09f; star(64 + o + (int)(cosf(a) * 30), 6 + (int)(sinf(a) * 3), 3, a * 2); } } break;
      case SLEEPY: { int h = 7 + (int)(4 * sinf(t / 900));
        for (int x : {38, 90}) box(x - 12, 38 - h, 24, h, 5);
        for (int i = 0; i < 2; i++) { float p = fmodf(t / 2200 + i * .5f, 1); if (p < .85f) txt(i ? "Z" : "z", 98 + (int)(p * 16), 26 - (int)(p * 20), false); }
        ring(64, 48, 2 + (int)(3 * (.5f + .5f * sinf(t / 450)))); } break;
      case RELAXED: arch(38, 28, 10, false, 3); arch(90, 28, 10, false, 3); blush(32, 44); blush(96, 44); smile(64, 44, 4); break;
      case SNEAKY: eyes(24, 26, 12, 2); mw(64, 50); ln(26, 14, 48, 18, 2); ln(80, 18, 102, 14, 2); break;
      case THINKING: eyes(24, 22, 5, -5); disc(111, 17, 2); disc(116, 12, 3); disc(122, 5, 4); break;
      case CONFUSED: box(26, 14, 24, 24, 6); hole(41, 24, 3); arch(90, 28, 10, true, 3); txt("??", 112, 16, true); break;
      case YAWN: { float k = .5f + .5f * sinf(t / 500); eyes(22, 10, 0, 0); disc(64, 46, 4 + (int)(5 * k)); txt("Zzz", 108, 18); } break;
      case FLY: { float fx = 64 + sinf(t / 200) * 40, fy = 20 + cosf(t / 300) * 12;
        disc((int)fx, (int)fy, 1); d.drawPixel((int)fx - 2, (int)fy - 2); d.drawPixel((int)fx + 2, (int)fy - 2);
        eyes(24, 26, (int)((fx - 64) / 5), (int)((fy - 26) / 3)); } break;
      case PETTED: { eyes(24, 14, 0, 4); blush(32, 46); blush(96, 46); smile(64, 46, 4);
        int hx = 64 + (int)(sinf(t / 160) * 16); box(hx - 14, 2, 28, 9, 4); ln(hx - 10, 11, hx - 10, 14); ln(hx, 11, hx, 14); ln(hx + 10, 11, hx + 10, 14);
        float p = fmodf(t / 1100, 1); heart(100, 46 - (int)(p * 30), 2); } break;
      case SQUISH: { float s = fabsf(sinf(t / 260)) * 8;
        for (int x : {38, 90}) box(x - 13 + (int)(s * .9f), 18 - (int)(s * .4f), 26 - (int)(s * 1.8f), 28 + (int)(s * .8f), 6);
        ln(2, 10, 14, 22, 2); ln(126, 10, 114, 22, 2); } break;
      case SNEEZE: { float p = fmodf(t, 3400);
        if (p < 2400) { eyes(24, 26, 0, 0); ln(60, 44, 68, 44); if (((int)(p / 120)) & 1) d.drawPixel(64, 41); }
        else { arch(38, 30, 10, true, 3); arch(90, 30, 10, true, 3); disc(64, 44, 5); txt("ACHOO!", 64, 62);
          for (int i = 0; i < 5; i++) drop(64 + (i - 2) * 12, 48 + (int)((p - 2400) / 12) % 10); } } break;
      case PEEK: { float s = .5f - .5f * cosf(2 * PI_ * fmodf(t, 5000) / 5000);
        eyes(24, 26, -60 + (int)(60 * s), 4); if (s > .7f) txt("PEEK", 64, 58); } break;
      case EAT: { eyes(22, 16, 0, -6); float p = fmodf(t, 4800) / 4800;
        disc(64, 46, 12); hole(62, 44, 2); hole(67, 49, 2); hole(60, 51, 1);
        d.setDrawColor(0); for (int k = 0; k < 5; k++) if (p > .15f + k * .15f) disc(64 + (int)(cosf(k * 1.3f) * 12), 46 + (int)(sinf(k * 1.3f) * 12), 5); d.setDrawColor(1);
        if (p > .15f) for (int k = 0; k < 3; k++) d.drawPixel(52 + k * 12, 58 + (int)(fmodf(t / 90 + k * 3, 5))); } break;
      case DANCE: { int y = (int)(sinf(t / 100) * 4), sx = (int)(sinf(t / 200) * 6);
        arch(38 + sx, 30 + y, 10, true, 3); arch(90 + sx, 30 - y, 10, true, 3); smile(64 + sx, 46, 6);
        txt("~", 18, 18 + y); txt("~", 110, 18 - y); } break;
      case PARTY: { eyes(24, 22, 0, 0); smile(64, 46, 6);
        star(18, 14, 5, t / 100); star(110, 14, 5, -t / 100);
        for (int i = 0; i < 12; i++) { int x = (i * 37 + 11) % 124, y = (int)fmodf(t / 22 + i * 19, 64); d.drawBox(x, y, 2, 2); } } break;
      case BOBA: { eyes(22, 18, -10, -6); box(92, 28, 22, 30, 3); d.setDrawColor(0); box(94, 31 + (int)(8 * (.5f + .5f * sinf(t / 900))), 18, 25, 2); d.setDrawColor(1);
        ln(103, 10, 99, 40, 2); for (int i = 0; i < 4; i++) disc(98 + (i % 2) * 9, 54 - (i / 2) * 5, 2); } break;
      case RAIN: { eyes(24, 16, 0, 12); arch(64, 20, 18, true, 3); ln(64, 20, 64, 44, 2); arch(60, 44, 3, false, 1);
        for (int i = 0; i < 9; i++) { int x = 6 + i * 14, y = (int)fmodf(t / 12 + i * 23, 64); if (x > 40 && x < 90 && y < 22) continue; ln(x, y, x - 1, y + 4); } } break;
      case LOVE_LETTER: { eyes(24, 18, 0, -8); box(50, 40, 28, 20, 3); d.setDrawColor(0);
        ln(50, 40, 64, 52); ln(78, 40, 64, 52); disc(60, 55, 1); d.setDrawColor(1);
        float p = fmodf(t / 1400, 1); heart(64 + (int)(sinf(p * 6) * 6), 38 - (int)(p * 22), 2 + (int)(p * 2)); } break;
      case WORKOUT: { int y = 14 - (int)(sinf(t / 280) * 7); eyes(22, 18, 0, 8);
        ln(30, y, 98, y, 3); disc(26, y, 6); disc(102, y, 6); disc(18, y, 3); disc(110, y, 3);
        if (sinf(t / 280) > .6f) drop(118, 30); } break;
      case GAMER: { float bx = 64 + sinf(t / 500) * 46, by = 30 + sinf(t / 330) * 20;
        box(4, (int)by - 8, 3, 16, 1); box(121, (int)by - 8, 3, 16, 1); disc((int)bx, (int)by, 3);
        for (int y = 0; y < 64; y += 6) d.drawPixel(64, y); txt("PLAY", 64, 62); } break;
      case PHYSICS: { float ex = sinf(t / 400) * 10, ey = cosf(t / 300) * 5; eyes(24, 26, (int)ex, (int)ey); mw(64, 50);
        disc(64 + (int)(sinf(t / 260) * 50), 56 - (int)(fabsf(sinf(t / 300)) * 10), 2); } break;
      case LISTENING: { int h = 32 + (int)(fmodf(t / 150, 3)); eyes(24, h, 0, 0);
        for (int i = 0; i < 3; i++) { int bh = 3 + (int)(fabsf(sinf(t / 130 + i * 1.7f)) * 10); box(4 + i * 5, 32 - bh / 2, 3, bh, 1); box(121 - i * 5, 32 - bh / 2, 3, bh, 1); } } break;
      case SPEAKING: { eyes(24, 24, 0, -6);
        if (faceTimeOverride < 0 && millis() - spkAt < 300) { int mh = 3 + (int)(spkLevel * 17), mw = 16 + (int)(spkLevel * 14); box(64 - mw / 2, 42 - mh / 2, mw, mh, 2); }   // follows the voice
        else { int mh = 3 + ((int)(t / 90) % 4) * 3; box(52, 42 - mh / 2, 24, mh, 1); } } break;
      default: eyes(); break;
    }
  }
};

template <class D> void drawFace(D& d, Mood m, const char* caption) {
  Face<D> f(d, faceTimeOverride >= 0 ? (float)faceTimeOverride : (float)millis() * animSpeed);
  f.draw(m);
  if (caption && *caption) {
    d.setDrawColor(1); d.setFont(u8g2_font_6x10_tf);
    int cw = d.getStrWidth(caption);
    int x = cw <= 128 ? (128 - cw) / 2 : 128 - (int)((millis() / 30) % (cw + 128));
    d.drawStr(x, 63, caption);
  }
}
