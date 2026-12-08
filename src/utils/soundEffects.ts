export type RobotSoundType =
  | 'boot'
  | 'tap'
  | 'screen'
  | 'happy'
  | 'sad'
  | 'angry'
  | 'dizzy'
  | 'love'
  | 'sleep'
  | 'alarm'
  | 'score'
  | 'gameover'
  | 'jump'
  | 'countdown'
  | 'lowbat';

export type SoundStyle = 'human' | 'synth';
export type VoicePersona = 'Zephyr' | 'Kore' | 'Puck' | 'Charon' | 'Fenrir';

const HUMAN_VOICE_EVENTS = new Set<RobotSoundType>([
  'dizzy',
  'happy',
  'sad',
  'angry',
  'love',
  'sleep',
  'alarm',
  'lowbat',
]);

let currentSoundStyle: SoundStyle = 'human';
let currentVoicePersona: VoicePersona = 'Zephyr';
let currentLanguage: 'bn' | 'en' = 'bn';

const voiceClipCache = new Map<string, string>(); // key -> ObjectURL
const pendingClipFetches = new Map<string, Promise<string | null>>();
let activeVoiceAudio: HTMLAudioElement | null = null;
let sfxCooldownUntil = 0;

export function configureSoundEngine(opts: {
  soundStyle?: SoundStyle;
  voicePersona?: VoicePersona;
  language?: 'bn' | 'en';
}) {
  if (opts.soundStyle) currentSoundStyle = opts.soundStyle;
  if (opts.voicePersona) currentVoicePersona = opts.voicePersona;
  if (opts.language) currentLanguage = opts.language;
}

export function stopActiveHumanVoice() {
  if (activeVoiceAudio) {
    activeVoiceAudio.pause();
    activeVoiceAudio.currentTime = 0;
    activeVoiceAudio = null;
  }
  if (typeof window !== 'undefined' && 'speechSynthesis' in window) {
    window.speechSynthesis.cancel();
  }
}

function getFallbackSpeechLine(type: RobotSoundType, lang: 'bn' | 'en'): string | null {
  const bn = lang === 'bn';
  switch (type) {
    case 'boot':
      return bn ? 'হ্যালো! আমি আরভিস, রেডি আছি!' : 'Hey there! I am ARVIS, ready!';
    case 'dizzy':
      return bn ? 'উফফ! আমার মাথা ঘুরছে!' : 'Whoa! My head is spinning!';
    case 'happy':
      return bn ? 'দারুণ! মনটা বেশ ভালো!' : 'Yay! Feeling great!';
    case 'love':
      return bn ? 'তোমার সাথে কথা বলে ভালো লাগে!' : 'Aww, you are the best!';
    case 'sad':
      return bn ? 'উহু, মনটা একটু খারাপ...' : 'Aww, feeling a little down...';
    case 'angry':
      return bn ? 'হুঁ! আমি কিন্তু রাগ করবো!' : 'Hey! Do not tease me!';
    case 'sleep':
      return bn ? 'খুব ঘুম পাচ্ছে...' : 'Getting sleepy now...';
    case 'alarm':
      return bn ? 'সময় হয়ে গেছে!' : 'Time is up!';
    case 'lowbat':
      return bn ? 'ব্যাটারি কমে গেছে!' : 'Battery is low!';
    default:
      return null;
  }
}

async function fetchHumanVoiceClip(
  type: RobotSoundType,
  lang: 'bn' | 'en',
  voice: VoicePersona
): Promise<string | null> {
  if (typeof window === 'undefined') return null;
  const key = `${type}:${lang}:${voice}`;
  const cached = voiceClipCache.get(key);
  if (cached) return cached;

  if (Date.now() < sfxCooldownUntil) return null;

  const existing = pendingClipFetches.get(key);
  if (existing) return existing;

  const promise = (async () => {
    try {
      const res = await fetch(
        `/api/arvis-sfx-voice?type=${encodeURIComponent(type)}&lang=${lang}&voice=${encodeURIComponent(voice)}`
      );
      if (res.status === 429) {
        sfxCooldownUntil = Date.now() + 20000;
        return null;
      }
      if (!res.ok) return null;
      const blob = await res.blob();
      const objUrl = URL.createObjectURL(blob);
      voiceClipCache.set(key, objUrl);
      return objUrl;
    } catch {
      return null;
    } finally {
      pendingClipFetches.delete(key);
    }
  })();

  pendingClipFetches.set(key, promise);
  return promise;
}

export async function preloadHumanVoices(_lang: 'bn' | 'en', _voice: VoicePersona) {
  // On-demand lazy fetch prevents hitting Gemini TTS free-tier RPM limits on startup.
}

async function playHumanVoiceReaction(type: RobotSoundType) {
  const lang = currentLanguage;
  const voice = currentVoicePersona;
  const key = `${type}:${lang}:${voice}`;

  let url = voiceClipCache.get(key) || null;
  if (!url) {
    url = await fetchHumanVoiceClip(type, lang, voice);
  }

  if (!url) {
    const line = getFallbackSpeechLine(type, lang);
    if (line && typeof window !== 'undefined' && 'speechSynthesis' in window) {
      stopActiveHumanVoice();
      const u = new SpeechSynthesisUtterance(line);
      u.lang = lang === 'bn' ? 'bn-BD' : 'en-US';
      window.speechSynthesis.speak(u);
      return;
    }
    playSynthFallback(type);
    return;
  }

  try {
    stopActiveHumanVoice();
    const audio = new Audio(url);
    activeVoiceAudio = audio;
    audio.onended = () => {
      if (activeVoiceAudio === audio) activeVoiceAudio = null;
    };
    await audio.play();
  } catch {
    playSynthFallback(type);
  }
}

// -------------------- Warm Synth Fallback & Crisp UI Ticks --------------------
interface AudioPipeline {
  ctx: AudioContext;
  bus: GainNode;
}

let sharedCtx: AudioContext | null = null;
let sharedBus: GainNode | null = null;

function getAudioPipeline(): AudioPipeline | null {
  try {
    const AudioCtx = window.AudioContext || (window as any).webkitAudioContext;
    if (!AudioCtx) return null;
    if (!sharedCtx) {
      sharedCtx = new AudioCtx();

      const bus = sharedCtx.createGain();
      bus.gain.value = 0.9;

      const dryFilter = sharedCtx.createBiquadFilter();
      dryFilter.type = 'lowpass';
      dryFilter.frequency.value = 3400;
      dryFilter.Q.value = 0.6;

      const delay = sharedCtx.createDelay(0.5);
      delay.delayTime.value = 0.068;
      const delayFilter = sharedCtx.createBiquadFilter();
      delayFilter.type = 'lowpass';
      delayFilter.frequency.value = 1800;
      const wetGain = sharedCtx.createGain();
      wetGain.gain.value = 0.22;
      const feedback = sharedCtx.createGain();
      feedback.gain.value = 0.18;

      bus.connect(dryFilter);
      dryFilter.connect(sharedCtx.destination);

      bus.connect(delay);
      delay.connect(delayFilter);
      delayFilter.connect(wetGain);
      wetGain.connect(sharedCtx.destination);
      delayFilter.connect(feedback);
      feedback.connect(delay);

      sharedBus = bus;
    }

    if (sharedCtx.state === 'suspended') {
      sharedCtx.resume().catch(() => {});
    }

    return sharedBus ? { ctx: sharedCtx, bus: sharedBus } : null;
  } catch {
    return null;
  }
}

function playSyllable(
  pipe: AudioPipeline,
  startFreq: number,
  endFreq: number,
  offsetSec: number,
  durationSec: number,
  opts?: {
    vol?: number;
    harmonicMix?: number;
    vibratoHz?: number;
    vibratoDepth?: number;
    wave?: OscillatorType;
  }
) {
  const { ctx, bus } = pipe;
  const start = ctx.currentTime + offsetSec;
  const vol = opts?.vol ?? 0.075;
  const harmonicMix = opts?.harmonicMix ?? 0.22;
  const attack = Math.min(0.015, durationSec * 0.22);

  const osc1 = ctx.createOscillator();
  const osc2 = ctx.createOscillator();
  const g1 = ctx.createGain();
  const g2 = ctx.createGain();
  const env = ctx.createGain();

  osc1.type = opts?.wave ?? 'sine';
  osc2.type = 'triangle';

  osc1.frequency.setValueAtTime(Math.max(50, startFreq), start);
  osc1.frequency.exponentialRampToValueAtTime(Math.max(50, endFreq), start + durationSec * 0.9);

  osc2.frequency.setValueAtTime(Math.max(100, startFreq * 2), start);
  osc2.frequency.exponentialRampToValueAtTime(Math.max(100, endFreq * 2), start + durationSec * 0.9);

  if (opts?.vibratoHz && opts?.vibratoDepth) {
    const lfo = ctx.createOscillator();
    const lfoGain = ctx.createGain();
    lfo.frequency.setValueAtTime(opts.vibratoHz, start);
    lfoGain.gain.setValueAtTime(opts.vibratoDepth, start);
    lfo.connect(lfoGain);
    lfoGain.connect(osc1.frequency);
    lfoGain.connect(osc2.frequency);
    lfo.start(start);
    lfo.stop(start + durationSec + 0.03);
  }

  g1.gain.value = 1.0;
  g2.gain.value = harmonicMix;

  env.gain.setValueAtTime(0.0001, start);
  env.gain.linearRampToValueAtTime(vol, start + attack);
  env.gain.exponentialRampToValueAtTime(vol * 0.65, start + durationSec * 0.55);
  env.gain.exponentialRampToValueAtTime(0.0001, start + durationSec);

  osc1.connect(g1);
  osc2.connect(g2);
  g1.connect(env);
  g2.connect(env);
  env.connect(bus);

  osc1.start(start);
  osc2.start(start);
  osc1.stop(start + durationSec + 0.03);
  osc2.stop(start + durationSec + 0.03);
}

function playSynthFallback(type: RobotSoundType) {
  const pipe = getAudioPipeline();
  if (!pipe) return;

  try {
    switch (type) {
      case 'boot':
        playSyllable(pipe, 523.25, 523.25, 0.0, 0.14, { vol: 0.06, harmonicMix: 0.18 });
        playSyllable(pipe, 659.25, 659.25, 0.08, 0.14, { vol: 0.065, harmonicMix: 0.2 });
        playSyllable(pipe, 783.99, 783.99, 0.16, 0.16, { vol: 0.07, harmonicMix: 0.22 });
        playSyllable(pipe, 1046.5, 1174.66, 0.25, 0.24, { vol: 0.075, harmonicMix: 0.25, vibratoHz: 6, vibratoDepth: 10 });
        playSyllable(pipe, 980, 1340, 0.44, 0.12, { vol: 0.065, harmonicMix: 0.15 });
        break;
      case 'tap':
        playSyllable(pipe, 640, 1080, 0.0, 0.068, { vol: 0.065, harmonicMix: 0.25 });
        break;
      case 'screen':
        playSyllable(pipe, 540, 820, 0.0, 0.06, { vol: 0.05, harmonicMix: 0.15 });
        break;
      case 'happy':
        playSyllable(pipe, 720, 960, 0.0, 0.085, { vol: 0.065, harmonicMix: 0.22 });
        playSyllable(pipe, 880, 1180, 0.085, 0.09, { vol: 0.07, harmonicMix: 0.24 });
        playSyllable(pipe, 1040, 1480, 0.175, 0.14, { vol: 0.075, harmonicMix: 0.2, vibratoHz: 11, vibratoDepth: 16 });
        break;
      case 'love':
        playSyllable(pipe, 659.25, 783.99, 0.0, 0.13, { vol: 0.06, harmonicMix: 0.2 });
        playSyllable(pipe, 880, 1046.5, 0.11, 0.14, { vol: 0.065, harmonicMix: 0.22 });
        playSyllable(pipe, 1174.66, 1318.5, 0.22, 0.24, { vol: 0.07, harmonicMix: 0.25, vibratoHz: 6, vibratoDepth: 14 });
        break;
      case 'sad':
        playSyllable(pipe, 560, 440, 0.0, 0.16, { vol: 0.06, harmonicMix: 0.12 });
        playSyllable(pipe, 440, 300, 0.15, 0.26, { vol: 0.055, harmonicMix: 0.1, vibratoHz: 5, vibratoDepth: 8 });
        break;
      case 'angry':
        playSyllable(pipe, 310, 220, 0.0, 0.1, { vol: 0.065, harmonicMix: 0.38, vibratoHz: 24, vibratoDepth: 16 });
        playSyllable(pipe, 270, 185, 0.11, 0.13, { vol: 0.07, harmonicMix: 0.42, vibratoHz: 26, vibratoDepth: 18 });
        break;
      case 'dizzy':
        playSyllable(pipe, 880, 620, 0.0, 0.12, { vol: 0.07, harmonicMix: 0.22, vibratoHz: 20, vibratoDepth: 48 });
        playSyllable(pipe, 740, 480, 0.11, 0.14, { vol: 0.07, harmonicMix: 0.24, vibratoHz: 18, vibratoDepth: 42 });
        playSyllable(pipe, 580, 340, 0.23, 0.16, { vol: 0.065, harmonicMix: 0.2, vibratoHz: 15, vibratoDepth: 35 });
        playSyllable(pipe, 360, 520, 0.38, 0.11, { vol: 0.055, harmonicMix: 0.18 });
        break;
      case 'sleep':
        playSyllable(pipe, 587.33, 440, 0.0, 0.18, { vol: 0.05, harmonicMix: 0.12 });
        playSyllable(pipe, 440, 329.63, 0.17, 0.28, { vol: 0.042, harmonicMix: 0.1 });
        break;
      case 'alarm':
        playSyllable(pipe, 698.46, 698.46, 0.0, 0.16, { vol: 0.07, harmonicMix: 0.28 });
        playSyllable(pipe, 880.0, 880.0, 0.12, 0.16, { vol: 0.07, harmonicMix: 0.28 });
        playSyllable(pipe, 1046.5, 1046.5, 0.24, 0.18, { vol: 0.075, harmonicMix: 0.3 });
        playSyllable(pipe, 1318.5, 1318.5, 0.36, 0.28, { vol: 0.08, harmonicMix: 0.25, vibratoHz: 5, vibratoDepth: 10 });
        break;
      case 'jump':
        playSyllable(pipe, 420, 890, 0.0, 0.085, { vol: 0.06, harmonicMix: 0.2 });
        break;
      case 'score':
        playSyllable(pipe, 987.77, 987.77, 0.0, 0.075, { vol: 0.06, harmonicMix: 0.25 });
        playSyllable(pipe, 1318.51, 1396.91, 0.065, 0.13, { vol: 0.065, harmonicMix: 0.25 });
        break;
      case 'countdown':
        playSyllable(pipe, 680, 620, 0.0, 0.055, { vol: 0.052, harmonicMix: 0.2 });
        break;
      case 'gameover':
        playSyllable(pipe, 523.25, 440, 0.0, 0.13, { vol: 0.06, harmonicMix: 0.22 });
        playSyllable(pipe, 415.3, 349.23, 0.13, 0.15, { vol: 0.06, harmonicMix: 0.2 });
        playSyllable(pipe, 329.63, 246.94, 0.27, 0.24, { vol: 0.055, harmonicMix: 0.16 });
        break;
      case 'lowbat':
        playSyllable(pipe, 580, 440, 0.0, 0.12, { vol: 0.055, harmonicMix: 0.18 });
        playSyllable(pipe, 440, 320, 0.13, 0.18, { vol: 0.05, harmonicMix: 0.15 });
        break;
    }
  } catch {
    // Ignore browser autoplay restrictions
  }
}

export function playRobotSound(type: RobotSoundType, enabled = true) {
  if (!enabled || typeof window === 'undefined') return;

  if (currentSoundStyle === 'human' && HUMAN_VOICE_EVENTS.has(type)) {
    void playHumanVoiceReaction(type);
    return;
  }

  playSynthFallback(type);
}
