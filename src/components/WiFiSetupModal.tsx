import React, { useState } from 'react';
import { Wifi, X, Check, Loader2 } from 'lucide-react';

interface WiFiSetupModalProps {
  isOpen: boolean;
  onClose: () => void;
  connectedWifi: string | null;
  onConnectWifi: (ssid: string | null) => void;
}

export const WiFiSetupModal: React.FC<WiFiSetupModalProps> = ({
  isOpen,
  onClose,
  connectedWifi,
  onConnectWifi
}) => {
  const [ssid, setSsid] = useState(connectedWifi || '');
  const [password, setPassword] = useState('');
  const [scanning, setScanning] = useState(false);
  const [networks, setNetworks] = useState<string[]>([
    'ARVIS-Home-5G', 'CyberCafe_Free', 'IoT_Lab_Network', 'SmartHome_WiFi'
  ]);
  const [justConnected, setJustConnected] = useState(false);

  if (!isOpen) return null;

  const handleScan = () => {
    setScanning(true);
    setTimeout(() => {
      setNetworks(['ARVIS-Home-5G', 'CyberCafe_Free', 'IoT_Lab_Network', 'SmartHome_WiFi', 'FastNet_Guest']);
      setScanning(false);
    }, 1000);
  };

  const handleConnect = (e: React.FormEvent) => {
    e.preventDefault();
    if (!ssid.trim()) return;
    onConnectWifi(ssid.trim());
    setJustConnected(true);
    setTimeout(() => {
      setJustConnected(false);
      onClose();
    }, 1500);
  };

  const handleResetWifi = () => {
    onConnectWifi(null);
    setSsid('');
    setPassword('');
  };

  return (
    <div className="fixed inset-0 bg-black/80 backdrop-blur-sm z-50 flex items-center justify-center p-4">
      <div className="bg-slate-900 border border-slate-800 rounded-2xl w-full max-w-md p-6 flex flex-col shadow-2xl">
        <div className="flex justify-between items-center border-b border-slate-800 pb-3 mb-4">
          <div className="flex items-center gap-2">
            <Wifi className="w-5 h-5 text-cyan-400" />
            <h3 className="text-base font-bold text-cyan-400">ARVIS-Setup Wi-Fi Portal</h3>
          </div>
          <button onClick={onClose} className="p-1.5 text-slate-400 hover:text-white rounded-lg hover:bg-slate-800 cursor-pointer">
            <X className="w-5 h-5" />
          </button>
        </div>

        {justConnected ? (
          <div className="flex flex-col items-center justify-center py-8 text-center gap-3">
            <div className="w-12 h-12 rounded-full bg-emerald-500/20 border border-emerald-500/40 flex items-center justify-center text-emerald-400">
              <Check className="w-6 h-6" />
            </div>
            <h4 className="text-sm font-bold text-emerald-400">Successfully Connected to {ssid}!</h4>
            <p className="text-xs text-slate-400">ARVIS is now online and syncing weather, clock & AI services.</p>
          </div>
        ) : (
          <form onSubmit={handleConnect} className="flex flex-col gap-4">
            {connectedWifi && (
              <div className="bg-emerald-950/50 border border-emerald-500/30 rounded-xl px-3 py-2 flex items-center justify-between text-xs text-emerald-300">
                <span>Connected: <strong>{connectedWifi}</strong></span>
                <button type="button" onClick={handleResetWifi} className="text-red-400 hover:underline cursor-pointer">
                  Forget
                </button>
              </div>
            )}

            <div>
              <div className="flex justify-between items-center mb-1">
                <label className="text-xs font-medium text-slate-300">Available Networks</label>
                <button
                  type="button"
                  onClick={handleScan}
                  disabled={scanning}
                  className="text-xs text-cyan-400 hover:underline flex items-center gap-1 cursor-pointer"
                >
                  {scanning && <Loader2 className="w-3 h-3 animate-spin" />}
                  Scan Wi-Fi
                </button>
              </div>
              <select
                value={ssid}
                onChange={e => setSsid(e.target.value)}
                className="w-full bg-slate-950 border border-slate-800 rounded-xl px-3 py-2 text-xs text-slate-100 focus:outline-none focus:border-cyan-500"
              >
                <option value="">-- Select Wi-Fi Network --</option>
                {networks.map(n => (
                  <option key={n} value={n}>{n}</option>
                ))}
              </select>
            </div>

            <div>
              <label className="text-xs font-medium text-slate-300 block mb-1">Network SSID</label>
              <input
                type="text"
                value={ssid}
                onChange={e => setSsid(e.target.value)}
                placeholder="Enter SSID..."
                required
                className="w-full bg-slate-950 border border-slate-800 rounded-xl px-3 py-2 text-xs text-slate-100 focus:outline-none focus:border-cyan-500"
              />
            </div>

            <div>
              <label className="text-xs font-medium text-slate-300 block mb-1">Password</label>
              <input
                type="password"
                value={password}
                onChange={e => setPassword(e.target.value)}
                placeholder="Enter Wi-Fi password..."
                className="w-full bg-slate-950 border border-slate-800 rounded-xl px-3 py-2 text-xs text-slate-100 focus:outline-none focus:border-cyan-500"
              />
            </div>

            <button
              type="submit"
              className="w-full py-3 bg-cyan-500 hover:bg-cyan-400 text-slate-950 font-bold text-xs rounded-xl shadow cursor-pointer transition mt-2"
            >
              Connect ARVIS to Wi-Fi
            </button>
          </form>
        )}
      </div>
    </div>
  );
};
