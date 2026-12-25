#pragma once
// Bengali caption ticker.
// The Bengali reply (UTF-8) is shaped by the bundled BanglaText library (src/BanglaText, MIT licence, patched),
// every word is drawn at full size into a small scratch buffer, scaled down to a one-line strip and put on the
// bottom line of the screen - exactly where the English caption goes - while the face stays on top.
// The strip scrolls sideways: while ARVIS is speaking it follows the words as they arrive (so text and voice stay
// together); a reply that is already complete (text + TTS path) scrolls at a steady reading pace.
// Layout is done in tiny steps (a few words per frame) so audio streaming is never held up.
#include "src/BanglaText/BanglaText.h"
#include "src/BanglaText/Kalpurush_20pt.h"

#define BN_H 15              // strip height in pixels (rows 64-BN_H .. 63); max 16
#define BN_SRC_TOP 3         // first font row that is used (rows above are only the tips of a few tall marks)
#define BN_SRC_ROWS 19       // font rows that are used: almost all ink is in font rows 6..22 (head line, body, u-kar)
#define BN_XNUM 5            // strip width = font width * BN_XNUM / BN_XDEN (a little narrower than the font)
#define BN_XDEN 6
#define BN_TOP_UP 18         // glyph height above the baseline, in font rows
#define BN_THR 38            // % of a box that must be inked for a strip pixel to be on
#define BN_STRIP_W 4096      // strip width in pixels (about 600 Bengali letters)
#define BN_TMP_W 480         // widest single word at full size
#define BN_GAP 3             // pixels between words (strip pixels)
#define BN_WORDS_PER_FRAME 3
#define BN_PACE 45           // px/s: reading pace for a finished reply / when the voice has stopped
#define BN_MAXV 140          // px/s: fastest catch-up
#define BN_IDLE_MS 900       // no new text for this long = speech is over

static BTfont bnFont;
static BanglaTextRenderer* bnR = nullptr;
static uint16_t* bnStrip = nullptr;              // one 16-bit column per pixel (bit 0 = top row of the strip)
static uint32_t* bnTmp = nullptr;                // full-size word: one 32-bit column per pixel
static uint32_t bnRowMask[BN_H];                 // font rows that belong to each strip row (bit per row)
static uint8_t bnRowN[BN_H];                     // how many font rows that is
static String bnRaw, bnSrc, bnTail;
static int bnPos = 0, bnX = 0, bnTailW = 0, bnCMin = 0;
static bool bnFull = false, bnShown = false, bnFresh = true, bnLaid = false;
static bool bnConst = false;                     // true: complete reply, scroll at a steady pace
static bool bnLiveOn = false;                    // true while the voice is playing (set by live.h)
static float bnScroll = -128;                    // text x at the left edge of the screen
static uint32_t bnChangeAt = 0, bnLastT = 0;

// true when the text contains Bengali letters (U+0980..U+09FF)
static bool bnHas(const String& s) {
  for (unsigned i = 0; i + 1 < s.length(); i++)
    if ((uint8_t)s[i] == 0xE0 && ((uint8_t)s[i + 1] == 0xA6 || (uint8_t)s[i + 1] == 0xA7)) return true;
  return false;
}
static bool bnHighBytes(const String& s) { for (unsigned i = 0; i < s.length(); i++) if ((uint8_t)s[i] & 0x80) return true; return false; }
static String bnAscii(const String& s) { String o; for (unsigned i = 0; i < s.length(); i++) if (!((uint8_t)s[i] & 0x80)) o += s[i]; return o; }

// keep plain ASCII and Bengali only (the font has nothing else, and emoji used to crash the library)
static String bnClean(const char* s) {
  String o; o.reserve(strlen(s));
  while (*s) {
    uint8_t c = (uint8_t)*s; uint32_t cp; int n;
    if (c < 0x80) { cp = c; n = 1; }
    else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; n = 2; }
    else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; n = 3; }
    else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; n = 4; }
    else { s++; continue; }
    int k = 1;
    for (; k < n; k++) { if (((uint8_t)s[k] & 0xC0) != 0x80) break; cp = (cp << 6) | ((uint8_t)s[k] & 0x3F); }
    if (k < n) { s += k; continue; }              // broken sequence
    s += n;
    if (cp == '\n' || cp == '\r' || cp == '\t' || cp == 0xA0) cp = ' ';
    if (cp >= 0x20 && cp < 0x7F) o += (char)cp;
    else if (cp >= 0x980 && cp <= 0x9FF) { o += (char)(0xE0 | (cp >> 12)); o += (char)(0x80 | ((cp >> 6) & 0x3F)); o += (char)(0x80 | (cp & 0x3F)); }
    else if (cp == 0x2018 || cp == 0x2019) o += '\'';
    else if (cp == 0x201C || cp == 0x201D) o += '"';
    else if (cp == 0x2013 || cp == 0x2014) o += '-';
    else if (cp == 0x2026) o += "...";
  }
  return o;
}

static void bnPix(int16_t x, int16_t y) {        // the library hands over x = height inside the word, y = distance along the word
  int X = y, R = BN_TOP_UP - (x + bnCMin) - BN_SRC_TOP;
  if (X < 0 || X >= BN_TMP_W || R < 0 || R >= BN_SRC_ROWS) return;
  bnTmp[X] |= 1UL << R;
}
static bool bnInit() {
  if (bnStrip) return true;
  bnStrip = (uint16_t*)calloc(BN_STRIP_W, sizeof(uint16_t));
  bnTmp = (uint32_t*)calloc(BN_TMP_W, sizeof(uint32_t));
  if (!bnStrip || !bnTmp) { free(bnStrip); free(bnTmp); bnStrip = nullptr; bnTmp = nullptr; return false; }
  for (int dy = 0; dy < BN_H; dy++) {            // which font rows are averaged into strip row dy
    int a = dy * BN_SRC_ROWS / BN_H, b = ((dy + 1) * BN_SRC_ROWS + BN_H - 1) / BN_H;
    if (b > BN_SRC_ROWS) b = BN_SRC_ROWS;
    bnRowMask[dy] = 0; bnRowN[dy] = b - a;
    for (int r = a; r < b; r++) bnRowMask[dy] |= 1UL << r;
  }
  bnFont = Kalpurush_20pt;
  bnR = new BanglaTextRenderer(&bnFont);
  return true;
}
static void bnReset() {
  if (bnStrip) memset(bnStrip, 0, BN_STRIP_W * sizeof(uint16_t));
  bnSrc = ""; bnTail = ""; bnPos = bnX = bnTailW = 0; bnFull = false; bnLaid = false;
  bnScroll = -128; bnLastT = bnChangeAt = millis();
}

// Draws one word at strip column 'at' (clearing 'clearW' old columns first). Returns its strip width, or -1 when the strip is full.
static int bnRenderWord(const String& w, int at, int clearW, int limit = BN_STRIP_W) {
  String s = w;
  if (s.length() > 90) { int cut = 90; while (cut > 0 && ((uint8_t)s[cut] & 0xC0) == 0x80) cut--; s = s.substring(0, cut); }
  std::string str(s.c_str());
  BTTextSize sz = bnR->getTextSize(str);
  if (sz.width <= 0) return 0;
  int srcW = sz.width < BN_TMP_W ? sz.width : BN_TMP_W;
  int sw = (srcW * BN_XNUM + BN_XDEN - 1) / BN_XDEN;
  if (at + sw > limit) return -1;
  memset(bnTmp, 0, srcW * sizeof(uint32_t));
  bnCMin = sz.miny;
  bnR->renderText(str, bnPix);
  int cw = clearW > sw ? clearW : sw;
  if (at + cw > limit) cw = limit - at;
  memset(bnStrip + at, 0, cw * sizeof(uint16_t));
  for (int dx = 0; dx < sw; dx++) {               // box-filter the full-size word down to the strip
    int a = dx * BN_XDEN / BN_XNUM, b = ((dx + 1) * BN_XDEN + BN_XNUM - 1) / BN_XNUM;
    if (b > srcW) b = srcW;
    if (a >= b) continue;
    uint16_t col = 0;
    for (int dy = 0; dy < BN_H; dy++) {
      int cnt = 0;
      for (int x = a; x < b; x++) cnt += __builtin_popcount(bnTmp[x] & bnRowMask[dy]);
      if (cnt * 100 >= (b - a) * bnRowN[dy] * BN_THR && cnt) col |= 1U << dy;
    }
    bnStrip[at + dx] = col;
  }
  return sw;
}

static inline int bnEnd() { return bnX + bnTailW; }      // where the laid-out text ends (strip pixels)

// takes the (growing) caption, lays out new words
static void bnUpdate(const String& raw) {
  bnShown = true;
  if (bnFresh) { bnReset(); bnRaw = ""; bnFresh = false; }
  if (raw != bnRaw) {                             // new or longer text (live captions grow while ARVIS speaks)
    bnRaw = raw;
    String c = bnClean(raw.c_str());
    if (!((int)c.length() >= bnPos && c.startsWith(bnSrc.substring(0, bnPos)))) bnReset();
    bnSrc = c; bnChangeAt = millis(); bnLaid = false;
  }
  if (bnLaid) return;
  int n = bnSrc.length();
  uint32_t t0 = millis();
  for (int budget = BN_WORDS_PER_FRAME; budget > 0 && !bnFull; budget--) {
    int p = bnPos; while (p < n && bnSrc[p] == ' ') p++;
    if (p >= n) { bnPos = p; bnLaid = true; break; }
    int e = p; while (e < n && bnSrc[e] != ' ') e++;
    String w = bnSrc.substring(p, e);
    bool growing = e >= n;                        // the last word may still be growing: show it now, redraw it if it changes
    int sw;
    if (w == bnTail && bnTailW) sw = bnTailW;     // already drawn
    else if ((sw = bnRenderWord(w, bnX, bnTailW)) < 0) { bnFull = true; break; }
    if (growing) { bnTail = w; bnTailW = sw; bnLaid = true; break; }
    bnX += sw + BN_GAP; bnPos = e; bnTail = ""; bnTailW = 0;
    if (millis() - t0 > 8) break;                 // keep the frame short so the audio never runs dry
  }
  if (bnFull) bnLaid = true;
}

// moves the strip: follows the arriving words while speaking, otherwise a steady reading pace
static void bnStep() {
  uint32_t now = millis();
  float dt = (now - bnLastT) / 1000.0f; bnLastT = now;
  if (dt > 0.25f) dt = 0.25f;
  float back = bnEnd() - (bnScroll + 128), v;      // how much laid-out text is still off the right edge
  bool talking = bnLiveOn || now - bnChangeAt < BN_IDLE_MS;
  if (!bnLaid && back <= 0) v = 0;                 // wait for the words to be laid out
  else if (bnConst) v = BN_PACE;
  else if (talking) v = back > 0 ? min(max(back * 3.0f, 18.0f), (float)BN_MAXV) : 0;
  else v = min(max(back * 3.0f, (float)BN_PACE), (float)BN_MAXV);
  bnScroll += v * dt;
}

// Puts the ticker on the bottom line of the screen (over the face). Call after the face is drawn.
static void bnDraw() {
  bnStep();
#if OLED_ROTATE == 2
  {                                               // OLED mounted upside down: the buffer is physical, so go through drawPixel
    int x0 = (int)floorf(bnScroll), end = bnEnd();
    for (int x = 0; x < 128; x++) {
      int sx = x0 + x;
      uint16_t col = (sx >= 0 && sx < end && sx < BN_STRIP_W) ? bnStrip[sx] : 0;
      for (int dy = 0; dy < BN_H; dy++) { u8g2.setDrawColor((col >> dy) & 1); u8g2.drawPixel(x, 64 - BN_H + dy); }
    }
    u8g2.setDrawColor(1);
    return;
  }
#endif
  uint8_t* d = u8g2.getBufferPtr();
  const int sh = (64 - BN_H) - 48;                // strip rows start this far into page 6
  const uint8_t keep = (uint8_t)((1 << sh) - 1);
  int x0 = (int)floorf(bnScroll), end = bnEnd();
  for (int x = 0; x < 128; x++) {
    int sx = x0 + x;
    uint16_t col = (sx >= 0 && sx < end && sx < BN_STRIP_W) ? bnStrip[sx] : 0;
    uint16_t v = (uint16_t)(col << sh);
    d[6 * 128 + x] = (d[6 * 128 + x] & keep) | (v & 0xFF);
    d[7 * 128 + x] = (v >> 8) & 0xFF;
  }
}
// ms until the text has scrolled off (for holding the caption a little after the voice has stopped)
static int bnRemainMs() {
  float rem = bnEnd() - bnScroll;
  return rem <= 0 ? 0 : (int)(rem * 1000.0f / BN_PACE);
}
static void bnIdle() { if (bnShown) { bnShown = false; bnFresh = true; bnConst = false; } }   // so the same text can play again from the start

// ---------- English caption ticker ----------
// Same behaviour as the Bengali line: the whole reply passes across the bottom line exactly once, following the
// voice while it arrives. Only the characters that are on screen are drawn, so the reply can be long.
#define EN_CW 6              // u8g2_font_6x10 character width
#define EN_PACE 70           // px/s when the text is complete (about 12 letters a second)
static String enRaw, enTxt;
static bool enOn = false;
static float enScroll = -128;
static uint32_t enLastT = 0;

static void enStop() { enOn = false; enRaw = ""; enTxt = ""; }

// Call every frame after the face is drawn. Returns false for a short status text (the face draws it centred).
static bool enDraw(const String& raw, bool speaking) {
  if (raw != enRaw) {                               // new or longer text
    String c = bnClean(raw.c_str());
    if (enOn && !c.startsWith(enTxt)) enOn = false; // a different text: start again from the right edge
    enRaw = raw; enTxt = c;
  }
  if (!enOn) {
    if (!enTxt.length() || (!speaking && !bnLiveOn && (int)enTxt.length() * EN_CW <= 128)) return false;
    enOn = true; enScroll = -128; enLastT = millis();
  }
  uint32_t now = millis();
  float dt = (now - enLastT) / 1000.0f; enLastT = now;
  if (dt > 0.25f) dt = 0.25f;
  int end = enTxt.length() * EN_CW;
  float back = end - (enScroll + 128), v;           // text that is still off the right edge
  if (bnLiveOn) v = back > 0 ? min(max(back * 3.0f, 30.0f), (float)BN_MAXV) : 0;
  else v = EN_PACE;
  enScroll += v * dt;
  if (enScroll > end) enScroll = end;               // shown once, no repeating
  int x0 = (int)floorf(enScroll);
  int first = x0 > 0 ? x0 / EN_CW : 0;
  int x = first * EN_CW - x0;
  u8g2.setDrawColor(0); u8g2.drawBox(0, 54, 128, 10); u8g2.setDrawColor(1);
  u8g2.setFont(u8g2_font_6x10_tf);
  for (int i = first; i < (int)enTxt.length() && x < 128; i++, x += EN_CW) {
    char s[2] = {enTxt[i], 0};
    u8g2.drawStr(x, 63, s);
  }
  return true;
}
// ms until the English text has scrolled off
static int enRemainMs() {
  if (!enOn) return 0;
  float rem = enTxt.length() * EN_CW - enScroll;
  return rem <= 0 ? 0 : (int)(rem * 1000.0f / EN_PACE);
}

// ---------- Bengali rows for the Tasks screen ----------
// The strip memory is split into TK_ROWS regions (one per visible task row). Each row is laid out a few words per frame.
#define TK_ROWS 4
#define TK_W (BN_STRIP_W / TK_ROWS)
struct TkRow { String txt; int pos = 0, x = 0; bool set = false, done = false; };
static TkRow tkr[TK_ROWS];
static void tkSet(int r, const String& t) {                      // re-lays out row r only when its text changed
  if (tkr[r].set && tkr[r].txt == t) return;
  tkr[r].set = true; tkr[r].done = false; tkr[r].pos = 0; tkr[r].x = 0;
  tkr[r].txt = bnClean(t.c_str());
  memset(bnStrip + r * TK_W, 0, TK_W * sizeof(uint16_t));
  bnFresh = true;                                                // the caption ticker shares this memory: make it lay itself out again
}
static int tkW(int r) { return tkr[r].x > BN_GAP ? tkr[r].x - BN_GAP : 0; }
static void tkPump(uint32_t budgetMs) {
  uint32_t t0 = millis();
  for (int r = 0; r < TK_ROWS; r++) {
    TkRow& k = tkr[r];
    while (k.set && !k.done) {
      int n = k.txt.length(), p = k.pos; while (p < n && k.txt[p] == ' ') p++;
      if (p >= n) { k.done = true; break; }
      int e = p; while (e < n && k.txt[e] != ' ') e++;
      int sw = bnRenderWord(k.txt.substring(p, e), r * TK_W + k.x, 0, (r + 1) * TK_W);
      if (sw < 0) { k.done = true; break; }                      // row full: rest is cut off
      k.x += sw + BN_GAP; k.pos = e;
      if (millis() - t0 > budgetMs) return;
    }
  }
}
