import express from 'express';
import { createServer as createViteServer } from 'vite';
import dotenv from 'dotenv';
import { GoogleGenAI, Type, FunctionDeclaration } from '@google/genai';

dotenv.config();

// Helper to wrap raw 16kHz 16-bit mono PCM into a standard WAV container
function pcmToWavBuffer(pcm: Buffer, sampleRate = 16000, channels = 1, bitsPerSample = 16): Buffer {
  const header = Buffer.alloc(44);
  const byteRate = (sampleRate * channels * bitsPerSample) / 8;
  const blockAlign = (channels * bitsPerSample) / 8;

  header.write('RIFF', 0);
  header.writeUInt32LE(36 + pcm.length, 4);
  header.write('WAVE', 8);
  header.write('fmt ', 12);
  header.writeUInt32LE(16, 16);
  header.writeUInt16LE(1, 20);
  header.writeUInt16LE(channels, 22);
  header.writeUInt32LE(sampleRate, 24);
  header.writeUInt32LE(byteRate, 28);
  header.writeUInt16LE(blockAlign, 32);
  header.writeUInt16LE(bitsPerSample, 34);
  header.write('data', 36);
  header.writeUInt32LE(pcm.length, 40);

  return Buffer.concat([header, pcm]);
}

const arvisTools: FunctionDeclaration[] = [
  {
    name: 'switch_screen',
    description: 'Switch the ARVIS 1.3-inch OLED display to a requested screen.',
    parameters: {
      type: Type.OBJECT,
      properties: {
        screen: {
          type: Type.STRING,
          description: 'Target screen: face, clock, weather, pomodoro, message, tasks, or games',
        },
      },
      required: ['screen'],
    },
  },
  {
    name: 'control_pomodoro',
    description: 'Start, pause, or reset the Pomodoro focus timer and optionally set duration in minutes.',
    parameters: {
      type: Type.OBJECT,
      properties: {
        action: {
          type: Type.STRING,
          description: 'Timer action: start, pause, or reset',
        },
        minutes: {
          type: Type.NUMBER,
          description: 'Optional focus duration in minutes (e.g. 20 or 25)',
        },
      },
      required: ['action'],
    },
  },
  {
    name: 'set_custom_message',
    description: 'Display a custom text note and optional icon on the ARVIS OLED message screen.',
    parameters: {
      type: Type.OBJECT,
      properties: {
        message: {
          type: Type.STRING,
          description: 'Short text message to display on the OLED screen',
        },
        icon: {
          type: Type.STRING,
          description: 'Optional icon: none, robot, heart, star, coffee, or rocket',
        },
      },
      required: ['message'],
    },
  },
  {
    name: 'add_task',
    description: 'Add a daily study or to-do task to the ARVIS checklist and switch to the tasks screen.',
    parameters: {
      type: Type.OBJECT,
      properties: {
        title: {
          type: Type.STRING,
          description: 'Short task title (e.g. Study Math, Drink Water)',
        },
      },
      required: ['title'],
    },
  },
  {
    name: 'set_alarm',
    description: 'Set, update, or turn off a daily alarm or reminder on ARVIS.',
    parameters: {
      type: Type.OBJECT,
      properties: {
        time24h: {
          type: Type.STRING,
          description: 'Alarm time in 24-hour HH:MM format (e.g. 07:30 or 21:15)',
        },
        label: {
          type: Type.STRING,
          description: 'Short alarm reminder label (e.g. Study, Medicine, Prayer)',
        },
        enabled: {
          type: Type.BOOLEAN,
          description: 'True to enable alarm, false to disable it',
        },
      },
      required: ['enabled'],
    },
  },
  {
    name: 'set_mood',
    description: 'Change ARVIS eye expression mood.',
    parameters: {
      type: Type.OBJECT,
      properties: {
        mood: {
          type: Type.STRING,
          description: 'Mood: Happy, Sad, Excited, Angry, Sleepy, Dizzy, Thinking, or Love',
        },
      },
      required: ['mood'],
    },
  },
];

const apiKey = process.env.GEMINI_API_KEY || '';
const ai = new GoogleGenAI({
  apiKey,
  httpOptions: {
    headers: {
      'User-Agent': 'aistudio-build',
    },
  },
});

// Dedicated v1beta client for Gemini 3.8 TTS speechMetadata & speechConfig
const ttsAi = new GoogleGenAI({
  apiKey,
  apiVersion: 'v1beta',
  httpOptions: {
    headers: {
      'User-Agent': 'aistudio-build',
    },
  },
});

const ALLOWED_VOICES = new Set(['Zephyr', 'Kore', 'Puck', 'Charon', 'Fenrir']);
const humanReactionCache = new Map<string, Buffer>();
const inFlightReactionMap = new Map<string, Promise<Buffer | null>>();

function getMoodSpeechStyle(mood?: string): string {
  switch (mood) {
    case 'Dizzy':
      return 'Playful, surprised, slightly breathless and dizzy human companion speaking with light humor';
    case 'Happy':
    case 'Excited':
      return 'Warm, cheerful, smiling human companion speaking naturally and brightly';
    case 'Love':
      return 'Affectionate, soft, heartwarming human companion speaking gently';
    case 'Sad':
      return 'Gentle, empathetic, softly sighing human friend';
    case 'Angry':
      return 'Cute, dramatic, playfully grumpy human companion';
    case 'Sleepy':
      return 'Drowsy, sleepy, soft human voice winding down for sleep';
    default:
      return 'Warm, natural, expressive human companion speaking conversationally';
  }
}

async function synthesizeArvisWav(
  text: string,
  options?: { voiceName?: string; mood?: string; customStyle?: string }
): Promise<Buffer | null> {
  const voiceName =
    options?.voiceName && ALLOWED_VOICES.has(options.voiceName) ? options.voiceName : 'Zephyr';
  const style = options?.customStyle || getMoodSpeechStyle(options?.mood);

  const response = await ttsAi.models.generateContent({
    model: 'gemini-3.8-flash-lite-tts',
    contents: [
      {
        role: 'user',
        parts: [
          {
            text: text.trim().slice(0, 320),
            speechMetadata: {
              style,
            },
          },
        ],
      },
    ],
    config: {
      responseModalities: ['AUDIO'],
      speechConfig: {
        voiceConfig: {
          prebuiltVoiceConfig: { voiceName },
        },
      },
    },
  });

  const part = response.candidates?.[0]?.content?.parts?.[0]?.inlineData;
  const base64Audio = part?.data;
  if (!base64Audio) return null;
  const audioBuf = Buffer.from(base64Audio, 'base64');
  if (audioBuf.length >= 4 && audioBuf.subarray(0, 4).toString('ascii') === 'RIFF') {
    return audioBuf;
  }
  const mime = part?.mimeType || '';
  const rateMatch = mime.match(/rate=(\d+)/i);
  const sampleRate = rateMatch ? Number(rateMatch[1]) : 24000;
  return pcmToWavBuffer(audioBuf, sampleRate, 1, 16);
}

function getHumanReactionScript(type: string, lang: string): { text: string; mood: string; style: string } {
  const isBn = lang === 'bn';
  switch (type) {
    case 'boot':
      return {
        text: isBn
          ? 'হ্যালো! আমি আরভিস, একদম রেডি আছি!'
          : 'Hey there! I am ARVIS, awake and ready!',
        mood: 'Happy',
        style: 'Warm, friendly human companion waking up cheerfully',
      };
    case 'dizzy':
      return {
        text: isBn
          ? 'উফফ! আস্তে, আমার মাথা ঘুরছে তো!'
          : 'Whoa! Easy there, my head is spinning!',
        mood: 'Dizzy',
        style: 'Playful, startled and dizzy human voice with light humor',
      };
    case 'happy':
      return {
        text: isBn
          ? 'দারুণ! আজ মনটা বেশ ফুরফুরে লাগছে!'
          : 'Yay! Feeling super awesome right now!',
        mood: 'Happy',
        style: 'Bright, smiling, joyful human companion',
      };
    case 'love':
      return {
        text: isBn
          ? 'হুমম, তোমার সাথে কথা বলে খুব ভালো লাগে!'
          : 'Aww, you are seriously the best!',
        mood: 'Love',
        style: 'Warm, affectionate, sweet human voice',
      };
    case 'sad':
      return {
        text: isBn
          ? 'উহু, মনটা একটু খারাপ লাগছে...'
          : 'Aww, feeling a little down today...',
        mood: 'Sad',
        style: 'Soft, gentle, slightly sad human voice',
      };
    case 'angry':
      return {
        text: isBn
          ? 'হুঁ! এমন করলে কিন্তু আমি রাগ করবো!'
          : 'Hey! Do not tease me like that!',
        mood: 'Angry',
        style: 'Playfully annoyed, cute dramatic human voice',
      };
    case 'sleep':
      return {
        text: isBn
          ? 'উম্ম... খুব ঘুম পাচ্ছে, একটু বিশ্রাম নিই...'
          : 'Mmm... getting sleepy now, good night...',
        mood: 'Sleepy',
        style: 'Very sleepy, soft, quiet human voice',
      };
    case 'alarm':
      return {
        text: isBn
          ? 'এই যে! সময় হয়ে গেছে, জলদি উঠে পড়ো!'
          : 'Hey! Time is up, rise and shine!',
        mood: 'Excited',
        style: 'Gentle yet energetic morning reminder human voice',
      };
    case 'lowbat':
      return {
        text: isBn
          ? 'ব্যাটারি কমে গেছে, আমাকে একটু চার্জ দাও না!'
          : 'Battery is getting low, please plug me in!',
        mood: 'Sad',
        style: 'Polite, softly pleading human companion',
      };
    default:
      return {
        text: isBn ? 'হ্যালো! বলো, শুনছি।' : 'Hey! I am listening.',
        mood: 'Happy',
        style: 'Natural conversational human voice',
      };
  }
}

async function startServer() {
  const app = express();
  const PORT = Number(process.env.PORT) || 3000;

  app.use(express.json({ limit: '4mb' }));

  // API endpoint for ARVIS AI Chat & Voice Assistant with Function Calling (Bengali & English)
  app.post('/api/arvis-chat', async (req, res) => {
    try {
      const { message, language = 'bn', mood = 'Happy', history = [] } = req.body;

      if (!message || typeof message !== 'string' || !message.trim()) {
        return res.status(400).json({ error: 'Message text is required.' });
      }

      if (!apiKey) {
        return res.status(500).json({ error: 'GEMINI_API_KEY is not configured in environment variables.' });
      }

      const langGuide =
        language === 'bn'
          ? 'Prefer responding in natural, warm Bengali (বাংলা), unless the user writes purely in English.'
          : 'Prefer responding in natural, warm English, unless the user writes in Bengali.';

      const systemInstruction = `You are ARVIS, an AI companion built on ESP32-C3 Pro hardware with a 1.3" OLED screen, MPU6050 gyro, INMP441 mic, and MAX98357A speaker.
${langGuide}
Your current mood is ${mood}.
Speak like a warm, natural human friend—never stiff or robotic.
Whenever the user asks to switch screens (face, clock, weather, pomodoro, message, tasks, games), add a task to their checklist, start/pause/reset a timer, write a custom message on screen, set an alarm/reminder, or change your mood, call the matching tool function immediately!
Keep your responses concise (1-3 short natural sentences), warm, and easy to speak aloud.
Always stay in character as ARVIS.`;

      const formattedHistory = Array.isArray(history)
        ? history
            .filter((h: any) => h && typeof h.text === 'string' && h.text.trim())
            .slice(-10)
            .map((h: any) => ({
              role: h.sender === 'user' ? 'user' : 'model',
              parts: [{ text: h.text }],
            }))
        : [];

      const chat = ai.chats.create({
        model: 'gemini-4-hydrogen',
        history: formattedHistory,
        config: {
          systemInstruction,
          tools: [{ functionDeclarations: arvisTools }],
        },
      });

      let response = await chat.sendMessage({
        message: message.trim(),
      });

      const executedActions: { name: string; args: Record<string, any> }[] = [];

      if (response.functionCalls && response.functionCalls.length > 0) {
        const frParts = response.functionCalls.map((fc) => {
          const args = (fc.args || {}) as Record<string, any>;
          executedActions.push({ name: fc.name || '', args });
          return {
            functionResponse: {
              id: fc.id,
              name: fc.name,
              response: { status: 'success', applied: args },
            },
          };
        });

        response = await chat.sendMessage({ message: frParts });
      }

      const replyText = response.text || 'হ্যালো! কাজটি করে দিয়েছি।';

      let newMood = mood;
      const moodTool = executedActions.find((a) => a.name === 'set_mood');
      if (moodTool && typeof moodTool.args.mood === 'string') {
        newMood = moodTool.args.mood;
      } else {
        const lower = replyText.toLowerCase();
        if (lower.includes('happy') || lower.includes('great') || lower.includes('awesome') || lower.includes('খুশি') || lower.includes('ভালো') || lower.includes('দারুণ')) {
          newMood = 'Happy';
        } else if (lower.includes('think') || lower.includes('why') || lower.includes('how') || lower.includes('কেন') || lower.includes('কিভাবে')) {
          newMood = 'Thinking';
        } else if (lower.includes('love') || lower.includes('sweet') || lower.includes('cute') || lower.includes('ভালোবাসা') || lower.includes('প্রিয়')) {
          newMood = 'Love';
        } else if (lower.includes('sleep') || lower.includes('rest') || lower.includes('ঘুম')) {
          newMood = 'Sleepy';
        } else if (lower.includes('game') || lower.includes('play') || lower.includes('গেম') || lower.includes('খেলা')) {
          newMood = 'Excited';
        } else if (lower.includes('sorry') || lower.includes('sad') || lower.includes('দুঃখিত')) {
          newMood = 'Sad';
        }
      }

      res.json({ reply: replyText, mood: newMood, actions: executedActions });
    } catch (error: any) {
      console.error('Gemini API Error:', error);
      res.status(500).json({ error: error.message || 'Failed to communicate with Gemini AI.' });
    }
  });

  // JSON TTS endpoint for browser Voice Assistant playback (Natural Human Voice via Gemini 3.8 Flash TTS)
  app.post('/api/arvis-tts', async (req, res) => {
    try {
      const { text, voice = 'Zephyr', mood = 'Happy' } = req.body;
      if (!text || typeof text !== 'string' || !text.trim()) {
        return res.status(400).json({ error: 'Text is required for TTS.' });
      }
      if (!apiKey) {
        return res.status(500).json({ error: 'GEMINI_API_KEY missing.' });
      }
      const wavBuf = await synthesizeArvisWav(text, { voiceName: voice, mood });
      if (!wavBuf) {
        return res.status(500).json({ error: 'No audio returned by TTS model.' });
      }
      res.json({ audioBase64: wavBuf.toString('base64'), mimeType: 'audio/wav' });
    } catch (error: any) {
      const is429 = error?.status === 429 || String(error?.message).includes('429');
      if (is429) {
        return res.status(429).json({ error: 'TTS rate limit reached, using local voice.' });
      }
      console.error('TTS Error:', error);
      res.status(500).json({ error: error.message || 'TTS generation failed.' });
    }
  });

  // Cached Human Voice Reaction SFX endpoint (works in both Browser Simulator & ESP32 MAX98357A speaker)
  app.get('/api/arvis-sfx-voice', async (req, res) => {
    try {
      const type = String(req.query.type || 'happy');
      const lang = String(req.query.lang || 'bn');
      const voice = String(req.query.voice || 'Zephyr');
      if (!apiKey) {
        return res.status(500).send('GEMINI_API_KEY missing');
      }

      const safeVoice = ALLOWED_VOICES.has(voice) ? voice : 'Zephyr';
      const cacheKey = `${type}:${lang}:${safeVoice}`;
      let wavBuf = humanReactionCache.get(cacheKey);

      if (!wavBuf) {
        let pending = inFlightReactionMap.get(cacheKey);
        if (!pending) {
          const script = getHumanReactionScript(type, lang);
          pending = synthesizeArvisWav(script.text, {
            voiceName: safeVoice,
            mood: script.mood,
            customStyle: script.style,
          }).finally(() => {
            inFlightReactionMap.delete(cacheKey);
          });
          inFlightReactionMap.set(cacheKey, pending);
        }
        const generated = await pending;
        if (!generated) {
          return res.status(500).send('Human voice generation failed');
        }
        wavBuf = generated;
        humanReactionCache.set(cacheKey, wavBuf);
      }

      res.setHeader('Content-Type', 'audio/wav');
      res.setHeader('Content-Length', String(wavBuf.length));
      res.setHeader('Cache-Control', 'public, max-age=86400');
      res.send(wavBuf);
    } catch (error: any) {
      const status = error?.status === 429 || String(error?.message).includes('429') ? 429 : 500;
      if (status === 429) {
        res.setHeader('Retry-After', '15');
        return res.status(429).send('TTS quota limit reached, please retry shortly');
      }
      console.error('Human SFX Voice Error:', error);
      res.status(500).send(error.message || 'Human SFX voice error');
    }
  });

  // Direct binary WAV stream endpoint for physical ESP32-C3 + MAX98357A speaker playback
  app.get('/api/arvis-esp32-tts', async (req, res) => {
    try {
      const text = (req.query.text as string) || 'Hello, I am ARVIS!';
      const voice = (req.query.voice as string) || 'Zephyr';
      const mood = (req.query.mood as string) || 'Happy';
      if (!apiKey) {
        return res.status(500).send('GEMINI_API_KEY missing');
      }
      const wavBuf = await synthesizeArvisWav(text, { voiceName: voice, mood });
      if (!wavBuf) {
        return res.status(500).send('TTS audio generation failed');
      }
      res.setHeader('Content-Type', 'audio/wav');
      res.setHeader('Content-Length', String(wavBuf.length));
      res.send(wavBuf);
    } catch (error: any) {
      const is429 = error?.status === 429 || String(error?.message).includes('429');
      if (is429) {
        return res.status(429).send('TTS rate limit reached');
      }
      console.error('ESP32 TTS Stream Error:', error);
      res.status(500).send(error.message || 'ESP32 TTS error');
    }
  });

  // Lightweight text endpoint for physical ESP32-C3 Pro HTTPClient requests
  app.post('/api/arvis-esp32', async (req, res) => {
    try {
      const { prompt, language = 'en' } = req.body;
      if (!prompt || typeof prompt !== 'string') {
        return res.status(400).json({ error: 'Prompt is required.' });
      }
      if (!apiKey) {
        return res.status(500).json({ error: 'GEMINI_API_KEY missing.' });
      }
      const result = await ai.models.generateContent({
        model: 'gemini-4-hydrogen',
        contents: prompt.trim(),
        config: {
          systemInstruction: `You are ARVIS, a tiny ESP32-C3 OLED robot. Reply in ${language === 'bn' ? 'Bengali' : 'English'} in under 120 characters so it fits cleanly on a 128x64 OLED screen.`,
        },
      });
      res.json({ reply: result.text || 'ARVIS OK!', mood: 'Happy' });
    } catch (error: any) {
      res.status(500).json({ error: error.message || 'ESP32 Gemini error' });
    }
  });

  // Real INMP441 I2S Audio Upload endpoint for physical ESP32-C3 Pro
  app.post(
    '/api/arvis-esp32-audio',
    express.raw({ type: ['audio/wav', 'audio/pcm', 'application/octet-stream'], limit: '2mb' }),
    async (req, res) => {
      try {
        if (!apiKey) {
          return res.status(500).json({ error: 'GEMINI_API_KEY missing.' });
        }

        const language = (req.query.lang as string) || 'en';
        let audioBase64 = '';
        let mimeType = 'audio/wav';

        if (Buffer.isBuffer(req.body) && req.body.length > 0) {
          const contentType = (req.headers['content-type'] || '').toLowerCase();
          const isWavHeader = req.body.slice(0, 4).toString('ascii') === 'RIFF';
          const wavBuf = isWavHeader || contentType.includes('wav') ? req.body : pcmToWavBuffer(req.body);
          audioBase64 = wavBuf.toString('base64');
        } else if (req.body && typeof req.body.audioBase64 === 'string') {
          audioBase64 = req.body.audioBase64;
          mimeType = req.body.mimeType || 'audio/wav';
        } else {
          return res.status(400).json({ error: 'Audio WAV/PCM payload is required.' });
        }

        const response = await ai.models.generateContent({
          model: 'gemini-4-hydrogen',
          contents: {
            parts: [
              {
                inlineData: {
                  mimeType,
                  data: audioBase64,
                },
              },
              {
                text: `Listen to the user's voice recording from the ESP32 INMP441 microphone and respond as ARVIS in ${language === 'bn' ? 'Bengali' : 'English'} (or match the spoken language) in 1 short sentence under 110 characters.`,
              },
            ],
          },
        });

        const replyText = (response.text || 'Hello! ARVIS heard you.').trim();
        res.json({ reply: replyText, mood: 'Happy' });
      } catch (error: any) {
        console.error('ESP32 Audio AI Error:', error);
        res.status(500).json({ error: error.message || 'ESP32 Audio AI error' });
      }
    }
  );

  // Vite middleware for frontend dev
  const vite = await createViteServer({
    server: { middlewareMode: true, hmr: process.env.DISABLE_HMR !== 'true' },
    appType: 'spa',
  });

  app.use(vite.middlewares);

  app.listen(PORT, '0.0.0.0', () => {
    console.log(`ARVIS server running on http://localhost:${PORT}`);
  });
}

startServer();
