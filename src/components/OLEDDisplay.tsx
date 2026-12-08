import React, { useEffect, useState, useRef, useCallback } from 'react';
import { ARVISState, ARVISScreen, ARVISMood, GameType, WeatherData, CustomIconType, PomodoroCommand, DailyTask } from '../types';
import { playRobotSound } from '../utils/soundEffects';

interface OLEDDisplayProps {
  powerOn: boolean;
  state: ARVISState;
  screen: ARVISScreen;
  mood: ARVISMood;
  customMessage: string;
  customIcon: CustomIconType;
  weather: WeatherData;
  tasks: DailyTask[];
  onToggleTask: (id: string) => void;
  activeGame: GameType;
  gameScores: Record<GameType, number>;
  onGameOver: (game: GameType, score: number) => void;
  onNextScreen: () => void;
  soundEnabled: boolean;
  nightDimmed: boolean;
  batteryLevel: number;
  isCharging: boolean;
  alarmEnabled: boolean;
  alarmRinging: boolean;
  alarmLabel: string;
  onDismissAlarm: () => void;
  pomodoroCommand: PomodoroCommand | null;
}

export const OLEDDisplay: React.FC<OLEDDisplayProps> = ({
  powerOn,
  state,
  screen,
  mood,
  customMessage,
  customIcon,
  weather,
  tasks,
  onToggleTask,
  activeGame,
  gameScores,
  onGameOver,
  onNextScreen,
  soundEnabled,
  nightDimmed,
  batteryLevel,
  isCharging,
  alarmEnabled,
  alarmRinging,
  alarmLabel,
  onDismissAlarm,
  pomodoroCommand
}) => {
  const [booting, setBooting] = useState(true);
  const [bootText, setBootText] = useState('');
  const [now, setNow] = useState(() => new Date());
  const [blink, setBlink] = useState(false);
  const [lookPos, setLookPos] = useState({ x: 0, y: 0 });
  const [burnShift, setBurnShift] = useState({ x: 0, y: 0 });

  // Pomodoro state (backed by refs to avoid nested setState during intervals)
  const [pomodoroTime, setPomodoroTime] = useState(25 * 60);
  const [pomodoroActive, setPomodoroActive] = useState(false);
  const [pomodoroMode, setPomodoroMode] = useState<'work' | 'break'>('work');
  const pomoRef = useRef({ seconds: 25 * 60, mode: 'work' as 'work' | 'break' });

  // Shared game UI state
  const [gameStarted, setGameStarted] = useState(false);
  const [gameCountdown, setGameCountdown] = useState<number | null>(null);
  const [lastScore, setLastScore] = useState<number | null>(null);

  // Jump physics state
  const [jumpPlayerY, setJumpPlayerY] = useState(0);
  const [jumpObsX, setJumpObsX] = useState(100);
  const [jumpScore, setJumpScore] = useState(0);
  const jumpRef = useRef({ y: 0, vy: 0, obsX: 100, score: 0 });

  // Flappy physics state
  const [birdY, setBirdY] = useState(45);
  const [pipeX, setPipeX] = useState(100);
  const [pipeGapTop, setPipeGapTop] = useState(25);
  const [flappyScore, setFlappyScore] = useState(0);
  const flappyRef = useRef({ y: 45, vy: 0, pipeX: 100, gapTop: 25, passed: false, score: 0 });

  // Dodge state
  const [playerX, setPlayerX] = useState(50);
  const [bullets, setBullets] = useState<{ x: number; y: number }[]>([]);
  const [dodgeScore, setDodgeScore] = useState(0);
  const dodgeRef = useRef({
    px: 50,
    bullets: [{ x: 20, y: 0 }, { x: 55, y: -35 }, { x: 85, y: -70 }],
    score: 0
  });

  // Live 1-second clock tick
  useEffect(() => {
    const t = setInterval(() => setNow(new Date()), 1000);
    return () => clearInterval(t);
  }, []);

  // Anti-burn-in pixel shift every 20s for Clock / Sleep / Night mode
  useEffect(() => {
    if (!powerOn) return;
    const shiftTimer = setInterval(() => {
      setBurnShift({
        x: Math.round((Math.random() - 0.5) * 4),
        y: Math.round((Math.random() - 0.5) * 4),
      });
    }, 20000);
    return () => clearInterval(shiftTimer);
  }, [powerOn]);

  // 3-second boot animation whenever power turns ON
  useEffect(() => {
    if (!powerOn) {
      setBooting(false);
      setBootText('');
      setGameStarted(false);
      setGameCountdown(null);
      return;
    }

    setBooting(true);
    const fullText = 'A R V I S';
    let idx = 0;
    setBootText('');

    const typing = setInterval(() => {
      idx++;
      setBootText(fullText.slice(0, idx));
      if (idx >= fullText.length) {
        clearInterval(typing);
      }
    }, 150);

    const done = setTimeout(() => {
      setBooting(false);
      playRobotSound('boot', soundEnabled);
    }, 3000);

    return () => {
      clearInterval(typing);
      clearTimeout(done);
    };
  }, [powerOn, soundEnabled]);

  // Reset game state when switching game or leaving games screen
  useEffect(() => {
    setGameStarted(false);
    setGameCountdown(null);
    setLastScore(null);
  }, [activeGame, screen]);

  // External Pomodoro voice/AI commands
  useEffect(() => {
    if (!pomodoroCommand || !powerOn) return;
    if (pomodoroCommand.action === 'start') {
      if (typeof pomodoroCommand.minutes === 'number' && pomodoroCommand.minutes > 0) {
        const secs = Math.min(90, Math.max(1, Math.round(pomodoroCommand.minutes))) * 60;
        pomoRef.current = { seconds: secs, mode: 'work' };
        setPomodoroMode('work');
        setPomodoroTime(secs);
      }
      setPomodoroActive(true);
      playRobotSound('happy', soundEnabled);
    } else if (pomodoroCommand.action === 'pause') {
      setPomodoroActive(false);
      playRobotSound('tap', soundEnabled);
    } else if (pomodoroCommand.action === 'reset') {
      const secs = (pomodoroCommand.minutes || 25) * 60;
      pomoRef.current = { seconds: secs, mode: 'work' };
      setPomodoroMode('work');
      setPomodoroTime(secs);
      setPomodoroActive(false);
      playRobotSound('tap', soundEnabled);
    }
  }, [pomodoroCommand, powerOn, soundEnabled]);

  // Natural organic blinking
  useEffect(() => {
    if (!powerOn || state === 'Sleeping' || mood === 'Dizzy' || booting) return;
    const interval = setInterval(() => {
      setBlink(true);
      setTimeout(() => setBlink(false), 140);
    }, 3000 + Math.random() * 2000);
    return () => clearInterval(interval);
  }, [powerOn, state, mood, booting]);

  // Organic eye gazing
  useEffect(() => {
    if (!powerOn || state === 'Sleeping' || state === 'Thinking' || screen !== 'face' || mood === 'Dizzy' || booting) return;
    const interval = setInterval(() => {
      const x = (Math.random() - 0.5) * 8;
      const y = (Math.random() - 0.5) * 4;
      setLookPos({ x, y });
    }, 3500);
    return () => clearInterval(interval);
  }, [powerOn, state, screen, mood, booting]);

  // Clean ref-backed Pomodoro 1-second ticker (zero nested setState)
  useEffect(() => {
    if (!pomodoroActive || !powerOn) return;
    const timer = setInterval(() => {
      if (pomoRef.current.seconds <= 1) {
        const nextMode = pomoRef.current.mode === 'work' ? 'break' : 'work';
        const nextSecs = nextMode === 'work' ? 25 * 60 : 5 * 60;
        pomoRef.current = { seconds: nextSecs, mode: nextMode };
        setPomodoroMode(nextMode);
        setPomodoroTime(nextSecs);
        setPomodoroActive(false);
        playRobotSound('alarm', soundEnabled);
      } else {
        pomoRef.current.seconds -= 1;
        setPomodoroTime(pomoRef.current.seconds);
      }
    }, 1000);
    return () => clearInterval(timer);
  }, [pomodoroActive, powerOn, soundEnabled]);

  const finishGame = useCallback((game: GameType, score: number) => {
    playRobotSound('gameover', soundEnabled);
    setGameStarted(false);
    setLastScore(score);
    onGameOver(game, score);
  }, [onGameOver, soundEnabled]);

  // Ref-backed smooth Game Loops
  useEffect(() => {
    if (!powerOn || screen !== 'games' || !gameStarted) return;

    if (activeGame === 'jump') {
      const id = setInterval(() => {
        const g = jumpRef.current;
        g.y = Math.max(0, g.y + g.vy);
        if (g.y > 0) g.vy -= 1.6;
        else g.vy = 0;

        g.obsX -= 3.2;
        if (g.obsX < -6) {
          g.obsX = 104;
          g.score += 1;
          playRobotSound('score', soundEnabled);
        }

        setJumpPlayerY(g.y);
        setJumpObsX(g.obsX);
        setJumpScore(g.score);

        if (g.obsX > 10 && g.obsX < 21 && g.y < 18) {
          clearInterval(id);
          finishGame('jump', g.score);
        }
      }, 33);
      return () => clearInterval(id);
    }

    if (activeGame === 'flappy') {
      const id = setInterval(() => {
        const f = flappyRef.current;
        f.vy += 0.45;
        f.y = Math.max(0, Math.min(86, f.y + f.vy));

        f.pipeX -= 2.4;
        if (f.pipeX < 18 && !f.passed) {
          f.passed = true;
          f.score += 1;
          playRobotSound('score', soundEnabled);
        }
        if (f.pipeX < -10) {
          f.pipeX = 105;
          f.passed = false;
          f.gapTop = 14 + Math.random() * 40;
        }

        setBirdY(f.y);
        setPipeX(f.pipeX);
        setPipeGapTop(f.gapTop);
        setFlappyScore(f.score);

        const hitPipeX = f.pipeX > 12 && f.pipeX < 25;
        const hitPipeY = f.y < f.gapTop || f.y > f.gapTop + 26;
        if (f.y >= 85 || (hitPipeX && hitPipeY)) {
          clearInterval(id);
          finishGame('flappy', f.score);
        }
      }, 33);
      return () => clearInterval(id);
    }

    if (activeGame === 'dodge') {
      const id = setInterval(() => {
        const d = dodgeRef.current;
        let collided = false;
        d.bullets = d.bullets.map(b => {
          const ny = b.y + 3.2;
          if (ny > 100) {
            d.score += 1;
            return { x: 8 + Math.random() * 84, y: -10 };
          }
          if (Math.abs(b.x - d.px) < 9 && ny > 76 && ny < 94) {
            collided = true;
          }
          return { x: b.x, y: ny };
        });

        setBullets(d.bullets.map(b => ({ ...b })));
        setDodgeScore(d.score);

        if (collided) {
          clearInterval(id);
          finishGame('dodge', d.score);
        }
      }, 33);
      return () => clearInterval(id);
    }
  }, [powerOn, screen, gameStarted, activeGame, finishGame, soundEnabled]);

  const startCurrentGame = () => {
    if (!powerOn) return;
    setLastScore(null);
    setGameCountdown(2);
    playRobotSound('countdown', soundEnabled);
    setTimeout(() => {
      setGameCountdown(1);
      playRobotSound('countdown', soundEnabled);
    }, 1000);
    setTimeout(() => {
      setGameCountdown(null);
      playRobotSound('happy', soundEnabled);
      jumpRef.current = { y: 0, vy: 0, obsX: 100, score: 0 };
      setJumpPlayerY(0);
      setJumpObsX(100);
      setJumpScore(0);

      flappyRef.current = { y: 45, vy: 0, pipeX: 100, gapTop: 25, passed: false, score: 0 };
      setBirdY(45);
      setPipeX(100);
      setPipeGapTop(25);
      setFlappyScore(0);

      dodgeRef.current = {
        px: 50,
        bullets: [{ x: 20, y: 0 }, { x: 55, y: -35 }, { x: 85, y: -70 }],
        score: 0
      };
      setPlayerX(50);
      setBullets([...dodgeRef.current.bullets]);
      setDodgeScore(0);

      setGameStarted(true);
    }, 2000);
  };

  const triggerJumpOrFlap = useCallback(() => {
    if (!gameStarted || screen !== 'games' || !powerOn) return;

    if (activeGame === 'jump') {
      if (jumpRef.current.y <= 1) {
        jumpRef.current.vy = 11.5;
        playRobotSound('jump', soundEnabled);
      }
    } else if (activeGame === 'flappy') {
      flappyRef.current.vy = -4.2;
      playRobotSound('jump', soundEnabled);
    }
  }, [gameStarted, screen, powerOn, activeGame, soundEnabled]);

  const moveDodge = (delta: number) => {
    dodgeRef.current.px = Math.max(8, Math.min(92, dodgeRef.current.px + delta));
    setPlayerX(dodgeRef.current.px);
  };

  useEffect(() => {
    const handleKeyDown = (e: KeyboardEvent) => {
      if (screen !== 'games' || !gameStarted || !powerOn) return;
      if (e.code === 'Space' || e.code === 'ArrowUp') {
        if (activeGame === 'jump' || activeGame === 'flappy') {
          e.preventDefault();
          triggerJumpOrFlap();
        }
      }
      if (activeGame === 'dodge') {
        if (e.code === 'ArrowLeft') { e.preventDefault(); moveDodge(-12); }
        if (e.code === 'ArrowRight') { e.preventDefault(); moveDodge(12); }
      }
    };
    window.addEventListener('keydown', handleKeyDown);
    return () => window.removeEventListener('keydown', handleKeyDown);
  }, [screen, gameStarted, powerOn, activeGame, triggerJumpOrFlap]);

  // Core 8 Mood Expressions
  const renderOLEDExpression = () => {
    if (state === 'Sleeping') {
      return (
        <div className="flex flex-col items-center justify-center gap-2" style={{ transform: `translate(${burnShift.x}px, ${burnShift.y}px)` }}>
          <div className="flex gap-16 text-cyan-400 font-mono text-2xl font-bold tracking-widest opacity-80 drop-shadow-[0_0_8px_rgba(6,182,212,0.8)]">
            <span>— —</span>
            <span>— —</span>
          </div>
          <div className="text-cyan-400/80 text-xs font-mono">. . . . .</div>
          <div className="flex gap-1 text-xs text-cyan-300/80 font-mono">
            <span className="animate-bounce">Z</span>
            <span className="animate-bounce delay-150">z</span>
            <span className="animate-bounce delay-300">z</span>
          </div>
        </div>
      );
    }

    if (blink && mood !== 'Dizzy') {
      return (
        <div className="flex flex-col items-center gap-3">
          <div className="flex gap-14 items-center justify-center">
            <div className="w-14 h-2 bg-cyan-400 rounded-full shadow-[0_0_12px_rgba(6,182,212,0.9)]"></div>
            <div className="w-14 h-2 bg-cyan-400 rounded-full shadow-[0_0_12px_rgba(6,182,212,0.9)]"></div>
          </div>
          <div className="w-6 h-1 bg-cyan-400/60 rounded-full"></div>
        </div>
      );
    }

    switch (mood) {
      case 'Happy':
        return (
          <div className="flex flex-col items-center gap-2.5" style={{ transform: `translate(${lookPos.x}px, ${lookPos.y}px)` }}>
            <div className="flex gap-12 items-center justify-center">
              <div className="text-3xl font-bold text-cyan-400 drop-shadow-[0_0_10px_rgba(6,182,212,0.9)]">⌒</div>
              <div className="text-3xl font-bold text-cyan-400 drop-shadow-[0_0_10px_rgba(6,182,212,0.9)]">⌒</div>
            </div>
            <div className="text-2xl font-bold text-cyan-400 tracking-wider drop-shadow-[0_0_10px_rgba(6,182,212,0.9)] animate-pulse">◡</div>
          </div>
        );

      case 'Excited':
        return (
          <div className="flex flex-col items-center gap-2.5 animate-pulse">
            <div className="flex gap-12 items-center justify-center">
              <div className="text-3xl text-yellow-300">★</div>
              <div className="text-3xl text-yellow-300">★</div>
            </div>
            <div className="text-xl font-bold text-cyan-300">O</div>
          </div>
        );

      case 'Angry':
        return (
          <div className="flex flex-col items-center gap-2.5">
            <div className="flex gap-10 items-center justify-center">
              <div className="w-12 h-5 bg-red-500 -rotate-12 rounded shadow-[0_0_14px_rgba(239,68,68,0.9)]"></div>
              <div className="w-12 h-5 bg-red-500 rotate-12 rounded shadow-[0_0_14px_rgba(239,68,68,0.9)]"></div>
            </div>
            <div className="w-12 h-2 bg-red-500 rounded-full shadow-[0_0_10px_rgba(239,68,68,0.8)]"></div>
          </div>
        );

      case 'Sad':
        return (
          <div className="flex flex-col items-center gap-2.5">
            <div className="flex gap-12 items-center justify-center">
              <div className="w-10 h-8 rounded-lg bg-cyan-400 shadow-[0_0_10px_rgba(6,182,212,0.8)] rotate-6"></div>
              <div className="w-10 h-8 rounded-lg bg-cyan-400 shadow-[0_0_10px_rgba(6,182,212,0.8)] -rotate-6"></div>
            </div>
            <div className="text-xl font-bold text-cyan-400">︿</div>
          </div>
        );

      case 'Love':
        return (
          <div className="flex flex-col items-center gap-2.5">
            <div className="flex gap-12 items-center justify-center">
              <div className="text-3xl text-pink-400 animate-pulse drop-shadow-[0_0_12px_rgba(244,114,182,0.9)]">♥</div>
              <div className="text-3xl text-pink-400 animate-pulse drop-shadow-[0_0_12px_rgba(244,114,182,0.9)]">♥</div>
            </div>
            <div className="text-xl text-pink-400 font-bold">◡</div>
          </div>
        );

      case 'Sleepy':
        return (
          <div className="flex flex-col items-center gap-2.5">
            <div className="flex gap-12 items-center justify-center">
              <div className="w-12 h-2 bg-cyan-400 rounded"></div>
              <div className="w-12 h-2 bg-cyan-400 rounded"></div>
            </div>
            <div className="text-xs text-cyan-300/80 font-mono">Z z z</div>
          </div>
        );

      case 'Dizzy':
        return (
          <div className="flex flex-col items-center gap-2.5 animate-bounce">
            <div className="flex gap-12 items-center justify-center">
              <div className="text-3xl font-extrabold text-cyan-300 animate-spin">@</div>
              <div className="text-3xl font-extrabold text-cyan-300 animate-spin">@</div>
            </div>
            <div className="text-xl font-bold text-cyan-400">~ ~ ~</div>
          </div>
        );

      case 'Thinking':
        return (
          <div className="flex flex-col items-center gap-2.5">
            <div className="flex gap-12 items-center justify-center">
              <div className="w-10 h-10 rounded-full border-2 border-dashed border-cyan-400 animate-spin"></div>
              <div className="w-10 h-10 rounded-full border-2 border-dashed border-cyan-400 animate-spin"></div>
            </div>
            <div className="text-xs text-yellow-400 font-mono animate-pulse">. . .</div>
          </div>
        );

      default:
        return (
          <div className="flex flex-col items-center gap-2.5" style={{ transform: `translate(${lookPos.x}px, ${lookPos.y}px)` }}>
            <div className="flex gap-10 items-center justify-center">
              <div className="relative w-12 h-14 bg-cyan-400 rounded-2xl shadow-[0_0_18px_rgba(6,182,212,0.85)] flex items-center justify-center overflow-hidden">
                <div className="absolute top-1.5 right-2 w-3 h-3 bg-white rounded-full opacity-90"></div>
              </div>
              <div className="relative w-12 h-14 bg-cyan-400 rounded-2xl shadow-[0_0_18px_rgba(6,182,212,0.85)] flex items-center justify-center overflow-hidden">
                <div className="absolute top-1.5 right-2 w-3 h-3 bg-white rounded-full opacity-90"></div>
              </div>
            </div>
            <div className="w-8 h-1.5 bg-cyan-400/80 rounded-full"></div>
          </div>
        );
    }
  };

  const renderCustomIcon = () => {
    switch (customIcon) {
      case 'robot': return <span className="text-xl">🤖</span>;
      case 'heart': return <span className="text-xl text-pink-400">♥</span>;
      case 'star': return <span className="text-xl text-yellow-300">★</span>;
      case 'coffee': return <span className="text-xl">☕</span>;
      case 'rocket': return <span className="text-xl">🚀</span>;
      default: return null;
    }
  };

  if (!powerOn) {
    return (
      <div className="relative w-[360px] h-[200px] bg-slate-950 rounded-3xl border-4 border-slate-800 p-3.5 flex flex-col items-center justify-center font-mono select-none">
        <div className="w-full h-full bg-black rounded-2xl border border-slate-900 flex flex-col items-center justify-center text-slate-700 text-xs">
          <span>POWER OFF</span>
          <span className="text-[10px] text-slate-800 mt-1">Flip Switch to Boot ARVIS</span>
        </div>
      </div>
    );
  }

  const lowBat = batteryLevel < 20 && !isCharging;

  return (
    <div className={`relative w-[360px] h-[200px] bg-slate-950 rounded-3xl border-4 border-cyan-500/60 shadow-[0_0_40px_rgba(6,182,212,0.35)] p-3.5 flex flex-col items-center justify-center overflow-hidden font-mono select-none ${mood === 'Dizzy' ? 'animate-pulse' : ''}`}>
      {/* OLED Scanline Overlay */}
      <div className="absolute inset-0 bg-[linear-gradient(rgba(18,16,16,0)_50%,rgba(0,0,0,0.35)_50%)] bg-[length:100%_4px] pointer-events-none z-20"></div>

      {/* Screen Container (respects Night Dimming) */}
      <div className={`relative w-full h-full bg-[#020b10] text-cyan-400 rounded-2xl p-3 flex flex-col justify-between overflow-hidden shadow-[inset_0_0_20px_rgba(0,0,0,0.9)] border border-cyan-500/40 transition-opacity duration-500 ${nightDimmed ? 'opacity-55' : 'opacity-100'}`}>
        
        {/* Top Status Bar */}
        <div className="flex justify-between items-center text-[10px] tracking-wider text-cyan-300/80 border-b border-cyan-500/30 pb-1">
          <span className="flex items-center gap-1 font-bold">
            <span className="w-1.5 h-1.5 rounded-full bg-cyan-400 animate-pulse"></span>
            ARVIS
          </span>
          <span className="uppercase text-[9px] bg-cyan-950 px-1.5 py-0.5 rounded text-cyan-200 border border-cyan-500/30">
            {booting ? 'BOOTING' : `${mood}${nightDimmed ? ' • DIM' : ''}`}
          </span>
          <span className="flex items-center gap-1.5">
            {alarmEnabled && <span title="Alarm Active" className="text-amber-300">⏰</span>}
            <span className={`font-bold ${lowBat ? 'text-red-400 animate-pulse' : isCharging ? 'text-emerald-300' : 'text-cyan-300'}`}>
              {isCharging ? '⚡' : ''}{Math.round(batteryLevel)}%
            </span>
          </span>
        </div>

        {/* Alarm Ringing Overlay */}
        {alarmRinging && !booting && (
          <button
            onClick={onDismissAlarm}
            className="absolute inset-x-2 top-8 bottom-7 z-30 bg-amber-950/95 border-2 border-amber-400 rounded-xl flex flex-col items-center justify-center gap-1.5 cursor-pointer animate-pulse"
          >
            <div className="text-base font-bold text-amber-300">⏰ ALARM!</div>
            <div className="text-xs text-amber-100 font-medium px-2 truncate max-w-full">
              {alarmLabel || 'Reminder Time'}
            </div>
            <div className="text-[10px] bg-amber-400 text-slate-950 px-2.5 py-0.5 rounded font-bold">
              TAP TO STOP
            </div>
          </button>
        )}

        {/* Main Content Area */}
        <div className="relative flex-1 flex flex-col items-center justify-center my-1 overflow-hidden">
          
          {booting ? (
            <div className="flex flex-col items-center justify-center gap-2">
              <div className="text-2xl font-bold tracking-widest text-cyan-300 drop-shadow-[0_0_12px_rgba(6,182,212,0.9)] animate-pulse">
                {bootText}
              </div>
              <div className="text-[10px] text-cyan-500 font-mono tracking-wider">ESP32-C3 PRO BOOTING...</div>
            </div>
          ) : (
            <>
              {/* 1. FACE SCREEN */}
              {screen === 'face' && (
                <div className="relative w-full h-full flex flex-col items-center justify-center">
                  {renderOLEDExpression()}

                  <div className="mt-1.5 h-4 flex items-center justify-center">
                    {state === 'Speaking' ? (
                      <div className="flex gap-1.5 items-center">
                        <span className="w-1.5 h-3 bg-cyan-400 rounded-full animate-bounce shadow-[0_0_6px_#22d3ee]"></span>
                        <span className="w-1.5 h-6 bg-cyan-400 rounded-full animate-bounce delay-75 shadow-[0_0_6px_#22d3ee]"></span>
                        <span className="w-1.5 h-4 bg-cyan-400 rounded-full animate-bounce delay-150 shadow-[0_0_6px_#22d3ee]"></span>
                        <span className="w-1.5 h-5 bg-cyan-400 rounded-full animate-bounce delay-100 shadow-[0_0_6px_#22d3ee]"></span>
                        <span className="w-1.5 h-2 bg-cyan-400 rounded-full animate-bounce shadow-[0_0_6px_#22d3ee]"></span>
                      </div>
                    ) : state === 'Listening' ? (
                      <div className="text-[10px] font-bold tracking-widest text-cyan-300 animate-pulse">● LISTENING...</div>
                    ) : state === 'Thinking' ? (
                      <div className="text-[10px] font-bold tracking-widest text-yellow-400 animate-pulse">⚙ THINKING...</div>
                    ) : lowBat ? (
                      <div className="text-[10px] font-bold text-red-400 animate-pulse">🪫 LOW BATTERY — PLUG USB</div>
                    ) : null}
                  </div>
                </div>
              )}

              {/* 2. CLOCK SCREEN */}
              {screen === 'clock' && (
                <div className="w-full h-full flex flex-col items-center justify-center" style={{ transform: `translate(${burnShift.x}px, ${burnShift.y}px)` }}>
                  <div className="text-3xl font-bold tracking-wider text-cyan-300 drop-shadow-[0_0_12px_rgba(6,182,212,0.9)]">
                    {now.toLocaleTimeString('en-US')}
                  </div>
                  <div className="text-xs text-cyan-400/90 mt-1.5">
                    {now.toLocaleDateString('en-US', { weekday: 'long', month: 'short', day: 'numeric', year: 'numeric' })}
                  </div>
                </div>
              )}

              {/* 3. WEATHER SCREEN (Current + AQI + 3-Day Forecast) */}
              {screen === 'weather' && (
                <div className="w-full h-full flex flex-col items-center justify-center px-1.5">
                  {weather.loading ? (
                    <div className="text-xs animate-pulse">Loading Open-Meteo &amp; AQI...</div>
                  ) : weather.error ? (
                    <div className="text-xs text-red-400">Weather Error: {weather.error}</div>
                  ) : (
                    <div className="flex flex-col items-center w-full">
                      <div className="flex items-center justify-between w-full px-1">
                        <span className="text-[10px] text-cyan-300 font-bold truncate max-w-[165px]">{weather.locationName}</span>
                        {weather.aqi !== undefined && (
                          <span className={`text-[9px] px-1.5 py-0.5 rounded font-bold border ${weather.aqi <= 50 ? 'bg-emerald-950 text-emerald-300 border-emerald-500/40' : weather.aqi <= 100 ? 'bg-amber-950 text-amber-300 border-amber-500/40' : 'bg-red-950 text-red-300 border-red-500/40'}`}>
                            AQI {weather.aqi} ({weather.aqiLabel})
                          </span>
                        )}
                      </div>
                      <div className="flex items-center gap-2.5 my-0.5">
                        <span className="text-xl font-bold text-cyan-200">{weather.temp}°C</span>
                        <span className="text-[10px] bg-cyan-900/60 px-1.5 py-0.5 rounded text-cyan-300 border border-cyan-500/30">{weather.condition}</span>
                        <span className="text-[9px] text-cyan-400/80">H:{weather.humidity}% W:{weather.windSpeed}</span>
                      </div>
                      {weather.forecast && weather.forecast.length > 0 && (
                        <div className="grid grid-cols-3 gap-1 w-full mt-1">
                          {weather.forecast.map(day => (
                            <div key={day.day} className="bg-cyan-950/60 border border-cyan-500/20 rounded px-1 py-0.5 text-center">
                              <div className="text-[8px] font-bold text-cyan-300">{day.day}</div>
                              <div className="text-[9px] text-cyan-100">{day.min}°/{day.max}°</div>
                              <div className="text-[8px] text-sky-400">💧{day.rainChance}%</div>
                            </div>
                          ))}
                        </div>
                      )}
                    </div>
                  )}
                </div>
              )}

              {/* 4. POMODORO SCREEN */}
              {screen === 'pomodoro' && (
                <div className="w-full h-full flex flex-col items-center justify-center">
                  <div className="text-xs uppercase tracking-widest text-cyan-300 mb-1">
                    {pomodoroMode === 'work' ? '🔥 Focus Work' : '☕ Rest Break'}
                  </div>
                  <div className="text-3xl font-bold tracking-widest text-cyan-200">
                    {Math.floor(pomodoroTime / 60).toString().padStart(2, '0')}:{(pomodoroTime % 60).toString().padStart(2, '0')}
                  </div>
                  <div className="flex gap-2 mt-2">
                    <button 
                      onClick={() => { playRobotSound('tap', soundEnabled); setPomodoroActive(!pomodoroActive); }}
                      className="px-3 py-1 bg-cyan-600 hover:bg-cyan-500 text-black text-[10px] font-bold rounded cursor-pointer"
                    >
                      {pomodoroActive ? 'PAUSE' : 'START'}
                    </button>
                    <button 
                      onClick={() => {
                        const resetSecs = pomodoroMode === 'work' ? 25 * 60 : 5 * 60;
                        pomoRef.current.seconds = resetSecs;
                        setPomodoroActive(false);
                        setPomodoroTime(resetSecs);
                      }}
                      className="px-2 py-0.5 bg-slate-800 hover:bg-slate-700 text-cyan-400 text-[10px] rounded cursor-pointer"
                    >
                      RESET
                    </button>
                  </div>
                </div>
              )}

              {/* 5. CUSTOM IMAGE / MESSAGE SCREEN */}
              {screen === 'message' && (
                <div className="w-full h-full flex flex-col items-center justify-center text-center px-2">
                  <div className="flex items-center gap-2 bg-cyan-950/90 border border-cyan-500/40 px-3 py-2 rounded-lg w-full max-h-[88px] overflow-y-auto justify-center">
                    {renderCustomIcon()}
                    <div className="text-sm text-cyan-200 font-medium break-words">
                      {customMessage || "ARVIS is ready!"}
                    </div>
                  </div>
                </div>
              )}

              {/* 6. DAILY TASKS / STUDY CHECKLIST SCREEN */}
              {screen === 'tasks' && (
                <div className="w-full h-full flex flex-col justify-start px-1.5 py-0.5 overflow-y-auto">
                  <div className="flex justify-between items-center text-[9px] text-cyan-300 font-bold mb-1">
                    <span>📋 DAILY TASKS</span>
                    <span>{tasks.filter(t => t.done).length}/{tasks.length} DONE</span>
                  </div>
                  {tasks.length === 0 ? (
                    <div className="text-[11px] text-cyan-400/70 m-auto">No tasks yet! Add from panel or voice.</div>
                  ) : (
                    <div className="space-y-1">
                      {tasks.slice(0, 4).map(t => (
                        <button
                          key={t.id}
                          onClick={() => { playRobotSound('tap', soundEnabled); onToggleTask(t.id); }}
                          className={`w-full text-left px-2 py-0.5 rounded text-[10px] flex items-center gap-1.5 border cursor-pointer transition ${t.done ? 'bg-cyan-950/30 border-cyan-500/20 text-cyan-500/70 line-through' : 'bg-cyan-950/70 border-cyan-500/40 text-cyan-200'}`}
                        >
                          <span className="font-bold">{t.done ? '✓' : '□'}</span>
                          <span className="truncate">{t.title}</span>
                        </button>
                      ))}
                    </div>
                  )}
                </div>
              )}

              {/* 6. GAMES SCREEN */}
              {screen === 'games' && (
                <div className="w-full h-full flex flex-col items-center justify-center relative">
                  {gameCountdown !== null ? (
                    <div className="text-3xl font-bold text-yellow-400 animate-ping">
                      {gameCountdown}
                    </div>
                  ) : !gameStarted ? (
                    <div className="flex flex-col items-center">
                      <div className="text-xs uppercase text-cyan-300 font-bold">
                        {activeGame.toUpperCase()} {lastScore !== null ? `• Score: ${lastScore}` : ''}
                      </div>
                      <div className="text-[10px] text-cyan-400/80 my-1">
                        Best: {gameScores[activeGame]}
                      </div>
                      <button
                        onClick={startCurrentGame}
                        className="px-3 py-1 bg-cyan-500 hover:bg-cyan-400 text-slate-950 font-bold text-xs rounded shadow cursor-pointer"
                      >
                        {lastScore !== null ? 'PLAY AGAIN' : 'START GAME'}
                      </button>
                    </div>
                  ) : (
                    <div className="relative w-full h-full bg-cyan-950/50 border border-cyan-500/30 rounded overflow-hidden">
                      
                      {activeGame === 'jump' && (
                        <div
                          onClick={triggerJumpOrFlap}
                          className="relative w-full h-full cursor-pointer"
                          title="Tap / Space to Jump"
                        >
                          <div className="absolute bottom-2 left-0 right-0 h-[1px] bg-cyan-500/40"></div>
                          <div className="absolute left-[13%] text-cyan-300 font-bold text-base leading-none" style={{ bottom: `${8 + jumpPlayerY}px` }}>
                            🤖
                          </div>
                          <div className="absolute bottom-2 text-red-400 font-bold text-base leading-none" style={{ left: `${jumpObsX}%` }}>
                            ▲
                          </div>
                          <div className="absolute top-1 left-2 text-[9px] text-cyan-400/70">TAP/SPACE</div>
                          <div className="absolute top-1 right-2 text-[10px] text-cyan-300 font-bold">
                            {jumpScore}
                          </div>
                        </div>
                      )}

                      {activeGame === 'flappy' && (
                        <div
                          onClick={triggerJumpOrFlap}
                          className="relative w-full h-full cursor-pointer"
                          title="Tap / Space to Flap"
                        >
                          <div className="absolute left-[15%] text-cyan-300 font-bold text-base leading-none" style={{ top: `${birdY}%` }}>
                            🤖
                          </div>
                          <div className="absolute top-0 w-3 bg-cyan-500 shadow-[0_0_6px_#22d3ee]" style={{ left: `${pipeX}%`, height: `${pipeGapTop}%` }}></div>
                          <div className="absolute bottom-0 w-3 bg-cyan-500 shadow-[0_0_6px_#22d3ee]" style={{ left: `${pipeX}%`, height: `${Math.max(0, 100 - pipeGapTop - 28)}%` }}></div>
                          <div className="absolute top-1 left-2 text-[9px] text-cyan-400/70">TAP/SPACE</div>
                          <div className="absolute top-1 right-2 text-[10px] text-cyan-300 font-bold">
                            {flappyScore}
                          </div>
                        </div>
                      )}

                      {activeGame === 'dodge' && (
                        <div className="relative w-full h-full">
                          <div onClick={() => moveDodge(-12)} className="absolute inset-y-0 left-0 w-1/2 z-10 cursor-pointer" title="Move Left"></div>
                          <div onClick={() => moveDodge(12)} className="absolute inset-y-0 right-0 w-1/2 z-10 cursor-pointer" title="Move Right"></div>
                          <div className="absolute bottom-1 text-cyan-300 font-bold text-base leading-none -translate-x-1/2" style={{ left: `${playerX}%` }}>
                            🚀
                          </div>
                          {bullets.map((b, i) => (
                            <div key={i} className="absolute w-2 h-3 bg-red-400 rounded-full -translate-x-1/2" style={{ left: `${b.x}%`, top: `${b.y}%` }}></div>
                          ))}
                          <div className="absolute top-1 left-2 text-[9px] text-cyan-400/70">◀ TAP ▶</div>
                          <div className="absolute top-1 right-2 text-[10px] text-cyan-300 font-bold">
                            {dodgeScore}
                          </div>
                        </div>
                      )}

                    </div>
                  )}
                </div>
              )}
            </>
          )}

        </div>

        {/* Bottom Navigation Hints */}
        <div className="flex justify-between items-center text-[9px] text-cyan-400/60 border-t border-cyan-500/30 pt-1">
          <span>Screen: {screen.toUpperCase()}</span>
          <button onClick={onNextScreen} className="hover:text-cyan-200 underline cursor-pointer">
            [Double Tap to Switch Screen]
          </button>
        </div>

      </div>
    </div>
  );
};
