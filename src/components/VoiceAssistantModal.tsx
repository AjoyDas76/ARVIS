import React, { useState, useRef } from 'react';
import { ARVISAction, ARVISMood, ARVISState, ChatMessage } from '../types';
import { Mic, Send, X, Bot, User, Globe, Volume2, VolumeX, Sparkles } from 'lucide-react';
import { playRobotSound, VoicePersona } from '../utils/soundEffects';

interface ExtendedChatMessage extends ChatMessage {
  actions?: ARVISAction[];
}

interface VoiceAssistantModalProps {
  isOpen: boolean;
  onClose: () => void;
  currentMood: ARVISMood;
  onMoodChange: (m: ARVISMood) => void;
  onStateChange: (s: ARVISState) => void;
  language: 'bn' | 'en';
  onLanguageChange: (lang: 'bn' | 'en') => void;
  voicePersona: VoicePersona;
  onVoicePersonaChange: (v: VoicePersona) => void;
  onExecuteActions: (actions: ARVISAction[]) => void;
  soundEnabled: boolean;
}

const VOICE_COMMAND_EXAMPLES = [
  '২৫ মিনিটের টাইমার চালু করো',
  'আবহাওয়া ও AQI দেখাও',
  'টাস্ক লিস্টে Math Study যোগ করো',
  'স্ক্রিনে Good Morning লেখো',
];

export const VoiceAssistantModal: React.FC<VoiceAssistantModalProps> = ({
  isOpen,
  onClose,
  currentMood,
  onMoodChange,
  onStateChange,
  language,
  onLanguageChange,
  voicePersona,
  onVoicePersonaChange,
  onExecuteActions,
  soundEnabled
}) => {
  const [messages, setMessages] = useState<ExtendedChatMessage[]>([
    {
      id: '1',
      sender: 'arvis',
      text: 'হ্যালো! আমি ARVIS। বাংলা বা ইংরেজিতে কথা বলুন—স্ক্রিন বদলানো, টাস্ক যোগ করা, টাইমার বা অ্যালার্ম সেট করতেও বলতে পারেন!',
      timestamp: new Date(),
      mood: 'Happy'
    }
  ]);
  const [input, setInput] = useState('');
  const [loading, setLoading] = useState(false);
  const [isListening, setIsListening] = useState(false);
  const [ttsEnabled, setTtsEnabled] = useState(true);
  const [micNotice, setMicNotice] = useState<string | null>(null);
  const recognitionRef = useRef<any>(null);
  const audioRef = useRef<HTMLAudioElement | null>(null);

  if (!isOpen) return null;

  const stopAllAudio = () => {
    if (audioRef.current) {
      audioRef.current.pause();
      audioRef.current = null;
    }
    if ('speechSynthesis' in window) {
      window.speechSynthesis.cancel();
    }
  };

  const handleClose = () => {
    stopAllAudio();
    if (recognitionRef.current && isListening) {
      try {
        recognitionRef.current.stop();
      } catch {
        // ignore
      }
    }
    setIsListening(false);
    onStateChange('Idle');
    onClose();
  };

  const speakReply = async (replyText: string, moodForVoice?: ARVISMood) => {
    if (!ttsEnabled) {
      onStateChange('Speaking');
      setTimeout(() => onStateChange('Idle'), 1600);
      return;
    }

    stopAllAudio();
    onStateChange('Speaking');

    try {
      const ttsRes = await fetch('/api/arvis-tts', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({
          text: replyText,
          language,
          voice: voicePersona,
          mood: moodForVoice || currentMood
        })
      });

      if (ttsRes.ok) {
        const ttsData = await ttsRes.json();
        if (ttsData.audioBase64) {
          const audio = new Audio(`data:${ttsData.mimeType || 'audio/wav'};base64,${ttsData.audioBase64}`);
          audioRef.current = audio;
          audio.onended = () => {
            onStateChange('Idle');
            audioRef.current = null;
          };
          audio.onerror = () => {
            onStateChange('Idle');
            audioRef.current = null;
          };
          await audio.play();
          return;
        }
      }
    } catch {
      // Fall back to browser speechSynthesis cleanly
    }

    if ('speechSynthesis' in window) {
      const utterance = new SpeechSynthesisUtterance(replyText);
      utterance.lang = language === 'bn' ? 'bn-BD' : 'en-US';
      utterance.onend = () => onStateChange('Idle');
      utterance.onerror = () => onStateChange('Idle');
      window.speechSynthesis.speak(utterance);
    } else {
      setTimeout(() => onStateChange('Idle'), 1800);
    }
  };

  const handleSend = async (textToSend?: string) => {
    const text = (textToSend ?? input).trim();
    if (!text || loading) return;

    setMicNotice(null);
    playRobotSound('tap', soundEnabled);

    const userMsg: ExtendedChatMessage = {
      id: Date.now().toString(),
      sender: 'user',
      text,
      timestamp: new Date()
    };

    const nextHistory = [...messages, userMsg];
    setMessages(nextHistory);
    if (!textToSend) setInput('');
    setLoading(true);
    onStateChange('Thinking');

    try {
      const res = await fetch('/api/arvis-chat', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({
          message: text,
          language,
          mood: currentMood,
          history: messages.slice(-8)
        })
      });

      const data = await res.json();
      if (res.ok) {
        const actions: ARVISAction[] = Array.isArray(data.actions) ? data.actions : [];
        if (actions.length > 0) {
          onExecuteActions(actions);
        }

        const arvisMsg: ExtendedChatMessage = {
          id: (Date.now() + 1).toString(),
          sender: 'arvis',
          text: data.reply,
          timestamp: new Date(),
          mood: data.mood,
          actions
        };
        setMessages(prev => [...prev, arvisMsg]);
        if (data.mood) {
          onMoodChange(data.mood);
        }

        await speakReply(data.reply, data.mood);
      } else {
        throw new Error(data.error || 'Failed to get response');
      }
    } catch (err: any) {
      console.error(err);
      const errorMsg: ExtendedChatMessage = {
        id: (Date.now() + 1).toString(),
        sender: 'arvis',
        text: err.message || 'Connection error. Please verify GEMINI_API_KEY.',
        timestamp: new Date(),
        mood: 'Sad'
      };
      setMessages(prev => [...prev, errorMsg]);
      onStateChange('Idle');
    } finally {
      setLoading(false);
    }
  };

  const toggleListening = () => {
    setMicNotice(null);
    const SpeechRecognition = (window as any).SpeechRecognition || (window as any).webkitSpeechRecognition;
    if (!SpeechRecognition) {
      setMicNotice('এই ব্রাউজারে মাইক্রোফোন ভয়েস ইনপুট সাপোর্ট করে না। অনুগ্রহ করে Chrome ব্যবহার করুন অথবা নিচে টাইপ করুন।');
      return;
    }

    if (isListening && recognitionRef.current) {
      recognitionRef.current.stop();
      setIsListening(false);
      onStateChange('Idle');
      return;
    }

    stopAllAudio();

    const recognition = new SpeechRecognition();
    recognitionRef.current = recognition;
    recognition.lang = language === 'bn' ? 'bn-BD' : 'en-US';
    recognition.interimResults = false;
    recognition.maxAlternatives = 1;

    recognition.onstart = () => {
      playRobotSound('tap', soundEnabled);
      setIsListening(true);
      onStateChange('Listening');
    };
    recognition.onresult = (event: any) => {
      const speechToText = event.results[0][0].transcript;
      setInput(speechToText);
      setIsListening(false);
      handleSend(speechToText);
    };
    recognition.onerror = (e: any) => {
      setIsListening(false);
      onStateChange('Idle');
      if (e.error === 'not-allowed') {
        setMicNotice('মাইক্রোফোন পারমিশন ব্লক করা আছে। ব্রাউজার থেকে Mic Allow করুন অথবা টেক্সট লিখুন।');
      } else {
        setMicNotice('ভয়েস শোনা যায়নি, আবার চেষ্টা করুন অথবা টেক্সট লিখুন।');
      }
    };
    recognition.onend = () => {
      setIsListening(false);
    };

    recognition.start();
  };

  return (
    <div className="fixed inset-0 bg-black/80 backdrop-blur-sm z-50 flex items-center justify-center p-4">
      <div className="bg-slate-900 border border-slate-800 rounded-2xl w-full max-w-2xl h-[590px] flex flex-col shadow-2xl overflow-hidden">
        
        {/* Header */}
        <div className="bg-slate-950 px-6 py-4 border-b border-slate-800 flex justify-between items-center">
          <div className="flex items-center gap-3">
            <div className="w-10 h-10 rounded-full bg-cyan-500/20 border border-cyan-500/40 flex items-center justify-center text-cyan-400">
              <Bot className="w-6 h-6 animate-pulse" />
            </div>
            <div>
              <h3 className="text-base font-bold text-cyan-400">ARVIS Smart Voice &amp; Command AI</h3>
              <p className="text-xs text-slate-400">Natural Gemini TTS Voice + Screen/Task/Timer/Alarm Actions</p>
            </div>
          </div>

          <div className="flex items-center gap-2">
            <button
              onClick={() => {
                if (ttsEnabled) stopAllAudio();
                setTtsEnabled(v => !v);
              }}
              title={ttsEnabled ? 'Mute Speaker' : 'Enable Speaker'}
              className="p-2 bg-slate-800 hover:bg-slate-700 text-cyan-300 rounded-lg text-xs cursor-pointer"
            >
              {ttsEnabled ? <Volume2 className="w-4 h-4" /> : <VolumeX className="w-4 h-4 text-slate-500" />}
            </button>
            <select
              value={voicePersona}
              onChange={(e) => onVoicePersonaChange(e.target.value as VoicePersona)}
              aria-label="Select Human Voice"
              className="px-2 py-1.5 bg-slate-800 text-emerald-300 rounded-lg text-xs font-medium border border-slate-700 focus:outline-none cursor-pointer"
            >
              <option value="Zephyr">Zephyr</option>
              <option value="Kore">Kore</option>
              <option value="Puck">Puck</option>
              <option value="Charon">Charon</option>
              <option value="Fenrir">Fenrir</option>
            </select>
            <button
              onClick={() => onLanguageChange(language === 'bn' ? 'en' : 'bn')}
              className="px-3 py-1.5 bg-slate-800 hover:bg-slate-700 text-cyan-300 rounded-lg text-xs font-medium flex items-center gap-1.5 cursor-pointer"
            >
              <Globe className="w-3.5 h-3.5" />
              {language === 'bn' ? 'বাংলা (BN)' : 'English (EN)'}
            </button>
            <button onClick={handleClose} className="p-2 text-slate-400 hover:text-white rounded-lg hover:bg-slate-800 cursor-pointer">
              <X className="w-5 h-5" />
            </button>
          </div>
        </div>

        {/* Quick Command Chips */}
        <div className="px-5 py-2.5 bg-slate-950/60 border-b border-slate-800/80 flex items-center gap-1.5 overflow-x-auto">
          <Sparkles className="w-3.5 h-3.5 text-cyan-400 shrink-0" />
          {VOICE_COMMAND_EXAMPLES.map(cmd => (
            <button
              key={cmd}
              onClick={() => handleSend(cmd)}
              disabled={loading}
              className="px-2.5 py-1 bg-slate-800 hover:bg-slate-700 text-cyan-300 text-[11px] rounded-lg border border-slate-700 whitespace-nowrap cursor-pointer disabled:opacity-50"
            >
              {cmd}
            </button>
          ))}
        </div>

        {/* Chat Messages */}
        <div className="flex-1 overflow-y-auto p-6 space-y-4 flex flex-col">
          {messages.map(msg => (
            <div
              key={msg.id}
              className={`flex items-start gap-3 max-w-[85%] ${msg.sender === 'user' ? 'ml-auto flex-row-reverse' : ''}`}
            >
              <div className={`w-8 h-8 rounded-full flex items-center justify-center shrink-0 ${msg.sender === 'user' ? 'bg-indigo-600 text-white' : 'bg-cyan-600 text-slate-950'}`}>
                {msg.sender === 'user' ? <User className="w-4 h-4" /> : <Bot className="w-4 h-4" />}
              </div>
              <div className={`p-3.5 rounded-2xl text-sm ${msg.sender === 'user' ? 'bg-indigo-600 text-white rounded-tr-none' : 'bg-slate-800 text-cyan-200 border border-cyan-500/30 rounded-tl-none'}`}>
                <p>{msg.text}</p>
                {msg.actions && msg.actions.length > 0 && (
                  <div className="flex flex-wrap gap-1 mt-1.5">
                    {msg.actions.map((act, idx) => (
                      <span key={idx} className="text-[10px] bg-emerald-950/80 border border-emerald-500/40 text-emerald-300 px-2 py-0.5 rounded font-mono">
                        ⚡ {act.name}
                      </span>
                    ))}
                  </div>
                )}
                <div className={`text-[10px] mt-1 flex items-center gap-2 ${msg.sender === 'user' ? 'text-indigo-200' : 'text-slate-400'}`}>
                  <span>{new Date(msg.timestamp).toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' })}</span>
                  {msg.mood && <span className="bg-cyan-950/60 px-1.5 py-0.5 rounded text-cyan-300">Mood: {msg.mood}</span>}
                </div>
              </div>
            </div>
          ))}
          {loading && (
            <div className="flex items-center gap-3 text-cyan-400">
              <div className="w-8 h-8 rounded-full bg-cyan-600/20 border border-cyan-500/40 flex items-center justify-center animate-spin">
                <Bot className="w-4 h-4" />
              </div>
              <p className="text-xs animate-pulse">ARVIS is thinking &amp; synthesizing voice...</p>
            </div>
          )}
        </div>

        {micNotice && (
          <div className="px-4 py-2 bg-amber-950/70 border-t border-amber-500/30 text-amber-300 text-xs">
            {micNotice}
          </div>
        )}

        {/* Input Footer */}
        <div className="p-4 bg-slate-950 border-t border-slate-800 flex items-center gap-3">
          <button
            onClick={toggleListening}
            className={`p-3 rounded-xl border transition cursor-pointer ${isListening ? 'bg-red-500 text-white border-red-400 animate-pulse' : 'bg-slate-800 text-cyan-400 border-cyan-500/30 hover:bg-slate-700'}`}
            title="Voice input (Speech to Text)"
          >
            <Mic className="w-5 h-5" />
          </button>

          <input
            type="text"
            value={input}
            onChange={e => setInput(e.target.value)}
            onKeyDown={e => e.key === 'Enter' && handleSend()}
            placeholder={language === 'bn' ? 'ARVIS-কে বলুন (যেমন: পমোডোরো চালু করো বা টাস্ক যোগ করো)...' : 'Ask or command ARVIS...'}
            className="flex-1 bg-slate-900 border border-slate-800 rounded-xl px-4 py-3 text-sm text-slate-100 focus:outline-none focus:border-cyan-500"
          />

          <button
            onClick={() => handleSend()}
            disabled={loading || !input.trim()}
            className="px-5 py-3 bg-cyan-500 hover:bg-cyan-400 disabled:opacity-50 text-slate-950 font-bold rounded-xl flex items-center gap-2 cursor-pointer transition shadow"
          >
            <Send className="w-4 h-4" />
            Send
          </button>
        </div>

      </div>
    </div>
  );
};
