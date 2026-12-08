import React, { useState, useEffect } from 'react';
import {
  ARVISState, ARVISScreen, ARVISMood, GameType, CustomIconType,
  WeatherCity, AlarmConfig, DailyTask, DiagnosticStep
} from '../types';
import {
  Mic, RefreshCw, Moon, Sun, Smartphone, Gamepad2, MessageSquareText,
  Monitor, Send, MapPin, Wifi, Volume2, VolumeX, Bell, BatteryCharging,
  BatteryLow, Battery, Sparkles, CheckSquare, Plus, Trash2, Activity, CheckCircle2, UserCheck
} from 'lucide-react';
import { SoundStyle, VoicePersona } from '../utils/soundEffects';

interface HardwareControlPanelProps {
  state: ARVISState;
  screen: ARVISScreen;
  onSelectScreen: (s: ARVISScreen) => void;
  mood: ARVISMood;
  onMoodChange: (m: ARVISMood) => void;
  customMessage: string;
  onCustomMessageChange: (msg: string) => void;
  customIcon: CustomIconType;
  onCustomIconChange: (icon: CustomIconType) => void;
  weatherCity: WeatherCity;
  availableCities: WeatherCity[];
  onWeatherCityChange: (city: WeatherCity) => void;
  connectedWifi: string | null;
  onSingleTap: () => void;
  onDoubleTap: () => void;
  onLongPressSleep: () => void;
  onShake: () => void;
  onFlip: () => void;
  onLift: () => void;
  powerOn: boolean;
  onTogglePower: () => void;
  activeGame: GameType;
  onSelectGame: (g: GameType) => void;
  onOpenWiFiSetup: () => void;
  soundEnabled: boolean;
  onToggleSound: () => void;
  soundStyle: SoundStyle;
  onSoundStyleChange: (s: SoundStyle) => void;
  voicePersona: VoicePersona;
  onVoicePersonaChange: (v: VoicePersona) => void;
  nightDimmed: boolean;
  onToggleNightDim: () => void;
  batteryLevel: number;
  onBatteryLevelChange: (lvl: number) => void;
  isCharging: boolean;
  onToggleCharging: () => void;
  alarm: AlarmConfig;
  onAlarmChange: (alarm: AlarmConfig) => void;
  onTestAlarm: () => void;
  tasks: DailyTask[];
  onAddTask: (title: string) => void;
  onToggleTask: (id: string) => void;
  onDeleteTask: (id: string) => void;
  diagnostics: DiagnosticStep[];
  isTestingHardware: boolean;
  onRunDiagnostics: () => void;
  onCalibrateGyro: () => void;
}

const CORE_MOODS: ARVISMood[] = [
  'Happy', 'Sad', 'Excited', 'Angry', 'Sleepy', 'Dizzy', 'Thinking', 'Love'
];

const SCREENS: { id: ARVISScreen; label: string }[] = [
  { id: 'face', label: 'Face' },
  { id: 'clock', label: 'Clock' },
  { id: 'weather', label: 'Weather' },
  { id: 'pomodoro', label: 'Pomodoro' },
  { id: 'message', label: 'Message' },
  { id: 'tasks', label: 'Tasks' },
  { id: 'games', label: 'Games' },
];

const CUSTOM_ICONS: { id: CustomIconType; label: string }[] = [
  { id: 'robot', label: '🤖 Robot' },
  { id: 'heart', label: '♥ Heart' },
  { id: 'star', label: '★ Star' },
  { id: 'coffee', label: '☕ Coffee' },
  { id: 'rocket', label: '🚀 Rocket' },
  { id: 'none', label: 'Text Only' },
];

export const HardwareControlPanel: React.FC<HardwareControlPanelProps> = ({
  state,
  screen,
  onSelectScreen,
  mood,
  onMoodChange,
  customMessage,
  onCustomMessageChange,
  customIcon,
  onCustomIconChange,
  weatherCity,
  availableCities,
  onWeatherCityChange,
  connectedWifi,
  onSingleTap,
  onDoubleTap,
  onLongPressSleep,
  onShake,
  onFlip,
  onLift,
  powerOn,
  onTogglePower,
  activeGame,
  onSelectGame,
  onOpenWiFiSetup,
  soundEnabled,
  onToggleSound,
  soundStyle,
  onSoundStyleChange,
  voicePersona,
  onVoicePersonaChange,
  nightDimmed,
  onToggleNightDim,
  batteryLevel,
  onBatteryLevelChange,
  isCharging,
  onToggleCharging,
  alarm,
  onAlarmChange,
  onTestAlarm,
  tasks,
  onAddTask,
  onToggleTask,
  onDeleteTask,
  diagnostics,
  isTestingHardware,
  onRunDiagnostics,
  onCalibrateGyro
}) => {
  const [draftMessage, setDraftMessage] = useState(customMessage);
  const [newTaskTitle, setNewTaskTitle] = useState('');

  useEffect(() => {
    setDraftMessage(customMessage);
  }, [customMessage]);

  const handleApplyMessage = (e?: React.FormEvent) => {
    if (e) e.preventDefault();
    onCustomMessageChange(draftMessage.trim() || 'ARVIS is ready!');
    if (powerOn) {
      onSelectScreen('message');
    }
  };

  const handleCreateTask = (e: React.FormEvent) => {
    e.preventDefault();
    if (!newTaskTitle.trim()) return;
    onAddTask(newTaskTitle.trim());
    setNewTaskTitle('');
    if (powerOn) onSelectScreen('tasks');
  };

  return (
    <div className="bg-slate-900 border border-slate-800 rounded-2xl p-5 shadow-2xl max-w-2xl w-full flex flex-col gap-5">
      
      {/* Device Body Top Header */}
      <div className="flex flex-wrap justify-between items-center gap-3 border-b border-slate-800 pb-3">
        <div>
          <h2 className="text-lg font-bold text-cyan-400 flex items-center gap-2">
            <Sparkles className="w-5 h-5 text-cyan-400" />
            ESP32-C3 Pro ARVIS Hardware Deck
          </h2>
          <p className="text-xs text-slate-400">Physical touch, MPU6050 gyro, J5019 power, speaker, tasks &amp; diagnostics</p>
        </div>
        <div className="flex flex-wrap items-center gap-2">
          <button
            onClick={onToggleSound}
            title={soundEnabled ? 'Mute Sounds' : 'Enable Sounds'}
            className={`px-2.5 py-1.5 text-xs font-medium rounded-lg border flex items-center gap-1 cursor-pointer transition ${soundEnabled ? 'bg-slate-800 text-cyan-300 border-cyan-500/30 hover:bg-slate-700' : 'bg-slate-950 text-slate-500 border-slate-800'}`}
          >
            {soundEnabled ? <Volume2 className="w-3.5 h-3.5" /> : <VolumeX className="w-3.5 h-3.5" />}
            {soundEnabled ? 'Sound On' : 'Muted'}
          </button>
          <button
            onClick={() => onSoundStyleChange(soundStyle === 'human' ? 'synth' : 'human')}
            title="Switch between Natural Human AI Voice and Robot Synth Chimes"
            className={`px-2.5 py-1.5 text-xs font-semibold rounded-lg border flex items-center gap-1 cursor-pointer transition ${soundStyle === 'human' ? 'bg-emerald-950/70 text-emerald-300 border-emerald-500/40' : 'bg-slate-800 text-slate-300 border-slate-700'}`}
          >
            <UserCheck className="w-3.5 h-3.5" />
            {soundStyle === 'human' ? 'Human Voice' : 'Robot Synth'}
          </button>
          {soundStyle === 'human' && (
            <select
              value={voicePersona}
              onChange={(e) => onVoicePersonaChange(e.target.value as VoicePersona)}
              aria-label="Human Voice Persona"
              className="bg-slate-800 border border-slate-700 rounded-lg px-2 py-1.5 text-xs text-cyan-300 focus:outline-none focus:border-cyan-500 cursor-pointer"
            >
              <option value="Zephyr">Zephyr (Soft Human)</option>
              <option value="Kore">Kore (Warm Female)</option>
              <option value="Puck">Puck (Cheerful)</option>
              <option value="Charon">Charon (Deep Calm)</option>
              <option value="Fenrir">Fenrir (Energetic)</option>
            </select>
          )}
          <button
            onClick={onToggleNightDim}
            title="Toggle OLED Night Dimming & Burn-in Shift"
            className={`px-2.5 py-1.5 text-xs font-medium rounded-lg border flex items-center gap-1 cursor-pointer transition ${nightDimmed ? 'bg-indigo-950 text-indigo-300 border-indigo-500/40' : 'bg-slate-800 text-slate-300 border-slate-700 hover:bg-slate-700'}`}
          >
            <Moon className="w-3.5 h-3.5" />
            {nightDimmed ? 'Night Dim' : 'Full Bright'}
          </button>
          <button
            onClick={onOpenWiFiSetup}
            className="px-3 py-1.5 bg-slate-800 hover:bg-slate-700 text-cyan-300 text-xs font-medium rounded-lg border border-cyan-500/30 flex items-center gap-1.5 cursor-pointer"
          >
            <Wifi className="w-3.5 h-3.5" />
            {connectedWifi ? `Wi-Fi: ${connectedWifi}` : 'ARVIS-Setup'}
          </button>
        </div>
      </div>

      {/* Physical Hardware Controls Grid */}
      <div className="grid grid-cols-1 md:grid-cols-2 gap-4">
        
        {/* TTP223 Touch & Power Switch */}
        <div className="bg-slate-950 p-4 rounded-xl border border-slate-800 flex flex-col gap-3">
          <h3 className="text-xs font-semibold text-slate-300 uppercase tracking-wider">Touch &amp; Power Controls</h3>
          
          <div className="flex gap-2">
            <button
              onClick={onSingleTap}
              disabled={!powerOn}
              className="flex-1 py-3 px-3 bg-cyan-600 hover:bg-cyan-500 disabled:opacity-50 text-slate-950 font-bold rounded-lg text-xs flex items-center justify-center gap-2 shadow cursor-pointer transition active:scale-95"
            >
              <Mic className="w-4 h-4" />
              Tap (Talk)
            </button>
            <button
              onClick={onDoubleTap}
              disabled={!powerOn}
              className="px-3 py-3 bg-slate-800 hover:bg-slate-700 disabled:opacity-50 text-cyan-300 font-bold rounded-lg text-xs flex items-center justify-center gap-1 cursor-pointer transition active:scale-95"
            >
              <RefreshCw className="w-3.5 h-3.5" />
              Double Tap
            </button>
          </div>

          <div className="flex items-center justify-between pt-1">
            <button
              onClick={onLongPressSleep}
              disabled={!powerOn}
              className="px-3 py-2 bg-indigo-950 hover:bg-indigo-900 disabled:opacity-50 text-indigo-300 border border-indigo-500/30 font-medium rounded-lg text-xs flex items-center gap-1.5 cursor-pointer"
            >
              <Moon className="w-3.5 h-3.5" />
              {state === 'Sleeping' ? 'Long Press (Wake)' : 'Long Press (Sleep)'}
            </button>

            <div className="flex items-center gap-2">
              <span className="text-xs text-slate-400">Power Switch</span>
              <button
                onClick={onTogglePower}
                aria-label="Toggle Power Switch"
                className={`w-12 h-6 flex items-center rounded-full p-1 transition cursor-pointer ${powerOn ? 'bg-cyan-500 justify-end' : 'bg-slate-700 justify-start'}`}
              >
                <div className="w-4 h-4 rounded-full bg-slate-950 shadow"></div>
              </button>
            </div>
          </div>
        </div>

        {/* MPU6050 Gyro Sensors & J5019 LiPo Battery */}
        <div className="bg-slate-950 p-4 rounded-xl border border-slate-800 flex flex-col justify-between gap-3">
          <div>
            <div className="flex items-center justify-between mb-2.5">
              <h3 className="text-xs font-semibold text-slate-300 uppercase tracking-wider">MPU6050 Gyro &amp; Motion</h3>
              <button
                type="button"
                disabled={!powerOn}
                onClick={onCalibrateGyro}
                className="px-2 py-0.5 rounded bg-slate-800 hover:bg-slate-700 disabled:opacity-50 text-cyan-300 border border-cyan-500/30 text-[10px] font-semibold cursor-pointer"
                title="Current orientation is locked as base on power-on; click to re-zero manually"
              >
                Re-Zero Base
              </button>
            </div>
            <div className="grid grid-cols-3 gap-2">
              <button
                onClick={onShake}
                disabled={!powerOn}
                className="py-2 px-2 bg-slate-800 hover:bg-slate-700 disabled:opacity-50 text-cyan-300 rounded text-xs font-medium cursor-pointer flex flex-col items-center gap-1"
              >
                <Smartphone className="w-4 h-4 text-yellow-400" />
                Shake (Dizzy)
              </button>
              <button
                onClick={onFlip}
                disabled={!powerOn}
                className="py-2 px-2 bg-slate-800 hover:bg-slate-700 disabled:opacity-50 text-indigo-300 rounded text-xs font-medium cursor-pointer flex flex-col items-center gap-1"
              >
                <Moon className="w-4 h-4" />
                Invert (Sleep)
              </button>
              <button
                onClick={onLift}
                disabled={!powerOn}
                className="py-2 px-2 bg-slate-800 hover:bg-slate-700 disabled:opacity-50 text-emerald-300 rounded text-xs font-medium cursor-pointer flex flex-col items-center gap-1"
              >
                <Sun className="w-4 h-4" />
                Lift (Wake)
              </button>
            </div>
          </div>

          {/* 3.7V 500mAh LiPo + J5019 Power Monitor */}
          <div className="border-t border-slate-800 pt-2.5 flex flex-col gap-1.5">
            <div className="flex justify-between items-center text-xs">
              <span className={`flex items-center gap-1.5 font-medium ${batteryLevel < 20 && !isCharging ? 'text-red-400' : 'text-emerald-400'}`}>
                {isCharging ? (
                  <BatteryCharging className="w-4 h-4 text-cyan-400" />
                ) : batteryLevel < 20 ? (
                  <BatteryLow className="w-4 h-4 text-red-400" />
                ) : (
                  <Battery className="w-4 h-4" />
                )}
                3.7V LiPo: {Math.round(batteryLevel)}% {isCharging ? '(Charging)' : batteryLevel < 20 ? '(LOW!)' : ''}
              </span>
              <button
                onClick={onToggleCharging}
                className={`px-2 py-0.5 rounded text-[11px] font-semibold cursor-pointer border transition ${isCharging ? 'bg-cyan-500/20 text-cyan-300 border-cyan-500/40' : 'bg-slate-800 text-slate-300 border-slate-700 hover:bg-slate-700'}`}
              >
                {isCharging ? '⚡ Type-C Connected' : 'Plug Type-C'}
              </button>
            </div>
            <input
              type="range"
              min={5}
              max={100}
              value={batteryLevel}
              onChange={(e) => onBatteryLevelChange(Number(e.target.value))}
              aria-label="Simulate LiPo Battery Level"
              className="w-full accent-cyan-400 h-1.5 bg-slate-800 rounded-lg cursor-pointer"
            />
          </div>
        </div>

      </div>

      {/* Test All Hardware One-Click Diagnostic Runner */}
      <div className="bg-slate-950 p-4 rounded-xl border border-slate-800 flex flex-col gap-3">
        <div className="flex flex-wrap justify-between items-center gap-2">
          <h3 className="text-xs font-semibold text-slate-300 uppercase tracking-wider flex items-center gap-2">
            <Activity className="w-4 h-4 text-emerald-400" />
            Hardware Diagnostic Self-Test
          </h3>
          <button
            type="button"
            disabled={!powerOn || isTestingHardware}
            onClick={onRunDiagnostics}
            className="px-3.5 py-1.5 bg-emerald-500 hover:bg-emerald-400 disabled:opacity-50 text-slate-950 font-bold text-xs rounded-lg flex items-center gap-1.5 cursor-pointer transition shadow"
          >
            <Activity className={`w-3.5 h-3.5 ${isTestingHardware ? 'animate-spin' : ''}`} />
            {isTestingHardware ? 'Testing Hardware...' : 'Test All Hardware'}
          </button>
        </div>

        {diagnostics.length > 0 && (
          <div className="grid grid-cols-1 sm:grid-cols-2 gap-2">
            {diagnostics.map(step => (
              <div
                key={step.id}
                className={`px-3 py-2 rounded-lg border text-xs flex items-center justify-between gap-2 ${
                  step.status === 'pass'
                    ? 'bg-emerald-950/40 border-emerald-500/30 text-emerald-300'
                    : step.status === 'running'
                    ? 'bg-cyan-950/50 border-cyan-500/40 text-cyan-300 animate-pulse'
                    : step.status === 'fail'
                    ? 'bg-red-950/40 border-red-500/30 text-red-300'
                    : 'bg-slate-900 border-slate-800 text-slate-500'
                }`}
              >
                <div className="flex items-center gap-2 truncate">
                  <CheckCircle2 className="w-3.5 h-3.5 shrink-0" />
                  <span className="truncate font-medium">{step.label}</span>
                </div>
                <span className="text-[10px] font-mono uppercase shrink-0">
                  {step.detail || step.status}
                </span>
              </div>
            ))}
          </div>
        )}
      </div>

      {/* Screen Switcher & Weather City */}
      <div className="bg-slate-950 p-4 rounded-xl border border-slate-800 flex flex-col gap-3">
        <div className="flex flex-wrap justify-between items-center gap-2">
          <h3 className="text-xs font-semibold text-slate-300 uppercase tracking-wider flex items-center gap-2">
            <Monitor className="w-4 h-4 text-cyan-400" />
            OLED Screen Switcher
          </h3>
          <div className="flex items-center gap-1.5">
            <MapPin className="w-3.5 h-3.5 text-cyan-400" />
            <select
              value={weatherCity.name}
              onChange={(e) => {
                const found = availableCities.find(c => c.name === e.target.value);
                if (found) onWeatherCityChange(found);
              }}
              className="bg-slate-900 border border-slate-800 rounded-lg px-2 py-1 text-[11px] text-cyan-300 focus:outline-none focus:border-cyan-500"
            >
              {availableCities.map(c => (
                <option key={c.name} value={c.name}>{c.name}</option>
              ))}
            </select>
          </div>
        </div>
        <div className="grid grid-cols-4 sm:grid-cols-7 gap-2">
          {SCREENS.map(s => (
            <button
              key={s.id}
              onClick={() => onSelectScreen(s.id)}
              disabled={!powerOn}
              className={`py-2 px-1 text-center rounded-lg text-xs font-bold transition cursor-pointer disabled:opacity-50 ${screen === s.id ? 'bg-cyan-500 text-slate-950 shadow' : 'bg-slate-800 text-slate-300 hover:bg-slate-700'}`}
            >
              {s.label}
            </button>
          ))}
        </div>
      </div>

      {/* Daily Task / Study Checklist */}
      <div className="bg-slate-950 p-4 rounded-xl border border-slate-800 flex flex-col gap-3">
        <h3 className="text-xs font-semibold text-slate-300 uppercase tracking-wider flex items-center gap-2">
          <CheckSquare className="w-4 h-4 text-cyan-400" />
          Daily Tasks &amp; Study Checklist (টাস্ক লিস্ট)
        </h3>
        <form onSubmit={handleCreateTask} className="flex gap-2">
          <input
            type="text"
            value={newTaskTitle}
            onChange={(e) => setNewTaskTitle(e.target.value)}
            placeholder="নতুন টাস্ক লিখুন (যেমন: Math Study, Drink Water)..."
            className="flex-1 bg-slate-900 border border-slate-800 rounded-lg px-3 py-2 text-xs text-slate-100 focus:outline-none focus:border-cyan-500"
          />
          <button
            type="submit"
            className="px-3.5 py-2 bg-cyan-500 hover:bg-cyan-400 text-slate-950 font-bold text-xs rounded-lg flex items-center gap-1 cursor-pointer"
          >
            <Plus className="w-3.5 h-3.5" />
            Add
          </button>
        </form>
        <div className="space-y-1.5 max-h-36 overflow-y-auto">
          {tasks.map(t => (
            <div key={t.id} className="flex items-center justify-between bg-slate-900 border border-slate-800 rounded-lg px-3 py-1.5 text-xs">
              <button
                type="button"
                onClick={() => onToggleTask(t.id)}
                className={`flex items-center gap-2 text-left flex-1 cursor-pointer ${t.done ? 'line-through text-slate-500' : 'text-slate-200'}`}
              >
                <span className={`w-4 h-4 rounded border flex items-center justify-center text-[10px] font-bold ${t.done ? 'bg-cyan-500 border-cyan-400 text-slate-950' : 'border-slate-600'}`}>
                  {t.done ? '✓' : ''}
                </span>
                <span>{t.title}</span>
              </button>
              <button
                type="button"
                onClick={() => onDeleteTask(t.id)}
                className="text-slate-500 hover:text-red-400 p-1 cursor-pointer"
                aria-label="Delete task"
              >
                <Trash2 className="w-3.5 h-3.5" />
              </button>
            </div>
          ))}
        </div>
      </div>

      {/* Daily Alarm & Reminder */}
      <div className="bg-slate-950 p-4 rounded-xl border border-slate-800 flex flex-col gap-2.5">
        <div className="flex flex-wrap justify-between items-center gap-2">
          <h3 className="text-xs font-semibold text-slate-300 uppercase tracking-wider flex items-center gap-2">
            <Bell className="w-4 h-4 text-amber-400" />
            Alarm &amp; Daily Reminder (অ্যালার্ম ও রিমাইন্ডার)
          </h3>
          <div className="flex items-center gap-2">
            <button
              type="button"
              disabled={!powerOn}
              onClick={onTestAlarm}
              className="px-2.5 py-1 bg-slate-800 hover:bg-slate-700 disabled:opacity-50 text-amber-300 text-[11px] font-medium rounded border border-slate-700 cursor-pointer"
            >
              Test Chime
            </button>
            <button
              type="button"
              onClick={() => onAlarmChange({ ...alarm, enabled: !alarm.enabled })}
              className={`px-3 py-1 rounded text-[11px] font-bold cursor-pointer transition ${alarm.enabled ? 'bg-amber-500 text-slate-950' : 'bg-slate-800 text-slate-400'}`}
            >
              {alarm.enabled ? 'ON' : 'OFF'}
            </button>
          </div>
        </div>
        <div className="flex flex-wrap gap-2">
          <input
            type="time"
            value={alarm.time}
            onChange={(e) => onAlarmChange({ ...alarm, time: e.target.value })}
            className="bg-slate-900 border border-slate-800 rounded-lg px-3 py-1.5 text-xs text-cyan-300 focus:outline-none focus:border-cyan-500"
          />
          <input
            type="text"
            value={alarm.label}
            onChange={(e) => onAlarmChange({ ...alarm, label: e.target.value })}
            placeholder="Reminder label (e.g. Study Time / Drink Water)"
            className="flex-1 min-w-[180px] bg-slate-900 border border-slate-800 rounded-lg px-3 py-1.5 text-xs text-slate-100 focus:outline-none focus:border-cyan-500"
          />
        </div>
      </div>

      {/* Core 8 Mood Selector */}
      <div className="bg-slate-950 p-4 rounded-xl border border-slate-800 flex flex-col gap-3">
        <div className="flex justify-between items-center">
          <h3 className="text-xs font-semibold text-slate-300 uppercase tracking-wider">
            Mood Selector ({mood})
          </h3>
        </div>
        
        <div className="flex flex-wrap gap-2">
          {CORE_MOODS.map(m => (
            <button
              key={m}
              onClick={() => {
                onMoodChange(m);
                if (powerOn) onSelectScreen('face');
              }}
              disabled={!powerOn}
              className={`px-3 py-1.5 rounded-lg text-xs font-bold transition cursor-pointer disabled:opacity-50 ${mood === m ? 'bg-cyan-500 text-slate-950 shadow' : 'bg-slate-800 text-slate-300 hover:bg-slate-700'}`}
            >
              {m}
            </button>
          ))}
        </div>
      </div>

      {/* Custom Image & Message Input */}
      <div className="bg-slate-950 p-4 rounded-xl border border-slate-800 flex flex-col gap-3">
        <h3 className="text-xs font-semibold text-slate-300 uppercase tracking-wider flex items-center gap-2">
          <MessageSquareText className="w-4 h-4 text-cyan-400" />
          Custom Image / Message (কাস্টম ছবি ও মেসেজ)
        </h3>
        <div className="flex flex-wrap gap-1.5">
          {CUSTOM_ICONS.map(ic => (
            <button
              key={ic.id}
              type="button"
              disabled={!powerOn}
              onClick={() => {
                onCustomIconChange(ic.id);
                if (powerOn) onSelectScreen('message');
              }}
              className={`px-2.5 py-1 rounded-lg text-[11px] font-medium transition cursor-pointer disabled:opacity-50 ${customIcon === ic.id ? 'bg-cyan-500 text-slate-950 font-bold' : 'bg-slate-800 text-slate-300 hover:bg-slate-700'}`}
            >
              {ic.label}
            </button>
          ))}
        </div>
        <form onSubmit={handleApplyMessage} className="flex gap-2">
          <input
            type="text"
            value={draftMessage}
            onChange={(e) => setDraftMessage(e.target.value)}
            disabled={!powerOn}
            placeholder="OLED-এ দেখানোর জন্য মেসেজ লিখুন..."
            className="flex-1 bg-slate-900 border border-slate-800 rounded-lg px-3 py-2 text-xs text-slate-100 focus:outline-none focus:border-cyan-500 disabled:opacity-50"
          />
          <button
            type="submit"
            disabled={!powerOn}
            className="px-4 py-2 bg-cyan-500 hover:bg-cyan-400 disabled:opacity-50 text-slate-950 font-bold text-xs rounded-lg flex items-center gap-1.5 cursor-pointer transition shadow"
          >
            <Send className="w-3.5 h-3.5" />
            Show
          </button>
        </form>
        <div className="flex flex-wrap gap-1.5">
          {['হ্যালো বস! 😊', 'ফোকাস টাইম 🎯', 'চা-বিরতি ☕', 'ARVIS Online 🤖'].map((preset) => (
            <button
              key={preset}
              type="button"
              disabled={!powerOn}
              onClick={() => {
                setDraftMessage(preset);
                onCustomMessageChange(preset);
                if (powerOn) onSelectScreen('message');
              }}
              className="px-2.5 py-1 bg-slate-800 hover:bg-slate-700 disabled:opacity-50 text-cyan-300 text-[11px] rounded border border-slate-700 cursor-pointer"
            >
              {preset}
            </button>
          ))}
        </div>
      </div>

      {/* Game Selector */}
      <div className="bg-slate-950 p-4 rounded-xl border border-slate-800 flex flex-col gap-3">
        <h3 className="text-xs font-semibold text-slate-300 uppercase tracking-wider flex items-center gap-2">
          <Gamepad2 className="w-4 h-4 text-cyan-400" />
          Retro Games Menu
        </h3>
        <div className="grid grid-cols-3 gap-2">
          {(['jump', 'flappy', 'dodge'] as GameType[]).map(g => (
            <button
              key={g}
              onClick={() => {
                onSelectGame(g);
                if (powerOn) onSelectScreen('games');
              }}
              disabled={!powerOn}
              className={`py-2 px-2 text-center rounded text-xs font-bold uppercase transition cursor-pointer disabled:opacity-50 ${activeGame === g ? 'bg-cyan-500 text-slate-950 shadow' : 'bg-slate-800 text-slate-300 hover:bg-slate-700'}`}
            >
              {g}
            </button>
          ))}
        </div>
      </div>

    </div>
  );
};
