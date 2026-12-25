#pragma once
// Internet radio: Bangladeshi FM stations streamed over Wi-Fi and played on the I2S speaker.
// Playback runs in its own task, which exists only while the radio is on, so all its memory is free again afterwards.
// Included by ARVIS.ino after u8g2, prefs, audio.h, ai.h and sfx.h.
#include <NetworkClient.h>
#include <NetworkClientSecure.h>
#include "radio_dec.h"

struct RadioStation { const char* name; const char* freq; const char* url; };
// Stream addresses belong to the stations / hosting services and can change; a new one can be typed on the web page.
static const RadioStation RADIO_LIST[] = {
  {"Bangladesh Betar", "90.0", "http://as3.digitalsynapsebd.com:8582/stream"},
  {"Dhaka FM",         "90.4", "http://118.179.219.244:8000/;"},
  {"Betar Dhaka-Ka",   "",     "http://as1.digitalsynapsebd.com:8582/;"},
  {"Radio Foorti",     "88.0", "https://radiofoorti.fm/api/stream"},
  {"Radio Today",      "89.6", "http://stream.zeno.fm/8wv4d8g4344tv"},
  {"Peoples Radio",    "91.6", "https://s3.myradiostream.com:14498/listen.mp3"},
};
static const int RADIO_COUNT = sizeof(RADIO_LIST) / sizeof(RADIO_LIST[0]);   // index RADIO_COUNT = the custom address

enum RadioState { RS_OFF, RS_CONNECT, RS_BUFFER, RS_PLAY, RS_ERROR };
static struct {
  bool want = false;                          // the user switched the radio on
  int hold = 0;                               // > 0: ARVIS needs the speaker / memory, the radio waits
  volatile bool quit = false;
  volatile TaskHandle_t task = nullptr;
  volatile RadioState state = RS_OFF;
  volatile int vol = 10;                      // 0..15
  int station = 0;
  String custom, url;                         // url is only changed while the task is not running
  char err[48] = {0};
} radio;

static const char* radioName() { return radio.station < RADIO_COUNT ? RADIO_LIST[radio.station].name : "Custom stream"; }
static const char* radioStateText() {
  switch (radio.state) { case RS_CONNECT: return "Connecting"; case RS_BUFFER: return "Buffering"; case RS_PLAY: return "Playing"; case RS_ERROR: return "Error";
    default: return radio.want ? "Waiting" : "Off"; }
}
static bool radioActive() { return radio.task != nullptr; }
static void radioLowMem(const char* what) {      // says how much RAM there was: free / largest block, in KB
  snprintf(radio.err, sizeof(radio.err), "Low RAM %uk/%uk %s", (unsigned)(ESP.getFreeHeap() / 1024), (unsigned)(ESP.getMaxAllocHeap() / 1024), what);
  radio.state = RS_ERROR; Serial.printf("radio: %s\n", radio.err);
}
static void radioFail(const char* why) { snprintf(radio.err, sizeof(radio.err), "%s", why); radio.state = RS_ERROR; Serial.printf("radio: %s\n", why); }

// ---------- connection ----------
// Opens url, follows redirects. Returns the connected client positioned at the audio data, or nullptr.
static NetworkClient* radioOpen(String url, bool& isAac) {
  for (int hop = 0; hop < 5 && !radio.quit; hop++) {
    bool tls = url.startsWith("https://");
    if (!tls && !url.startsWith("http://")) { radioFail("Bad address"); return nullptr; }
    int hs = tls ? 8 : 7, slash = url.indexOf('/', hs);
    String host = slash < 0 ? url.substring(hs) : url.substring(hs, slash), path = slash < 0 ? String("/") : url.substring(slash);
    int port = tls ? 443 : 80, colon = host.indexOf(':');
    if (colon > 0) { port = host.substring(colon + 1).toInt(); host = host.substring(0, colon); }
    NetworkClient* c;
    if (tls) { NetworkClientSecure* s = new NetworkClientSecure(); secure(*s); s->setHandshakeTimeout(12); c = s; }
    else c = new NetworkClient();
    if (!c->connect(host.c_str(), port)) { delete c; if (tls && ESP.getMaxAllocHeap() < 40000) radioLowMem("https"); else radioFail("Cannot connect"); return nullptr; }
    c->printf("GET %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: ARVIS/1.0\r\nAccept: */*\r\nConnection: close\r\n\r\n", path.c_str(), host.c_str());
    String line, type, location; int code = 0; bool first = true, done = false;
    uint32_t t0 = millis(); int total = 0;
    while (!done && !radio.quit && millis() - t0 < 10000 && total < 6000) {
      if (!c->available()) { if (!c->connected()) break; delay(5); continue; }
      char ch = c->read(); total++;
      if (ch == '\r') continue;
      if (ch != '\n') { if (line.length() < 400) line += ch; continue; }
      if (first) { first = false; int sp = line.indexOf(' '); code = sp > 0 ? line.substring(sp + 1).toInt() : 0; }   // "HTTP/1.x 200" or "ICY 200"
      else if (!line.length()) done = true;
      else {
        String low = line; low.toLowerCase();
        if (low.startsWith("content-type:")) { type = low.substring(13); type.trim(); }
        else if (low.startsWith("location:")) { location = line.substring(9); location.trim(); }
      }
      line = "";
    }
    if (done && code >= 300 && code < 400 && location.length()) {
      if (location.startsWith("/")) location = url.substring(0, slash < 0 ? url.length() : slash) + location;
      url = location; c->stop(); delete c; continue;
    }
    if (!done || code != 200) { char e[32]; snprintf(e, sizeof(e), "Server answered %d", code); radioFail(e); c->stop(); delete c; return nullptr; }
    if (type.indexOf("mpegurl") >= 0 || type.indexOf("html") >= 0 || type.indexOf("ogg") >= 0) { radioFail("Unsupported stream format"); c->stop(); delete c; return nullptr; }
    isAac = type.indexOf("aac") >= 0;
    return c;
  }
  if (!radio.quit) radioFail("Too many redirects");
  return nullptr;
}

// ---------- playback ----------
static void radioSession() {
  radio.state = RS_CONNECT;
  bool isAac = false;
  NetworkClient* c = nullptr;
  if (radio.url.startsWith("https://")) c = radioOpen("http://" + radio.url.substring(8), isAac);   // try without TLS first: saves about 45 KB
  if (!c && !radio.quit) { radio.state = RS_CONNECT; c = radioOpen(radio.url, isAac); }
  if (!c) return;
  Serial.printf("radio: connected (%s), free %u, largest %u\n", isAac ? "AAC" : "MP3", (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
  RadioDec dec;                                   // decoder first: it needs the largest blocks
  int16_t* pcm = (int16_t*)malloc(RD_PCM_MAX * sizeof(int16_t));
  bool decOk = pcm && dec.begin(isAac);
  uint8_t* in = nullptr; size_t CAP = 0;          // network buffer: as large as the memory allows
  for (size_t want : {10240, 8192, 6144, 4096})
    if (decOk && (ESP.getMaxAllocHeap() >= want + 8192 || want == 4096) && (in = (uint8_t*)malloc(want))) { CAP = want; break; }
  const size_t PRE = CAP * 2 / 3;
  if (in) {
    size_t len = 0; int rate = 0, ch = 2, curRate = 0, frames = 0; bool filling = true;
    uint32_t lastData = millis();
    radio.state = RS_BUFFER;
    while (!radio.quit) {
      int avail = c->available();
      if (avail > 0 && len < CAP) {
        int n = c->read(in + len, min((size_t)avail, CAP - len));
        if (n > 0) { len += n; lastData = millis(); }
      }
      if (millis() - lastData > 8000 || (!c->connected() && !c->available() && len < 512)) { radioFail("Stream stopped"); break; }
      if (filling) {
        if (len < PRE) { delay(5); continue; }
        filling = false;
      }
      int n = dec.step(in, len, pcm, rate, ch);
      if (n < 0) {
        if (len >= CAP) len = 0;                       // junk that never decodes
        if (!c->available()) { filling = true; radio.state = RS_BUFFER; delay(5); }
        continue;
      }
      if (n == 0) { if (++frames % 64 == 0) delay(1); continue; }
      if (rate != curRate) { curRate = rate; audioRate(rate); }
      radio.state = RS_PLAY; radio.err[0] = 0;
      int vol = radio.vol, gain = vol * vol * 768 / 225;          // 15 = 3x, the same maximum as ARVIS's voice
      int count = n / (ch < 1 ? 1 : ch);
      int32_t out[128]; size_t done;
      for (int i = 0; i < count && !radio.quit;) {
        int k = 0;
        for (; k < 64 && i < count; k++, i++) {
          int32_t v = ch == 2 ? ((int32_t)pcm[2 * i] + pcm[2 * i + 1]) / 2 : pcm[i];
          v = (v * gain) >> 8;
          if (v > 24000) v = 24000 + (int32_t)((int64_t)8767 * (v - 24000) / (v - 24000 + 8767));        // soft limiter: loud, without harsh clipping
          else if (v < -24000) v = -24000 - (int32_t)((int64_t)8767 * (-v - 24000) / (-v - 24000 + 8767));
          out[2 * k] = out[2 * k + 1] = v * 65536;
        }
        i2s_channel_write(txCh, out, k * 8, &done, 500);          // blocks while the speaker buffer is full
      }
      if (++frames % 16 == 0) delay(1);                           // always leave time for the screen and the web page
    }
  } else radioLowMem(decOk ? "buffer" : "decoder");
  dec.end(); free(in); free(pcm); c->stop(); delete c;
}

static void radioTask(void*) {
  int wait = 2000;
  while (!radio.quit) {
    uint32_t t0 = millis();
    radioSession();
    if (radio.quit) break;
    wait = millis() - t0 > 30000 ? 2000 : min(wait * 2, 30000);   // reconnect, more slowly if it keeps failing
    for (int i = 0; i < wait / 50 && !radio.quit; i++) delay(50);
  }
  audioRate(16000);
  radio.state = RS_OFF;
  radio.task = nullptr;
  vTaskDelete(nullptr);
}

// ---------- control (call from loop only) ----------
static void radioHalt() {                      // stops the task and waits until it has released everything
  if (!radio.task) return;
  radio.quit = true;
  while (radio.task) delay(10);
  delay(30);                                   // lets the idle task reclaim the stack
}
static void radioLaunch() {
  if (radio.task || !radio.want || radio.hold) return;
  if (WiFi.status() != WL_CONNECTED) { radioFail("No Wi-Fi"); return; }
  radio.url = radio.station < RADIO_COUNT ? String(RADIO_LIST[radio.station].url) : radio.custom;
  radio.quit = false; radio.err[0] = 0; radio.state = RS_CONNECT;
  sfxStop();
  TaskHandle_t h = nullptr;
  if (xTaskCreate(radioTask, "radio", 9216, nullptr, 2, &h) != pdPASS) { radioLowMem("task"); return; }
  radio.task = h;                              // the task has a higher priority, so it is already running here
}
static void radioPower(bool on) { radio.want = on; radioHalt(); radio.state = RS_OFF; radio.err[0] = 0; if (on) radioLaunch(); }
static void radioSelect(int i) {
  int n = RADIO_COUNT + (radio.custom.length() ? 1 : 0);
  radio.station = (i % n + n) % n; prefs.putInt("rdst", radio.station);
  radioPower(true);
}
static bool radioSetCustom(const String& u) {
  if (u.length() < 10 || u.length() > 200 || !(u.startsWith("http://") || u.startsWith("https://"))) return false;
  for (unsigned i = 0; i < u.length(); i++) if ((uint8_t)u[i] <= 32) return false;
  radioHalt();
  radio.custom = u; prefs.putString("rdurl", u);
  radioSelect(RADIO_COUNT);
  return true;
}
static void radioVolume(int v) { radio.vol = constrain(v, 0, 15); prefs.putInt("rdvol", radio.vol); }

// While one of these exists, the radio is silent and its memory is free (voice chat, reminders, alarm, self-test).
struct RadioPause {
  RadioPause() { radio.hold++; radioHalt(); }
  ~RadioPause() { radio.hold--; radioLaunch(); }
};

static void radioBegin() {
  radio.custom = prefs.getString("rdurl", "");
  radio.station = constrain(prefs.getInt("rdst", 0), 0, radio.custom.length() ? RADIO_COUNT : RADIO_COUNT - 1);
  radio.vol = constrain(prefs.getInt("rdvol", 10), 0, 15);
}
static void radioTick() {                      // call every loop(): starts again once Wi-Fi is back
  static uint32_t t = 0;
  if (radio.want && !radio.task && !radio.hold && millis() - t > 3000) { t = millis(); if (WiFi.status() == WL_CONNECTED) radioLaunch(); }
}

// ---------- OLED screen ----------
static void radioDraw() {
  auto mid = [](const char* s, int y) { u8g2.drawStr((128 - u8g2.getStrWidth(s)) / 2, y, s); };
  u8g2.setDrawColor(1); u8g2.setFont(u8g2_font_5x7_tf);
  u8g2.drawStr(1, 7, "FM RADIO");
  const char* st = radioStateText();
  u8g2.drawStr(127 - u8g2.getStrWidth(st), 7, st);
  u8g2.drawHLine(0, 10, 128);
  const char* f = radio.station < RADIO_COUNT ? RADIO_LIST[radio.station].freq : "";
  if (f[0]) {
    u8g2.setFont(u8g2_font_logisoso24_tn); int w = u8g2.getStrWidth(f), x0 = (128 - w - 20) / 2;
    u8g2.drawStr(x0, 39, f);
    u8g2.setFont(u8g2_font_6x10_tf); u8g2.drawStr(x0 + w + 3, 39, "FM");
  } else {                                                    // no frequency: an antenna with waves
    u8g2.drawLine(64, 22, 58, 39); u8g2.drawLine(64, 22, 70, 39); u8g2.drawDisc(64, 22, 2);
    u8g2.drawCircle(64, 22, 7, U8G2_DRAW_UPPER_RIGHT | U8G2_DRAW_UPPER_LEFT);
  }
  u8g2.setFont(u8g2_font_6x10_tf); mid(radioName(), 51);
  u8g2.setFont(u8g2_font_5x7_tf);
  if (radio.state == RS_ERROR) mid(radio.err, 63);
  else mid(radio.want ? "2x: off   tap: menu" : "2x: on    tap: menu", 63);
  if (radio.state == RS_PLAY) for (int i = 0; i < 4; i++) {   // small level bars
    int h = 3 + (int)((millis() / (90 + i * 37) + i * 3) % 8);
    u8g2.drawBox(4 + i * 4, 40 - h, 2, h); u8g2.drawBox(110 + i * 4, 40 - h, 2, h);
  }
}
