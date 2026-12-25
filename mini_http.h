#pragma once
// Small HTTP server for the control center. Unlike the stock WebServer it keeps several connections at once,
// so idle "pre-connect" sockets from Chrome no longer block the page for seconds.
// Same handler API as WebServer (arg, header, send, send_P, sendHeader, setContentLength, sendContent).
#ifdef ARDUINO
#include <Arduino.h>
#include <NetworkServer.h>
#include <NetworkClient.h>
#include <functional>
typedef NetworkClient HttpClient;
typedef NetworkServer HttpListener;
#endif

enum HttpMethod { HM_ANY, HM_GET, HM_POST, HM_OTHER };

class MiniServer {
 public:
  typedef std::function<void()> Handler;
  explicit MiniServer(uint16_t port) : listener(port, 6) {}
  void begin() { listener.begin(); }
  void on(const char* uri, Handler h) { addRoute(uri, HM_ANY, h); }
  void on(const char* uri, HttpMethod m, Handler h) { addRoute(uri, m, h); }
  void onNotFound(Handler h) { notFound = h; }
  void setGate(std::function<bool(const String&)> g) { gate = g; }   // called before every handler; returns false after it has sent its own answer (login check)
  void collectHeaders(const char**, size_t) {}
  HttpMethod method() const { return reqMethod; }
  String arg(const String& name) const {
    if (name == "plain") return plain;
    String key = String("&") + name + "=";
    int i = argStr.indexOf(key); if (i < 0) return String();
    int s = i + key.length(), e = argStr.indexOf('&', s); if (e < 0) e = argStr.length();
    return urlDecode(argStr.substring(s, e));
  }
  String header(const String& name) const {
    String key = String("\n") + lower(name) + ":";
    int i = hdrLower.indexOf(key); if (i < 0) return String();
    int s = i + key.length(), e = hdrLower.indexOf('\n', s); if (e < 0) e = hdrLower.length();
    String v = hdrRaw.substring(s, e); v.trim(); return v;
  }
  void sendHeader(const String& k, const String& v) { extra += k + ": " + v + "\r\n"; }
  void setContentLength(size_t n) { fixedLen = (long)n; }
  void send(int code, const char* type, const String& body) { sendRaw(code, type, body.c_str(), body.length()); }
  void send_P(int code, const char* type, const char* body) { sendRaw(code, type, body, strlen(body)); }
  void sendContent(const char* p, size_t n) { writeAll(p, n); }

  void handleClient() {
    for (int k = 0; k < kPool; k++) {                                // take every connection that is waiting
      HttpClient nc = listener.accept();
      if (!nc) break;
      int slot = -1;
      for (int i = 0; i < kPool; i++) if (!pool[i].used) { slot = i; break; }
      if (slot < 0) {                                                // full: drop the oldest connection (prefer ones that sent nothing)
        uint32_t best = 0;
        for (int i = 0; i < kPool; i++) { uint32_t age = millis() - pool[i].t0 + (pool[i].buf.length() == 0 ? 100000UL : 0); if (age >= best) { best = age; slot = i; } }
        pool[slot].c.stop(); pool[slot].used = false;
      }
      pool[slot].c = nc; pool[slot].buf = ""; pool[slot].t0 = millis(); pool[slot].used = true;
    }
    int served = 0;
    for (int i = 0; i < kPool; i++) {
      Conn& cn = pool[i]; if (!cn.used) continue;
      int a = cn.c.available();
      if (a > 0) {
        uint8_t tmp[512]; int n = cn.c.read(tmp, a > 512 ? 512 : a);
        for (int j = 0; j < n; j++) cn.buf += (char)tmp[j];
        if (cn.buf.length() > kMaxReq) { replyAndClose(cn, 413, "too big"); continue; }
      }
      int st = requestState(cn.buf);
      if (st == 1) { if (served < 2) { dispatch(cn); closeConn(cn); served++; } }
      else if (st < 0) replyAndClose(cn, 400, "bad request");
      else if (!cn.c.connected() && cn.c.available() == 0) closeConn(cn);
      else if (millis() - cn.t0 > (cn.buf.length() ? 4000UL : 2500UL)) closeConn(cn);   // idle pre-connects go away quickly
    }
  }

 private:
  static const int kPool = 6;
  static const size_t kMaxReq = 9000;
  struct Route { String uri; HttpMethod m; Handler h; };
  struct Conn { HttpClient c; String buf; uint32_t t0 = 0; bool used = false; };
  HttpListener listener; Conn pool[kPool];
  Route routes[24]; int nRoutes = 0; Handler notFound; std::function<bool(const String&)> gate;
  HttpClient* cur = nullptr; HttpMethod reqMethod = HM_GET;
  String argStr, plain, hdrLower, hdrRaw, extra; long fixedLen = -1; bool sent = false;

  void addRoute(const char* uri, HttpMethod m, Handler h) { if (nRoutes < 24) { routes[nRoutes].uri = uri; routes[nRoutes].m = m; routes[nRoutes].h = h; nRoutes++; } }
  static String lower(String s) { s.toLowerCase(); return s; }
  static String urlDecode(const String& s) {
    String o; for (unsigned i = 0; i < s.length(); i++) {
      char c = s[i];
      if (c == '+') o += ' ';
      else if (c == '%' && i + 2 < s.length() + 0 && isxdigit(s[i + 1]) && isxdigit(s[i + 2])) { char h[3] = {s[i + 1], s[i + 2], 0}; o += (char)strtol(h, nullptr, 16); i += 2; }
      else o += c;
    }
    return o;
  }
  // 0 = need more data, 1 = complete, -1 = bad
  int requestState(const String& b) {
    int he = b.indexOf("\r\n\r\n");
    if (he < 0) return b.length() > 4000 ? -1 : 0;
    String head = lower(b.substring(0, he)); int cl = 0;
    int i = head.indexOf("\ncontent-length:");
    if (i >= 0) { int e = head.indexOf('\n', i + 1); if (e < 0) e = head.length(); cl = head.substring(i + 16, e).toInt(); }
    if (cl < 0 || cl > 8000) return -1;
    return (int)b.length() - (he + 4) >= cl ? 1 : 0;
  }
  void closeConn(Conn& cn) { cn.c.stop(); cn.used = false; cn.buf = ""; }
  void replyAndClose(Conn& cn, int code, const char* msg) { cur = &cn.c; extra = ""; fixedLen = -1; sendRaw(code, "text/plain", msg, strlen(msg)); closeConn(cn); }
  static const char* statusText(int c) {
    switch (c) { case 200: return "OK"; case 302: return "Found"; case 400: return "Bad Request"; case 403: return "Forbidden"; case 401: return "Unauthorized"; case 404: return "Not Found"; case 429: return "Too Many Requests"; case 413: return "Payload Too Large"; default: return "Error"; }
  }
  bool writeAll(const char* p, size_t n) {
    uint32_t t = millis();
    while (n) {
      size_t w = cur->write((const uint8_t*)p, n > 1436 ? 1436 : n);
      if (w == 0) { if (millis() - t > 4000 || !cur->connected()) return false; delay(2); continue; }
      p += w; n -= w; t = millis();
    }
    return true;
  }
  void sendRaw(int code, const char* type, const char* body, size_t n) {
    char h[160];
    snprintf(h, sizeof(h), "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %ld\r\nConnection: close\r\n", code, statusText(code), type, fixedLen >= 0 ? fixedLen : (long)n);
    String head = String(h) + extra + "\r\n"; sent = true;
    if (!writeAll(head.c_str(), head.length())) return;
    if (n) writeAll(body, n);
  }
  void dispatch(Conn& cn) {
    String& b = cn.buf; int he = b.indexOf("\r\n\r\n");
    int le = b.indexOf("\r\n"); String line = b.substring(0, le);
    int sp1 = line.indexOf(' '), sp2 = line.indexOf(' ', sp1 + 1);
    String m = line.substring(0, sp1), uri = line.substring(sp1 + 1, sp2 > 0 ? sp2 : line.length());
    reqMethod = m == "GET" ? HM_GET : m == "POST" ? HM_POST : HM_OTHER;
    String path = uri, query; int q = uri.indexOf('?'); if (q >= 0) { path = uri.substring(0, q); query = uri.substring(q + 1); }
    hdrRaw = String("\n") + b.substring(le + 2, he); hdrLower = lower(hdrRaw);
    String body = b.substring(he + 4);
    argStr = String("&") + query; plain = "";
    if (hdrLower.indexOf("application/x-www-form-urlencoded") >= 0) argStr += String("&") + body; else plain = body;
    argStr += "&";
    cur = &cn.c; extra = ""; fixedLen = -1; sent = false;
    if (gate && !gate(path)) { if (!sent) send(403, "text/plain", "forbidden"); return; }
    for (int i = 0; i < nRoutes; i++) if (routes[i].uri == path && (routes[i].m == HM_ANY || routes[i].m == reqMethod)) { routes[i].h(); if (!sent) send(500, "text/plain", "no response"); return; }
    if (notFound) notFound(); else send(404, "text/plain", "Not found");
    if (!sent) send(404, "text/plain", "Not found");
  }
};
