# ARVIS – ESP32-C3 AI Desktop Robot

ARVIS is a small desktop companion robot built on the ESP32-C3. It has an animated OLED face, talks in **Bangla and English** using Google Gemini, reacts to touch and motion, plays internet FM radio and mini games, and is controlled from a built-in web dashboard.

**Developed by:** Ajoy Das

---

## Features

### Voice assistant
- Push-to-talk: hold the touch sensor (or BOOT button), speak, release.
- Real-time voice conversation through the Gemini Live API, with a text + text-to-speech fallback.
- Replies in Bangla or English, shown as scrolling text on the OLED (Bengali script supported).
- Web search through TinyFish for news and other changing facts.
- Voice commands: timer, stopwatch, reminders, alarm, tasks, face mood, screens, games, volume, brightness, weather city, wallpaper, animation mode, FM radio, screen off.

### Animated face
- 38 expressions, each with its own reaction sound.
- Natural idle behaviour, loop-one and play-all modes, three animation speeds.

### Motion and touch
| Action | Result |
|---|---|
| Shake | Dizzy, then angry |
| Lift | Scared, relaxed when put down |
| Turn upside down | Sleeps |
| 1 tap | Next screen / select next item |
| 2 taps | Open / change expression |
| 3 taps | Games / Tasks (resets stopwatch on its screen) |
| 4 taps | Self-test |
| Long press | Talk to ARVIS |

### Screens and tools
- Clock (12/24-hour, NTP), alarm, up to 4 reminders.
- Weather, 4-day forecast and air quality (Open-Meteo, no key needed).
- Task list (up to 8, Bangla or English).
- 25-minute Pomodoro, countdown timer, stopwatch.
- Three wallpapers.
- Battery level, Wi-Fi status, auto screen-off and dimming.

### Games
Star Fighter, Turbo Race and Brick Breaker. Tilt to move, tap for action, hold to exit. High scores are saved.

### Internet FM radio
Bangladesh Betar, Dhaka FM, Betar Dhaka-Ka, Radio Foorti, Radio Today, Peoples Radio, plus one custom MP3/AAC stream. Stream addresses belong to third parties and may change.

### Web control center (`http://arvis.local`)
- Live view of the OLED screen.
- Emotions, screens, tap buttons, radio, alarm, tasks and wallpaper editor.
- Settings: name, city, time zone, brightness, volume, sleep time, sound effects, API keys.
- Change Wi-Fi and factory reset.

---

## Hardware

| Component | Purpose |
|---|---|
| ESP32-C3 (SuperMini) | Main controller, Wi-Fi |
| 1.3" OLED SH1106 128×64, I2C (0.96" SSD1306 also supported) | Display |
| MPU6050 (I2C, address 0x68) | Motion and tilt |
| INMP441 I2S microphone | Voice input |
| I2S amplifier (e.g. MAX98357A) + speaker | Voice, sounds, radio |
| Digital touch sensor (e.g. TTP223) | Touch input |
| Li-ion cell (3.7 V) + charger/protection module | Power |
| 2 × 100 kΩ resistors | Battery voltage divider |

## Connections

| ESP32-C3 pin | Connects to |
|---|---|
| GPIO4 | SDA of OLED and MPU6050 |
| GPIO5 | SCL of OLED and MPU6050 |
| GPIO6 | Mic SCK and amplifier BCLK (shared) |
| GPIO7 | Mic WS and amplifier LRC (shared) |
| GPIO10 | Mic SD (data out) |
| GPIO1 | Amplifier DIN |
| GPIO3 | Touch sensor OUT |
| GPIO0 | Midpoint of battery divider |
| GPIO9 | On-board BOOT button (no wiring) |

- Mic `L/R` → GND.
- Battery divider: `BAT+ → 100 kΩ → GPIO0 → 100 kΩ → GND`.
- All grounds must be common. Power each module at the voltage its datasheet specifies.

Pins and options can be changed in `config.h`.

---

## Software setup

1. Install the Arduino IDE and the **esp32 by Espressif** board package (3.x).
2. Install the libraries **U8g2** and **ArduinoJson** (v7).
3. Keep the folder name `ARVIS` and open `ARVIS.ino`.
4. Select **ESP32C3 Dev Module**, enable **USB CDC On Boot**, and choose a large app partition such as **Huge APP**.
5. Upload. Do not touch the sensor while the robot boots (it calibrates itself).

## First run

1. Connect to the Wi-Fi network **ARVIS-Setup** and open `http://192.168.4.1`.
2. Choose your Wi-Fi and create a dashboard username and password.
3. Open `http://arvis.local` (or the IP shown on the screen).
4. In **Settings**, add your **Gemini API key** and, for web search, a **TinyFish key**.

Forgot the login? Hold **BOOT** during the start-up animation until the bar fills.

---

## Project structure

| File | Contents |
|---|---|
| `ARVIS.ino` | Main program, screens, input, Wi-Fi, web API |
| `config.h` | Pins and options |
| `face.h`, `screens.h` | Face animations, clock and weather screens |
| `ai.h`, `live.h` | Gemini text/TTS, web search, Live voice |
| `audio.h`, `sfx.h`, `sfx_data.h` | I2S audio and reaction sounds |
| `radio.h`, `radio_dec.h` | Internet radio |
| `games.h`, `tilt.h` | Games and tilt control |
| `web.h`, `mini_http.h` | Dashboard pages and HTTP server |
| `bn.h`, `src/BanglaText/` | Bengali text rendering |
| `src/helix/` | MP3/AAC decoders |

## Security notes
- API keys are entered on the dashboard and stored on the device, not in this source code.
- The dashboard uses plain HTTP, so use it only on a trusted network. Do not expose it to the internet.

## Credits and licences
- [BanglaText](https://github.com/mamunul/BanglaText) by Mamunul Mazid – MIT (modified copy, see `src/BanglaText/NOTICE.txt`).
- Kalpurush font (rendered glyph data).
- Helix MP3/AAC decoders © RealNetworks – RPSL/RCSL, via [arduino-libhelix](https://github.com/pschatzmann/arduino-libhelix). See the licence files in `src/helix/`.
- Google Gemini API, TinyFish Search, Open-Meteo.
