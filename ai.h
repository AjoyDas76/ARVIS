#pragma once
#include <NetworkClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <mbedtls/base64.h>

extern const uint8_t caStart[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t caEnd[]   asm("_binary_x509_crt_bundle_end");

#define API_HOST "generativelanguage.googleapis.com"
#define REC_CHUNK 4096
#define REC_MAX   40
#define REC_DECIM 2                  // 16 kHz mic -> 8 kHz file (half the upload)
#define REC_KEEP_HEAP 100000         // heap that must stay free for TLS
static uint8_t* rec[REC_MAX];
static int recChunks = 0;
static size_t recBytes = 0;
static String aiError;
static bool ttsBlocked = false;     // set when the daily TTS quota is used up
String contextNow();
static void (*speakStart)() = nullptr;   // called once, right before the first sound plays
struct Act { String name, val, reply, args; float num = 0; };
static Act acts[4];
static int nActs = 0;

static const char TOOLS_JSON[] PROGMEM = R"J({"tools":[{"functionDeclarations":[
{"name":"web_search","description":"Search the web. Use for news, who currently holds an office, sports, prices, or any fact that may have changed.","parameters":{"type":"OBJECT","properties":{"query":{"type":"STRING","description":"short search query in English"},"question":{"type":"STRING","description":"the user's full question, in the user's own language and script"}},"required":["query","question"]}},
{"name":"set_timer","description":"Start a countdown timer shown on the robot screen. Also use for a pomodoro or focus session.","parameters":{"type":"OBJECT","properties":{"minutes":{"type":"NUMBER"},"seconds":{"type":"NUMBER","description":"use for durations given in seconds; added to minutes"},"label":{"type":"STRING","description":"optional short English label, e.g. Pomodoro or Tea"},"reply":{"type":"STRING","description":"short spoken confirmation in the user's language"}},"required":["reply"]}},
{"name":"cancel_timer","description":"Stop the running timer","parameters":{"type":"OBJECT","properties":{"reply":{"type":"STRING"}},"required":["reply"]}},
{"name":"stopwatch","description":"Start, stop or reset the stopwatch and show it","parameters":{"type":"OBJECT","properties":{"action":{"type":"STRING","enum":["start","stop","reset"]},"reply":{"type":"STRING"}},"required":["action","reply"]}},
{"name":"set_reminder","description":"Remind the user after a delay in minutes or seconds: the robot beeps and shows or speaks the message when the time comes","parameters":{"type":"OBJECT","properties":{"minutes":{"type":"NUMBER"},"seconds":{"type":"NUMBER","description":"use for durations given in seconds; added to minutes"},"message":{"type":"STRING","description":"what to remind, short, in the user's language"},"reply":{"type":"STRING"}},"required":["message","reply"]}},
{"name":"cancel_reminders","description":"Cancel all pending reminders","parameters":{"type":"OBJECT","properties":{"reply":{"type":"STRING"}},"required":["reply"]}},
{"name":"set_alarm","description":"Set the daily alarm at a clock time","parameters":{"type":"OBJECT","properties":{"time":{"type":"STRING","description":"24-hour HH:MM"},"reply":{"type":"STRING"}},"required":["time","reply"]}},
{"name":"clear_alarm","description":"Turn the alarm off","parameters":{"type":"OBJECT","properties":{"reply":{"type":"STRING"}},"required":["reply"]}},
{"name":"set_mood","description":"Change the robot face expression","parameters":{"type":"OBJECT","properties":{"mood":{"type":"STRING","enum":["happy","excited","love","thinking","sad","angry","scared","relaxed","dizzy","sleepy","wake","wink","laugh","star","curious","cool","shy","surprised","cry","sneaky","confused","yawn","fly","petted","squish","sneeze","peek","eat","dance","party","boba","rain","love_letter","workout","gamer","physics"]},"reply":{"type":"STRING"}},"required":["mood","reply"]}},
{"name":"add_task","description":"Add an item to the task list","parameters":{"type":"OBJECT","properties":{"task":{"type":"STRING","description":"short task text (under 40 characters) in the language the user spoke: Bengali script for Bangla, English for English. Never write Bangla in English letters"},"reply":{"type":"STRING"}},"required":["task","reply"]}},
{"name":"clear_tasks","description":"Delete all tasks","parameters":{"type":"OBJECT","properties":{"reply":{"type":"STRING"}},"required":["reply"]}},
{"name":"show_screen","description":"Show a screen on the display","parameters":{"type":"OBJECT","properties":{"screen":{"type":"STRING","enum":["face","clock","weather","tasks","timer","stopwatch","games","menu"]},"reply":{"type":"STRING"}},"required":["screen","reply"]}},
{"name":"start_game","description":"Start a game: shooter = space shooting, racer = car racing, breaker = brick breaker","parameters":{"type":"OBJECT","properties":{"game":{"type":"STRING","enum":["shooter","racer","breaker"]},"reply":{"type":"STRING"}},"required":["game","reply"]}},
{"name":"set_volume","description":"Change the speaker volume","parameters":{"type":"OBJECT","properties":{"percent":{"type":"NUMBER","description":"5 to 100"},"direction":{"type":"STRING","enum":["up","down"]},"reply":{"type":"STRING"}},"required":["reply"]}},
{"name":"set_brightness","description":"Change the screen brightness","parameters":{"type":"OBJECT","properties":{"percent":{"type":"NUMBER","description":"5 to 100"},"direction":{"type":"STRING","enum":["up","down"]},"reply":{"type":"STRING"}},"required":["reply"]}},
{"name":"set_city","description":"Set the city used for the weather","parameters":{"type":"OBJECT","properties":{"city":{"type":"STRING","description":"city name in English"},"reply":{"type":"STRING"}},"required":["city","reply"]}},
{"name":"wallpaper","description":"Turn the photo wallpaper mode on or off, or show the next photo","parameters":{"type":"OBJECT","properties":{"action":{"type":"STRING","enum":["on","off","next"]},"reply":{"type":"STRING"}},"required":["action","reply"]}},
{"name":"set_animation","description":"Face animation mode: natural idle life, or play all expressions one after another","parameters":{"type":"OBJECT","properties":{"mode":{"type":"STRING","enum":["natural","all"]},"reply":{"type":"STRING"}},"required":["mode","reply"]}},
{"name":"radio","description":"Turn the FM radio on or off. Use when the user asks to play, start, stop or close the radio or FM","parameters":{"type":"OBJECT","properties":{"action":{"type":"STRING","enum":["on","off"]},"reply":{"type":"STRING"}},"required":["action","reply"]}},
{"name":"display_off","description":"Turn the screen off to sleep","parameters":{"type":"OBJECT","properties":{"reply":{"type":"STRING"}},"required":["reply"]}}
]}]})J";

static String searchKey;                    // TinyFish key, saved from the web page
static String searchQuery, searchQuestion;  // set when the Live model asks for a search
String urlEncode(const String& s);
static void secure(NetworkClientSecure& c);

// Top results as short text; empty on failure. Call only when no other TLS connection is open (RAM).
static String webSearch(const String& query) {
  if (!searchKey.length()) { aiError = "Set search key on web"; return ""; }
  NetworkClientSecure c; secure(c);
  HTTPClient http;
  http.useHTTP10(true); http.setTimeout(10000);
  http.begin(c, "https://api.search.tinyfish.ai/?query=" + urlEncode(query));
  http.addHeader("X-API-Key", searchKey);
  int code = http.GET();
  Serial.printf("search: \"%s\" -> %d\n", query.c_str(), code);
  if (code != 200) { aiError = "Search error " + String(code); http.end(); return ""; }
  JsonDocument f, d;
  f["results"][0]["title"] = true; f["results"][0]["snippet"] = true;
  DeserializationError e = deserializeJson(d, http.getStream(), DeserializationOption::Filter(f));
  http.end();
  String out; int n = 0;
  if (!e) for (JsonObject x : d["results"].as<JsonArray>()) {
    String line = String(x["title"] | "") + ": " + String(x["snippet"] | "");
    out += "- " + line.substring(0, 320) + "\n";
    if (++n == 4) break;
  }
  if (!out.length()) aiError = "No search result";
  return out;
}
static String searchPrompt(const String& question, const String& results) {
  return "Question: " + question + "\nWeb search results:\n" + results +
         "Answer the question from these results, in the language and script of the question. Do not call web_search again.";
}

static void recFree() { for (int i = 0; i < recChunks; i++) free(rec[i]); recChunks = 0; recBytes = 0; }

static void secure(NetworkClientSecure& c) { c.setCACertBundle(caStart, caEnd - caStart); c.setTimeout(20000); }

static void record(bool (*held)()) {
  recFree(); audioRate(16000);
  int16_t tmp[64];
  for (int i = 0; i < 6; i++) audioRead(tmp, 64);          // drop start-up noise
  size_t off = REC_CHUNK;
  uint32_t start = millis();
  bool full = false;
  while (!full && held() && millis() - start < 5000) {
    size_t n = audioRead(tmp, 64);
    for (size_t i = 0; i + REC_DECIM <= n; i += REC_DECIM) {
      int16_t v = REC_DECIM == 2 ? (tmp[i] + tmp[i + 1]) / 2 : tmp[i];
      if (off >= REC_CHUNK) {
        if (recChunks >= REC_MAX || ESP.getFreeHeap() < REC_KEEP_HEAP) { full = true; break; }
        if (!(rec[recChunks] = (uint8_t*)malloc(REC_CHUNK))) { full = true; break; }
        recChunks++; off = 0;
      }
      *(int16_t*)(rec[recChunks - 1] + off) = v; off += 2; recBytes += 2;
    }
  }
  Serial.printf("recorded %u bytes, free heap %u\n", (unsigned)recBytes, (unsigned)ESP.getFreeHeap());
}

static bool sendAll(NetworkClientSecure& c, const uint8_t* p, size_t n) {
  while (n) { size_t w = c.write(p, n); if (!w) return false; p += w; n -= w; }
  return true;
}

// Sends the recording as base64 WAV without building it all in RAM
static bool sendWav(NetworkClientSecure& c) {
  uint8_t h[44] = {'R','I','F','F',0,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,1,0,
                   0,0,0,0, 0,0,0,0, 2,0,16,0,'d','a','t','a',0,0,0,0};
  uint32_t riff = recBytes + 36, data = recBytes, rate = 16000 / REC_DECIM, brate = rate * 2;
  memcpy(h + 4, &riff, 4); memcpy(h + 24, &rate, 4); memcpy(h + 28, &brate, 4); memcpy(h + 40, &data, 4);
  uint8_t in[768]; unsigned char out[1040]; size_t fill = 0, olen;
  auto push = [&](const uint8_t* p, size_t n) {
    while (n) {
      size_t k = min(n, sizeof(in) - fill);
      memcpy(in + fill, p, k); fill += k; p += k; n -= k;
      if (fill == sizeof(in)) {
        mbedtls_base64_encode(out, sizeof(out), &olen, in, fill);
        if (!sendAll(c, out, olen)) return false;
        fill = 0;
      }
    }
    return true;
  };
  if (!push(h, 44)) return false;
  for (size_t left = recBytes, i = 0; left; i++) {
    size_t n = min(left, (size_t)REC_CHUNK);
    if (!push(rec[i], n)) return false;
    left -= n;
  }
  if (fill) { mbedtls_base64_encode(out, sizeof(out), &olen, in, fill); return sendAll(c, out, olen); }
  return true;
}

static String sysPrompt() {
  return String("You are ARVIS, a small friendly AI desktop robot. Reply in the user's language "
                "(Bangla or English), at most two short sentences by default; if the user asks for more detail or a number of sentences or lines, give it, up to six sentences, plain text, no emoji. "
                "If asked who you are, say you are ARVIS, their AI robot. "
                "If asked who made, built or developed you, say Ajoy Das made you (in Bangla: অজয় দাশ). "
                "You control your own body with functions: timer, stopwatch, reminder, alarm, face mood, tasks, screens, games, "
                "volume, brightness, FM radio on/off, weather city, wallpaper, animation mode, screen off. "
                "When the user asks you to DO any of these you MUST call the matching function (several if needed), then confirm briefly. "
                "Never say a task is done unless you called its function. If the user asks for something you have no function for, "
                "say honestly that you cannot do that yet. Timers and reminders accept minutes and seconds: for 'in 10 seconds' set seconds=10, for 'in half an hour' set minutes=30; "
                "for clock times use 24-hour HH:MM computed from the current time below. "
                "If the user says 'after a while' without a duration, ask how many minutes. "
                "For news, who currently holds an office, sports, prices or anything that may have changed, call web_search first. "
                "When adding a task, write the task text in the same language as the user: Bangla in Bengali script, English in English. ") + contextNow();
}

// text == nullptr -> send the recorded voice
static String askGemini(const String& key, const char* text, bool tools = true) {
  String body;
  {                                           // JSON documents are freed here, before TLS needs the RAM
    String sys = sysPrompt();
    JsonDocument q, tl;
    deserializeJson(tl, TOOLS_JSON);
    if (tools) q["tools"] = tl["tools"];
    q["system_instruction"]["parts"][0]["text"] = sys;
    JsonObject part = q["contents"][0]["parts"][0].to<JsonObject>();
    if (text) part["text"] = text;
    else { part["inline_data"]["mime_type"] = "audio/wav"; part["inline_data"]["data"] = "@@"; }
    body.reserve(measureJson(q) + 1);
    serializeJson(q, body);
  }
  size_t headLen = body.length(), tailAt = body.length(), b64 = 0;   // no second copy of the body
  if (!text) {
    headLen = body.indexOf("@@"); tailAt = headLen + 2;
    b64 = 4 * ((recBytes + 44 + 2) / 3);
  }
  NetworkClientSecure c; secure(c);
  Serial.printf("heap before TLS: %u, largest block %u\n", (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
  if (!c.connect(API_HOST, 443)) { char e[80]; c.lastError(e, sizeof(e)); Serial.println(e); aiError = "No connection"; recFree(); return ""; }
  Serial.printf("TLS up, heap %u\n", (unsigned)ESP.getFreeHeap());
  c.printf("POST /v1beta/models/%s:generateContent HTTP/1.0\r\nHost: %s\r\nx-goog-api-key: %s\r\n"
           "Connection: close\r\nContent-Type: application/json\r\nContent-Length: %u\r\n\r\n",
           TEXT_MODEL, API_HOST, key.c_str(), (unsigned)(headLen + b64 + (body.length() - tailAt)));
  bool ok = sendAll(c, (const uint8_t*)body.c_str(), headLen);
  if (ok && !text) ok = sendWav(c) && sendAll(c, (const uint8_t*)body.c_str() + tailAt, body.length() - tailAt);
  recFree(); body = String();
  if (!ok) { char e[80]; c.lastError(e, sizeof(e)); Serial.printf("send failed: %s, heap %u\n", e, (unsigned)ESP.getFreeHeap()); aiError = "Send failed"; return ""; }
  String status = c.readStringUntil('\n');
  if (status.indexOf(" 200") < 0) { aiError = "API error " + status.substring(9, 12); Serial.println(status); return ""; }
  while (c.connected() || c.available()) { String l = c.readStringUntil('\n'); if (l.length() <= 1) break; }
  JsonDocument filter, r;
  JsonObject pf = filter["candidates"][0]["content"]["parts"][0].to<JsonObject>();
  pf["text"] = true; pf["functionCall"] = true;
  if (deserializeJson(r, c, DeserializationOption::Filter(filter))) { aiError = "Bad reply"; return ""; }
  if (tools) nActs = 0;
  String out, sq, sqn;
  for (JsonObject p : r["candidates"][0]["content"]["parts"].as<JsonArray>()) {
    if (p["text"].is<const char*>()) out += p["text"].as<const char*>();
    JsonObject fc = p["functionCall"];
    if (!fc.isNull() && fc["name"] == "web_search") { sq = fc["args"]["query"] | ""; sqn = fc["args"]["question"] | sq.c_str(); }
    else if (!fc.isNull() && nActs < 4) {
      Act& a = acts[nActs++]; JsonObject g = fc["args"];
      a.name = fc["name"] | ""; a.num = g["minutes"] | 0.0f; a.reply = g["reply"] | ""; a.val = ""; a.args = ""; serializeJson(g, a.args);
      for (const char* k : {"time", "mood", "task", "screen", "game"}) if (g[k].is<const char*>()) a.val = g[k].as<const char*>();
      Serial.println("action: " + a.name + " " + a.val + " " + String(a.num));
    }
  }
  if (tools && sq.length()) {                 // free this connection first, then search, then ask again
    r.clear(); c.stop();
    String res = webSearch(sq);
    if (!res.length()) return "";
    String p = searchPrompt(sqn, res);
    return askGemini(key, p.c_str(), false);
  }
  out.trim();
  if (!out.length() && nActs) out = acts[0].reply.length() ? acts[0].reply : String("OK");
  if (!out.length()) aiError = "Empty reply";
  return out;
}

// Streams 24 kHz PCM from Gemini TTS, decoding base64 on the fly (no PSRAM needed)
static bool speak(const String& key, const String& text, void (*frame)()) {
  JsonDocument q;
  q["contents"][0]["role"] = "user";
  q["contents"][0]["parts"][0]["text"] = text;
  q["generationConfig"]["responseModalities"][0] = "AUDIO";
  q["generationConfig"]["speechConfig"]["voiceConfig"]["voice"] = TTS_VOICE;
  String body; serializeJson(q, body);
  NetworkClientSecure c; secure(c);
  HTTPClient http;
  http.useHTTP10(true); http.setTimeout(20000);
  http.begin(c, "https://" API_HOST "/v1beta/models/" TTS_MODEL ":streamGenerateContent?alt=sse");
  http.addHeader("Content-Type", "application/json");
  http.addHeader("x-goog-api-key", key);
  int code = http.POST(body);
  if (code == 429) ttsBlocked = true;
  if (code != 200) { aiError = code == 429 ? "Voice quota over" : "TTS error " + String(code); Serial.println(http.getString()); http.end(); return false; }
  audioRate(24000);
  const char* mark = "\"data\"";
  int m = 0, state = 0;                       // 0 find key, 1 find quote, 2 base64
  char b64[512]; int nb = 0; uint8_t pcm[386]; int carry = 0;
  uint8_t buf[512]; uint32_t last = millis(), drawn = 0; bool started = false;
  while ((c.connected() || c.available()) && millis() - last < 8000) {
    int n = c.read(buf, sizeof(buf));
    if (n <= 0) { delay(2); continue; }
    last = millis();
    for (int i = 0; i < n; i++) {
      char ch = buf[i];
      if (state == 0) { m = ch == mark[m] ? m + 1 : (ch == '"'); if (!mark[m]) { state = 1; m = 0; } }
      else if (state == 1) { if (ch == '"') { state = 2; nb = 0; } }
      else {
        bool end = ch == '"';
        if (!end && ch != '\\') b64[nb++] = ch;
        if (nb == sizeof(b64) || (end && nb)) {
          size_t olen = 0;
          mbedtls_base64_decode(pcm + carry, sizeof(pcm) - carry, &olen, (uint8_t*)b64, nb);
          size_t total = carry + olen;
          if (!started) { started = true; if (speakStart) speakStart(); }   // face + text start together with the voice
          audioPlay((int16_t*)pcm, total / 2);
          carry = total & 1; if (carry) pcm[0] = pcm[total - 1];
          nb = 0;
        }
        if (end) state = 0;
      }
    }
    if (millis() - drawn > 80) { frame(); drawn = millis(); }
  }
  http.end();
  return true;
}
