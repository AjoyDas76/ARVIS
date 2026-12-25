#pragma once
// Gemini Live API over a small built-in WebSocket client (streams audio, no size limit, no extra library)
#include <NetworkClientSecure.h>

struct MiniWS {
  NetworkClientSecure c;
  bool up = false, inFrame = false, inMsg = false, fin = false;
  uint8_t op = 0, ctrl[125]; size_t ctrlN = 0; uint64_t rem = 0;
  void (*onStart)() = nullptr; void (*onBytes)(const uint8_t*, size_t) = nullptr; void (*onEnd)() = nullptr;

  bool readN(uint8_t* b, size_t n) {
    uint32_t t = millis(); size_t g = 0;
    while (g < n) {
      int r = c.read(b + g, n - g);
      if (r > 0) { g += r; t = millis(); }
      else { if (millis() - t > 4000 || (!c.connected() && !c.available())) return false; delay(1); }
    }
    return true;
  }
  bool open(const char* host, const char* path) {
    up = inFrame = inMsg = false;
    c.stop(); c.setCACertBundle(caStart, caEnd - caStart); c.setTimeout(8);
    if (!c.connect(host, 443)) { Serial.println("ws: TLS connect failed"); return false; }
    uint8_t k[16]; for (auto& b : k) b = esp_random() & 0xFF;
    unsigned char kb[40]; size_t ol = 0; mbedtls_base64_encode(kb, sizeof(kb) - 1, &ol, k, 16); kb[ol] = 0;
    c.printf("GET %s HTTP/1.1\r\nHost: %s\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
             "Sec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\n\r\n", path, host, kb);
    ((Stream&)c).setTimeout(8000);                          // Stream timeout (ms); the default 1 s is too short
    for (uint32_t t = millis(); !c.available() && c.connected() && millis() - t < 8000;) delay(10);
    String st = c.readStringUntil('\n');
    if (st.indexOf(" 101") < 0) {
      Serial.println("ws: handshake failed: " + st);
      uint32_t t = millis(); String body;
      while (millis() - t < 1500 && body.length() < 500) { while (c.available()) body += (char)c.read(); delay(5); }
      Serial.println(body); c.stop(); return false;
    }
    for (;;) { String h = c.readStringUntil('\n'); if (h.length() <= 1) break; }
    up = true; return true;
  }
  bool sendRaw(const uint8_t* p, size_t n) {
    while (n) { size_t w = c.write(p, n); if (!w) { up = false; return false; } p += w; n -= w; }
    return true;
  }
  bool sendFrame(uint8_t opcode, const uint8_t* p, size_t n) {
    uint8_t h[8]; size_t hn = 0; h[hn++] = 0x80 | opcode;
    if (n < 126) h[hn++] = 0x80 | n; else { h[hn++] = 0x80 | 126; h[hn++] = n >> 8; h[hn++] = n & 255; }
    uint8_t m[4]; uint32_t r = esp_random(); memcpy(m, &r, 4); memcpy(h + hn, m, 4); hn += 4;
    if (!sendRaw(h, hn)) return false;
    uint8_t buf[256];
    for (size_t i = 0; i < n;) {
      size_t k = min((size_t)256, n - i);
      for (size_t j = 0; j < k; j++) buf[j] = p[i + j] ^ m[(i + j) & 3];
      if (!sendRaw(buf, k)) return false;
      i += k;
    }
    return true;
  }
  bool sendText(const String& s) { return sendFrame(1, (const uint8_t*)s.c_str(), s.length()); }
  void close() { if (up) sendFrame(8, nullptr, 0); c.stop(); up = false; }

  // processes whatever has arrived; returns false once the connection is gone
  bool step() {
    if (!up) return false;
    for (int guard = 0; guard < 200 && up; guard++) {
      if (!inFrame) {
        if (c.available() < 2) break;
        uint8_t h[2]; if (!readN(h, 2)) { up = false; break; }
        fin = h[0] & 0x80; op = h[0] & 0x0F;
        uint64_t len = h[1] & 0x7F;
        if (len == 126) { uint8_t e[2]; if (!readN(e, 2)) { up = false; break; } len = (e[0] << 8) | e[1]; }
        else if (len == 127) { uint8_t e[8]; if (!readN(e, 8)) { up = false; break; } len = 0; for (int i = 0; i < 8; i++) len = (len << 8) | e[i]; }
        if (h[1] & 0x80) { uint8_t mk[4]; if (!readN(mk, 4)) { up = false; break; } }
        rem = len; inFrame = true; ctrlN = 0;
        if (op <= 2 && !inMsg) { inMsg = true; if (onStart) onStart(); }
      } else if (rem > 0 && c.available() <= 0) break;
      bool data = op <= 2;
      if (rem > 0) {
        uint8_t buf[512]; int r = c.read(buf, (size_t)min((uint64_t)sizeof(buf), rem));
        if (r <= 0) break;
        rem -= r;
        if (data) { if (onBytes) onBytes(buf, r); }
        else for (int i = 0; i < r && ctrlN < sizeof(ctrl); i++) ctrl[ctrlN++] = buf[i];
      }
      if (rem == 0) {
        inFrame = false;
        if (data) { if (fin) { inMsg = false; if (onEnd) onEnd(); } }
        else if (op == 8) { if (ctrlN >= 2) Serial.printf("ws: closed, code %d: %.*s\n", (ctrl[0] << 8) | ctrl[1], (int)ctrlN - 2, (const char*)ctrl + 2); up = false; c.stop(); }
        else if (op == 9) sendFrame(10, ctrl, ctrlN);
      }
    }
    if (up && !c.connected() && c.available() == 0) up = false;
    return up;
  }
};

static MiniWS ws;
static bool lwsSetup = false, lwsDone = false, lwsGotAudio = false, lwsRate24 = false, lwsHasText = false;
static uint32_t lwsLastRx = 0, liveBlockedUntil = 0, lwsDrawAt = 0;
static String liveErr;
static int lwsMicPeak = 0;        // loudest mic sample of the last question (diagnostic)
static void (*liveFrame)() = nullptr;

// ---- streaming message parser: audio is decoded and played while it arrives ----
static String lhead; static int lstate = 0, lmatch = 0, lnb = 0, lcarry = 0;
static char lb64[512]; static uint8_t lpcm[390];

static void lflush() {
  if (!lnb) return;
  if (!lwsGotAudio) {
    lwsGotAudio = true; mood = SPEAKING; if (!lwsHasText) caption = ""; bnLiveOn = true; bnConst = false; Serial.println("live: audio started");
    if (liveFrame) { liveFrame(); lwsDrawAt = millis(); }       // speaking face on screen before the first sound, not after it
  }
  if (!lwsRate24) { audioRate(24000); lwsRate24 = true; }
  size_t olen = 0;
  if (mbedtls_base64_decode(lpcm + lcarry, sizeof(lpcm) - lcarry, &olen, (const uint8_t*)lb64, lnb) == 0) {
    size_t total = lcarry + olen;
    audioPlay((int16_t*)lpcm, total / 2);
    lcarry = total & 1; if (lcarry) lpcm[0] = lpcm[total - 1];
    if (liveFrame && millis() - lwsDrawAt > 80) { liveFrame(); lwsDrawAt = millis(); }   // keep face + caption moving while the voice plays
  }
  lnb = 0;
}
static void lStart() { lhead = ""; lstate = 0; lmatch = 0; lnb = 0; lcarry = 0; lwsLastRx = millis(); }
static void lBytes(const uint8_t* p, size_t n) {
  static const char* mark = "\"data\"";
  lwsLastRx = millis();
  for (size_t i = 0; i < n; i++) {
    char ch = p[i];
    if (lstate == 3) {
      if (ch == '"') { lflush(); lstate = 0; lmatch = 0; lhead += '"'; }
      else if (ch > ' ' && ch != '\\') { lb64[lnb++] = ch; if (lnb == (int)sizeof(lb64)) lflush(); }
      continue;
    }
    if (lhead.length() < 4000) lhead += ch;
    bool space = ch == ' ' || ch == '\n' || ch == '\r' || ch == '\t';
    if (lstate == 0) { lmatch = ch == mark[lmatch] ? lmatch + 1 : (ch == '"' ? 1 : 0); if (!mark[lmatch]) { lstate = 1; lmatch = 0; } }
    else if (lstate == 1) { if (ch == ':') lstate = 2; else if (!space) { lstate = 0; lmatch = ch == '"'; } }
    else if (lstate == 2) { if (ch == '"') lstate = 3; else if (!space) { lstate = 0; lmatch = ch == '"'; } }
  }
}
static void lEnd() {
  JsonDocument f, d;
  JsonObject sc = f["serverContent"].to<JsonObject>();
  sc["outputTranscription"]["text"] = true; sc["turnComplete"] = true;
  f["setupComplete"] = true; f["toolCall"]["functionCalls"][0] = true; f["goAway"] = true;
  if (deserializeJson(d, lhead, DeserializationOption::Filter(f))) { Serial.println("live: bad json " + lhead.substring(0, 120)); return; }
  if (!d["setupComplete"].isNull()) { lwsSetup = true; Serial.println("live: setup complete"); return; }
  if (!d["goAway"].isNull()) liveErr = "Server closing";
  JsonVariant tc = d["toolCall"]["functionCalls"];
  if (!tc.isNull()) {
    JsonDocument r; JsonArray out = r["toolResponse"]["functionResponses"].to<JsonArray>();
    for (JsonObject fc : tc.as<JsonArray>()) {
      if (fc["name"] == "web_search") {        // handled after this session closes (not enough RAM for two TLS links)
        searchQuery = fc["args"]["query"] | ""; searchQuestion = fc["args"]["question"] | searchQuery.c_str();
        lwsDone = true; continue;
      }
      if (nActs < 4) {
        Act& a = acts[nActs++]; JsonObject g = fc["args"];
        a.name = fc["name"] | ""; a.num = g["minutes"] | 0.0f; a.val = ""; a.args = ""; serializeJson(g, a.args);
        for (const char* k : {"time", "mood", "task", "screen", "game"}) if (g[k].is<const char*>()) a.val = g[k].as<const char*>();
        Serial.println("action: " + a.name + " " + a.val + " " + String(a.num));
      }
      JsonObject o = out.add<JsonObject>();
      o["name"] = fc["name"]; o["id"] = fc["id"]; o["response"]["result"] = "ok";
    }
    if (out.size() && !searchQuery.length()) { String s; serializeJson(r, s); ws.sendText(s); }
  }
  const char* t = d["serverContent"]["outputTranscription"]["text"];
  if (!t && !lwsGotAudio) Serial.println("live msg: " + lhead.substring(0, 200));   // show anything else the server says
  if (t) { Serial.print("live out: "); Serial.println(t); if (*t && !lwsHasText) { lwsHasText = true; caption = ""; } for (const char* q = t; *q; q++) if (caption.length() < 2400) caption += *q; }
  if (d["serverContent"]["turnComplete"] | false) { lwsDone = true; bnLiveOn = false; Serial.println("live: turn complete"); }
}

static void liveClose() { ws.close(); }

// Opens the session; returns true when the server accepted the setup
static bool liveOpen(bool answerOnly = false) {   // answerOnly: no tools, short prompt (saves RAM)
  lhead = String();
  if (millis() < liveBlockedUntil || WiFi.status() != WL_CONNECTED || !apiKey.length()) return false;
  lwsSetup = lwsDone = lwsGotAudio = lwsRate24 = lwsHasText = false; liveErr = ""; nActs = 0; searchQuery = ""; searchQuestion = ""; bnLiveOn = false;
  ws.onStart = lStart; ws.onBytes = lBytes; ws.onEnd = lEnd;
  Serial.printf("live: opening, free heap %u\n", (unsigned)ESP.getFreeHeap());
  String path = "/ws/google.ai.generativelanguage.v1beta.GenerativeService.BidiGenerateContent?key=" + apiKey;
  String m;                                   // setup message is built and its JSON freed BEFORE connecting
  {
    JsonDocument d, tl; if (!answerOnly) deserializeJson(tl, TOOLS_JSON);
    JsonObject s = d["setup"].to<JsonObject>();
    s["model"] = "models/" LIVE_MODEL;
    s["generationConfig"]["responseModalities"][0] = "AUDIO";
    if (answerOnly) s["systemInstruction"]["parts"][0]["text"] = "You are ARVIS, a friendly desktop robot. Reply in the language of the question, at most two short sentences by default; if the user asks for more detail or a number of sentences or lines, give it, up to six sentences, no emoji. If asked who made, built or developed you, say Ajoy Das made you (in Bangla: অজয় দাশ).";
    else { s["systemInstruction"]["parts"][0]["text"] = sysPrompt(); s["tools"] = tl["tools"]; }
    s["outputAudioTranscription"].to<JsonObject>();
    serializeJson(d, m);  }
  Serial.printf("live: largest block %u\n", (unsigned)ESP.getMaxAllocHeap());
  bool ok = ws.open(API_HOST, path.c_str());
  if (!ok) { delay(300); ok = ws.open(API_HOST, path.c_str()); }   // one retry
  if (ok) {
    ws.sendText(m); m = String();
    uint32_t t = millis();
    while (!lwsSetup && ws.up && millis() - t < 8000) { ws.step(); delay(2); }
  }
  if (!lwsSetup) {
    Serial.println("live: setup failed " + liveErr);
    if (!answerOnly) { message("Live failed", "see Serial"); delay(1500); }
    ws.close();
    if (!answerOnly && ESP.getMaxAllocHeap() > 45000) liveBlockedUntil = millis() + 120000UL;   // low RAM: try Live again next time                // use the fallback for 2 minutes
    return false;
  }
  return true;
}

static void liveSendMic(const int16_t* pcm, size_t n) {
  unsigned char b64[1400]; size_t olen = 0;
  mbedtls_base64_encode(b64, sizeof(b64) - 1, &olen, (const uint8_t*)pcm, n * 2); b64[olen] = 0;
  String m; m.reserve(olen + 70);
  m += "{\"realtimeInput\":{\"audio\":{\"data\":\""; m += (const char*)b64; m += "\",\"mimeType\":\"audio/pcm;rate=16000\"}}}";
  ws.sendText(m);
}

// Waits for the reply, plays it and closes the session.
static void liveReceive() {
  lwsLastRx = millis();
  uint32_t drawn = 0, start = millis();
  while (ws.up && !lwsDone && millis() - start < 90000 && millis() - lwsLastRx < 12000) {
    ws.step();
    if (millis() - drawn > 120 && liveFrame) { liveFrame(); drawn = millis(); }
    delay(1);
  }
  Serial.printf("live: finished audio=%d done=%d up=%d actions=%d\n", (int)lwsGotAudio, (int)lwsDone, (int)ws.up, nActs);
  if (!lwsGotAudio && !nActs && !searchQuery.length()) { mood = SAD; caption = lwsMicPeak < 300 ? "Mic silent" : "No reply"; moodUntil = millis() + 4000; }
  bnLiveOn = false;
  ws.close();
  audioRate(16000);
}

// Talk while the pad is held, then play the reply. Call after liveOpen() succeeded.
static void liveTalk(bool (*held)()) {
  audioRate(16000); lwsRate24 = false;
  int16_t tmp[64], buf[512]; size_t n = 0;
  for (int i = 0; i < 6; i++) audioRead(tmp, 64);
  uint32_t start = millis(); lwsMicPeak = 0;
  while (held() && ws.up && !lwsGotAudio && millis() - start < 25000) {
    size_t k = audioRead(tmp, 64);
    for (size_t i = 0; i < k; i++) { buf[n++] = tmp[i]; lwsMicPeak = max(lwsMicPeak, abs((int)tmp[i])); }
    if (n >= 512) { liveSendMic(buf, n); n = 0; }
    ws.step();
  }
  if (n && ws.up && !lwsGotAudio) liveSendMic(buf, n);
  Serial.printf("live: mic done after %lu ms, up=%d\n", (unsigned long)(millis() - start), (int)ws.up);
  Serial.printf("live: mic peak %d (silent below 300)\n", lwsMicPeak);
  if (ws.up && !lwsGotAudio) ws.sendText("{\"realtimeInput\":{\"audioStreamEnd\":true}}");
  if (!lwsGotAudio) { mood = THINKING; if (!lwsHasText) caption = "THINKING..."; }
  liveReceive();
}
static void liveSendText(const String& text) {
  JsonDocument d; d["realtimeInput"]["text"] = text;
  String m; serializeJson(d, m); ws.sendText(m);
}
