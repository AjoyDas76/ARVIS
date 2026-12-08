import React, { useState, useEffect, useCallback, useRef } from 'react';
import {
  ARVISState, ARVISScreen, ARVISMood, GameType, GameScores,
  WeatherData, CustomIconType, WeatherCity, AlarmConfig,
  PomodoroCommand, ARVISAction, DailyTask, DiagnosticStep, ForecastDay
} from './types';
import { OLEDDisplay } from './components/OLEDDisplay';
import { HardwareControlPanel } from './components/HardwareControlPanel';
import { VoiceAssistantModal } from './components/VoiceAssistantModal';
import { FirmwareStudio } from './components/FirmwareStudio';
import { WiringGuide } from './components/WiringGuide';
import { WiFiSetupModal } from './components/WiFiSetupModal';
import { Bot, Code, Cpu, MessageSquare } from 'lucide-react';
import {
  playRobotSound,
  configureSoundEngine,
  SoundStyle,
  VoicePersona
} from './utils/soundEffects';

const CORE_MOODS: ARVISMood[] = [
  'Happy', 'Sad', 'Excited', 'Angry', 'Sleepy', 'Dizzy', 'Thinking', 'Love'
];

const CITIES: WeatherCity[] = [
  { name: 'Dhaka, Bangladesh', lat: 23.8103, lon: 90.4125 },
  { name: 'Chattogram, BD', lat: 22.3569, lon: 91.7832 },
  { name: 'Sylhet, BD', lat: 24.8949, lon: 91.8687 },
  { name: 'Rajshahi, BD', lat: 24.3745, lon: 88.6042 },
  { name: 'Khulna, BD', lat: 22.8456, lon: 89.5403 },
  { name: 'Kolkata, IN', lat: 22.5726, lon: 88.3639 },
  { name: 'London, UK', lat: 51.5072, lon: -0.1276 },
];

export default function App() {
  const [state, setState] = useState<ARVISState>('Idle');
  const [screen, setScreen] = useState<ARVISScreen>('face');
  const [mood, setMood] = useState<ARVISMood>('Happy');
  const [powerOn, setPowerOn] = useState(true);
  const [customMessage, setCustomMessage] = useState(() => {
    return localStorage.getItem('arvis_custom_message') || 'ARVIS AI Companion Ready';
  });
  const [customIcon, setCustomIcon] = useState<CustomIconType>(() => {
    return (localStorage.getItem('arvis_custom_icon') as CustomIconType) || 'robot';
  });
  const [connectedWifi, setConnectedWifi] = useState<string | null>(() => {
    return localStorage.getItem('arvis_wifi_ssid') || 'ARVIS-Home-5G';
  });
  const [weatherCity, setWeatherCity] = useState<WeatherCity>(() => {
    const saved = localStorage.getItem('arvis_weather_city');
    if (saved) {
      try {
        return JSON.parse(saved);
      } catch {
        // ignore
      }
    }
    return CITIES[0];
  });
  const [activeTab, setActiveTab] = useState<'simulator' | 'firmware' | 'wiring'>('simulator');
  const [activeGame, setActiveGame] = useState<GameType>('jump');
  const [isVoiceModalOpen, setIsVoiceModalOpen] = useState(false);
  const [isWiFiModalOpen, setIsWiFiModalOpen] = useState(false);
  const [language, setLanguage] = useState<'bn' | 'en'>('bn');

  const [soundEnabled, setSoundEnabled] = useState(() => {
    return localStorage.getItem('arvis_sound') !== 'false';
  });
  const [soundStyle, setSoundStyle] = useState<SoundStyle>(() => {
    return (localStorage.getItem('arvis_sound_style') as SoundStyle) || 'human';
  });
  const [voicePersona, setVoicePersona] = useState<VoicePersona>(() => {
    return (localStorage.getItem('arvis_voice_persona') as VoicePersona) || 'Zephyr';
  });
  const [nightDimmed, setNightDimmed] = useState(() => {
    const saved = localStorage.getItem('arvis_night_dim');
    if (saved !== null) return saved === 'true';
    const hr = new Date().getHours();
    return hr >= 22 || hr < 6;
  });
  const [batteryLevel, setBatteryLevel] = useState(94);
  const [isCharging, setIsCharging] = useState(false);
  const [alarm, setAlarm] = useState<AlarmConfig>(() => {
    const saved = localStorage.getItem('arvis_alarm');
    if (saved) {
      try {
        return JSON.parse(saved);
      } catch {
        // ignore
      }
    }
    return { enabled: false, time: '07:30', label: 'Morning Routine' };
  });
  const [alarmRinging, setAlarmRinging] = useState(false);
  const lastTriggeredMinuteRef = useRef<string>('');
  const [pomodoroCommand, setPomodoroCommand] = useState<PomodoroCommand | null>(null);

  // Daily Tasks persisted in localStorage
  const [tasks, setTasks] = useState<DailyTask[]>(() => {
    const saved = localStorage.getItem('arvis_tasks');
    if (saved) {
      try {
        return JSON.parse(saved);
      } catch {
        // ignore
      }
    }
    return [
      { id: 't1', title: 'Study 30 mins (Pomodoro)', done: false },
      { id: 't2', title: 'Drink 1 glass water', done: false },
      { id: 't3', title: 'Test ESP32-C3 Wiring', done: true },
    ];
  });

  // Hardware Diagnostic State
  const [diagnostics, setDiagnostics] = useState<DiagnosticStep[]>([]);
  const [isTestingHardware, setIsTestingHardware] = useState(false);

  const [gameScores, setGameScores] = useState<GameScores>(() => {
    const saved = localStorage.getItem('arvis_game_scores');
    if (saved) {
      try {
        const parsed = JSON.parse(saved);
        return {
          jump: Number(parsed.jump) || 0,
          flappy: Number(parsed.flappy) || 0,
          dodge: Number(parsed.dodge) || 0,
        };
      } catch {
        // ignore
      }
    }
    return { jump: 0, flappy: 0, dodge: 0 };
  });

  const [weather, setWeather] = useState<WeatherData>({
    temp: 28,
    condition: 'Clear Sky',
    humidity: 65,
    windSpeed: 12,
    locationName: weatherCity.name,
    loading: true
  });

  // Persist preferences
  useEffect(() => {
    localStorage.setItem('arvis_game_scores', JSON.stringify(gameScores));
  }, [gameScores]);

  useEffect(() => {
    localStorage.setItem('arvis_tasks', JSON.stringify(tasks));
  }, [tasks]);

  useEffect(() => {
    localStorage.setItem('arvis_custom_message', customMessage);
  }, [customMessage]);

  useEffect(() => {
    localStorage.setItem('arvis_custom_icon', customIcon);
  }, [customIcon]);

  useEffect(() => {
    localStorage.setItem('arvis_weather_city', JSON.stringify(weatherCity));
  }, [weatherCity]);

  useEffect(() => {
    localStorage.setItem('arvis_sound', String(soundEnabled));
  }, [soundEnabled]);

  useEffect(() => {
    localStorage.setItem('arvis_sound_style', soundStyle);
    localStorage.setItem('arvis_voice_persona', voicePersona);
    configureSoundEngine({ soundStyle, voicePersona, language });
  }, [soundStyle, voicePersona, language]);

  useEffect(() => {
    localStorage.setItem('arvis_night_dim', String(nightDimmed));
  }, [nightDimmed]);

  useEffect(() => {
    localStorage.setItem('arvis_alarm', JSON.stringify(alarm));
  }, [alarm]);

  useEffect(() => {
    if (connectedWifi) {
      localStorage.setItem('arvis_wifi_ssid', connectedWifi);
    } else {
      localStorage.removeItem('arvis_wifi_ssid');
    }
  }, [connectedWifi]);

  // Simulate battery charge / gentle drain + low-battery chime
  useEffect(() => {
    const id = setInterval(() => {
      setBatteryLevel(prev => {
        if (isCharging) return Math.min(100, prev + 1);
        if (!powerOn) return prev;
        return Math.max(5, prev - 0.15);
      });
    }, 6000);
    return () => clearInterval(id);
  }, [isCharging, powerOn]);

  useEffect(() => {
    if (powerOn && !isCharging && batteryLevel > 18 && batteryLevel < 20) {
      playRobotSound('lowbat', soundEnabled);
    }
  }, [batteryLevel, isCharging, powerOn, soundEnabled]);

  // Daily Alarm Checker
  useEffect(() => {
    if (!powerOn || !alarm.enabled) return;
    const checker = setInterval(() => {
      const d = new Date();
      const hhmm = `${String(d.getHours()).padStart(2, '0')}:${String(d.getMinutes()).padStart(2, '0')}`;
      if (hhmm === alarm.time && lastTriggeredMinuteRef.current !== hhmm) {
        lastTriggeredMinuteRef.current = hhmm;
        setAlarmRinging(true);
        setState('Idle');
        setMood('Excited');
        playRobotSound('alarm', soundEnabled);
      }
    }, 2000);
    return () => clearInterval(checker);
  }, [powerOn, alarm, soundEnabled]);

  useEffect(() => {
    if (!alarmRinging || !powerOn) return;
    const repeat = setInterval(() => {
      playRobotSound('alarm', soundEnabled);
    }, 2200);
    return () => clearInterval(repeat);
  }, [alarmRinging, powerOn, soundEnabled]);

  // Fetch Open-Meteo Current + 3-Day Forecast + US AQI
  useEffect(() => {
    setWeather(w => ({ ...w, locationName: weatherCity.name, loading: true, error: undefined }));
    const controller = new AbortController();

    const weatherReq = fetch(
      `https://api.open-meteo.com/v1/forecast?latitude=${weatherCity.lat}&longitude=${weatherCity.lon}&current=temperature_2m,relative_humidity_2m,wind_speed_10m,weather_code&daily=temperature_2m_max,temperature_2m_min,precipitation_probability_max&forecast_days=3&timezone=auto`,
      { signal: controller.signal }
    ).then(r => r.json());

    const aqiReq = fetch(
      `https://air-quality-api.open-meteo.com/v1/air-quality?latitude=${weatherCity.lat}&longitude=${weatherCity.lon}&current=us_aqi`,
      { signal: controller.signal }
    ).then(r => r.json());

    Promise.allSettled([weatherReq, aqiReq]).then(([wRes, aRes]) => {
      if (controller.signal.aborted) return;

      if (wRes.status === 'fulfilled' && wRes.value?.current) {
        const data = wRes.value;
        const code = data.current.weather_code;
        let condition = 'Clear Sky';
        if (code >= 1 && code <= 3) condition = 'Partly Cloudy';
        else if (code >= 45 && code <= 48) condition = 'Foggy';
        else if (code >= 51 && code <= 67) condition = 'Rainy';
        else if (code >= 71 && code <= 77) condition = 'Snow';
        else if (code >= 80 && code <= 99) condition = 'Storm / Rain';

        const forecast: ForecastDay[] = [];
        if (data.daily && Array.isArray(data.daily.time)) {
          data.daily.time.slice(0, 3).forEach((isoDate: string, idx: number) => {
            const label = idx === 0
              ? 'Today'
              : new Date(isoDate + 'T12:00:00').toLocaleDateString('en-US', { weekday: 'short' });
            forecast.push({
              day: label,
              min: Math.round(data.daily.temperature_2m_min[idx]),
              max: Math.round(data.daily.temperature_2m_max[idx]),
              rainChance: Math.round(data.daily.precipitation_probability_max?.[idx] ?? 0),
            });
          });
        }

        let aqi: number | undefined;
        let aqiLabel: string | undefined;
        if (aRes.status === 'fulfilled' && aRes.value?.current?.us_aqi !== undefined) {
          aqi = Math.round(aRes.value.current.us_aqi);
          if (aqi <= 50) aqiLabel = 'Good';
          else if (aqi <= 100) aqiLabel = 'Mod';
          else if (aqi <= 150) aqiLabel = 'Sensitive';
          else aqiLabel = 'Poor';
        }

        setWeather({
          temp: Math.round(data.current.temperature_2m),
          condition,
          humidity: data.current.relative_humidity_2m,
          windSpeed: Math.round(data.current.wind_speed_10m),
          locationName: weatherCity.name,
          aqi,
          aqiLabel,
          forecast,
          loading: false
        });
      } else {
        setWeather(w => ({ ...w, loading: false, error: 'Failed to load weather' }));
      }
    });

    return () => controller.abort();
  }, [weatherCity]);

  // Random mood shifts periodically on Face screen
  useEffect(() => {
    if (!powerOn || state !== 'Idle' || screen !== 'face' || isTestingHardware) return;
    const interval = setInterval(() => {
      const randomMood = CORE_MOODS[Math.floor(Math.random() * CORE_MOODS.length)];
      setMood(randomMood);
    }, 15000);
    return () => clearInterval(interval);
  }, [powerOn, state, screen, isTestingHardware]);

  // 3-Minute Auto-Sleep Inactivity Timer
  useEffect(() => {
    if (!powerOn) return;
    let timeout = setTimeout(() => {
      setState('Sleeping');
      setMood('Sleepy');
    }, 3 * 60 * 1000);

    const resetTimer = () => {
      if (state === 'Sleeping') return;
      clearTimeout(timeout);
      timeout = setTimeout(() => {
        setState('Sleeping');
        setMood('Sleepy');
      }, 3 * 60 * 1000);
    };

    window.addEventListener('mousemove', resetTimer);
    window.addEventListener('keydown', resetTimer);
    window.addEventListener('click', resetTimer);

    return () => {
      clearTimeout(timeout);
      window.removeEventListener('mousemove', resetTimer);
      window.removeEventListener('keydown', resetTimer);
      window.removeEventListener('click', resetTimer);
    };
  }, [powerOn, state]);

  // Task handlers
  const handleAddTask = useCallback((title: string) => {
    setTasks(prev => [{ id: Date.now().toString(), title, done: false }, ...prev]);
    playRobotSound('happy', soundEnabled);
  }, [soundEnabled]);

  const handleToggleTask = useCallback((id: string) => {
    setTasks(prev => prev.map(t => (t.id === id ? { ...t, done: !t.done } : t)));
  }, []);

  const handleDeleteTask = useCallback((id: string) => {
    setTasks(prev => prev.filter(t => t.id !== id));
  }, []);

  // One-click "Test All Hardware" Diagnostic Runner
  const handleRunDiagnostics = async () => {
    if (!powerOn || isTestingHardware) return;
    setIsTestingHardware(true);
    const initial: DiagnosticStep[] = [
      { id: 'oled', label: '1.3" OLED Matrix', status: 'pending' },
      { id: 'moods', label: '8 Core Moods', status: 'pending' },
      { id: 'speaker', label: 'MAX98357A Speaker', status: 'pending' },
      { id: 'gyro', label: 'MPU6050 Gyro Sensor', status: 'pending' },
      { id: 'weather', label: 'Weather + AQI Feed', status: 'pending' },
      { id: 'power', label: 'LiPo ADC & Alarm', status: 'pending' },
    ];
    setDiagnostics(initial);

    const updateStep = (id: string, status: DiagnosticStep['status'], detail?: string) => {
      setDiagnostics(prev => prev.map(s => (s.id === id ? { ...s, status, detail } : s)));
    };
    const wait = (ms: number) => new Promise(r => setTimeout(r, ms));

    updateStep('oled', 'running', 'Checking...');
    setScreen('clock');
    await wait(550);
    setScreen('tasks');
    await wait(450);
    updateStep('oled', 'pass', '128x64 OK');

    updateStep('moods', 'running', 'Cycling...');
    setScreen('face');
    setMood('Excited');
    await wait(450);
    setMood('Love');
    await wait(450);
    setMood('Happy');
    updateStep('moods', 'pass', '8/8 OK');

    updateStep('speaker', 'running', 'Chime...');
    playRobotSound('boot', soundEnabled);
    await wait(650);
    updateStep('speaker', 'pass', soundEnabled ? 'Audio OK' : 'Muted');

    updateStep('gyro', 'running', 'Reading...');
    setMood('Dizzy');
    await wait(550);
    setMood('Happy');
    updateStep('gyro', 'pass', '0x68 OK');

    updateStep('weather', 'running', 'Checking...');
    setScreen('weather');
    await wait(550);
    updateStep('weather', weather.error ? 'fail' : 'pass', weather.error ? 'Offline' : `${weather.temp}°C / AQI ${weather.aqi ?? '--'}`);

    updateStep('power', 'running', 'Checking...');
    await wait(450);
    updateStep('power', batteryLevel < 20 && !isCharging ? 'fail' : 'pass', `${Math.round(batteryLevel)}%`);

    setScreen('face');
    playRobotSound('happy', soundEnabled);
    setIsTestingHardware(false);
  };

  // Execute AI Function Calling actions
  const handleExecuteAIActions = useCallback((actions: ARVISAction[]) => {
    if (!powerOn) return;
    actions.forEach(act => {
      if (act.name === 'switch_screen') {
        const s = act.args.screen as ARVISScreen;
        if (['face', 'clock', 'weather', 'pomodoro', 'message', 'tasks', 'games'].includes(s)) {
          setScreen(s);
          playRobotSound('screen', soundEnabled);
        }
      } else if (act.name === 'control_pomodoro') {
        setScreen('pomodoro');
        setPomodoroCommand({
          id: Date.now() + Math.random(),
          action: (act.args.action as 'start' | 'pause' | 'reset') || 'start',
          minutes: typeof act.args.minutes === 'number' ? act.args.minutes : undefined
        });
      } else if (act.name === 'set_custom_message') {
        if (typeof act.args.message === 'string') {
          setCustomMessage(act.args.message);
        }
        if (typeof act.args.icon === 'string' && ['none', 'robot', 'heart', 'star', 'coffee', 'rocket'].includes(act.args.icon)) {
          setCustomIcon(act.args.icon as CustomIconType);
        }
        setScreen('message');
        playRobotSound('happy', soundEnabled);
      } else if (act.name === 'add_task') {
        if (typeof act.args.title === 'string' && act.args.title.trim()) {
          handleAddTask(act.args.title.trim());
          setScreen('tasks');
        }
      } else if (act.name === 'set_alarm') {
        setAlarm(prev => ({
          enabled: Boolean(act.args.enabled),
          time: typeof act.args.time24h === 'string' && /^\d{2}:\d{2}$/.test(act.args.time24h) ? act.args.time24h : prev.time,
          label: typeof act.args.label === 'string' && act.args.label.trim() ? act.args.label : prev.label,
        }));
        playRobotSound('tap', soundEnabled);
      } else if (act.name === 'set_mood') {
        const m = act.args.mood as ARVISMood;
        if (CORE_MOODS.includes(m)) {
          setMood(m);
          setScreen('face');
        }
      }
    });
  }, [powerOn, soundEnabled, handleAddTask]);

  const handleSingleTap = () => {
    if (!powerOn) return;
    if (alarmRinging) {
      setAlarmRinging(false);
      return;
    }
    playRobotSound('tap', soundEnabled);
    if (state === 'Sleeping') {
      setState('Idle');
      setMood('Happy');
      return;
    }
    setIsVoiceModalOpen(true);
  };

  const handleDoubleTap = useCallback(() => {
    if (!powerOn) return;
    playRobotSound('screen', soundEnabled);
    const screens: ARVISScreen[] = ['face', 'clock', 'weather', 'pomodoro', 'message', 'tasks', 'games'];
    setScreen(prev => {
      const idx = screens.indexOf(prev);
      return screens[(idx + 1) % screens.length];
    });
  }, [powerOn, soundEnabled]);

  const handleLongPressSleep = () => {
    if (!powerOn) return;
    if (state === 'Sleeping') {
      setState('Idle');
      setMood('Happy');
      playRobotSound('happy', soundEnabled);
    } else {
      setState('Sleeping');
      setMood('Sleepy');
      playRobotSound('sleep', soundEnabled);
    }
  };

  const handleShake = () => {
    if (!powerOn) return;
    playRobotSound('dizzy', soundEnabled);
    setScreen('face');
    setMood('Dizzy');
    setState('Idle');
    setTimeout(() => {
      setMood('Happy');
    }, 3000);
  };

  const handleFlip = () => {
    if (!powerOn) return;
    setScreen('face');
    setState('Sleeping');
    setMood('Sleepy');
    playRobotSound('sleep', soundEnabled);
  };

  const handleLift = () => {
    if (!powerOn) return;
    setScreen('face');
    setState('Idle');
    setMood('Excited');
    playRobotSound('happy', soundEnabled);
  };

  const handleCalibrateGyro = () => {
    if (!powerOn) return;
    setState('Idle');
    setMood('Happy');
    setCustomMessage('MPU6050 Base Zeroed!');
    setScreen('message');
    playRobotSound('happy', soundEnabled);
  };

  const handleTogglePower = () => {
    const nextPower = !powerOn;
    setPowerOn(nextPower);
    setAlarmRinging(false);
    if (nextPower) {
      setState('Idle');
      setMood('Happy');
      setScreen('face');
    } else {
      setIsVoiceModalOpen(false);
    }
  };

  const handleGameOver = useCallback((game: GameType, score: number) => {
    setGameScores(prev => ({
      ...prev,
      [game]: Math.max(prev[game], score)
    }));
  }, []);

  return (
    <div className="min-h-screen bg-slate-950 text-slate-100 flex flex-col font-sans select-none">
      
      {/* Top Navbar */}
      <header className="bg-slate-900 border-b border-slate-800 px-6 py-4 flex flex-col sm:flex-row justify-between items-center gap-4">
        <div className="flex items-center gap-3">
          <div className="w-10 h-10 rounded-xl bg-cyan-500/20 border border-cyan-500/40 flex items-center justify-center text-cyan-400 shadow-[0_0_15px_rgba(6,182,212,0.3)]">
            <Bot className="w-6 h-6 animate-pulse" />
          </div>
          <div>
            <h1 className="text-lg font-bold text-cyan-400 flex items-center gap-2">
              ARVIS AI Robot Companion
              <span className="text-[10px] bg-cyan-950 px-2 py-0.5 rounded text-cyan-300 border border-cyan-500/30">ESP32-C3 Pro</span>
            </h1>
            <p className="text-xs text-slate-400">Bengali &amp; English Voice AI, Tasks, Weather + AQI, 3 Games &amp; ESP32 Studio</p>
          </div>
        </div>

        <div className="flex flex-wrap items-center gap-2">
          <button
            onClick={() => setActiveTab('simulator')}
            className={`px-4 py-2 rounded-xl text-xs font-bold transition flex items-center gap-2 cursor-pointer ${activeTab === 'simulator' ? 'bg-cyan-500 text-slate-950 shadow' : 'bg-slate-800 text-slate-300 hover:bg-slate-700'}`}
          >
            <Bot className="w-4 h-4" />
            Simulator
          </button>
          <button
            onClick={() => setActiveTab('firmware')}
            className={`px-4 py-2 rounded-xl text-xs font-bold transition flex items-center gap-2 cursor-pointer ${activeTab === 'firmware' ? 'bg-cyan-500 text-slate-950 shadow' : 'bg-slate-800 text-slate-300 hover:bg-slate-700'}`}
          >
            <Code className="w-4 h-4" />
            Firmware Studio
          </button>
          <button
            onClick={() => setActiveTab('wiring')}
            className={`px-4 py-2 rounded-xl text-xs font-bold transition flex items-center gap-2 cursor-pointer ${activeTab === 'wiring' ? 'bg-cyan-500 text-slate-950 shadow' : 'bg-slate-800 text-slate-300 hover:bg-slate-700'}`}
          >
            <Cpu className="w-4 h-4" />
            Wiring Guide
          </button>
          <button
            onClick={() => powerOn && setIsVoiceModalOpen(true)}
            disabled={!powerOn}
            className="px-4 py-2 bg-indigo-600 hover:bg-indigo-500 disabled:opacity-50 text-white rounded-xl text-xs font-bold transition flex items-center gap-2 cursor-pointer shadow"
          >
            <MessageSquare className="w-4 h-4" />
            AI Voice Chat
          </button>
        </div>
      </header>

      {/* Main Body */}
      <main className="flex-1 flex flex-col items-center justify-center p-6 gap-6 max-w-5xl mx-auto w-full">
        
        {activeTab === 'simulator' && (
          <div className="flex flex-col items-center gap-6 w-full">
            
            {/* OLED Screen Preview Deck */}
            <div className="flex flex-col items-center">
              <div className="text-xs uppercase tracking-wider text-slate-400 mb-2 font-mono flex items-center gap-2">
                <span className={`w-2 h-2 rounded-full ${powerOn ? 'bg-cyan-400 animate-ping' : 'bg-slate-600'}`}></span>
                1.3" I2C OLED Display (128x64 Matrix)
              </div>
              <OLEDDisplay
                powerOn={powerOn}
                state={state}
                screen={screen}
                mood={mood}
                customMessage={customMessage}
                customIcon={customIcon}
                weather={weather}
                tasks={tasks}
                onToggleTask={handleToggleTask}
                activeGame={activeGame}
                gameScores={gameScores}
                onGameOver={handleGameOver}
                onNextScreen={handleDoubleTap}
                soundEnabled={soundEnabled}
                nightDimmed={nightDimmed}
                batteryLevel={batteryLevel}
                isCharging={isCharging}
                alarmEnabled={alarm.enabled}
                alarmRinging={alarmRinging}
                alarmLabel={alarm.label}
                onDismissAlarm={() => setAlarmRinging(false)}
                pomodoroCommand={pomodoroCommand}
              />
            </div>

            {/* Hardware Physical Control Deck */}
            <HardwareControlPanel
              state={state}
              screen={screen}
              onSelectScreen={(s) => { playRobotSound('screen', soundEnabled); setScreen(s); }}
              mood={mood}
              onMoodChange={(m) => {
                setMood(m);
                if (m === 'Happy' || m === 'Excited') playRobotSound('happy', soundEnabled);
                else if (m === 'Sad') playRobotSound('sad', soundEnabled);
                else if (m === 'Angry') playRobotSound('angry', soundEnabled);
                else if (m === 'Dizzy') playRobotSound('dizzy', soundEnabled);
                else if (m === 'Love') playRobotSound('love', soundEnabled);
                else if (m === 'Sleepy') playRobotSound('sleep', soundEnabled);
              }}
              customMessage={customMessage}
              onCustomMessageChange={setCustomMessage}
              customIcon={customIcon}
              onCustomIconChange={setCustomIcon}
              weatherCity={weatherCity}
              availableCities={CITIES}
              onWeatherCityChange={setWeatherCity}
              connectedWifi={connectedWifi}
              onSingleTap={handleSingleTap}
              onDoubleTap={handleDoubleTap}
              onLongPressSleep={handleLongPressSleep}
              onShake={handleShake}
              onFlip={handleFlip}
              onLift={handleLift}
              powerOn={powerOn}
              onTogglePower={handleTogglePower}
              activeGame={activeGame}
              onSelectGame={setActiveGame}
              onOpenWiFiSetup={() => setIsWiFiModalOpen(true)}
              soundEnabled={soundEnabled}
              onToggleSound={() => setSoundEnabled(v => !v)}
              soundStyle={soundStyle}
              onSoundStyleChange={setSoundStyle}
              voicePersona={voicePersona}
              onVoicePersonaChange={setVoicePersona}
              nightDimmed={nightDimmed}
              onToggleNightDim={() => setNightDimmed(v => !v)}
              batteryLevel={batteryLevel}
              onBatteryLevelChange={setBatteryLevel}
              isCharging={isCharging}
              onToggleCharging={() => setIsCharging(v => !v)}
              alarm={alarm}
              onAlarmChange={setAlarm}
              onTestAlarm={() => { setAlarmRinging(true); playRobotSound('alarm', soundEnabled); }}
              tasks={tasks}
              onAddTask={handleAddTask}
              onToggleTask={handleToggleTask}
              onDeleteTask={handleDeleteTask}
              diagnostics={diagnostics}
              isTestingHardware={isTestingHardware}
              onRunDiagnostics={handleRunDiagnostics}
              onCalibrateGyro={handleCalibrateGyro}
            />

          </div>
        )}

        {activeTab === 'firmware' && <FirmwareStudio />}
        {activeTab === 'wiring' && <WiringGuide />}

      </main>

      {/* Modals */}
      <VoiceAssistantModal
        isOpen={isVoiceModalOpen}
        onClose={() => setIsVoiceModalOpen(false)}
        currentMood={mood}
        onMoodChange={setMood}
        onStateChange={setState}
        language={language}
        onLanguageChange={setLanguage}
        voicePersona={voicePersona}
        onVoicePersonaChange={setVoicePersona}
        onExecuteActions={handleExecuteAIActions}
        soundEnabled={soundEnabled}
      />

      <WiFiSetupModal
        isOpen={isWiFiModalOpen}
        onClose={() => setIsWiFiModalOpen(false)}
        connectedWifi={connectedWifi}
        onConnectWifi={setConnectedWifi}
      />

      {/* Footer */}
      <footer className="bg-slate-900 border-t border-slate-800 py-4 text-center text-xs text-slate-500">
        ARVIS ESP32-C3 Pro AI Robot Companion &bull; Ready for Physical Build
      </footer>

    </div>
  );
}
