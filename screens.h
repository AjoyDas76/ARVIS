#pragma once
// Clock and weather screens (pure drawing code, shared by the firmware and the host preview)
#include <math.h>
#include <string.h>
#include <stdio.h>

struct WxInfo {
  bool ok = false, day = true;
  float t = NAN, feels = NAN, wind = NAN, aqi = NAN;
  int hum = -1, code = 0;
  float hi[4] = {0, 0, 0, 0}, lo[4] = {0, 0, 0, 0};
  int dcode[4] = {0, 0, 0, 0}, rain[4] = {0, 0, 0, 0};
  char dow[4][4] = {{0}, {0}, {0}, {0}};
  char city[26] = {0};
};
struct ClockInfo {
  bool synced = false, pm = false, h24 = false, alarm = false;
  int h = 0, m = 0, s = 0, bat = -1, wifi = 0;
  float secf = 0;
  char date[20] = {0}, alarmAt[6] = {0}, extra[20] = {0};
};

inline const char* wxText(int c) {
  switch (c) {
    case 0: return "Clear sky"; case 1: return "Mostly clear"; case 2: return "Partly cloudy"; case 3: return "Overcast";
    case 45: case 48: return "Foggy";
    case 51: case 53: case 55: return "Drizzle"; case 56: case 57: return "Icy drizzle";
    case 61: return "Light rain"; case 63: return "Rain"; case 65: return "Heavy rain"; case 66: case 67: return "Freezing rain";
    case 71: return "Light snow"; case 73: return "Snow"; case 75: return "Heavy snow"; case 77: return "Snow grains";
    case 80: return "Showers"; case 81: return "Rain showers"; case 82: return "Heavy showers"; case 85: case 86: return "Snow showers";
    case 95: return "Thunderstorm"; case 96: case 99: return "Hail storm";
    default: return "Unknown";
  }
}
inline const char* wxShort(int c) {
  switch (c) {
    case 0: case 1: return "Clear"; case 2: return "P.Cloudy"; case 3: return "Overcast"; case 45: case 48: return "Fog";
    case 51: case 53: case 55: case 56: case 57: return "Drizzle"; case 61: case 63: case 65: case 66: case 67: return "Rain";
    case 71: case 73: case 75: case 77: case 85: case 86: return "Snow"; case 80: case 81: case 82: return "Showers";
    case 95: case 96: case 99: return "Storm"; default: return "";
  }
}
inline const char* aqiText(float a) {
  if (isnan(a)) return "-"; if (a <= 50) return "Good"; if (a <= 100) return "Fair"; if (a <= 150) return "Poor";
  if (a <= 200) return "Bad"; if (a <= 300) return "V.Bad"; return "Haz.";
}
enum WxKind { WK_SUN, WK_MOON, WK_PARTLY, WK_PARTLY_N, WK_CLOUD, WK_FOG, WK_RAIN, WK_SNOW, WK_STORM };
inline WxKind wxKind(int c, bool day) {
  if (c == 0 || c == 1) return day ? WK_SUN : WK_MOON;
  if (c == 2) return day ? WK_PARTLY : WK_PARTLY_N;
  if (c == 3) return WK_CLOUD;
  if (c == 45 || c == 48) return WK_FOG;
  if ((c >= 51 && c <= 67) || (c >= 80 && c <= 82)) return WK_RAIN;
  if ((c >= 71 && c <= 77) || c == 85 || c == 86) return WK_SNOW;
  if (c >= 95) return WK_STORM;
  return WK_CLOUD;
}

template <class D> struct Scr {
  D& d; uint32_t ms;
  Scr(D& dd, uint32_t m) : d(dd), ms(m) {}
  void box(int x, int y, int w, int h, int r) { if (w > 0 && h > 0) d.drawRBox(x, y, w, h, r); }
  void ctext(const char* s, int cx, int y) { d.drawStr(cx - d.getStrWidth(s) / 2, y, s); }
  void cloud(int cx, int cy, int w, int g, int col) {              // g > 0 grows the shape (used as a black halo)
    d.setDrawColor(col);
    int bw = (int)(w * .8f) + 2 * g, bh = (int)(w * .24f) + 2 * g;
    box(cx - (int)(w * .4f) - g, cy - g, bw, bh, bh / 2);
    d.drawDisc(cx - (int)(w * .2f), cy, (int)(w * .17f) + g);
    d.drawDisc(cx + (int)(w * .02f), cy - (int)(w * .1f), (int)(w * .23f) + g);
    d.drawDisc(cx + (int)(w * .26f), cy + (int)(w * .03f), (int)(w * .14f) + g);
    d.setDrawColor(1);
  }
  void sun(int cx, int cy, int r) {
    d.drawDisc(cx, cy, r);
    float rot = ms / 2500.0f; int in = r + 2, out = r + 2 + (r > 6 ? 4 : 2);
    for (int i = 0; i < 8; i++) { float a = rot + i * 0.7853982f; d.drawLine(cx + (int)lroundf(cosf(a) * in), cy + (int)lroundf(sinf(a) * in), cx + (int)lroundf(cosf(a) * out), cy + (int)lroundf(sinf(a) * out)); }
  }
  void moon(int cx, int cy, int r) {
    d.drawDisc(cx, cy, r); d.setDrawColor(0); d.drawDisc(cx + r * 6 / 10, cy - r * 3 / 10, r * 8 / 10); d.setDrawColor(1);
  }
  void icon(int cx, int cy, int s, WxKind k) {                      // s = bounding box
    int h = s / 2;
    switch (k) {
      case WK_SUN: sun(cx, cy, s * 3 / 10); break;
      case WK_MOON: moon(cx - 1, cy, s * 3 / 8); d.drawPixel(cx + h - 2, cy - h + 3); d.drawPixel(cx + h - 5, cy - h + 1); break;
      case WK_PARTLY: sun(cx + s / 5, cy - s / 5, s / 5 + 1); cloud(cx - s / 12, cy + s / 8, s * 8 / 10, 2, 0); cloud(cx - s / 12, cy + s / 8, s * 8 / 10, 0, 1); break;
      case WK_PARTLY_N: moon(cx + s / 5, cy - s / 5, s / 5 + 1); cloud(cx - s / 12, cy + s / 8, s * 8 / 10, 2, 0); cloud(cx - s / 12, cy + s / 8, s * 8 / 10, 0, 1); break;
      case WK_CLOUD: cloud(cx, cy, s * 9 / 10, 0, 1); break;
      case WK_FOG: {
        cloud(cx, cy - s / 5, s * 7 / 10, 0, 1);
        for (int i = 0; i < 3; i++) { int off = (int)(sinf(ms / 700.0f + i * 1.7f) * 2); d.drawHLine(cx - h + 2 + off + (i & 1) * 3, cy + s / 8 + i * 4, s - 8); }
      } break;
      case WK_RAIN: {
        cloud(cx, cy - s / 5, s * 8 / 10, 0, 1);
        for (int i = 0; i < 3; i++) { int ph = (ms / 110 + i * 3) % 8; int x = cx - s / 5 + i * (s / 5), y = cy + s / 12 + ph; if (ph < 7) d.drawLine(x, y, x - 1, y + 2); }
      } break;
      case WK_SNOW: {
        cloud(cx, cy - s / 5, s * 8 / 10, 0, 1);
        for (int i = 0; i < 3; i++) { int ph = (ms / 230 + i * 3) % 8; int x = cx - s / 5 + i * (s / 5) + (int)(sinf(ms / 400.0f + i) * 1.5f); if (ph < 7) d.drawBox(x, cy + s / 12 + ph, 2, 2); }
      } break;
      case WK_STORM: {
        cloud(cx, cy - s / 5, s * 8 / 10, 0, 1);
        if ((ms / 450) % 3 != 2) { int bx = cx, by = cy + s / 12; d.setDrawColor(1); d.drawTriangle(bx + 2, by, bx - 3, by + 5, bx + 1, by + 5); d.drawTriangle(bx + 1, by + 4, bx - 2, by + 10, bx + 3, by + 3); }
      } break;
    }
  }
  void wifi(int x, int y, int bars) {                                // x,y = bottom left
    for (int i = 0; i < 4; i++) { int hh = 2 + i * 2; if (i < bars) d.drawBox(x + i * 3, y - hh, 2, hh); else d.drawPixel(x + i * 3, y - 1); }
  }
  void battery(int x, int y, int pct) {                              // x,y = top left, 14x7
    d.drawFrame(x, y, 12, 7); d.drawBox(x + 12, y + 2, 2, 3);
    if (pct >= 0) { int w = (pct * 8 + 50) / 100; d.drawBox(x + 2, y + 2, w, 3); }
  }
  void tempStr(float t, char* b, size_t n) { if (isnan(t)) snprintf(b, n, "--"); else snprintf(b, n, "%d", (int)lroundf(t)); }
  void degree(int x, int y) { d.drawCircle(x, y, 1); }
};

template <class D> void drawClock(D& d, const ClockInfo& c, const WxInfo& w, uint32_t ms) {
  Scr<D> s(d, ms); char b[24];
  d.setDrawColor(1); d.setFont(u8g2_font_5x7_tf);
  if (c.synced) d.drawStr(1, 7, c.date); else d.drawStr(1, 7, "SYNCING...");
  s.wifi(96, 8, c.wifi); s.battery(112, 1, c.bat);
  d.drawHLine(0, 10, 128);
  if (c.synced) {
    int hh = c.h24 ? c.h : (c.h % 12 == 0 ? 12 : c.h % 12);
    snprintf(b, sizeof(b), c.h24 ? "%02d" : "%d", hh);
    char mm[4]; snprintf(mm, sizeof(mm), "%02d", c.m);
    d.setFont(u8g2_font_logisoso28_tn);
    int hw = d.getStrWidth(b), mw = d.getStrWidth(mm), colw = 7;
    d.setFont(u8g2_font_6x10_tf);
    int sideW = 13, total = hw + colw + mw + 3 + sideW, x0 = (128 - total) / 2;
    d.setFont(u8g2_font_logisoso28_tn);
    d.drawStr(x0, 44, b); d.drawStr(x0 + hw + colw, 44, mm);
    bool on = true;                                                      // colon pulses by size
    int cx = x0 + hw + colw / 2 + 1, pulse = (c.secf - (int)c.secf) < 0.5f ? 2 : 1;
    if (on) { int q = pulse + 2; d.drawBox(cx - q / 2, 24, q, q); d.drawBox(cx - q / 2, 35, q, q); }    // 3x3 dots, 2x2 on the off beat
    int sx = x0 + hw + colw + mw + 3;
    d.setFont(u8g2_font_6x10_tf);
    if (!c.h24) d.drawStr(sx, 27, c.pm ? "PM" : "AM");
    snprintf(b, sizeof(b), "%02d", c.s); d.setFont(u8g2_font_5x7_tf); d.drawStr(sx + 1, c.h24 ? 27 : 40, b);
    d.drawFrame(1, 49, 126, 4); d.drawBox(3, 50, (int)(c.secf / 60.0f * 122), 2);
  } else { d.setFont(u8g2_font_6x10_tf); s.ctext("Waiting for Wi-Fi", 64, 34); }
  // bottom row: weather on the left, timer / alarm on the right
  d.setFont(u8g2_font_5x7_tf);
  if (w.ok) {
    s.tempStr(w.t, b, sizeof(b)); int bw = d.getStrWidth(b);
    d.drawStr(1, 63, b); s.degree(1 + bw + 2, 57); d.drawStr(1 + bw + 6, 63, "C");
    char cd[16]; snprintf(cd, sizeof(cd), "%s", wxShort(w.code));
    int room = (c.extra[0] || c.alarm ? 56 : 100) - (bw + 14);
    while (cd[0] && d.getStrWidth(cd) > room) cd[strlen(cd) - 1] = 0;
    d.drawStr(1 + bw + 13, 63, cd);
  }
  const char* r = c.extra[0] ? c.extra : nullptr; int kind = 0;           // 0 bell (alarm), 1 timer, 2 stopwatch
  if (r) { if (!strncmp(r, "TMR ", 4)) { kind = 1; r += 4; } else if (!strncmp(r, "SW ", 3)) { kind = 2; r += 3; } }
  else if (c.alarm) r = c.alarmAt;
  if (r) {
    int tx = 127 - d.getStrWidth(r), ix = tx - 9;
    d.drawStr(tx, 63, r);
    if (kind == 0) { d.drawBox(ix + 2, 57, 4, 4); d.drawHLine(ix + 1, 61, 6); d.drawPixel(ix + 3, 62); d.drawPixel(ix + 4, 62); d.drawPixel(ix + 3, 56); }
    else { d.drawCircle(ix + 3, 60, 3); d.drawPixel(ix + 3, 55); d.drawVLine(ix + 3, 58, 3); if (kind == 1) d.drawHLine(ix + 3, 60, 2); else d.drawPixel(ix + 5, 58); }
  }
}

template <class D> void drawWeather(D& d, const WxInfo& w, int page, uint32_t ms) {
  Scr<D> s(d, ms); char b[32];
  d.setDrawColor(1); d.setFont(u8g2_font_5x7_tf);
  if (!w.ok) { d.setFont(u8g2_font_6x10_tf); s.ctext(w.city[0] ? w.city : "Weather", 64, 22); s.ctext("Fetching weather...", 64, 40); return; }
  // page dots
  for (int i = 0; i < 2; i++) { if (i == page) d.drawDisc(118 + i * 6, 4, 2); else d.drawCircle(118 + i * 6, 4, 2); }
  if (page == 0) {
    char cn[20]; snprintf(cn, sizeof(cn), "%s", w.city[0] ? w.city : "Weather"); d.drawStr(1, 7, cn);
    s.icon(18, 28, 30, wxKind(w.code, w.day));
    s.tempStr(w.t, b, sizeof(b));
    d.setFont(u8g2_font_logisoso24_tn); int tw = d.getStrWidth(b); d.drawStr(40, 37, b);
    s.degree(40 + tw + 4, 17); d.setFont(u8g2_font_6x10_tf); d.drawStr(40 + tw + 9, 24, "C");
    d.setFont(u8g2_font_6x10_tf); d.drawStr(40, 47, wxText(w.code));
    d.setFont(u8g2_font_5x7_tf);
    char f[8], hm[8], wd[10];
    s.tempStr(w.feels, f, sizeof(f)); snprintf(hm, sizeof(hm), w.hum >= 0 ? "%d%%" : "--", w.hum);
    snprintf(wd, sizeof(wd), isnan(w.wind) ? "--" : "%d", (int)lroundf(w.wind));
    snprintf(b, sizeof(b), "Feels %s", f); d.drawStr(1, 56, b); int fw = d.getStrWidth(b);
    int dx = fw + 9;                                                  // humidity: droplet + value
    d.drawPixel(dx + 2, 49); d.drawTriangle(dx + 2, 49, dx, 53, dx + 4, 53); d.drawDisc(dx + 2, 54, 2);
    d.drawStr(dx + 8, 56, hm); int hw = d.getStrWidth(hm);
    int wx2 = dx + 8 + hw + 7;                                        // wind: three streaks + km/h
    d.drawHLine(wx2, 50, 5); d.drawHLine(wx2 + 1, 52, 6); d.drawHLine(wx2, 54, 4);
    snprintf(b, sizeof(b), isnan(w.wind) ? "--" : "%dkm/h", (int)lroundf(w.wind)); d.drawStr(wx2 + 9, 56, b);
    char h[8], l[8]; s.tempStr(w.hi[0], h, sizeof(h)); s.tempStr(w.lo[0], l, sizeof(l));
    if (isnan(w.aqi)) snprintf(b, sizeof(b), "H%s L%s", h, l); else snprintf(b, sizeof(b), "H%s L%s  AQI %d %s", h, l, (int)w.aqi, aqiText(w.aqi));
    d.drawStr(1, 63, b);
  } else {
    d.drawStr(1, 7, "NEXT 3 DAYS");
    for (int i = 1; i <= 3; i++) {
      int cx = 21 + (i - 1) * 43;
      if (i > 1) for (int y = 12; y < 62; y += 3) d.drawPixel(cx - 21, y);
      d.setFont(u8g2_font_6x10_tf); s.ctext(w.dow[i][0] ? w.dow[i] : "---", cx, 20);
      s.icon(cx, 32, 22, wxKind(w.dcode[i], true));
      char h[8], l[8]; s.tempStr(w.hi[i], h, sizeof(h)); s.tempStr(w.lo[i], l, sizeof(l));
      snprintf(b, sizeof(b), "%s/%s", h, l); s.ctext(b, cx, 53);
      d.setFont(u8g2_font_5x7_tf); snprintf(b, sizeof(b), "%d%%", w.rain[i]); int tw = d.getStrWidth(b);
      d.drawDisc(cx - tw / 2 - 3, 61, 1); d.drawPixel(cx - tw / 2 - 3, 58); d.drawStr(cx - tw / 2 + 1, 63, b);
    }
  }
}
