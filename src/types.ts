export type ARVISState = 'Idle' | 'Listening' | 'Thinking' | 'Speaking' | 'Sleeping';

export type ARVISScreen = 'face' | 'clock' | 'weather' | 'pomodoro' | 'message' | 'tasks' | 'games';

export type ARVISMood =
  | 'Happy'
  | 'Sad'
  | 'Excited'
  | 'Angry'
  | 'Sleepy'
  | 'Dizzy'
  | 'Thinking'
  | 'Love';

export type GameType = 'jump' | 'flappy' | 'dodge';

export type CustomIconType = 'none' | 'robot' | 'heart' | 'star' | 'coffee' | 'rocket';

export interface GameScores {
  jump: number;
  flappy: number;
  dodge: number;
}

export interface WeatherCity {
  name: string;
  lat: number;
  lon: number;
}

export interface ForecastDay {
  day: string;
  min: number;
  max: number;
  rainChance: number;
}

export interface WeatherData {
  temp: number;
  condition: string;
  humidity: number;
  windSpeed: number;
  locationName: string;
  aqi?: number;
  aqiLabel?: string;
  forecast?: ForecastDay[];
  loading: boolean;
  error?: string;
}

export interface DailyTask {
  id: string;
  title: string;
  done: boolean;
}

export interface DiagnosticStep {
  id: string;
  label: string;
  status: 'pending' | 'running' | 'pass' | 'fail';
  detail?: string;
}

export interface ChatMessage {
  id: string;
  sender: 'user' | 'arvis';
  text: string;
  timestamp: Date;
  mood?: ARVISMood;
}

export interface AlarmConfig {
  enabled: boolean;
  time: string; // HH:MM 24h
  label: string;
}

export interface PomodoroCommand {
  id: number;
  action: 'start' | 'pause' | 'reset';
  minutes?: number;
}

export interface ARVISAction {
  name: string;
  args: Record<string, any>;
}
