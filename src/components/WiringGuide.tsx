import React from 'react';
import { Cpu, CheckCircle, AlertTriangle, BookOpen } from 'lucide-react';

interface PartInfo {
  name: string;
  pins: string;
  description: string;
}

const PARTS: PartInfo[] = [
  {
    name: 'ESP32-C3 Pro Mini / SuperMini',
    pins: 'Main MCU (3.3V Logic, 5V In via 5V Pin)',
    description: 'Core Wi-Fi & BLE controller (4MB Flash, 400KB SRAM). Uses USB CDC on boot; avoids GPIO 18/19 (USB D-/D+) and GPIO 2/8/9 (Strapping/Boot).'
  },
  {
    name: '1.3" I2C OLED (SH1106 / SSD1306)',
    pins: 'SDA → GPIO 4, SCL → GPIO 5, VCC → 3.3V, GND → GND',
    description: 'Most 1.3" OLEDs use SH1106 (address 0x3C). Shares I2C bus with MPU6050.'
  },
  {
    name: 'MPU6050 Gyro / Accelerometer',
    pins: 'SDA → GPIO 4, SCL → GPIO 5, VCC → 3.3V, GND → GND',
    description: 'Shares I2C bus (0x68). Detects shake (dizzy), upside-down (sleep), and lift (wake).'
  },
  {
    name: 'TTP223 Touch Sensor',
    pins: 'I/O (SIG) → GPIO 3, VCC → 3.3V, GND → GND',
    description: 'Safe non-strapping GPIO 3. Handles single tap (talk), double tap (next screen), long press (sleep/wake).'
  },
  {
    name: 'INMP441 I2S Microphone',
    pins: 'SCK → GPIO 6, WS → GPIO 7, SD → GPIO 10, L/R → GND, VDD → 3.3V, GND → GND',
    description: 'Shares I2S clock pins (BCLK/WS) with MAX98357A on ESP32-C3 single I2S0 controller.'
  },
  {
    name: 'MAX98357A I2S Amplifier',
    pins: 'BCLK → GPIO 6, LRC → GPIO 7, DIN → GPIO 1, VIN → 5V (after switch), GND → GND',
    description: 'Drives 4Ω speaker. Uses GPIO 1 (safe pin) instead of USB GPIO 18. Connected to 5V for full volume.'
  },
  {
    name: '4Ω 3W Speaker',
    pins: 'Speaker (+) → MAX98357A (+), Speaker (-) → MAX98357A (-)',
    description: 'Outputs ARVIS voice responses, Pomodoro alerts, and retro game sound effects.'
  },
  {
    name: '3.7V 500mAh LiPo Battery',
    pins: 'Battery (+) → J5019 B+, Battery (-) → J5019 B-',
    description: 'Always keep battery connected directly to J5019 B+/B- so it charges safely even when robot is switched off.'
  },
  {
    name: 'J5019 Type-C Charging + 5V Boost',
    pins: '5V OUT+ → Switch → ESP32 5V & MAX98357A VIN | OUT- → Common GND',
    description: 'Charges LiPo via USB Type-C and boosts to regulated 5V output.'
  },
  {
    name: 'SPDT Slide Power Switch',
    pins: 'In series on J5019 OUT+ wire → ESP32 5V Pin',
    description: 'Cuts power to ESP32 & Amp while still allowing Type-C battery charging.'
  },
  {
    name: 'Battery % Voltage Monitor (Optional)',
    pins: 'LiPo (+) → 100kΩ → GPIO 0 (ADC1) → 100kΩ → GND',
    description: 'Uses safe non-strapping GPIO 0 (avoiding boot strapping pin GPIO 2). Two 100kΩ resistors halve 4.2V max to 2.1V for live Battery %.'
  }
];

export const WiringGuide: React.FC = () => {
  return (
    <div className="bg-slate-900 border border-slate-800 rounded-2xl p-6 shadow-2xl max-w-4xl w-full flex flex-col gap-5">
      <div className="border-b border-slate-800 pb-4">
        <h2 className="text-lg font-bold text-cyan-400 flex items-center gap-2">
          <Cpu className="w-5 h-5 text-cyan-400" />
          ARVIS Hardware Parts & Safe ESP32-C3 Wiring Guide
        </h2>
        <p className="text-xs text-slate-400">Verified pinout with zero strapping/USB pin conflicts for building your physical ARVIS robot</p>
      </div>

      {/* Important Hardware Notes */}
      <div className="grid grid-cols-1 md:grid-cols-2 gap-3">
        <div className="bg-amber-950/40 border border-amber-500/30 rounded-xl p-3.5 text-xs text-amber-200 flex gap-2.5">
          <AlertTriangle className="w-4 h-4 text-amber-400 shrink-0 mt-0.5" />
          <div>
            <p className="font-bold text-amber-300 mb-1">Important ESP32-C3 Hardware Rules:</p>
            <ul className="list-disc pl-4 space-y-1 text-[11px] text-amber-100/90">
              <li>ESP32-C3 has only <strong>1 I2S bus (I2S_NUM_0)</strong>, so INMP441 & MAX98357A share BCLK (GPIO 6) & WS/LRC (GPIO 7) in half-duplex mode.</li>
              <li><strong>Never use GPIO 18/19</strong> (USB D-/D+) or <strong>GPIO 2/8/9</strong> (Strapping/Boot pins) for audio, touch, or ADC.</li>
              <li>Connect <strong>INMP441 L/R to GND</strong> so it outputs Left channel cleanly.</li>
            </ul>
          </div>
        </div>

        <div className="bg-cyan-950/40 border border-cyan-500/30 rounded-xl p-3.5 text-xs text-cyan-200 flex gap-2.5">
          <BookOpen className="w-4 h-4 text-cyan-400 shrink-0 mt-0.5" />
          <div>
            <p className="font-bold text-cyan-300 mb-1">Required Arduino IDE Libraries &amp; Board:</p>
            <ul className="list-disc pl-4 space-y-1 text-[11px] text-cyan-100/90">
              <li><strong>U8g2</strong> (by oliver) — supports SH1106 & SSD1306 1.3" OLED + Night contrast</li>
              <li><strong>WiFiManager</strong> (by tzapu) — <code>ARVIS-Setup</code> portal + built-in <code>WebServer</code> &amp; <code>ESPmDNS</code> (<code>arvis.local</code>)</li>
              <li><strong>MPU6050</strong> (by Electronic Cats) &amp; <strong>ArduinoJson</strong> (v7)</li>
              <li>Board: <strong>ESP32C3 Dev Module</strong> | USB CDC On Boot: <strong>Enabled</strong> | Partition: <strong>Huge APP (3MB No OTA)</strong></li>
            </ul>
          </div>
        </div>
      </div>

      <div className="grid grid-cols-1 md:grid-cols-2 gap-4">
        {PARTS.map((part, idx) => (
          <div key={idx} className="bg-slate-950 p-4 rounded-xl border border-slate-800 flex flex-col justify-between">
            <div>
              <div className="flex justify-between items-start mb-1">
                <h3 className="text-sm font-bold text-cyan-300">{part.name}</h3>
                <CheckCircle className="w-4 h-4 text-emerald-400 shrink-0" />
              </div>
              <p className="text-xs text-slate-400 mb-2">{part.description}</p>
            </div>
            <div className="bg-slate-900 px-3 py-1.5 rounded border border-slate-800 text-[11px] font-mono text-cyan-400">
              <span className="text-slate-500 font-sans text-[10px] uppercase block mb-0.5">Wiring Pins:</span>
              {part.pins}
            </div>
          </div>
        ))}
      </div>
    </div>
  );
};
