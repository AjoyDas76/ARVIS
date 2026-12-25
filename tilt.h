// ---------- tilt control: gyro + accelerometer, direction learned from the player ----------
static struct { float n[3], axis[3], bias[3]; } tcal;     // neutral gravity, "right" direction, gyro offset
static bool tcalOk = false, tcalLoaded = false;
static float tg[3], tw[3];                                // gravity estimate, raw gyro

static bool imuRead(float a[3], float w[3]) {
  Wire.beginTransmission(0x68); Wire.write(0x3B);
  if (Wire.endTransmission(false) || Wire.requestFrom(0x68, 14) != 14) return false;
  int16_t v[7];
  for (int i = 0; i < 7; i++) { int h = Wire.read(); v[i] = (h << 8) | Wire.read(); }
  for (int i = 0; i < 3; i++) { a[i] = v[i] / 16384.0f; w[i] = v[4 + i] / 131.0f * 0.0174533f; }   // g, rad/s
  return true;
}
static void tiltUpdate() {
  static uint32_t last = 0;
  float a[3];
  if (!imuRead(a, tw)) return;
  uint32_t us = micros(); float dt = (us - last) / 1e6f; last = us;
  if (dt > 0.2f) { for (int i = 0; i < 3; i++) tg[i] = a[i]; return; }   // first read after a pause
  float wx_ = tw[0] - tcal.bias[0], wy_ = tw[1] - tcal.bias[1], wz_ = tw[2] - tcal.bias[2];
  float x = tg[0], y = tg[1], z = tg[2];                  // gyro turns the gravity vector at once
  tg[0] += (y * wz_ - z * wy_) * dt; tg[1] += (z * wx_ - x * wz_) * dt; tg[2] += (x * wy_ - y * wx_) * dt;
  float m = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
  float k = (m > 0.85f && m < 1.15f) ? 0.03f : 0.0f;      // ignore the accelerometer while shaking
  for (int i = 0; i < 3; i++) tg[i] += k * (a[i] - tg[i]);
}
static void tiltDir(float out[3]) {
  float m = sqrtf(tg[0] * tg[0] + tg[1] * tg[1] + tg[2] * tg[2]);
  for (int i = 0; i < 3; i++) out[i] = m > 0.1f ? tg[i] / m : 0;
}
static void tiltLoad() {
  if (tcalLoaded) return;
  tcalLoaded = true; tcalOk = prefs.getBytes("tcal", &tcal, sizeof(tcal)) == sizeof(tcal);
}
void tiltForget() { prefs.remove("tcal"); tcal = {}; tcalOk = false; tcalLoaded = true; }

static float tiltRight() {                                // + = tilted right, 0 until calibrated
  tiltLoad(); tiltUpdate();
  if (!tcalOk) return 0;
  float d[3], s = 0; tiltDir(d);
  for (int i = 0; i < 3; i++) s += (d[i] - tcal.n[i]) * tcal.axis[i];
  return s;
}
static void tiltNote(const char* a, const char* b) {
  u8g2.clearBuffer(); u8g2.setFont(u8g2_font_6x10_tf); center(a, 28); center(b, 46); u8g2.sendBuffer();
}
static void tiltCalibrate() {
  tiltNote("Hold still, level", "..."); delay(1200);
  float a[3], w[3], sa[3] = {}, sw[3] = {}; int n = 0;
  for (int i = 0; i < 50; i++) { if (imuRead(a, w)) { for (int j = 0; j < 3; j++) { sa[j] += a[j]; sw[j] += w[j]; } n++; } delay(10); }
  if (!n) return;
  float m = sqrtf(sa[0] * sa[0] + sa[1] * sa[1] + sa[2] * sa[2]);
  for (int j = 0; j < 3; j++) { tcal.n[j] = sa[j] / m; tcal.bias[j] = sw[j] / n; tg[j] = sa[j] / n; }
  tiltNote("Tilt RIGHT", "and hold");
  uint32_t start = millis(), since = 0;
  while (millis() - start < 12000) {
    tiltUpdate();
    float d[3], len = 0; tiltDir(d);
    for (int j = 0; j < 3; j++) { d[j] -= tcal.n[j]; len += d[j] * d[j]; }
    len = sqrtf(len);
    if (len < 0.35f) since = 0;                           // about 20 degrees
    else if (!since) since = millis();
    else if (millis() - since > 500) {
      for (int j = 0; j < 3; j++) tcal.axis[j] = d[j] / len;
      prefs.putBytes("tcal", &tcal, sizeof(tcal)); tcalOk = true;
      tiltNote("OK!", "level it again"); delay(1500); return;
    }
    delay(10);
  }
  tiltNote("Not detected", "try again"); delay(1200);
}
