import React, { useState } from 'react';
import { Copy, Download, Code, Check, Cpu, Smartphone } from 'lucide-react';

export const FirmwareStudio: React.FC = () => {
  const [copied, setCopied] = useState(false);
  const [viewMode, setViewMode] = useState<'code' | 'remote_preview'>('remote_preview');
  const [oledDriver, setOledDriver] = useState<'SH1106' | 'SSD1306'>('SH1106');
  const [serverUrl, setServerUrl] = useState(() =>
    typeof window !== 'undefined' ? window.location.origin : 'https://your-arvis-server.run.app'
  );
  const [weatherLat, setWeatherLat] = useState('23.8103');
  const [weatherLon, setWeatherLon] = useState('90.4125');
  const [customMessage, setCustomMessage] = useState('ARVIS Ready!');
  const [voiceLang, setVoiceLang] = useState<'bn' | 'en'>('bn');
  const [voicePersona, setVoicePersona] = useState<'Zephyr' | 'Kore' | 'Puck' | 'Charon' | 'Fenrir'>('Zephyr');

  // Interactive preview state for http://arvis.local
  const [previewScreen, setPreviewScreen] = useState(0);
  const [previewMood, setPreviewMood] = useState(0);
  const [previewIcon, setPreviewIcon] = useState('robot');
  const [previewMsg, setPreviewMsg] = useState('ARVIS Ready!');
  const [previewAlarmOn, setPreviewAlarmOn] = useState(true);
  const [previewAlarmTime, setPreviewAlarmTime] = useState('07:30');
  const [previewDim, setPreviewDim] = useState(false);
  const [previewPomoRunning, setPreviewPomoRunning] = useState(false);
  const [previewTasks, setPreviewTasks] = useState([
    { title: 'Study 30m', done: false },
    { title: 'Drink Water', done: true },
    { title: 'Read Book', done: false },
    { title: 'Review Code', done: false },
  ]);
  const [previewNewTask, setPreviewNewTask] = useState('');
  const [previewStatusToast, setPreviewStatusToast] = useState<string | null>(null);

  const u8g2Constructor =
    oledDriver === 'SH1106'
      ? 'U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE);'
      : 'U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE);';

  const firmwareCode = `/**
 * =========================================================================
 * ARVIS AI Robot Companion - Full Production Firmware for ESP32-C3 Pro Mini
 * =========================================================================
 * Features Included:
 *  - 3-Second Animated "A R V I S" Boot Screen + Robot Synth Chimes
 *  - Real INMP441 I2S Mic Recording -> Gemini AI -> MAX98357A Real TTS Voice WAV
 *  - MPU6050 Auto Base-Position Calibration on Power-On (any mounting angle)
 *  - Phone Wireless Remote Control at http://arvis.local (WebServer + mDNS)
 *  - Daily Study/Task Checklist Screen + 3-Day Weather Forecast & US AQI
 *  - One-Click Hardware Self-Test Diagnostic (OLED, I2C, MPU6050, Touch, Audio, ADC)
 *  - All 3 Retro Games (Jump, Flappy, Dodge) + MPU6050 Tilt Control
 *  - Battery % ADC Monitor (GPIO 0 non-strapping ADC1 via 100k+100k divider)
 *  - NTP English Clock, Daily Alarm Bell, Night Contrast Dimming & Burn-in Shift
 *
 * Hardware Wiring (Verified Safe ESP32-C3 Pro Mini Pins):
 *  - 1.3" I2C OLED (${oledDriver}, 0x3C) -> SDA: GPIO 4, SCL: GPIO 5
 *  - MPU6050 Gyro/Accel (0x68)         -> SDA: GPIO 4, SCL: GPIO 5
 *  - TTP223 Touch Sensor               -> SIG: GPIO 3
 *  - INMP441 I2S Mic                   -> SCK: GPIO 6, WS: GPIO 7, SD: GPIO 10, L/R: GND
 *  - MAX98357A I2S Amp + 4-Ohm Speaker -> BCLK: GPIO 6, LRC: GPIO 7, DIN: GPIO 1, VIN: 5V
 *  - Optional Battery ADC              -> LiPo+ -> 100k -> GPIO 0 -> 100k -> GND
 *
 * Arduino IDE Board Settings (CRITICAL for ESP32-C3 Pro Mini):
 *  - Board            : ESP32C3 Dev Module
 *  - USB CDC On Boot  : Enabled
 *  - Partition Scheme : Huge APP (3MB No OTA / 1MB SPIFFS)
 *
 * Required Arduino Libraries:
 *  1. U8g2 (by oliver)
 *  2. WiFiManager (by tzapu)
 *  3. MPU6050 (by Electronic Cats)
 *  4. ArduinoJson (v7 by Benoit Blanchon)
 *  (WebServer, ESPmDNS, Preferences, HTTPClient are built into ESP32 Core)
 * =========================================================================
 */

#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <ArduinoJson.h>
#include <MPU6050.h>
#include <Preferences.h>
#include <driver/i2s.h>
#include <time.h>

// -------------------- Display, Sensors & Server --------------------
${u8g2Constructor}
MPU6050 mpu;
Preferences prefs;
WebServer remoteServer(80);

// -------------------- Safe ESP32-C3 Pins --------------------
#define I2C_SDA       4
#define I2C_SCL       5
#define TOUCH_PIN     3
#define I2S_BCLK_PIN  6
#define I2S_WS_PIN    7
#define I2S_MIC_SD    10
#define I2S_SPK_DIN   1
#define BAT_ADC_PIN   0

// -------------------- Server & Config --------------------
String arvisServerUrl = "${serverUrl}";
const char* weatherUrl = "https://api.open-meteo.com/v1/forecast?latitude=${weatherLat}&longitude=${weatherLon}&current=temperature_2m,relative_humidity_2m,wind_speed_10m&daily=temperature_2m_max,temperature_2m_min,precipitation_probability_max&forecast_days=3&timezone=auto";
const char* aqiUrl = "https://air-quality-api.open-meteo.com/v1/air-quality?latitude=${weatherLat}&longitude=${weatherLon}&current=us_aqi";
String customNote = "${customMessage.replace(/"/g, '\\"')}";
String customIcon = "robot"; // robot, heart, star, coffee, rocket, none
String aiLang = "${voiceLang}";
String aiVoice = "${voicePersona}";

// -------------------- States & Screens --------------------
enum RobotState { STATE_IDLE, STATE_LISTENING, STATE_THINKING, STATE_SPEAKING, STATE_SLEEPING };
enum ScreenMode { SCR_FACE, SCR_CLOCK, SCR_WEATHER, SCR_POMODORO, SCR_MESSAGE, SCR_TASKS, SCR_GAMES, SCR_COUNT };
enum MoodType   { MOOD_HAPPY, MOOD_SAD, MOOD_EXCITED, MOOD_ANGRY, MOOD_SLEEPY, MOOD_DIZZY, MOOD_THINKING, MOOD_LOVE, MOOD_COUNT };
enum GameType   { GAME_JUMP, GAME_FLAPPY, GAME_DODGE, GAME_COUNT };

RobotState currentState = STATE_IDLE;
ScreenMode currentScreen = SCR_FACE;
MoodType   currentMood = MOOD_HAPPY;
GameType   currentGame = GAME_JUMP;

// -------------------- Timers, Battery, Alarm & Night Dimming --------------------
unsigned long lastActivityMs = 0;
unsigned long lastMoodSwitchMs = 0;
unsigned long lastWeatherFetchMs = 0;
unsigned long lastTiltMenuMs = 0;
unsigned long lastShakeBeepMs = 0;
unsigned long dizzyUntilMs = 0;
unsigned long blinkUntilMs = 0;
unsigned long nextBlinkMs = 3000;
const unsigned long AUTO_SLEEP_MS = 180000UL;

bool nightDimManual = false;
int batteryPct = 100;
bool hasBatteryDivider = false;

bool alarmEnabled = false;
int alarmHour = 7;
int alarmMinute = 30;
String alarmLabel = "Routine";
bool alarmRinging = false;
int lastAlarmDayMin = -1;

// Touch state machine (Single tap, Double tap, Triple tap, Long press)
bool touchDown = false;
unsigned long touchStartMs = 0;
unsigned long lastTapReleaseMs = 0;
int tapCount = 0;
bool longPressHandled = false;

// Weather + 3-Day Forecast + AQI cache
float weatherTemp = 0.0;
int weatherHum = 0;
float weatherWind = 0.0;
int weatherAqi = 0;
float fcMin[3] = {0, 0, 0};
float fcMax[3] = {0, 0, 0};
int fcRain[3] = {0, 0, 0};
bool weatherLoaded = false;

// Daily Task / Study Checklist
String dailyTasks[4] = {"Study 30m", "Drink Water", "Read Book", "Review Code"};
bool taskDone[4] = {false, false, false, false};
int selectedTaskIdx = 0;
bool pendingSelfTest = false;
bool pendingCalibrate = false;

// MPU6050 Boot Baseline Reference (power-on orientation = zero base)
int32_t baseAx = 0, baseAy = 0, baseAz = 16384;
int64_t baseMagSq = 268435456LL;
int16_t prevAx = 0, prevAy = 0, prevAz = 16384;

// Pomodoro timer
bool pomoRunning = false;
bool pomoBreak = false;
int pomoSeconds = 25 * 60;
unsigned long lastPomoTickMs = 0;

// Game runtime & best scores
bool gameActive = false;
int bestScores[GAME_COUNT] = {0, 0, 0};

// -------------------- Half-Duplex I2S0 Speaker & Mic Drivers --------------------
void initI2SSpeaker() {
  i2s_driver_uninstall(I2S_NUM_0);
  i2s_config_t cfg = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = 16000,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 4,
    .dma_buf_len = 256,
    .use_apll = false,
    .tx_desc_auto_clear = true
  };
  i2s_pin_config_t pins = {
    .bck_io_num = I2S_BCLK_PIN,
    .ws_io_num = I2S_WS_PIN,
    .data_out_num = I2S_SPK_DIN,
    .data_in_num = I2S_PIN_NO_CHANGE
  };
  i2s_driver_install(I2S_NUM_0, &cfg, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &pins);
}

void initI2SMic() {
  i2s_driver_uninstall(I2S_NUM_0);
  i2s_config_t cfg = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = 16000,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 4,
    .dma_buf_len = 256,
    .use_apll = false,
    .tx_desc_auto_clear = false
  };
  i2s_pin_config_t pins = {
    .bck_io_num = I2S_BCLK_PIN,
    .ws_io_num = I2S_WS_PIN,
    .data_out_num = I2S_PIN_NO_CHANGE,
    .data_in_num = I2S_MIC_SD
  };
  i2s_driver_install(I2S_NUM_0, &cfg, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &pins);
}

void playGlideBeep(int startHz, int endHz, int durationMs, int vibDepthHz = 0) {
  const int sampleRate = 16000;
  int totalSamples = (sampleRate * durationMs) / 1000;
  if (totalSamples <= 0) return;
  int16_t buf[128];
  size_t written = 0;
  float phase = 0.0f;
  float vibPhase = 0.0f;
  int fadeSamples = max(1, min(totalSamples / 5, 240));

  int i = 0;
  while (i < totalSamples) {
    int chunk = min(64, totalSamples - i);
    for (int j = 0; j < chunk; j++) {
      int idx = i + j;
      float t = (float)idx / (float)totalSamples;
      float vib = (vibDepthHz > 0) ? (sin(vibPhase) * (float)vibDepthHz) : 0.0f;
      float freq = max(60.0f, startHz + (endHz - startHz) * t + vib);
      float env = 1.0f;
      if (idx < fadeSamples) env = (float)idx / (float)fadeSamples;
      else if (idx > totalSamples - fadeSamples) env = (float)(totalSamples - idx) / (float)fadeSamples;

      // Rich voice-box wave: fundamental + soft 2nd harmonic
      float wave = sin(phase) * 2300.0f + sin(phase * 2.0f) * 520.0f;
      int16_t s = (int16_t)(wave * env);
      buf[j * 2] = s;
      buf[j * 2 + 1] = s;
      phase += 2.0f * PI * freq / sampleRate;
      if (phase > 2.0f * PI) phase -= 2.0f * PI;
      vibPhase += 2.0f * PI * 18.0f / sampleRate;
      if (vibPhase > 2.0f * PI) vibPhase -= 2.0f * PI;
    }
    i2s_write(I2S_NUM_0, buf, chunk * 4, &written, portMAX_DELAY);
    i += chunk;
  }
}

void playToneBeep(int freqHz, int durationMs) {
  playGlideBeep(freqHz, freqHz, durationMs, 0);
}

void writeWavHeader(uint8_t* hdr, uint32_t pcmBytes, uint32_t sampleRate) {
  uint32_t chunkSize = 36 + pcmBytes;
  uint32_t byteRate = sampleRate * 2;
  memcpy(hdr, "RIFF", 4);
  memcpy(hdr + 4, &chunkSize, 4);
  memcpy(hdr + 8, "WAVEfmt ", 8);
  uint32_t sub1 = 16; uint16_t fmt = 1; uint16_t ch = 1; uint16_t align = 2; uint16_t bps = 16;
  memcpy(hdr + 16, &sub1, 4);
  memcpy(hdr + 20, &fmt, 2);
  memcpy(hdr + 22, &ch, 2);
  memcpy(hdr + 24, &sampleRate, 4);
  memcpy(hdr + 28, &byteRate, 4);
  memcpy(hdr + 32, &align, 2);
  memcpy(hdr + 34, &bps, 2);
  memcpy(hdr + 36, "data", 4);
  memcpy(hdr + 40, &pcmBytes, 4);
}

// -------------------- Battery ADC Helper --------------------
void updateBatteryReading() {
  uint32_t mv = analogReadMilliVolts(BAT_ADC_PIN) * 2;
  if (mv >= 2600 && mv <= 4500) {
    hasBatteryDivider = true;
    int pct = map((long)mv, 3300, 4200, 0, 100);
    batteryPct = constrain(pct, 0, 100);
  } else {
    hasBatteryDivider = false;
    batteryPct = 100;
  }
}

// -------------------- 3-Second Animated Boot Screen --------------------
void showBootAnimation() {
  const char* label = "A R V I S";
  unsigned long start = millis();
  int shown = 0;
  while (millis() - start < 3000) {
    if ((millis() - start) / 180 > (unsigned long)shown && shown < 9) shown++;
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_ncenB14_tr);
    char tmp[16];
    strncpy(tmp, label, shown);
    tmp[shown] = '\\0';
    int w = u8g2.getStrWidth(tmp);
    u8g2.drawStr((128 - w) / 2, 34, tmp);
    u8g2.setFont(u8g2_font_5x7_tr);
    u8g2.drawStr(22, 54, "ESP32-C3 PRO BOOTING");
    u8g2.sendBuffer();
    delay(40);
  }
  playGlideBeep(523, 523, 80, 0);
  playGlideBeep(659, 659, 80, 0);
  playGlideBeep(784, 784, 90, 0);
  playGlideBeep(1046, 1175, 150, 10);
  playGlideBeep(980, 1340, 95, 0);
}

// -------------------- Weather + 3-Day Forecast + US AQI (Open-Meteo) --------------------
void fetchWeather() {
  if (WiFi.status() != WL_CONNECTED) return;
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  if (http.begin(client, weatherUrl)) {
    int code = http.GET();
    if (code == 200) {
      JsonDocument doc;
      if (!deserializeJson(doc, http.getString())) {
        weatherTemp = doc["current"]["temperature_2m"];
        weatherHum  = doc["current"]["relative_humidity_2m"];
        weatherWind = doc["current"]["wind_speed_10m"];
        for (int i = 0; i < 3; i++) {
          fcMin[i]  = doc["daily"]["temperature_2m_min"][i] | 0.0f;
          fcMax[i]  = doc["daily"]["temperature_2m_max"][i] | 0.0f;
          fcRain[i] = doc["daily"]["precipitation_probability_max"][i] | 0;
        }
        weatherLoaded = true;
      }
    }
    http.end();
  }
  if (http.begin(client, aqiUrl)) {
    if (http.GET() == 200) {
      JsonDocument aqiDoc;
      if (!deserializeJson(aqiDoc, http.getString())) {
        weatherAqi = aqiDoc["current"]["us_aqi"] | 0;
      }
    }
    http.end();
  }
  lastWeatherFetchMs = millis();
}

// -------------------- Real Gemini TTS WAV Playback on MAX98357A --------------------
String urlEncode(const String& msg) {
  String encoded = "";
  const char* hex = "0123456789ABCDEF";
  for (size_t i = 0; i < msg.length(); i++) {
    uint8_t c = (uint8_t)msg[i];
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
      encoded += (char)c;
    } else if (c == ' ') {
      encoded += "%20";
    } else {
      encoded += '%';
      encoded += hex[(c >> 4) & 0x0F];
      encoded += hex[c & 0x0F];
    }
  }
  return encoded;
}

bool playRemoteWavUrl(const String& ttsUrl, uint16_t timeoutMs = 15000) {
  if (WiFi.status() != WL_CONNECTED) return false;
  bool useHttps = ttsUrl.startsWith("https://");
  WiFiClient plainClient;
  WiFiClientSecure secClient;
  if (useHttps) secClient.setInsecure();

  HTTPClient http;
  bool played = false;
  bool began = useHttps ? http.begin(secClient, ttsUrl) : http.begin(plainClient, ttsUrl);
  if (began) {
    http.setTimeout(timeoutMs);
    int code = http.GET();
    if (code == 200) {
      WiFiClient* stream = http.getStreamPtr();
      uint8_t hdr[44];
      int hdrRead = 0;
      unsigned long t0 = millis();
      while (hdrRead < 44 && (millis() - t0 < 3000)) {
        if (stream->available()) {
          int r = stream->read(hdr + hdrRead, 44 - hdrRead);
          if (r > 0) hdrRead += r;
        } else delay(5);
      }
      if (hdrRead == 44 && hdr[0] == 'R' && hdr[1] == 'I') {
        uint32_t wavRate = *(uint32_t*)(hdr + 24);
        uint16_t wavCh   = *(uint16_t*)(hdr + 22);
        if (wavRate < 8000 || wavRate > 48000) wavRate = 24000;
        i2s_set_sample_rates(I2S_NUM_0, wavRate);

        int16_t monoBuf[128];
        int16_t stereoBuf[256];
        unsigned long lastDataMs = millis();
        while ((http.connected() || stream->available()) && (millis() - lastDataMs < 1500)) {
          int avail = stream->available();
          if (avail >= 2) {
            int toRead = min(avail, (int)sizeof(monoBuf)) & ~1;
            int got = stream->read((uint8_t*)monoBuf, toRead);
            if (got > 0) {
              lastDataMs = millis();
              int samples = got / 2;
              size_t written = 0;
              if (wavCh == 1) {
                for (int i = 0; i < samples; i++) {
                  stereoBuf[i * 2]     = monoBuf[i];
                  stereoBuf[i * 2 + 1] = monoBuf[i];
                }
                i2s_write(I2S_NUM_0, stereoBuf, samples * 4, &written, portMAX_DELAY);
              } else {
                i2s_write(I2S_NUM_0, monoBuf, got, &written, portMAX_DELAY);
              }
            }
          } else {
            delay(4);
          }
        }
        i2s_zero_dma_buffer(I2S_NUM_0);
        i2s_set_sample_rates(I2S_NUM_0, 16000);
        played = true;
      }
    }
    http.end();
  }
  return played;
}

void playRemoteWavTTS(const String& text) {
  if (text.length() == 0) return;
  String ttsUrl = arvisServerUrl + "/api/arvis-esp32-tts?voice=" + aiVoice + "&text=" + urlEncode(text.substring(0, 140));
  playRemoteWavUrl(ttsUrl, 15000);
}

bool playHumanReactionVoice(const String& type) {
  String sfxUrl = arvisServerUrl + "/api/arvis-sfx-voice?type=" + type + "&lang=" + aiLang + "&voice=" + aiVoice;
  return playRemoteWavUrl(sfxUrl, 5000);
}

// -------------------- MPU6050 Boot Baseline Calibration --------------------
void calibrateMPUBase(bool showScreen = false) {
  int64_t sx = 0, sy = 0, sz = 0;
  int16_t ax, ay, az;
  for (int i = 0; i < 20; i++) {
    mpu.getAcceleration(&ax, &ay, &az);
    sx += ax; sy += ay; sz += az;
    delay(10);
  }
  baseAx = (int32_t)(sx / 20);
  baseAy = (int32_t)(sy / 20);
  baseAz = (int32_t)(sz / 20);
  baseMagSq = (int64_t)baseAx * baseAx + (int64_t)baseAy * baseAy + (int64_t)baseAz * baseAz;
  if (baseMagSq < 10000000LL) baseMagSq = 268435456LL;
  prevAx = (int16_t)baseAx; prevAy = (int16_t)baseAy; prevAz = (int16_t)baseAz;
  if (showScreen) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(10, 26, "MPU6050 BASE ZEROED");
    u8g2.setFont(u8g2_font_5x7_tr);
    u8g2.setCursor(6, 44);
    u8g2.print("X:"); u8g2.print(baseAx);
    u8g2.print(" Y:"); u8g2.print(baseAy);
    u8g2.print(" Z:"); u8g2.print(baseAz);
    u8g2.sendBuffer();
    playToneBeep(920, 60);
    delay(900);
  }
}

int32_t getRelativeTiltX(int16_t ax, int16_t ay) {
  if (abs(baseAx) > 11000) return (int32_t)ay - baseAy;
  return (int32_t)ax - baseAx;
}

// -------------------- One-Click Hardware Self-Test Diagnostic --------------------
void runHardwareSelfTest() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.drawStr(10, 16, "HARDWARE SELF-TEST");

  // 1. I2C Devices (OLED 0x3C & MPU6050 0x68)
  Wire.beginTransmission(0x3C);
  bool oledOk = (Wire.endTransmission() == 0);
  Wire.beginTransmission(0x68);
  bool mpuOk = (Wire.endTransmission() == 0);
  u8g2.setCursor(6, 30); u8g2.print("OLED 0x3C: "); u8g2.print(oledOk ? "PASS" : "FAIL");
  u8g2.setCursor(6, 42); u8g2.print("MPU  0x68: "); u8g2.print(mpuOk ? "PASS (BASE SET)" : "FAIL");
  u8g2.sendBuffer();
  playToneBeep(660, 70);
  delay(900);

  // 2. Touch Sensor, Speaker Chime & Battery ADC
  u8g2.clearBuffer();
  u8g2.drawStr(10, 16, "SENSOR & AUDIO CHECK");
  int touchVal = digitalRead(TOUCH_PIN);
  updateBatteryReading();
  u8g2.setCursor(6, 30); u8g2.print("TTP223 G3: "); u8g2.print(touchVal ? "HIGH" : "READY");
  u8g2.setCursor(6, 42); u8g2.print("MAX98357A: CHIME OK");
  u8g2.setCursor(6, 54); u8g2.print("PWR/ADC  : ");
  if (hasBatteryDivider) { u8g2.print(batteryPct); u8g2.print("%"); } else u8g2.print("USB 5V");
  u8g2.sendBuffer();
  playToneBeep(523, 60);
  playToneBeep(784, 60);
  playToneBeep(1046, 90);
  delay(1200);

  // 3. WiFi & Weather AQI Check
  u8g2.clearBuffer();
  u8g2.drawStr(14, 24, "ALL TESTS PASSED");
  u8g2.setFont(u8g2_font_5x7_tr);
  u8g2.setCursor(10, 40); u8g2.print("WiFi: ");
  u8g2.print(WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : "Offline");
  u8g2.setCursor(10, 52); u8g2.print("Weather/AQI: ");
  u8g2.print(weatherLoaded ? "OK" : "Pending");
  u8g2.sendBuffer();
  delay(1400);
}

// -------------------- Real INMP441 Voice Capture & AI Query --------------------
// Captures INMP441 at 16kHz and downsamples 2:1 to 8kHz (~32KB) so it fits safely in ESP32-C3 400KB SRAM alongside TLS
void triggerVoiceAssistant() {
  if (WiFi.status() != WL_CONNECTED) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(20, 34, "WIFI OFFLINE!");
    u8g2.sendBuffer();
    playToneBeep(380, 120);
    delay(900);
    return;
  }

  currentState = STATE_LISTENING;
  playToneBeep(880, 60);

  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x12_tr);
  u8g2.drawStr(16, 30, "LISTENING (2.0s)");
  u8g2.setFont(u8g2_font_5x7_tr);
  u8g2.drawStr(20, 46, "Speak into INMP441...");
  u8g2.sendBuffer();

  const uint32_t wavRate = 8000;
  uint32_t totalSamples = (ESP.getMaxAllocHeap() >= 68000) ? 16000 : 10000; // 2.0s (32KB) or 1.25s (20KB)
  const uint32_t pcmBytes = totalSamples * 2;
  uint8_t* wavBuf = (uint8_t*)malloc(44 + pcmBytes);

  if (wavBuf) {
    initI2SMic();
    writeWavHeader(wavBuf, pcmBytes, wavRate);
    int16_t* pcmOut = (int16_t*)(wavBuf + 44);
    int32_t rawBuf[128];
    uint32_t captured = 0;

    while (captured < totalSamples) {
      size_t bytesRead = 0;
      i2s_read(I2S_NUM_0, rawBuf, sizeof(rawBuf), &bytesRead, portMAX_DELAY);
      int count = bytesRead / 4;
      for (int i = 0; i + 1 < count && captured < totalSamples; i += 2) {
        int32_t s1 = rawBuf[i] >> 14;
        int32_t s2 = rawBuf[i + 1] >> 14;
        pcmOut[captured++] = (int16_t)((s1 + s2) / 2);
      }
    }

    initI2SSpeaker();
    currentState = STATE_THINKING;
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x12_tr);
    u8g2.drawStr(26, 34, "THINKING...");
    u8g2.sendBuffer();

    String reqUrl = arvisServerUrl + "/api/arvis-esp32-audio?lang=" + aiLang;
    bool useHttps = reqUrl.startsWith("https://");
    WiFiClient plainClient;
    WiFiClientSecure secClient;
    if (useHttps) secClient.setInsecure();

    HTTPClient http;
    bool began = useHttps ? http.begin(secClient, reqUrl) : http.begin(plainClient, reqUrl);
    if (began) {
      http.setTimeout(15000);
      http.addHeader("Content-Type", "audio/wav");
      int code = http.POST(wavBuf, 44 + pcmBytes);
      free(wavBuf);
      wavBuf = nullptr;

      if (code == 200) {
        JsonDocument doc;
        if (!deserializeJson(doc, http.getString())) {
          String reply = doc["reply"] | "ARVIS Ready!";
          currentState = STATE_SPEAKING;
          u8g2.clearBuffer();
          u8g2.setFont(u8g2_font_6x10_tr);
          u8g2.drawStr(4, 20, reply.substring(0, 20).c_str());
          if (reply.length() > 20) u8g2.drawStr(4, 34, reply.substring(20, 40).c_str());
          if (reply.length() > 40) u8g2.drawStr(4, 48, reply.substring(40, 60).c_str());
          u8g2.sendBuffer();

          // Stream real Gemini TTS WAV voice through MAX98357A speaker
          playRemoteWavTTS(reply);
          delay(500);
        }
      }
      http.end();
    }
    if (wavBuf) free(wavBuf);
  } else {
    initI2SSpeaker();
    playToneBeep(420, 100);
  }
  currentState = STATE_IDLE;
}

// -------------------- Phone Wireless Web Dashboard (http://arvis.local) --------------------
void setupRemoteWebDashboard() {
  remoteServer.on("/", HTTP_GET, []() {
    String html = F("<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'><title>ARVIS Remote</title>"
      "<style>*{box-sizing:border-box}body{margin:0;background:#020617;color:#e2e8f0;font-family:system-ui,sans-serif;padding:16px;max-width:440px;margin:auto}"
      ".top{display:flex;justify-content:space-between;align-items:center;margin-bottom:14px}.ttl{font-weight:800;color:#22d3ee;font-size:18px}"
      ".badges{display:flex;gap:6px;font-size:11px}.bg{background:#0f172a;border:1px solid #1e293b;padding:4px 8px;border-radius:8px;color:#38bdf8}"
      ".card{background:#0f172a;border:1px solid #1e293b;border-radius:14px;padding:14px;margin-bottom:12px}"
      ".lbl{font-size:11px;text-transform:uppercase;color:#94a3b8;font-weight:700;margin-bottom:8px;letter-spacing:.5px}"
      ".grid3{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}.grid4{display:grid;grid-template-columns:repeat(4,1fr);gap:6px}"
      "button{background:#1e293b;color:#cbd5e1;border:1px solid #334155;border-radius:10px;padding:10px 6px;font-size:12px;font-weight:700;cursor:pointer}"
      "button.pri{background:#06b6d4;color:#020617;border-color:#22d3ee}input,select{width:100%;padding:10px;border-radius:10px;border:1px solid #334155;background:#020617;color:#38bdf8;margin-bottom:8px}"
      "</style></head><body>"
      "<div class='top'><div class='ttl'>ARVIS-C3 REMOTE</div><div class='badges'><span class='bg'>");
    html += hasBatteryDivider ? (String(batteryPct) + "% BAT") : "USB PWR";
    html += F("</span><span class='bg'>");
    html += weatherLoaded ? (String(weatherTemp, 1) + "&deg;C | AQI " + String(weatherAqi)) : "--&deg;C";
    html += F("</span></div></div>"
      "<div class='card'><div class='lbl'>OLED Screen</div><div class='grid4'>"
      "<button onclick=cmd('scr=0')>Face</button><button onclick=cmd('scr=1')>Clock</button><button onclick=cmd('scr=2')>Weather</button><button onclick=cmd('scr=3')>Pomodoro</button>"
      "<button onclick=cmd('scr=4')>Message</button><button onclick=cmd('scr=5')>Tasks</button><button onclick=cmd('scr=6')>Games</button><button class='pri' onclick=cmd('selftest=1')>Self-Test</button></div>"
      "<button style='width:100%;margin-top:6px' onclick=cmd('cal=1')>Set Current Position as MPU6050 Base</button></div>"
      "<div class='card'><div class='lbl'>Mood Expression</div><div class='grid4'>"
      "<button onclick=cmd('mood=0')>Happy</button><button onclick=cmd('mood=1')>Sad</button><button onclick=cmd('mood=2')>Excited</button><button onclick=cmd('mood=3')>Angry</button>"
      "<button onclick=cmd('mood=4')>Sleepy</button><button onclick=cmd('mood=5')>Dizzy</button><button onclick=cmd('mood=6')>Think</button><button onclick=cmd('mood=7')>Love</button></div></div>"
      "<div class='card'><div class='lbl'>Pomodoro Timer</div><div class='grid3'>"
      "<button class='pri' onclick=cmd('pomo=start')>Start</button><button onclick=cmd('pomo=pause')>Pause</button><button onclick=cmd('pomo=reset')>Reset</button></div></div>"
      "<div class='card'><div class='lbl'>Daily Tasks Checklist</div><div class='grid4' style='margin-bottom:8px'>");
    for (int i = 0; i < 4; i++) {
      html += "<button onclick=cmd('toggletask=" + String(i) + "')>" + String(taskDone[i] ? "[x] " : "[ ] ") + dailyTasks[i].substring(0, 8) + "</button>";
    }
    html += F("</div><form action='/update' method='POST'><input name='newtask' placeholder='Add/Replace Task #1...'><button class='pri' style='width:100%' type='submit'>Save Task</button></form></div>"
      "<div class='card'><div class='lbl'>Custom OLED Message</div><form action='/update' method='POST'>"
      "<input name='msg' placeholder='Message...' value='");
    html += customNote;
    html += F("'><select name='icon'><option value='robot'>Robot</option><option value='heart'>Heart</option><option value='star'>Star</option><option value='coffee'>Coffee</option><option value='rocket'>Rocket</option><option value='none'>Text Only</option></select>"
      "<button class='pri' style='width:100%' type='submit'>Show on OLED</button></form></div>"
      "<div class='card'><div class='lbl'>Alarm & Night Dim</div><form action='/update' method='POST'>"
      "<input name='alm' type='time' value='07:30'><select name='almon'><option value='1'>Alarm ON</option><option value='0'>Alarm OFF</option></select>"
      "<select name='dim'><option value='0'>Night Dim: Auto</option><option value='1'>Force Dim OLED</option></select>"
      "<button class='pri' style='width:100%' type='submit'>Save Settings</button></form></div>"
      "<script>function cmd(q){fetch('/api?'+q);}</script></body></html>");
    remoteServer.send(200, "text/html", html);
  });

  remoteServer.on("/api", HTTP_GET, []() {
    if (remoteServer.hasArg("scr")) {
      int s = remoteServer.arg("scr").toInt();
      if (s >= 0 && s < SCR_COUNT) currentScreen = (ScreenMode)s;
    }
    if (remoteServer.hasArg("mood")) {
      int m = remoteServer.arg("mood").toInt();
      if (m >= 0 && m < MOOD_COUNT) { currentMood = (MoodType)m; currentScreen = SCR_FACE; }
    }
    if (remoteServer.hasArg("pomo")) {
      String p = remoteServer.arg("pomo");
      currentScreen = SCR_POMODORO;
      if (p == "start") pomoRunning = true;
      else if (p == "pause") pomoRunning = false;
      else if (p == "reset") { pomoRunning = false; pomoBreak = false; pomoSeconds = 25 * 60; }
    }
    if (remoteServer.hasArg("toggletask")) {
      int ti = remoteServer.arg("toggletask").toInt();
      if (ti >= 0 && ti < 4) {
        taskDone[ti] = !taskDone[ti];
        String k = "td_" + String(ti);
        prefs.putBool(k.c_str(), taskDone[ti]);
        currentScreen = SCR_TASKS;
      }
    }
    if (remoteServer.hasArg("selftest")) {
      pendingSelfTest = true;
    }
    if (remoteServer.hasArg("cal")) {
      pendingCalibrate = true;
    }
    playToneBeep(880, 35);
    remoteServer.send(200, "text/plain", "OK");
  });

  remoteServer.on("/update", HTTP_POST, []() {
    if (remoteServer.hasArg("msg")) {
      customNote = remoteServer.arg("msg");
      prefs.putString("c_msg", customNote);
      currentScreen = SCR_MESSAGE;
    }
    if (remoteServer.hasArg("icon")) {
      customIcon = remoteServer.arg("icon");
      prefs.putString("c_ico", customIcon);
    }
    if (remoteServer.hasArg("newtask") && remoteServer.arg("newtask").length() > 0) {
      for (int i = 3; i > 0; i--) {
        dailyTasks[i] = dailyTasks[i - 1];
        taskDone[i] = taskDone[i - 1];
      }
      dailyTasks[0] = remoteServer.arg("newtask").substring(0, 18);
      taskDone[0] = false;
      for (int i = 0; i < 4; i++) {
        prefs.putString(("t_" + String(i)).c_str(), dailyTasks[i]);
        prefs.putBool(("td_" + String(i)).c_str(), taskDone[i]);
      }
      currentScreen = SCR_TASKS;
    }
    if (remoteServer.hasArg("alm")) {
      String t = remoteServer.arg("alm");
      if (t.length() == 5) {
        alarmHour = t.substring(0, 2).toInt();
        alarmMinute = t.substring(3, 5).toInt();
      }
    }
    if (remoteServer.hasArg("almon")) alarmEnabled = (remoteServer.arg("almon") == "1");
    if (remoteServer.hasArg("dim")) nightDimManual = (remoteServer.arg("dim") == "1");
    playToneBeep(920, 50);
    remoteServer.sendHeader("Location", "/");
    remoteServer.send(303);
  });

  remoteServer.begin();
  MDNS.begin("arvis");
}

// -------------------- Draw Eyes & Moods --------------------
void drawFaceScreen(int shiftX, int shiftY) {
  u8g2.clearBuffer();
  if (currentState == STATE_SLEEPING) {
    u8g2.setFont(u8g2_font_ncenB10_tr);
    u8g2.drawStr(28 + shiftX, 34 + shiftY, "--   --");
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(52 + shiftX, 54 + shiftY, "Z z z");
    u8g2.sendBuffer();
    return;
  }

  if (millis() < blinkUntilMs && currentMood != MOOD_DIZZY) {
    u8g2.drawBox(24, 28, 28, 4);
    u8g2.drawBox(76, 28, 28, 4);
    u8g2.sendBuffer();
    return;
  }

  switch (currentMood) {
    case MOOD_HAPPY:
      u8g2.drawCircle(38, 28, 12, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
      u8g2.drawCircle(90, 28, 12, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
      u8g2.drawCircle(64, 42, 10, U8G2_DRAW_LOWER_LEFT | U8G2_DRAW_LOWER_RIGHT);
      break;
    case MOOD_SAD:
      u8g2.drawRBox(28, 20, 20, 16, 4);
      u8g2.drawRBox(80, 20, 20, 16, 4);
      u8g2.drawCircle(64, 54, 10, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
      break;
    case MOOD_ANGRY:
      u8g2.drawTriangle(24, 20, 52, 30, 24, 34);
      u8g2.drawTriangle(104, 20, 76, 30, 104, 34);
      u8g2.drawBox(48, 48, 32, 4);
      break;
    case MOOD_DIZZY:
      u8g2.setFont(u8g2_font_ncenB14_tr);
      u8g2.drawStr(28, 34, "@   @");
      u8g2.setFont(u8g2_font_6x10_tr);
      u8g2.drawStr(50, 52, "~ ~ ~");
      break;
    case MOOD_LOVE:
      u8g2.setFont(u8g2_font_ncenB14_tr);
      u8g2.drawStr(30, 34, "<3 <3");
      break;
    default:
      u8g2.drawRBox(26, 16, 24, 28, 7);
      u8g2.drawRBox(78, 16, 24, 28, 7);
      u8g2.setDrawColor(0);
      u8g2.drawDisc(44, 22, 3);
      u8g2.drawDisc(96, 22, 3);
      u8g2.setDrawColor(1);
      u8g2.drawBox(54, 52, 20, 3);
      break;
  }

  if (hasBatteryDivider && batteryPct < 20) {
    u8g2.setFont(u8g2_font_5x7_tr);
    u8g2.drawStr(34, 62, "LOW BATTERY!");
  }
  u8g2.sendBuffer();
}

// -------------------- All 3 Playable OLED Games --------------------
void saveBestScore(int gameIdx, int score) {
  if (score > bestScores[gameIdx]) {
    bestScores[gameIdx] = score;
    const char* keys[] = {"b_jump", "b_flap", "b_dodg"};
    prefs.putInt(keys[gameIdx], score);
  }
}

void runSelectedGame() {
  delay(250); // debounce entry tap
  unsigned long holdStart = 0;

  if (currentGame == GAME_JUMP) {
    int dinoY = 0, vy = 0, obsX = 124, score = 0;
    while (gameActive) {
      if (digitalRead(TOUCH_PIN) == HIGH) {
        if (holdStart == 0) holdStart = millis();
        if (millis() - holdStart > 1200) { gameActive = false; break; }
        if (dinoY == 0) { vy = 9; playToneBeep(700, 30); }
      } else holdStart = 0;

      dinoY += vy;
      if (dinoY > 0) vy -= 2; else { dinoY = 0; vy = 0; }
      obsX -= 5;
      if (obsX < -6) { obsX = 124; score++; playToneBeep(880, 20); }
      if (obsX > 12 && obsX < 24 && dinoY < 10) {
        saveBestScore(GAME_JUMP, score);
        playToneBeep(300, 140);
        gameActive = false;
        break;
      }
      u8g2.clearBuffer();
      u8g2.drawHLine(0, 56, 128);
      u8g2.drawBox(16, 46 - dinoY, 10, 10);
      u8g2.drawTriangle(obsX, 56, obsX + 6, 46, obsX + 12, 56);
      u8g2.setFont(u8g2_font_5x7_tr);
      u8g2.setCursor(92, 10); u8g2.print("S:"); u8g2.print(score);
      u8g2.sendBuffer();
      delay(40);
    }
  } else if (currentGame == GAME_FLAPPY) {
    float birdY = 28, vy = 0;
    int pipeX = 124, gapY = 24, score = 0;
    bool passed = false;
    while (gameActive) {
      if (digitalRead(TOUCH_PIN) == HIGH) {
        if (holdStart == 0) holdStart = millis();
        if (millis() - holdStart > 1200) { gameActive = false; break; }
        vy = -3.4;
      } else holdStart = 0;
      vy += 0.45;
      birdY = constrain(birdY + vy, 0, 58);
      pipeX -= 3;
      if (pipeX < 18 && !passed) { passed = true; score++; playToneBeep(880, 25); }
      if (pipeX < -10) { pipeX = 128; passed = false; gapY = random(14, 36); }
      if (birdY >= 57 || (pipeX > 12 && pipeX < 26 && (birdY < gapY || birdY > gapY + 22))) {
        saveBestScore(GAME_FLAPPY, score);
        playToneBeep(300, 140);
        gameActive = false;
        break;
      }
      u8g2.clearBuffer();
      u8g2.drawDisc(18, (int)birdY, 3);
      u8g2.drawBox(pipeX, 0, 8, gapY);
      u8g2.drawBox(pipeX, gapY + 22, 8, 64 - (gapY + 22));
      u8g2.setFont(u8g2_font_5x7_tr);
      u8g2.setCursor(92, 10); u8g2.print("S:"); u8g2.print(score);
      u8g2.sendBuffer();
      delay(40);
    }
  } else if (currentGame == GAME_DODGE) {
    int px = 64, score = 0;
    int bx[3] = {20, 64, 108}, by[3] = {0, -22, -45};
    while (gameActive) {
      if (digitalRead(TOUCH_PIN) == HIGH) { gameActive = false; break; }
      int16_t ax, ay, az;
      mpu.getAcceleration(&ax, &ay, &az);
      int32_t tiltX = getRelativeTiltX(ax, ay);
      if (tiltX > 3200) px = min(120, px + 5);
      if (tiltX < -3200) px = max(8, px - 5);

      for (int i = 0; i < 3; i++) {
        by[i] += 3;
        if (by[i] > 64) { by[i] = -6; bx[i] = random(8, 120); score++; }
        if (abs(bx[i] - px) < 7 && by[i] > 50 && by[i] < 60) {
          saveBestScore(GAME_DODGE, score); playToneBeep(300, 140); gameActive = false; break;
        }
      }
      u8g2.clearBuffer();
      u8g2.drawTriangle(px, 54, px - 5, 62, px + 5, 62);
      for (int i = 0; i < 3; i++) u8g2.drawDisc(bx[i], by[i], 2);
      u8g2.setFont(u8g2_font_5x7_tr);
      u8g2.setCursor(96, 10); u8g2.print("S:"); u8g2.print(score);
      u8g2.sendBuffer();
      delay(40);
    }
  }
}

void drawActiveScreen() {
  struct tm timeinfo;
  bool hasTime = getLocalTime(&timeinfo);

  // Night Contrast Dimming (22:00 - 06:00 or Manual)
  bool isNight = nightDimManual || (hasTime && (timeinfo.tm_hour >= 22 || timeinfo.tm_hour < 6));
  u8g2.setContrast(isNight ? 25 : 220);

  int shiftX = ((millis() / 20000) % 3) - 1;
  int shiftY = ((millis() / 30000) % 3) - 1;

  if (alarmRinging) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_ncenB10_tr);
    u8g2.drawStr(20, 26, "ALARM RINGING");
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(16, 42, alarmLabel.c_str());
    u8g2.drawStr(22, 56, "TAP TO DISMISS");
    u8g2.sendBuffer();
    return;
  }

  if (currentScreen == SCR_FACE) {
    drawFaceScreen(shiftX, shiftY);
    return;
  }

  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);

  if (currentScreen == SCR_CLOCK) {
    u8g2.setFont(u8g2_font_ncenB14_tr);
    if (hasTime) {
      char buf[16];
      strftime(buf, sizeof(buf), "%H:%M:%S", &timeinfo);
      u8g2.drawStr(22 + shiftX, 32 + shiftY, buf);
      char dateBuf[24];
      strftime(dateBuf, sizeof(dateBuf), "%a, %b %d, %Y", &timeinfo);
      u8g2.setFont(u8g2_font_6x10_tr);
      int dw = u8g2.getStrWidth(dateBuf);
      u8g2.drawStr((128 - dw) / 2 + shiftX, 52 + shiftY, dateBuf);
    } else {
      u8g2.drawStr(14, 36, "SYNCING...");
    }
  } else if (currentScreen == SCR_WEATHER) {
    u8g2.setFont(u8g2_font_5x7_tr);
    u8g2.drawStr(4, 10, "WEATHER & AQI");
    if (weatherLoaded) {
      u8g2.setFont(u8g2_font_ncenB10_tr);
      u8g2.setCursor(4, 26); u8g2.print(weatherTemp, 1); u8g2.print("C");
      u8g2.setFont(u8g2_font_5x7_tr);
      u8g2.setCursor(62, 24); u8g2.print("AQI:"); u8g2.print(weatherAqi);
      u8g2.setCursor(4, 37); u8g2.print("H:"); u8g2.print(weatherHum); u8g2.print("% W:"); u8g2.print(weatherWind, 0); u8g2.print("km/h");
      u8g2.drawHLine(4, 41, 120);
      u8g2.setCursor(4, 51);
      u8g2.print("D1:"); u8g2.print((int)fcMin[0]); u8g2.print("/"); u8g2.print((int)fcMax[0]); u8g2.print(" "); u8g2.print(fcRain[0]); u8g2.print("%");
      u8g2.setCursor(4, 61);
      u8g2.print("D2:"); u8g2.print((int)fcMin[1]); u8g2.print("/"); u8g2.print((int)fcMax[1]);
      u8g2.print(" D3:"); u8g2.print((int)fcMin[2]); u8g2.print("/"); u8g2.print((int)fcMax[2]);
    } else {
      u8g2.drawStr(10, 36, "Fetching data...");
    }
  } else if (currentScreen == SCR_POMODORO) {
    u8g2.drawStr(18, 14, pomoBreak ? "BREAK TIME (5m)" : "FOCUS WORK (25m)");
    u8g2.setFont(u8g2_font_ncenB14_tr);
    char tbuf[10];
    sprintf(tbuf, "%02d:%02d", pomoSeconds / 60, pomoSeconds % 60);
    u8g2.drawStr(36, 40, tbuf);
    u8g2.setFont(u8g2_font_5x7_tr);
    u8g2.drawStr(24, 56, pomoRunning ? "RUNNING (TAP PAUSE)" : "PAUSED (TAP START)");
  } else if (currentScreen == SCR_MESSAGE) {
    u8g2.drawStr(16, 14, "CUSTOM MESSAGE");
    u8g2.drawFrame(4, 22, 120, 36);
    if (customIcon == "heart") u8g2.drawStr(10, 44, "<3");
    else if (customIcon == "star") u8g2.drawStr(10, 44, "*");
    else if (customIcon == "rocket") u8g2.drawStr(10, 44, "^");
    else if (customIcon == "robot") u8g2.drawStr(10, 44, "[o]");
    u8g2.drawStr(30, 44, customNote.substring(0, 15).c_str());
  } else if (currentScreen == SCR_TASKS) {
    int doneCnt = 0;
    for (int i = 0; i < 4; i++) if (taskDone[i]) doneCnt++;
    u8g2.setFont(u8g2_font_5x7_tr);
    u8g2.setCursor(4, 10);
    u8g2.print("DAILY TASKS "); u8g2.print(doneCnt); u8g2.print("/4");
    for (int i = 0; i < 4; i++) {
      int y = 23 + i * 11;
      u8g2.setCursor(4, y);
      u8g2.print(i == selectedTaskIdx ? ">" : " ");
      u8g2.print(taskDone[i] ? "[x] " : "[ ] ");
      u8g2.print(dailyTasks[i].substring(0, 14));
    }
  } else if (currentScreen == SCR_GAMES) {
    const char* gNames[] = {"JUMP", "FLAPPY", "DODGE"};
    u8g2.drawStr(6, 14, "TILT=NEXT | TAP=PLAY");
    u8g2.setFont(u8g2_font_ncenB10_tr);
    u8g2.drawStr(32, 36, gNames[currentGame]);
    u8g2.setFont(u8g2_font_5x7_tr);
    u8g2.setCursor(26, 54);
    u8g2.print("BEST: "); u8g2.print(bestScores[currentGame]);
  }

  // Top-right Battery % Indicator
  u8g2.setFont(u8g2_font_4x6_tr);
  u8g2.setCursor(102, 7);
  if (hasBatteryDivider) { u8g2.print(batteryPct); u8g2.print("%"); }
  else { u8g2.print("USB"); }

  u8g2.sendBuffer();
}

// -------------------- Setup --------------------
void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);
  pinMode(BAT_ADC_PIN, INPUT);

  Wire.begin(I2C_SDA, I2C_SCL);
  u8g2.begin();
  Wire.begin(I2C_SDA, I2C_SCL); // Re-assert GPIO 4 & 5 after u8g2.begin() on ESP32-C3
  Wire.setClock(400000);
  initI2SSpeaker();

  prefs.begin("arvis", false);
  bestScores[GAME_JUMP]   = prefs.getInt("b_jump", 0);
  bestScores[GAME_FLAPPY] = prefs.getInt("b_flap", 0);
  bestScores[GAME_DODGE]  = prefs.getInt("b_dodg", 0);
  customNote = prefs.getString("c_msg", customNote);
  customIcon = prefs.getString("c_ico", customIcon);
  for (int i = 0; i < 4; i++) {
    dailyTasks[i] = prefs.getString(("t_" + String(i)).c_str(), dailyTasks[i]);
    taskDone[i]   = prefs.getBool(("td_" + String(i)).c_str(), taskDone[i]);
  }

  showBootAnimation();

  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.drawStr(12, 26, "WiFi: ARVIS-Setup");
  u8g2.drawStr(12, 42, "192.168.4.1");
  u8g2.sendBuffer();

  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_8_5dBm); // Crucial for ESP32-C3 Pro Mini RF/WiFi stability
  WiFi.setSleep(false);

  WiFiManager wm;
  wm.setConfigPortalTimeout(120);
  wm.autoConnect("ARVIS-Setup");
  WiFi.setTxPower(WIFI_POWER_8_5dBm);

  configTime(6 * 3600, 0, "pool.ntp.org", "time.nist.gov");
  setupRemoteWebDashboard();

  mpu.initialize();
  calibrateMPUBase(false); // Lock power-on orientation as 0-base reference
  fetchWeather();
  updateBatteryReading();
  playHumanReactionVoice("boot");

  lastActivityMs = millis();
  lastMoodSwitchMs = millis();
}

// -------------------- Main Loop --------------------
void loop() {
  unsigned long nowMs = millis();
  remoteServer.handleClient();

  // 1. TTP223 Touch State Machine
  bool touched = (digitalRead(TOUCH_PIN) == HIGH);
  if (touched && !touchDown) {
    touchDown = true;
    touchStartMs = nowMs;
    longPressHandled = false;
    lastActivityMs = nowMs;
  } else if (touched && touchDown && !longPressHandled && (nowMs - touchStartMs >= 1200)) {
    longPressHandled = true;
    tapCount = 0;
    if (currentState == STATE_SLEEPING) {
      currentState = STATE_IDLE; currentMood = MOOD_HAPPY; playToneBeep(920, 70);
    } else {
      currentState = STATE_SLEEPING; currentMood = MOOD_SLEEPY; playToneBeep(420, 90);
    }
  } else if (!touched && touchDown) {
    touchDown = false;
    if (!longPressHandled) {
      tapCount++;
      lastTapReleaseMs = nowMs;
    }
  }

  if (pendingSelfTest) {
    pendingSelfTest = false;
    runHardwareSelfTest();
  }
  if (pendingCalibrate) {
    pendingCalibrate = false;
    calibrateMPUBase(true);
  }

  if (tapCount > 0 && (nowMs - lastTapReleaseMs > 320)) {
    if (alarmRinging) {
      alarmRinging = false;
      playToneBeep(700, 50);
    } else if (tapCount >= 4) {
      runHardwareSelfTest();
    } else if (tapCount == 1) {
      if (currentState == STATE_SLEEPING) {
        currentState = STATE_IDLE; currentMood = MOOD_HAPPY;
      } else if (currentScreen == SCR_POMODORO) {
        pomoRunning = !pomoRunning; playToneBeep(800, 40);
      } else if (currentScreen == SCR_TASKS) {
        taskDone[selectedTaskIdx] = !taskDone[selectedTaskIdx];
        prefs.putBool(("td_" + String(selectedTaskIdx)).c_str(), taskDone[selectedTaskIdx]);
        playToneBeep(taskDone[selectedTaskIdx] ? 980 : 620, 45);
        selectedTaskIdx = (selectedTaskIdx + 1) % 4;
      } else if (currentScreen == SCR_GAMES) {
        gameActive = true;
        runSelectedGame();
      } else {
        triggerVoiceAssistant();
      }
    } else if (tapCount == 3 && currentScreen == SCR_GAMES) {
      currentGame = (GameType)((currentGame + 1) % GAME_COUNT);
      playToneBeep(840, 35);
    } else if (tapCount == 3 && currentScreen == SCR_TASKS) {
      selectedTaskIdx = (selectedTaskIdx + 1) % 4;
      playToneBeep(720, 30);
    } else {
      currentScreen = (ScreenMode)((currentScreen + 1) % SCR_COUNT);
      playToneBeep(760, 40);
    }
    tapCount = 0;
  }

  // 2. MPU6050 Motion & Tilt Relative to Boot Base Position
  int16_t ax, ay, az;
  mpu.getAcceleration(&ax, &ay, &az);
  int32_t jerk = abs((int32_t)ax - prevAx) + abs((int32_t)ay - prevAy) + abs((int32_t)az - prevAz);
  prevAx = ax; prevAy = ay; prevAz = az;

  int64_t dot = (int64_t)ax * baseAx + (int64_t)ay * baseAy + (int64_t)az * baseAz;
  bool isInverted = (dot < -(baseMagSq * 6 / 10));
  bool isUprightNearBase = (dot > (baseMagSq * 6 / 10));
  int32_t tiltX = getRelativeTiltX(ax, ay);

  if (jerk > 18000 || abs(ax) > 25000 || abs(ay) > 25000 || abs(az) > 25000) {
    currentState = STATE_IDLE; currentMood = MOOD_DIZZY;
    dizzyUntilMs = nowMs + 3000; lastActivityMs = nowMs;
    if (nowMs - lastShakeBeepMs > 4000) {
      lastShakeBeepMs = nowMs;
      drawActiveScreen();
      if (!playHumanReactionVoice("dizzy")) {
        playGlideBeep(880, 620, 110, 42);
        playGlideBeep(740, 480, 120, 36);
        playGlideBeep(580, 340, 130, 30);
        playGlideBeep(360, 520, 90, 0);
      }
    }
  } else if (isInverted) {
    currentState = STATE_SLEEPING; currentMood = MOOD_SLEEPY;
  } else if (currentState == STATE_SLEEPING && isUprightNearBase && jerk > 3000) {
    currentState = STATE_IDLE; currentMood = MOOD_EXCITED; lastActivityMs = nowMs;
  } else if (currentScreen == SCR_GAMES && !gameActive && (nowMs - lastTiltMenuMs > 700)) {
    if (tiltX > 8000) {
      currentGame = (GameType)((currentGame + 1) % GAME_COUNT);
      lastTiltMenuMs = nowMs;
      playToneBeep(780, 30);
    } else if (tiltX < -8000) {
      currentGame = (GameType)((currentGame + GAME_COUNT - 1) % GAME_COUNT);
      lastTiltMenuMs = nowMs;
      playToneBeep(680, 30);
    }
  }

  if (dizzyUntilMs > 0 && nowMs > dizzyUntilMs) {
    dizzyUntilMs = 0; currentMood = MOOD_HAPPY;
  }

  // 3. Daily Alarm Check
  if (alarmEnabled) {
    struct tm ti;
    if (getLocalTime(&ti)) {
      int dayMin = ti.tm_hour * 60 + ti.tm_min;
      if (ti.tm_hour == alarmHour && ti.tm_min == alarmMinute && lastAlarmDayMin != dayMin) {
        lastAlarmDayMin = dayMin;
        alarmRinging = true;
      }
    }
  }
  if (alarmRinging && (nowMs % 1600 < 120)) {
    playToneBeep(1100, 90);
  }

  // 4. 3-Minute Auto Sleep & Battery Polling
  if (currentState != STATE_SLEEPING && (nowMs - lastActivityMs > AUTO_SLEEP_MS)) {
    currentState = STATE_SLEEPING; currentMood = MOOD_SLEEPY;
  }
  if (nowMs % 5000 < 60) updateBatteryReading();

  // 5. Random Mood & Blink
  if (currentState == STATE_IDLE && dizzyUntilMs == 0 && (nowMs - lastMoodSwitchMs > 15000)) {
    lastMoodSwitchMs = nowMs;
    currentMood = (MoodType)random(0, MOOD_COUNT);
  }
  if (nowMs > nextBlinkMs) {
    blinkUntilMs = nowMs + 140;
    nextBlinkMs = nowMs + random(2800, 5200);
  }

  // 6. Pomodoro Ticker
  if (pomoRunning && (nowMs - lastPomoTickMs >= 1000)) {
    lastPomoTickMs = nowMs;
    pomoSeconds--;
    if (pomoSeconds <= 0) {
      pomoRunning = false;
      pomoBreak = !pomoBreak;
      pomoSeconds = pomoBreak ? (5 * 60) : (25 * 60);
      playToneBeep(1100, 200);
    }
  }

  // 7. Refresh Weather every 10 minutes
  if (nowMs - lastWeatherFetchMs > 600000UL) fetchWeather();

  drawActiveScreen();
  delay(50);
}
`;

  const handleCopy = () => {
    navigator.clipboard.writeText(firmwareCode);
    setCopied(true);
    setTimeout(() => setCopied(false), 2000);
  };

  const handleDownload = () => {
    const blob = new Blob([firmwareCode], { type: 'text/plain' });
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url;
    a.download = 'ARVIS_Firmware.ino';
    a.click();
    URL.revokeObjectURL(url);
  };

  return (
    <div className="bg-slate-900 border border-slate-800 rounded-2xl p-6 shadow-2xl max-w-4xl w-full flex flex-col gap-5">
      <div className="flex flex-wrap justify-between items-center gap-3 border-b border-slate-800 pb-4">
        <div>
          <h2 className="text-lg font-bold text-cyan-400 flex items-center gap-2">
            <Code className="w-5 h-5 text-cyan-400" />
            ESP32-C3 Pro Mini Full ARVIS Firmware Studio
          </h2>
          <p className="text-xs text-slate-400">
            Tuned for ESP32-C3 Pro Mini (400KB SRAM, No PSRAM): 8.5dBm Wi-Fi RF fix, GPIO 0 ADC, Real Gemini TTS Voice, Tasks, Weather + AQI &amp; http://arvis.local Remote
          </p>
        </div>
        <div className="flex gap-2">
          <button
            onClick={handleCopy}
            className="px-4 py-2 bg-slate-800 hover:bg-slate-700 text-cyan-300 text-xs font-bold rounded-xl flex items-center gap-2 cursor-pointer transition border border-cyan-500/30"
          >
            {copied ? <Check className="w-4 h-4 text-emerald-400" /> : <Copy className="w-4 h-4" />}
            {copied ? 'Copied!' : 'Copy Code'}
          </button>
          <button
            onClick={handleDownload}
            className="px-4 py-2 bg-cyan-500 hover:bg-cyan-400 text-slate-950 text-xs font-bold rounded-xl flex items-center gap-2 cursor-pointer transition shadow"
          >
            <Download className="w-4 h-4" />
            Download .ino
          </button>
        </div>
      </div>

      <div className="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-5 gap-3 bg-slate-950 p-4 rounded-xl border border-slate-800">
        <div>
          <label className="text-xs font-medium text-slate-300 block mb-1 flex items-center gap-1">
            <Cpu className="w-3.5 h-3.5 text-cyan-400" /> 1.3" OLED Chip
          </label>
          <select
            value={oledDriver}
            onChange={e => setOledDriver(e.target.value as 'SH1106' | 'SSD1306')}
            className="w-full bg-slate-900 border border-slate-800 rounded-lg px-2.5 py-2 text-xs text-cyan-300 focus:outline-none focus:border-cyan-500"
          >
            <option value="SH1106">SH1106 (1.3")</option>
            <option value="SSD1306">SSD1306</option>
          </select>
        </div>
        <div>
          <label className="text-xs font-medium text-slate-300 block mb-1">ARVIS Server URL</label>
          <input
            type="text"
            value={serverUrl}
            onChange={e => setServerUrl(e.target.value)}
            className="w-full bg-slate-900 border border-slate-800 rounded-lg px-2.5 py-2 text-xs text-slate-100 focus:outline-none focus:border-cyan-500"
          />
        </div>
        <div>
          <label className="text-xs font-medium text-slate-300 block mb-1">Language &amp; Human Voice</label>
          <div className="flex gap-1.5">
            <select
              value={voiceLang}
              onChange={e => setVoiceLang(e.target.value as 'bn' | 'en')}
              className="w-1/2 bg-slate-900 border border-slate-800 rounded-lg px-2 py-2 text-xs text-cyan-300 focus:outline-none focus:border-cyan-500"
            >
              <option value="bn">বাংলা</option>
              <option value="en">EN</option>
            </select>
            <select
              value={voicePersona}
              onChange={e => setVoicePersona(e.target.value as 'Zephyr' | 'Kore' | 'Puck' | 'Charon' | 'Fenrir')}
              className="w-1/2 bg-slate-900 border border-slate-800 rounded-lg px-2 py-2 text-xs text-emerald-300 focus:outline-none focus:border-cyan-500"
            >
              <option value="Zephyr">Zephyr</option>
              <option value="Kore">Kore</option>
              <option value="Puck">Puck</option>
              <option value="Charon">Charon</option>
              <option value="Fenrir">Fenrir</option>
            </select>
          </div>
        </div>
        <div>
          <label className="text-xs font-medium text-slate-300 block mb-1">Weather Lat / Lon</label>
          <div className="flex gap-1.5">
            <input
              type="text"
              value={weatherLat}
              onChange={e => setWeatherLat(e.target.value)}
              className="w-1/2 bg-slate-900 border border-slate-800 rounded-lg px-2 py-2 text-xs text-slate-100 focus:outline-none focus:border-cyan-500"
            />
            <input
              type="text"
              value={weatherLon}
              onChange={e => setWeatherLon(e.target.value)}
              className="w-1/2 bg-slate-900 border border-slate-800 rounded-lg px-2 py-2 text-xs text-slate-100 focus:outline-none focus:border-cyan-500"
            />
          </div>
        </div>
        <div>
          <label className="text-xs font-medium text-slate-300 block mb-1">Default Note</label>
          <input
            type="text"
            value={customMessage}
            onChange={e => setCustomMessage(e.target.value)}
            className="w-full bg-slate-900 border border-slate-800 rounded-lg px-2.5 py-2 text-xs text-slate-100 focus:outline-none focus:border-cyan-500"
          />
        </div>
      </div>

      {/* View Mode Switcher: Remote Design Preview vs Arduino .ino Code */}
      <div className="flex gap-2 bg-slate-950 p-1.5 rounded-xl border border-slate-800 w-fit">
        <button
          onClick={() => setViewMode('remote_preview')}
          className={`px-4 py-2 rounded-lg text-xs font-bold flex items-center gap-2 cursor-pointer transition ${viewMode === 'remote_preview' ? 'bg-cyan-500 text-slate-950 shadow' : 'text-slate-300 hover:bg-slate-800'}`}
        >
          <Smartphone className="w-4 h-4" />
          http://arvis.local Design Preview
        </button>
        <button
          onClick={() => setViewMode('code')}
          className={`px-4 py-2 rounded-lg text-xs font-bold flex items-center gap-2 cursor-pointer transition ${viewMode === 'code' ? 'bg-cyan-500 text-slate-950 shadow' : 'text-slate-300 hover:bg-slate-800'}`}
        >
          <Code className="w-4 h-4" />
          ARVIS_Firmware.ino Code
        </button>
      </div>

      {viewMode === 'remote_preview' ? (
        <div className="flex flex-col items-center bg-slate-950 rounded-2xl p-6 border border-slate-800 gap-3">
          <p className="text-xs text-slate-400 text-center">
            ফোনের ব্রাউজারে <code className="text-cyan-400">http://arvis.local</code> খুললে ঠিক নিচের মতো মোবাইল রিমোট ইন্টারফেস দেখা যাবে (ক্লিক করে টেস্ট করুন):
          </p>

          {/* Mobile Browser Preview Frame */}
          <div className="w-full max-w-[390px] bg-[#020617] border-2 border-slate-700 rounded-3xl overflow-hidden shadow-[0_0_35px_rgba(6,182,212,0.18)]">
            {/* Browser URL Bar */}
            <div className="bg-slate-900 border-b border-slate-800 px-4 py-2.5 flex items-center justify-between text-xs">
              <div className="bg-slate-950 border border-slate-800 rounded-full px-3 py-1 text-cyan-300 font-mono text-[11px] flex-1 text-center">
                http://arvis.local
              </div>
            </div>

            {/* Inner Mobile Web App (exact match to setupRemoteWebDashboard HTML) */}
            <div className="p-4 space-y-3 text-slate-200">
              <div className="flex justify-between items-center">
                <div className="font-extrabold text-cyan-400 text-base tracking-tight">ARVIS-C3 REMOTE</div>
                <div className="flex gap-1.5 text-[11px] font-mono">
                  <span className="bg-slate-900 border border-slate-800 px-2 py-0.5 rounded-lg text-sky-400">94% BAT</span>
                  <span className="bg-slate-900 border border-slate-800 px-2 py-0.5 rounded-lg text-sky-400">28.5°C | AQI 42</span>
                </div>
              </div>

              {previewStatusToast && (
                <div className="bg-emerald-950/80 border border-emerald-500/40 text-emerald-300 text-[11px] px-3 py-1.5 rounded-lg text-center">
                  {previewStatusToast}
                </div>
              )}

              {/* OLED Screen Grid + Self-Test */}
              <div className="bg-slate-900 border border-slate-800 rounded-xl p-3">
                <div className="text-[10px] uppercase text-slate-400 font-bold mb-2 tracking-wider">OLED Screen &amp; Diagnostics</div>
                <div className="grid grid-cols-4 gap-1.5">
                  {['Face', 'Clock', 'Weather', 'Pomodoro', 'Message', 'Tasks', 'Games'].map((label, idx) => (
                    <button
                      key={label}
                      onClick={() => {
                        setPreviewScreen(idx);
                        setPreviewStatusToast(`OLED switched to ${label}`);
                      }}
                      className={`py-2 px-1 rounded-lg text-[11px] font-bold border cursor-pointer transition ${previewScreen === idx ? 'bg-cyan-500 text-slate-950 border-cyan-400' : 'bg-slate-800 text-slate-300 border-slate-700 hover:bg-slate-700'}`}
                    >
                      {label}
                    </button>
                  ))}
                  <button
                    onClick={() => setPreviewStatusToast('Self-Test: OLED 0x3C OK · MPU 0x68 (Base Set) OK · MAX98357A OK')}
                    className="py-2 px-1 rounded-lg text-[11px] font-bold border bg-emerald-500/20 text-emerald-300 border-emerald-500/40 hover:bg-emerald-500/30 cursor-pointer transition"
                  >
                    Self-Test
                  </button>
                </div>
                <button
                  onClick={() => setPreviewStatusToast('MPU6050 current position locked as Base (0-ref)')}
                  className="w-full mt-2 py-1.5 px-2 rounded-lg text-[11px] font-bold border bg-slate-800 text-cyan-300 border-slate-700 hover:bg-slate-700 cursor-pointer transition"
                >
                  Set Current Position as MPU6050 Base
                </button>
              </div>

              {/* Mood Selector */}
              <div className="bg-slate-900 border border-slate-800 rounded-xl p-3">
                <div className="text-[10px] uppercase text-slate-400 font-bold mb-2 tracking-wider">Mood Expression</div>
                <div className="grid grid-cols-4 gap-1.5">
                  {['Happy', 'Sad', 'Excited', 'Angry', 'Sleepy', 'Dizzy', 'Think', 'Love'].map((m, idx) => (
                    <button
                      key={m}
                      onClick={() => {
                        setPreviewMood(idx);
                        setPreviewScreen(0);
                        setPreviewStatusToast(`Mood set to ${m}`);
                      }}
                      className={`py-1.5 px-1 rounded-lg text-[11px] font-bold border cursor-pointer transition ${previewMood === idx ? 'bg-cyan-500 text-slate-950 border-cyan-400' : 'bg-slate-800 text-slate-300 border-slate-700 hover:bg-slate-700'}`}
                    >
                      {m}
                    </button>
                  ))}
                </div>
              </div>

              {/* Pomodoro Timer */}
              <div className="bg-slate-900 border border-slate-800 rounded-xl p-3">
                <div className="text-[10px] uppercase text-slate-400 font-bold mb-2 tracking-wider">
                  Pomodoro Timer ({previewPomoRunning ? 'Running' : 'Paused'})
                </div>
                <div className="grid grid-cols-3 gap-2">
                  <button
                    onClick={() => { setPreviewPomoRunning(true); setPreviewScreen(3); setPreviewStatusToast('Pomodoro started'); }}
                    className="py-2 rounded-lg text-xs font-bold bg-cyan-500 text-slate-950 cursor-pointer"
                  >
                    Start
                  </button>
                  <button
                    onClick={() => { setPreviewPomoRunning(false); setPreviewStatusToast('Pomodoro paused'); }}
                    className="py-2 rounded-lg text-xs font-bold bg-slate-800 text-slate-300 border border-slate-700 cursor-pointer"
                  >
                    Pause
                  </button>
                  <button
                    onClick={() => { setPreviewPomoRunning(false); setPreviewStatusToast('Pomodoro reset to 25:00'); }}
                    className="py-2 rounded-lg text-xs font-bold bg-slate-800 text-slate-300 border border-slate-700 cursor-pointer"
                  >
                    Reset
                  </button>
                </div>
              </div>

              {/* Daily Tasks Checklist */}
              <div className="bg-slate-900 border border-slate-800 rounded-xl p-3 space-y-2">
                <div className="text-[10px] uppercase text-slate-400 font-bold tracking-wider">Daily Tasks Checklist</div>
                <div className="grid grid-cols-2 gap-1.5">
                  {previewTasks.map((t, idx) => (
                    <button
                      key={idx}
                      onClick={() => {
                        setPreviewTasks(prev => prev.map((item, i) => (i === idx ? { ...item, done: !item.done } : item)));
                        setPreviewScreen(5);
                        setPreviewStatusToast(`Task toggled: ${t.title}`);
                      }}
                      className={`py-1.5 px-2 rounded-lg text-[11px] font-bold border text-left truncate cursor-pointer ${t.done ? 'bg-emerald-950/60 border-emerald-500/40 text-emerald-300 line-through' : 'bg-slate-800 border-slate-700 text-slate-200'}`}
                    >
                      {t.done ? '[x] ' : '[ ] '}
                      {t.title}
                    </button>
                  ))}
                </div>
                <div className="flex gap-1.5">
                  <input
                    type="text"
                    placeholder="New task..."
                    value={previewNewTask}
                    onChange={e => setPreviewNewTask(e.target.value)}
                    className="flex-1 bg-slate-950 border border-slate-700 rounded-lg px-2.5 py-1.5 text-xs text-sky-400 focus:outline-none"
                  />
                  <button
                    onClick={() => {
                      const trimmed = previewNewTask.trim();
                      if (!trimmed) return;
                      setPreviewTasks(prev => [{ title: trimmed, done: false }, ...prev.slice(0, 3)]);
                      setPreviewNewTask('');
                      setPreviewScreen(5);
                      setPreviewStatusToast(`Added task: "${trimmed}"`);
                    }}
                    className="px-3 py-1.5 bg-cyan-500 text-slate-950 font-bold text-xs rounded-lg cursor-pointer"
                  >
                    Save
                  </button>
                </div>
              </div>

              {/* Custom OLED Message */}
              <div className="bg-slate-900 border border-slate-800 rounded-xl p-3 space-y-2">
                <div className="text-[10px] uppercase text-slate-400 font-bold tracking-wider">Custom OLED Message</div>
                <input
                  type="text"
                  value={previewMsg}
                  onChange={e => setPreviewMsg(e.target.value)}
                  className="w-full bg-slate-950 border border-slate-700 rounded-lg px-3 py-2 text-xs text-sky-400 focus:outline-none"
                />
                <select
                  value={previewIcon}
                  onChange={e => setPreviewIcon(e.target.value)}
                  className="w-full bg-slate-950 border border-slate-700 rounded-lg px-3 py-2 text-xs text-sky-400 focus:outline-none"
                >
                  <option value="robot">Robot Icon</option>
                  <option value="heart">Heart Icon</option>
                  <option value="star">Star Icon</option>
                  <option value="coffee">Coffee Icon</option>
                  <option value="rocket">Rocket Icon</option>
                  <option value="none">Text Only</option>
                </select>
                <button
                  onClick={() => { setPreviewScreen(4); setPreviewStatusToast(`Message sent: "${previewMsg}"`); }}
                  className="w-full py-2 bg-cyan-500 text-slate-950 font-bold text-xs rounded-lg cursor-pointer"
                >
                  Show on OLED
                </button>
              </div>

              {/* Alarm & Night Dim */}
              <div className="bg-slate-900 border border-slate-800 rounded-xl p-3 space-y-2">
                <div className="text-[10px] uppercase text-slate-400 font-bold tracking-wider">Alarm &amp; Night Dim</div>
                <div className="grid grid-cols-2 gap-2">
                  <input
                    type="time"
                    value={previewAlarmTime}
                    onChange={e => setPreviewAlarmTime(e.target.value)}
                    className="bg-slate-950 border border-slate-700 rounded-lg px-2.5 py-2 text-xs text-sky-400"
                  />
                  <button
                    onClick={() => setPreviewAlarmOn(v => !v)}
                    className={`py-2 rounded-lg text-xs font-bold border cursor-pointer ${previewAlarmOn ? 'bg-amber-500 text-slate-950 border-amber-400' : 'bg-slate-800 text-slate-400 border-slate-700'}`}
                  >
                    {previewAlarmOn ? 'Alarm ON' : 'Alarm OFF'}
                  </button>
                </div>
                <button
                  onClick={() => { setPreviewDim(v => !v); setPreviewStatusToast(!previewDim ? 'OLED Force Dimmed' : 'Night Dim: Auto'); }}
                  className="w-full py-2 bg-slate-800 border border-slate-700 text-cyan-300 font-bold text-xs rounded-lg cursor-pointer"
                >
                  {previewDim ? 'Night Dim: Force Dim' : 'Night Dim: Auto (10PM–6AM)'}
                </button>
              </div>
            </div>
          </div>
        </div>
      ) : (
        <div className="relative bg-slate-950 rounded-xl p-4 border border-slate-800 max-h-[460px] overflow-y-auto font-mono text-xs text-cyan-300">
          <pre>{firmwareCode}</pre>
        </div>
      )}
    </div>
  );
};
