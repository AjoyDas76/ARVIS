#pragma once
// OLED: 1.3" = SH1106. For a 0.96" SSD1306 set 0.
#define OLED_SH1106   1
#define PIN_SDA       4
#define PIN_SCL       5
#define PIN_TOUCH     3
#define PIN_BCLK      6
#define PIN_WS        7
#define PIN_SPK_DIN   1
#define PIN_MIC_SD    10
#define PIN_BAT       0
#define BAT_DIVIDER   2.0f          // 100k + 100k
#define TZ_OFFSET     (6 * 3600)    // Bangladesh, UTC+6
#define TEXT_MODEL    "gemini-flash-lite-latest"
#define TTS_MODEL     "gemini-3.8-flash-lite-tts"
#define TTS_VOICE     "Puck"
#define TILT_SIGN     1             // set -1 if games steer backwards
#define VOLUME_SHIFT  15            // 16 = loudest, 14 = quiet
#define SPEAK_ON_COMMANDS 0         // 1 = also speak confirmations (uses more TTS quota)
#define USE_LIVE      1             // 1 = Gemini Live (talk + hear in one session), 0 = old text+TTS path
#define LIVE_MODEL    "gemini-3.8-live"
#define OLED_I2C_HZ  400000         // try 800000 for smoother games and animations; go back if the screen glitches
#define PIN_BOOT      9             // BOOT button also works as a touch input
#define OLED_ROTATE   0             // 2 = mount the OLED upside down
#define OLED_ROT      (OLED_ROTATE == 2 ? U8G2_R2 : U8G2_R0)
#define WIFI_TX_POWER WIFI_POWER_8_5dBm   // ESP32-C3 SuperMini boards drop Wi-Fi at full power; use WIFI_POWER_19_5dBm for maximum range
