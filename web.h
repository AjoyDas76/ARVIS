#pragma once
// Control center (served at http://arvis.local) and Wi-Fi setup page (served by the ARVIS-Setup hotspot).
// Design: ARVIS v3 web interface (modern redesign: glass cards, sidebar on desktop / floating tab bar on mobile).
// API + JS logic + emotion/animation preview rendering: unchanged from v2.2.

// ---------- Wi-Fi setup page (served in setup mode) ----------
const char SETUP_PAGE[] PROGMEM = R"HTML(<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#060a14" media="(prefers-color-scheme:dark)"><meta name="theme-color" content="#eef2f9" media="(prefers-color-scheme:light)">
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 44 44'%3E%3Crect width='44' height='44' rx='13' fill='%2322d3ee'/%3E%3Crect x='10' y='13' width='8' height='13' rx='4' fill='%23031119'/%3E%3Crect x='26' y='13' width='8' height='13' rx='4' fill='%23031119'/%3E%3C/svg%3E">
<title>ARVIS Wi-Fi Setup</title>
<style>
:root{--f:ui-rounded,"SF Pro Rounded","Segoe UI Variable Display","Segoe UI",system-ui,-apple-system,Roboto,sans-serif;--m:ui-monospace,"SF Mono","Cascadia Mono",Menlo,Consolas,monospace;
--bg:#eef2f9;--card:#ffffffd9;--card2:#f1f5fb;--ink:#0b1324;--mut:#5b6a82;--ln:#dbe3ef;--pk:#0a8cb0;--pk2:#0a8cb01a;--pk3:#5b5bf0;--g:linear-gradient(135deg,#0ea5c6,#5b5bf0);
--ok:#16a34a;--er:#e11d48;--on:#fff;--glow:#0ea5c64d;--sh:0 1px 2px #0b13240d,0 22px 44px -26px #0b132466;
--mesh:radial-gradient(820px 520px at 90% -8%,#6366f12b,transparent 62%),radial-gradient(720px 520px at -8% 2%,#06b6d42b,transparent 60%);--dots:#0b132414;color-scheme:light}
@media(prefers-color-scheme:dark){:root{--bg:#060a14;--card:#ffffff0c;--card2:#ffffff10;--ink:#e9f0fb;--mut:#8a9ab4;--ln:#ffffff18;--pk:#3fdcff;--pk2:#3fdcff1f;--pk3:#8b7bff;--g:linear-gradient(135deg,#3fdcff,#8b7bff);
--ok:#4ade80;--er:#ff6b88;--on:#031119;--glow:#3fdcff52;--sh:inset 0 1px 0 #ffffff12,0 26px 50px -32px #000;
--mesh:radial-gradient(820px 520px at 90% -8%,#8b7bff30,transparent 62%),radial-gradient(720px 520px at -8% 2%,#3fdcff22,transparent 60%);--dots:#ffffff12;color-scheme:dark}}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html{background:var(--bg)}
body{margin:0;color:var(--ink);font:16px/1.45 var(--f);-webkit-font-smoothing:antialiased;min-height:100vh}
body::before{content:"";position:fixed;inset:0;z-index:-2;background:var(--mesh)}
body::after{content:"";position:fixed;inset:0;z-index:-1;background:radial-gradient(var(--dots) 1px,transparent 1.2px) 0 0/22px 22px;-webkit-mask-image:linear-gradient(#000,transparent 65%);mask-image:linear-gradient(#000,transparent 65%);pointer-events:none}
button,input{font-family:inherit}
@keyframes up{from{opacity:0;transform:translateY(12px)}to{opacity:1;transform:none}}
@keyframes spin{to{transform:rotate(360deg)}}
@keyframes bl{0%,92%,100%{transform:scaleY(1)}95.5%{transform:scaleY(.1)}}
@keyframes pop{from{transform:scale(.4);opacity:0}to{transform:scale(1);opacity:1}}
.w{max-width:460px;margin:auto;padding:max(28px,env(safe-area-inset-top)) 16px 44px;animation:up .55s cubic-bezier(.2,.8,.2,1) both}
.dev{position:relative;width:176px;margin:8px auto 22px;border-radius:30px;padding:4px;overflow:hidden;isolation:isolate;background:#0b1522;box-shadow:0 30px 60px -26px var(--glow),0 0 0 1px #ffffff12}
.dev::before{content:"";position:absolute;inset:-70%;z-index:-1;background:conic-gradient(from 0deg,#0000 0 52%,var(--pk) 76%,var(--pk3) 90%,#0000);animation:spin 6s linear infinite}
.face{width:100%;display:block;border-radius:26px;background:#0a1420}
.face .eyes{transform-origin:80px 44px;animation:bl 4.8s infinite}
h1{font-size:27px;font-weight:800;letter-spacing:-.02em;text-align:center;margin:0 0 6px;line-height:1.15}
h1 span{background:var(--g);-webkit-background-clip:text;background-clip:text;color:transparent;-webkit-text-fill-color:transparent}
p.s{text-align:center;color:var(--mut);margin:0 0 22px;font-size:15px}
.card{background:var(--card);border:1px solid var(--ln);border-radius:28px;padding:18px;margin-bottom:14px;box-shadow:var(--sh)}
.hd{display:flex;align-items:center;justify-content:space-between;margin-bottom:10px}.hd b{font:700 11.5px var(--m);letter-spacing:.14em;text-transform:uppercase;color:var(--mut)}
.net{display:flex;align-items:center;gap:12px;width:100%;border:1px solid transparent;background:none;color:var(--ink);font:inherit;text-align:left;padding:13px 12px;border-radius:18px;cursor:pointer;transition:background .2s,border-color .2s}
.net+.net{margin-top:2px}
.net:hover,.net.on{background:var(--pk2);border-color:var(--pk2)}.net:active{transform:scale(.985)}.net .n{flex:1;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;font-weight:650}
.bars{display:flex;align-items:flex-end;gap:2.5px;height:18px}.bars i{width:4.5px;background:var(--ln);border-radius:2px}.bars i.f{background:var(--pk)}
.lk{width:15px;height:15px;fill:var(--mut)}
button.b{border:1px solid var(--ln);background:var(--card2);color:var(--ink);padding:9px 16px;border-radius:99px;font:650 14px var(--f);cursor:pointer;transition:transform .15s,border-color .2s}
button.b:active{transform:scale(.96)}button.b:hover{border-color:var(--pk)}
button.go{width:100%;background:var(--g);color:var(--on);border:0;padding:15px;border-radius:20px;font:750 16px var(--f);margin-top:16px;cursor:pointer;box-shadow:0 14px 26px -14px var(--glow);transition:transform .15s}
button.go:active{transform:scale(.98)}button.go:disabled{opacity:.5}
label{display:block;font-size:13px;font-weight:600;color:var(--mut);margin-top:14px}
input{width:100%;padding:13px 14px;border-radius:15px;border:1px solid var(--ln);background:var(--card2);color:var(--ink);font:500 16px var(--f);margin-top:6px;transition:border-color .2s,box-shadow .2s}
input:focus{outline:0;border-color:var(--pk);box-shadow:0 0 0 4px var(--pk2)}
.pw{display:flex;gap:8px;align-items:center}.pw input{margin:6px 0 0}.pw button{margin-top:6px}
.msg{text-align:center;color:var(--mut);padding:16px 4px}
#st{text-align:center}#st p{color:var(--mut);margin:8px 0}#st b{color:var(--ink)}
.ok,.er{display:block;font-size:21px;font-weight:800;margin-bottom:6px}
.ok{color:var(--ok)}.er{color:var(--er)}
.ok::before,.er::before{display:grid;place-items:center;width:60px;height:60px;margin:6px auto 14px;border-radius:50%;color:#fff;font-size:30px;font-weight:800;animation:pop .5s cubic-bezier(.2,1.4,.4,1) both}
.ok::before{content:"\2713";background:var(--ok);box-shadow:0 14px 30px -10px var(--ok)}
.er::before{content:"!";background:var(--er);box-shadow:0 14px 30px -10px var(--er)}
.sp{width:30px;height:30px;border:3.5px solid var(--pk2);border-top-color:var(--pk);border-right-color:var(--pk3);border-radius:50%;margin:12px auto;animation:spin .9s linear infinite}
.hide{display:none}
@media(prefers-reduced-motion:reduce){*,*::before,*::after{animation:none!important;transition:none!important}}
</style></head><body><div class="w">
<div class="dev"><svg class="face" viewBox="0 0 160 88" aria-hidden="true"><g class="eyes"><rect x="40" y="22" width="28" height="34" rx="12" fill="#d6f6ff"/><rect x="92" y="22" width="28" height="34" rx="12" fill="#d6f6ff"/></g><path d="M64 68q16 11 32 0" stroke="#d6f6ff" stroke-width="5.5" fill="none" stroke-linecap="round"/></svg></div>
<h1>Let's get <span>ARVIS</span> online</h1><p class="s">Pick your home Wi-Fi so ARVIS can chat, tell the time and check the weather.</p>
<div id="v1"><div class="card"><div class="hd"><b>Wi-Fi networks</b><button class="b" id="rs">Rescan</button></div><div id="nl"><div class="sp"></div></div>
<button class="net hide" id="keep"><span class="n"></span></button>
<button class="net" id="hid"><span class="n">Other (hidden) network...</span></button></div></div>
<div id="v2" class="hide"><div class="card"><div class="hd"><b id="sn"></b><button class="b" id="bk">Back</button></div>
<label id="ssl" class="hide">Network name<input id="ss" maxlength="32" autocapitalize="none" autocorrect="off"></label>
<label id="pl">Password<span class="pw"><input id="pw" type="password" maxlength="63" autocomplete="off" autocapitalize="none"><button class="b" type="button" id="sh">Show</button></span></label>
<div id="lg" class="hide"><hr style="border:0;border-top:1px solid var(--ln);margin:18px 0 6px"><b>Create your dashboard login</b>
<p class="s" style="text-align:left;margin:4px 0 0;font-size:13px">You will need it to open ARVIS from a phone or computer. It is shown once, here and on the robot's screen.</p>
<label>Username<input id="lu" maxlength="15" autocapitalize="none" autocorrect="off" autocomplete="off" placeholder="3-15: letters, numbers, . _ -"></label>
<label>Password<input id="lp" type="password" maxlength="15" autocomplete="new-password" placeholder="6-15 characters, no spaces"></label>
<label>Confirm password<input id="lq" type="password" maxlength="15" autocomplete="new-password"></label></div>
<button class="go" id="cn">Connect</button></div></div>
<div id="v3" class="card hide"><div class="msg" id="st"></div></div>
</div>
<script>
(()=>{
const $=s=>document.querySelector(s),H={'X-ARVIS':'1'};
let sel=null,open=false,need=false,cur='',lu='',lp='';
const bars=p=>{const n=p>=75?4:p>=50?3:p>=25?2:1;let h='<span class="bars">';for(let i=1;i<=4;i++)h+='<i class="'+(i<=n?'f':'')+'" style="height:'+(i*4)+'px"></i>';return h+'</span>'};
const lock='<svg class="lk" viewBox="0 0 24 24"><path d="M18 8h-1V6a5 5 0 0 0-10 0v2H6a2 2 0 0 0-2 2v10a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V10a2 2 0 0 0-2-2zM9 6a3 3 0 0 1 6 0v2H9z"/></svg>';
function show(v){['v1','v2','v3'].forEach(i=>$('#'+i).classList.toggle('hide',i!=v))}
async function scan(){if(open)return;const l=$('#nl');l.innerHTML='<div class="sp"></div>';let nets=[];
try{const r=await fetch('/api/scan',{cache:'no-store'});nets=r.ok?await r.json():[]}catch(e){nets=[]}
if(open)return;l.innerHTML='';if(!nets.length)l.innerHTML='<div class="msg">No networks found. Tap Rescan.</div>';
nets.forEach(n=>{const b=document.createElement('button');b.className='net';b.innerHTML='<span class="n"></span>'+(n.e?lock:'')+bars(n.p);b.firstChild.textContent=n.s;b.onclick=()=>pick(n);l.append(b)})}
function pick(n){sel=n;open=true;$('#lg').classList.toggle('hide',!need);$('#sn').textContent=n?n.s:'Hidden network';$('#ssl').classList.toggle('hide',!!n);$('#pl').classList.toggle('hide',!!n&&!n.e);$('#pw').value='';show('v2');setTimeout(()=>(n?$('#pw'):$('#ss')).focus(),50)}
$('#rs').onclick=scan;
$('#hid').onclick=()=>pick(null);
$('#keep').onclick=()=>pick({s:cur,e:0,keep:1});
async function init(){try{const j=await(await fetch('/api/connect_status',{cache:'no-store'})).json();need=!!j.needLogin;if(need&&j.cur){cur=j.cur;$('#keep').classList.remove('hide');$('#keep').firstChild.textContent='Keep current Wi-Fi ('+cur+')'}}catch(e){}scan()}
$('#bk').onclick=()=>{open=false;show('v1');scan()};
$('#sh').onclick=()=>{const p=$('#pw');p.type=p.type=='password'?'text':'password';$('#sh').textContent=p.type=='password'?'Show':'Hide'};
$('#cn').onclick=async()=>{const s=sel?sel.s:$('#ss').value.trim();if(!s)return;
if(need){const u=$('#lu').value.trim(),p=$('#lp').value;
if(!/^[A-Za-z0-9_.-]{3,15}$/.test(u)){alert('Username: 3-15 letters, numbers, dot, dash or underscore.');return}
if(!/^[\x21-\x7e]{6,15}$/.test(p)){alert('Password: 6-15 characters, no spaces.');return}
if(p!==$('#lq').value){alert('The two passwords do not match.');return}lu=u;lp=p}
$('#st').innerHTML='<div class="sp"></div>Connecting to <b></b>...';$('#st').querySelector('b').textContent=s;show('v3');
try{const r=await fetch('/api/connect',{method:'POST',headers:Object.assign({'Content-Type':'application/x-www-form-urlencoded'},H),body:new URLSearchParams({ssid:s,pass:(sel&&!sel.e)?'':$('#pw').value,keep:(sel&&sel.keep)?'1':'0',user:lu,upass:lp}).toString()});if(!r.ok)throw 0}
catch(e){$('#st').innerHTML='<div class="er">Could not connect</div><p>ARVIS did not accept the request. Try again.</p><button class="b" id="rt">Try again</button>';$('#rt').onclick=()=>{show('v2')};return}
let tries=0;const t=setInterval(async()=>{tries++;try{const j=await(await fetch('/api/connect_status',{cache:'no-store'})).json();
if(j.state=='connected'){clearInterval(t);$('#st').innerHTML='<div class="ok">ARVIS is online!</div><p>It joined <b></b> and got the address <b></b>.</p><p>You can switch your phone back to your normal Wi-Fi. Then open <b>http://arvis.local</b> (or that address) for the control center.</p>'+(need?'<div class="card" style="text-align:left;margin:14px 0 0"><b>Your dashboard login</b><br>Username: <b></b><br>Password: <b></b><br><small style="color:var(--mut)">Write it down now. It is also on the robot\'s screen and will not be shown again.</small></div>':'');const b=$('#st').querySelectorAll('b');b[0].textContent=j.ssid;b[1].textContent=j.ip;if(need){b[4].textContent=lu;b[5].textContent=lp;lp=''}}
else if(j.state=='failed'){clearInterval(t);$('#st').innerHTML='<div class="er">Could not connect</div><p></p><button class="b" id="rt">Try again</button>';$('#st').querySelector('p').textContent=j.message||'Check the password and try again.';$('#rt').onclick=()=>{show('v2')}}}
catch(e){if(tries>40){clearInterval(t);$('#st').innerHTML='<p>If this page stopped responding, ARVIS probably connected. Switch your phone back to your home Wi-Fi and open <b>http://arvis.local</b>.</p>'}}},1000)};
init();
})();
</script></body></html>)HTML";

// ---------- Control center ----------
const char CONTROL_PAGE[] PROGMEM = R"HTML(<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#060a14" media="(prefers-color-scheme:dark)"><meta name="theme-color" content="#eef2f9" media="(prefers-color-scheme:light)">
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 44 44'%3E%3Crect width='44' height='44' rx='13' fill='%2322d3ee'/%3E%3Crect x='10' y='13' width='8' height='13' rx='4' fill='%23031119'/%3E%3Crect x='26' y='13' width='8' height='13' rx='4' fill='%23031119'/%3E%3C/svg%3E">
<title>ARVIS Control Center</title>
<script>(()=>{let s=null;try{s=localStorage.getItem('arvis-t')}catch(e){}document.documentElement.dataset.t=s||(matchMedia('(prefers-color-scheme:dark)').matches?'dark':'light')})()</script>
<style>
:root{--f:ui-rounded,"SF Pro Rounded","Segoe UI Variable Display","Segoe UI",system-ui,-apple-system,Roboto,sans-serif;--m:ui-monospace,"SF Mono","Cascadia Mono",Menlo,Consolas,monospace;
--bg:#eef2f9;--card:#ffffffd9;--card2:#f1f5fb;--ink:#0b1324;--mut:#5b6a82;--ln:#dbe3ef;--pk:#0a8cb0;--pk2:#0a8cb01a;--pk3:#5b5bf0;--g:linear-gradient(135deg,#0ea5c6,#5b5bf0);
--ok:#16a34a;--er:#e11d48;--oled:#0a1420;--on:#fff;--glow:#0ea5c64d;--nav:#ffffffcc;--sh:0 1px 2px #0b13240d,0 22px 44px -26px #0b132466;
--mesh:radial-gradient(820px 520px at 90% -8%,#6366f12b,transparent 62%),radial-gradient(720px 520px at -8% 2%,#06b6d42b,transparent 60%);--dots:#0b132414;color-scheme:light}
:root[data-t=dark]{--bg:#060a14;--card:#ffffff0c;--card2:#ffffff10;--ink:#e9f0fb;--mut:#8a9ab4;--ln:#ffffff18;--pk:#3fdcff;--pk2:#3fdcff1f;--pk3:#8b7bff;--g:linear-gradient(135deg,#3fdcff,#8b7bff);
--ok:#4ade80;--er:#ff6b88;--on:#031119;--glow:#3fdcff52;--nav:#0d1424c7;--sh:inset 0 1px 0 #ffffff12,0 26px 50px -32px #000;
--mesh:radial-gradient(820px 520px at 90% -8%,#8b7bff30,transparent 62%),radial-gradient(720px 520px at -8% 2%,#3fdcff22,transparent 60%);--dots:#ffffff12;color-scheme:dark}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html{background:var(--bg)}
body{margin:0;color:var(--ink);font:15px/1.45 var(--f);-webkit-font-smoothing:antialiased;min-height:100vh}
body::before{content:"";position:fixed;inset:0;z-index:-2;background:var(--mesh)}
body::after{content:"";position:fixed;inset:0;z-index:-1;background:radial-gradient(var(--dots) 1px,transparent 1.2px) 0 0/22px 22px;-webkit-mask-image:linear-gradient(#000,transparent 65%);mask-image:linear-gradient(#000,transparent 65%);pointer-events:none}
button,input,select{font-family:inherit}
.i{width:20px;height:20px;fill:none;stroke:currentColor;stroke-width:1.9;stroke-linecap:round;stroke-linejoin:round;flex:none;display:block}
.mono{font:600 11px var(--m);letter-spacing:.1em;text-transform:uppercase;color:var(--mut)}
@keyframes up{from{opacity:0;transform:translateY(12px)}to{opacity:1;transform:none}}
@keyframes spin{to{transform:rotate(360deg)}}
@keyframes pulse{0%{box-shadow:0 0 0 0 currentColor}70%,100%{box-shadow:0 0 0 7px #0000}}
@keyframes blink{0%,92%,100%{transform:scaleY(1)}95.5%{transform:scaleY(.1)}}
/* ---------- shell ---------- */
.side{display:contents}
.top{position:sticky;top:0;z-index:20;display:flex;align-items:center;gap:10px;padding:max(10px,env(safe-area-inset-top)) 14px 10px;background:var(--nav);-webkit-backdrop-filter:blur(18px) saturate(1.5);backdrop-filter:blur(18px) saturate(1.5);border-bottom:1px solid var(--ln)}
.brand{display:flex;align-items:center;gap:11px;flex:1;min-width:0}
.logo{width:40px;height:40px;flex:none;filter:drop-shadow(0 6px 14px var(--glow))}
.logo .e{animation:blink 5.5s infinite;transform-box:fill-box;transform-origin:center}
h1{font-size:19px;margin:0;font-weight:800;letter-spacing:.04em;line-height:1.1}
h1 small{display:block;font:600 10px var(--m);letter-spacing:.14em;text-transform:uppercase;color:var(--mut);margin-top:3px}
.pill{display:flex;align-items:center;gap:8px;background:var(--card2);border:1px solid var(--ln);border-radius:99px;padding:7px 13px;font:600 11px var(--m);letter-spacing:.06em;text-transform:uppercase;color:var(--mut)}
.dot{width:8px;height:8px;border-radius:50%;background:var(--mut);flex:none}.dot.on{background:var(--ok);color:var(--ok);animation:pulse 2s infinite}
#th{width:40px;height:40px;border-radius:50%;border:1px solid var(--ln);background:var(--card2);color:var(--ink);display:grid;place-items:center;padding:0;cursor:pointer;transition:transform .2s,border-color .2s}
#th:active{transform:rotate(25deg) scale(.92)}
nav{position:fixed;z-index:30;left:12px;right:12px;max-width:440px;margin:auto;bottom:calc(12px + env(safe-area-inset-bottom));display:flex;gap:4px;padding:6px;border-radius:26px;background:var(--nav);-webkit-backdrop-filter:blur(20px) saturate(1.6);backdrop-filter:blur(20px) saturate(1.6);border:1px solid var(--ln);box-shadow:0 22px 44px -14px #0008}
nav button{flex:1;display:flex;flex-direction:column;align-items:center;gap:4px;border:0;background:none;color:var(--mut);font:700 11px var(--f);padding:10px 4px 9px;border-radius:20px;cursor:pointer;transition:background .25s,color .25s,box-shadow .25s}
nav button.on{background:var(--g);color:var(--on);box-shadow:0 10px 22px -10px var(--glow)}
#ft{display:none}
.main{padding:16px 14px calc(116px + env(safe-area-inset-bottom));max-width:720px;margin:auto}
.ph{display:none}
.pane{display:none}.pane.on{display:block;animation:up .4s cubic-bezier(.2,.8,.2,1)}
.cols{display:flex;flex-direction:column;gap:14px}.col{display:contents}
.o1{order:1}.o2{order:2}.o3{order:3}.o4{order:4}.o5{order:5}.o6{order:6}.o7{order:7}
/* ---------- cards ---------- */
.card{position:relative;background:var(--card);border:1px solid var(--ln);border-radius:28px;padding:18px;box-shadow:var(--sh)}
.pane.on .card{animation:up .55s both cubic-bezier(.2,.8,.2,1)}
.pane.on .col>.card:nth-child(2),.pane.on .gal>.card:nth-child(2){animation-delay:.05s}.pane.on .col>.card:nth-child(3),.pane.on .gal>.card:nth-child(3){animation-delay:.1s}.pane.on .col>.card:nth-child(4),.pane.on .gal>.card:nth-child(4){animation-delay:.15s}
.card h2{font-size:16.5px;margin:0;font-weight:750;letter-spacing:-.01em;line-height:1.2}
.card p.h{margin:3px 0 0;color:var(--mut);font-size:12.5px}
.ch{display:flex;align-items:center;gap:12px;margin-bottom:16px}.ch>div{flex:1;min-width:0}
.ic{width:42px;height:42px;border-radius:15px;background:var(--pk2);color:var(--pk);display:grid;place-items:center;flex:none;box-shadow:inset 0 0 0 1px var(--pk2)}
.badge{background:var(--pk2);color:var(--pk);border-radius:99px;padding:5px 12px;font:700 11.5px var(--m);letter-spacing:.03em;white-space:nowrap}
.sub{color:var(--mut);font-size:13px;margin:0 0 14px}
/* hero: live screen */
.hero{padding:16px 16px 14px;overflow:hidden}
.hero::before{content:"";position:absolute;left:50%;top:44%;width:120%;height:70%;transform:translate(-50%,-50%);background:radial-gradient(closest-side,var(--glow),transparent);pointer-events:none}
.hero>*{position:relative}
.hh{display:flex;align-items:center;justify-content:space-between;margin:2px 4px 14px}
.live{display:flex;align-items:center;gap:8px;font:700 11px var(--m);letter-spacing:.14em;color:var(--pk)}
.live i{width:8px;height:8px;border-radius:50%;background:var(--pk);color:var(--pk);animation:pulse 1.8s infinite}
.dev{position:relative;border-radius:26px;padding:4px;overflow:hidden;isolation:isolate;background:#0b1522;box-shadow:0 30px 60px -28px var(--glow),0 0 0 1px #ffffff12}
.dev::before{content:"";position:absolute;inset:-70%;z-index:-1;background:conic-gradient(from 0deg,#0000 0 52%,var(--pk) 76%,var(--pk3) 90%,#0000);animation:spin 6s linear infinite}
canvas.oled{width:100%;aspect-ratio:2/1;background:var(--oled);border-radius:22px;image-rendering:pixelated;display:block;position:relative}
.stat{color:var(--mut);font:600 11.5px var(--m);letter-spacing:.06em;text-transform:uppercase;margin:14px 2px 0;min-height:18px;text-align:center}
/* emotion + screen tiles */
.mg{display:grid;grid-template-columns:repeat(auto-fill,minmax(96px,1fr));gap:10px}.mg.q{grid-template-columns:repeat(3,1fr)}
.mood{position:relative;display:flex;flex-direction:column;gap:9px;border:1px solid var(--ln);background:var(--card2);border-radius:20px;padding:6px 6px 11px;font:700 12px var(--f);color:var(--ink);text-align:center;cursor:pointer;transition:transform .2s,border-color .2s,box-shadow .25s,background .2s}
.mood canvas{display:block;width:100%;height:auto;aspect-ratio:2/1;image-rendering:pixelated;border-radius:14px;background:var(--oled)}
.mood:active{transform:scale(.95)}
.mood.on{border-color:var(--pk);background:var(--pk2);color:var(--pk);box-shadow:0 0 0 1px var(--pk),0 16px 30px -16px var(--glow)}
.mcat{display:flex;align-items:center;gap:12px;font:700 11.5px var(--m);letter-spacing:.14em;text-transform:uppercase;color:var(--mut);margin:0 2px 14px}.mcat::after{content:"";flex:1;height:1px;background:var(--ln)}
.gal{display:flex;flex-direction:column;gap:14px}
.tiles{display:grid;grid-template-columns:repeat(4,1fr);gap:8px}
.tile{display:flex;flex-direction:column;align-items:center;gap:8px;padding:14px 2px 11px;border:1px solid var(--ln);background:var(--card2);color:var(--mut);border-radius:20px;font:700 11.5px var(--f);cursor:pointer;transition:transform .2s,background .2s,border-color .2s,box-shadow .25s}
.tile .i{width:24px;height:24px;color:var(--ink);transition:color .2s}
.tile:active{transform:scale(.94)}
.tile.on{background:var(--g);color:var(--on);border-color:#0000;box-shadow:0 14px 26px -14px var(--glow)}.tile.on .i{color:var(--on)}
/* controls */
.seg{display:flex;background:var(--card2);border:1px solid var(--ln);border-radius:18px;padding:4px;gap:3px;margin-top:14px}
.seg button{flex:1;border:0;background:none;color:var(--ink);padding:10px 4px;border-radius:14px;font:650 12.5px var(--f);cursor:pointer;transition:background .2s,color .2s}
.seg button:active{background:var(--card);box-shadow:0 1px 4px #0003}
.seg button.on{background:var(--g);color:var(--on);box-shadow:0 8px 18px -10px var(--glow)}
.seg.w{flex-wrap:wrap;background:none;border:0;padding:0;gap:8px}
.seg.w button{flex:1 1 auto;border:1px solid var(--ln);background:var(--card2);border-radius:99px;padding:10px 14px}
button.b{border:1px solid var(--ln);background:var(--card2);color:var(--ink);padding:10px 18px;border-radius:99px;font:650 14px var(--f);cursor:pointer;transition:transform .15s,border-color .2s}
button.b:active{transform:scale(.96)}
button.go{background:var(--g);color:var(--on);border:0;font-weight:750;box-shadow:0 14px 26px -14px var(--glow)}
button.warn{color:var(--er)}
input,select{width:100%;padding:12px 14px;border-radius:15px;border:1px solid var(--ln);background:var(--card2);color:var(--ink);font:500 15px var(--f);letter-spacing:0;text-transform:none;margin-top:6px;transition:border-color .2s,box-shadow .2s}
input:focus,select:focus{outline:0;border-color:var(--pk);box-shadow:0 0 0 4px var(--pk2)}
select{-webkit-appearance:none;appearance:none;padding-right:40px;background-image:url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' fill='none' stroke='%238a9ab4' stroke-width='2.4' stroke-linecap='round' stroke-linejoin='round'%3E%3Cpath d='M6 9l6 6 6-6'/%3E%3C/svg%3E");background-repeat:no-repeat;background-position:right 13px center;background-size:18px}
option{background:var(--bg);color:var(--ink)}
label{display:block;font-size:13px;font-weight:600;color:var(--mut);margin-top:16px}
.two{display:grid;grid-template-columns:1fr 1fr;gap:12px}
.field{display:flex;align-items:center;gap:8px;background:var(--card2);border:1px solid var(--ln);border-radius:20px;padding:5px 5px 5px 16px;transition:border-color .2s,box-shadow .2s}
.field:focus-within{border-color:var(--pk);box-shadow:0 0 0 4px var(--pk2)}
.field input{border:0;background:none;margin:0;padding:10px 0;flex:1;min-width:0;outline:none;box-shadow:none}
.send{width:44px;height:44px;border-radius:15px;border:0;background:var(--g);color:var(--on);display:grid;place-items:center;cursor:pointer;flex:none;padding:0;box-shadow:0 10px 20px -10px var(--glow);transition:transform .15s}.send:active{transform:scale(.9)}
.al{display:flex;gap:8px;align-items:center}
.al input{margin:0;font:700 20px var(--m);letter-spacing:0;text-align:center;flex:1;padding:11px 8px;min-width:0}
:root[data-t=dark] input::-webkit-calendar-picker-indicator{filter:invert(.85)}
ul.t{list-style:none;margin:0 0 12px;padding:0}
ul.t li{display:flex;align-items:center;gap:12px;padding:10px 8px 10px 14px;border-radius:17px;background:var(--card2);border:1px solid var(--ln);margin-bottom:8px;animation:up .3s both}
ul.t li span{flex:1;min-width:0;overflow-wrap:anywhere}
ul.t li::before{content:"";width:17px;height:17px;border-radius:50%;border:2px solid var(--pk);flex:none}
.tkx{border:0;background:none;color:var(--mut);font-size:22px;line-height:1;width:36px;height:36px;border-radius:50%;cursor:pointer;flex:none;padding:0;display:grid;place-items:center}
.tkx:hover,.tkx:active{color:var(--er);background:var(--pk2)}
.empty{color:var(--mut);text-align:center;padding:16px;font-size:13px;border:1px dashed var(--ln);border-radius:17px;margin-bottom:8px}
/* sliders + switches */
.sl{margin-top:18px}.sl:first-of-type{margin-top:0}
.slh{display:flex;justify-content:space-between;align-items:center;font-size:14px;font-weight:650}
.slh b{background:var(--pk2);color:var(--pk);border-radius:99px;padding:3px 11px;font:700 12px var(--m)}
.slr{display:flex;align-items:center;gap:10px;margin-top:6px}.slr i{width:22px;height:22px;color:var(--mut);flex:none;display:grid;place-items:center}.slr i .i{width:20px;height:20px}
input[type=range]{-webkit-appearance:none;appearance:none;flex:1;width:auto;height:32px;margin:0;padding:0;border:0;background:none;--v:50%;cursor:pointer;box-shadow:none}
input[type=range]:focus{outline:none;box-shadow:none}
input[type=range]::-webkit-slider-runnable-track{height:8px;border-radius:99px;background:linear-gradient(90deg,var(--pk),var(--pk3) var(--v),var(--ln) var(--v))}
input[type=range]::-moz-range-track{height:8px;border-radius:99px;background:var(--ln)}
input[type=range]::-moz-range-progress{height:8px;border-radius:99px;background:linear-gradient(90deg,var(--pk),var(--pk3))}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:24px;height:24px;border-radius:50%;background:#fff;border:0;margin-top:-8px;box-shadow:0 0 0 4px var(--pk2),0 3px 10px #0006;transition:transform .15s}
input[type=range]::-moz-range-thumb{width:24px;height:24px;border-radius:50%;background:#fff;border:0;box-shadow:0 0 0 4px var(--pk2),0 3px 10px #0006}
input[type=range]:active::-webkit-slider-thumb{transform:scale(1.14)}
.sw{display:flex;align-items:center;justify-content:space-between;gap:14px;margin-top:18px;color:var(--ink);font-size:14.5px;font-weight:650}.sw small{display:block;color:var(--mut);font-size:12px;font-weight:450;margin-top:1px}
.sw input{-webkit-appearance:none;appearance:none;width:52px;height:32px;border-radius:99px;background:var(--ln);border:0;padding:0;margin:0;position:relative;flex:none;cursor:pointer;transition:background .25s;box-shadow:none}
.sw input::after{content:"";position:absolute;top:3px;left:3px;width:26px;height:26px;border-radius:50%;background:#fff;box-shadow:0 2px 6px #0005;transition:left .25s cubic-bezier(.3,1.4,.5,1)}
.sw input:checked{background:var(--g)}.sw input:checked::after{left:23px}
hr{border:0;border-top:1px solid var(--ln);margin:20px 0 0}
.kv{display:grid;grid-template-columns:auto 1fr;gap:10px 18px;font-size:14px;align-items:center}
.kv b{font:600 11px var(--m);letter-spacing:.08em;text-transform:uppercase;color:var(--mut)}.kv span{font-weight:650;text-align:right;overflow-wrap:anywhere}
/* wallpapers */
.wps{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin:16px 0 0}
.wpslot{border:1px solid var(--ln);border-radius:18px;padding:6px;background:var(--card2)}
.wpslot canvas{width:100%;aspect-ratio:2/1;border-radius:11px;background:var(--oled);image-rendering:pixelated;display:block}
.wpslot span{display:block;font:600 10.5px var(--m);letter-spacing:.08em;text-transform:uppercase;color:var(--mut);margin:7px 3px 6px}
.wpb{display:block;text-align:center;font:650 12px var(--f);padding:7px 0;border:1px solid var(--ln);border-radius:99px;margin-top:4px;cursor:pointer;background:var(--card);color:var(--ink);width:100%;margin-left:0;text-transform:none;letter-spacing:0}
.wpedit{border-top:1px solid var(--ln);padding-top:16px;margin-top:18px}
.wpedit canvas{width:100%;max-width:420px;aspect-ratio:2/1;background:var(--oled);border-radius:16px;image-rendering:pixelated;display:block;margin:12px 0}
[hidden]{display:none!important}
/* animations page */
.acols{display:flex;flex-direction:column;gap:14px}.aside{display:contents}
.pv{position:sticky;top:calc(max(10px,env(safe-area-inset-top)) + 67px);z-index:6;display:grid;grid-template-columns:46% 1fr;gap:14px;align-items:center;padding:10px;background:var(--nav);-webkit-backdrop-filter:blur(18px);backdrop-filter:blur(18px)}
.pv .dev{border-radius:20px;padding:3px}.pv canvas.oled{border-radius:17px}
.pvt{display:flex;flex-direction:column;gap:3px;min-width:0}.pvt b{font-size:19px;letter-spacing:-.01em;line-height:1.15;overflow-wrap:anywhere}.pvt small{color:var(--mut);font-size:12px;line-height:1.35;margin-top:3px}
.pvc{order:0}
#toast{position:fixed;left:50%;bottom:calc(98px + env(safe-area-inset-bottom));transform:translateX(-50%) translateY(30px) scale(.96);background:var(--ink);color:var(--bg);padding:11px 20px;border-radius:99px;transition:.3s cubic-bezier(.2,.9,.3,1.2);opacity:0;pointer-events:none;font:650 14px var(--f);z-index:50;box-shadow:0 16px 36px -12px #0009;max-width:90vw;text-align:center}
#toast.on{transform:translateX(-50%);opacity:1}
@media(hover:hover){.mood:hover{transform:translateY(-3px);border-color:var(--pk)}.tile:hover{border-color:var(--pk);transform:translateY(-2px)}.seg.w button:hover,button.b:hover{border-color:var(--pk)}nav button:not(.on):hover{color:var(--ink)}#th:hover{border-color:var(--pk)}}
/* FM card */
#fmc .seg.w button.on{background:var(--g);color:var(--on);border-color:#0000}
/* ---------- desktop ---------- */
@media(min-width:900px){
.app{display:grid;grid-template-columns:272px minmax(0,1fr);min-height:100vh}
.side{display:flex;flex-direction:column;gap:8px;position:sticky;top:0;height:100vh;padding:28px 18px 22px;border-right:1px solid var(--ln);background:linear-gradient(180deg,var(--card),#0000)}
.top{display:contents}
.brand{order:1;flex:none;margin:0 6px 26px}.logo{width:46px;height:46px}h1{font-size:22px}
nav{order:2;position:static;max-width:none;margin:0;flex-direction:column;gap:6px;padding:0;border:0;background:none;box-shadow:none;-webkit-backdrop-filter:none;backdrop-filter:none}
nav button{flex-direction:row;gap:13px;font-size:14.5px;padding:13px 16px;border-radius:17px;justify-content:flex-start;position:relative}
nav button.on{background:var(--pk2);color:var(--pk);box-shadow:inset 0 0 0 1px var(--pk2)}
nav button.on::before{content:"";position:absolute;left:-18px;top:25%;bottom:25%;width:4px;border-radius:0 4px 4px 0;background:var(--g)}
.pill{order:8;margin-top:auto;justify-content:center}
#th{order:9;width:100%;height:46px;border-radius:99px;display:flex;gap:10px;font:650 13px var(--f);align-items:center;justify-content:center}
#th::after{content:"Switch theme"}
#ft{order:10;display:block;text-align:center;font:600 11px var(--m);letter-spacing:.06em;color:var(--mut);margin-top:4px;overflow-wrap:anywhere}
.main{width:100%;max-width:1280px;padding:36px 40px 60px}
.ph{display:block;margin:0 4px 24px}.ph h2{font-size:30px;font-weight:800;letter-spacing:-.02em;margin:0}.ph p{margin:4px 0 0;color:var(--mut);font-size:14.5px}
.cols{display:grid;grid-template-columns:minmax(0,1.3fr) minmax(0,1fr);gap:22px;align-items:start}
.col{display:flex;flex-direction:column;gap:22px;min-width:0}
.card{padding:22px}.hero{padding:20px}.al input{font-size:26px;letter-spacing:.04em}
.mg{grid-template-columns:repeat(auto-fill,minmax(128px,1fr))}.mg.q{grid-template-columns:repeat(3,1fr)}
.acols{display:grid;grid-template-columns:360px minmax(0,1fr);gap:22px;align-items:start}
.aside{display:flex;flex-direction:column;gap:22px;position:sticky;top:28px}
.pv{position:relative;top:0;display:block;padding:20px;background:var(--card);-webkit-backdrop-filter:none;backdrop-filter:none}
.pv .dev{border-radius:26px;padding:4px}.pv canvas.oled{border-radius:22px}
.pvt{margin-top:16px;text-align:center}.pvt b{font-size:22px}
.gal{gap:22px}
#toast{bottom:32px}
.wps{gap:12px}
}
@media(min-width:1320px){.main{padding-left:56px;padding-right:56px}}
@media(max-width:380px){.pill span#pt{display:none}.pill{padding:7px 10px}.tile{font-size:10.5px}.card{padding:15px}}
@media(prefers-reduced-motion:reduce){*,*::before,*::after{animation:none!important;transition:none!important}}
</style></head><body>
<svg width="0" height="0" style="position:absolute" aria-hidden="true"><defs>
<symbol id="i-radio" viewBox="0 0 24 24"><rect x="3" y="9" width="18" height="11" rx="3"/><path d="M7 9l10-5.5M14 13h3M14 16h3"/><circle cx="8.5" cy="14.5" r="2.5"/></symbol>
<symbol id="i-home" viewBox="0 0 24 24"><path d="M3.5 11.2L12 3.5l8.5 7.7"/><path d="M5.5 9.8V20h4.2v-5.6h4.6V20h4.2V9.8"/></symbol>
<symbol id="i-smile" viewBox="0 0 24 24"><circle cx="12" cy="12" r="9"/><path d="M8 14.2s1.5 2.6 4 2.6 4-2.6 4-2.6M9 9.6h.01M15 9.6h.01"/></symbol>
<symbol id="i-sliders" viewBox="0 0 24 24"><path d="M4 6h8.5M17.5 6H20M4 12h2.5M11.5 12H20M4 18h9.5M18.5 18H20"/><circle cx="15" cy="6" r="2.5"/><circle cx="9" cy="12" r="2.5"/><circle cx="16" cy="18" r="2.5"/></symbol>
<symbol id="i-clock" viewBox="0 0 24 24"><circle cx="12" cy="12" r="9"/><path d="M12 7v5.2l3.4 2"/></symbol>
<symbol id="i-cloud" viewBox="0 0 24 24"><path d="M17.5 19H8a4.5 4.5 0 1 1 1.2-8.8A6 6 0 0 1 20.2 13.6 2.9 2.9 0 0 1 17.5 19z"/></symbol>
<symbol id="i-hourglass" viewBox="0 0 24 24"><path d="M7 3h10M7 21h10M8 3v3.6l4 5.4-4 5.4V21M16 3v3.6l-4 5.4 4 5.4V21"/></symbol>
<symbol id="i-stopwatch" viewBox="0 0 24 24"><circle cx="12" cy="13.5" r="7.5"/><path d="M12 9.5v4.2l2.2 1.6M9.5 2.8h5M12 2.8v3.2"/></symbol>
<symbol id="i-check" viewBox="0 0 24 24"><rect x="3.5" y="3.5" width="17" height="17" rx="5"/><path d="M8.2 12.4l2.6 2.6 5-5.4"/></symbol>
<symbol id="i-game" viewBox="0 0 24 24"><rect x="2.5" y="6.5" width="19" height="11.5" rx="5.7"/><path d="M8 9.8v4.6M5.7 12.1h4.6"/><circle cx="15.2" cy="11" r=".6" fill="currentColor"/><circle cx="17.8" cy="13.4" r=".6" fill="currentColor"/></symbol>
<symbol id="i-menu" viewBox="0 0 24 24"><path d="M4 7h16M4 12h16M4 17h10"/></symbol>
<symbol id="i-tv" viewBox="0 0 24 24"><rect x="3" y="4" width="18" height="12.5" rx="3.5"/><path d="M8 20.5h8M12 16.5v4"/></symbol>
<symbol id="i-spark" viewBox="0 0 24 24"><path d="M11 3.5l1.9 5.4 5.4 1.9-5.4 1.9L11 18.1l-1.9-5.4L3.7 10.8l5.4-1.9z"/><path d="M19 15.5l.7 1.8 1.8.7-1.8.7-.7 1.8-.7-1.8-1.8-.7 1.8-.7z"/></symbol>
<symbol id="i-alarm" viewBox="0 0 24 24"><circle cx="12" cy="13" r="7.5"/><path d="M12 9v4.2l2.6 1.6M4.6 4.6L2.5 6.9M19.4 4.6l2.1 2.3"/></symbol>
<symbol id="i-image" viewBox="0 0 24 24"><rect x="3" y="4" width="18" height="16" rx="4"/><circle cx="9" cy="9.8" r="1.8"/><path d="M4 17.5l5-4.8 4 3.8 3-2.8 4 3.8"/></symbol>
<symbol id="i-wifi" viewBox="0 0 24 24"><path d="M2.5 9.2a14 14 0 0 1 19 0M5.6 12.6a9.5 9.5 0 0 1 12.8 0M8.8 16a5 5 0 0 1 6.4 0"/><circle cx="12" cy="19.4" r="1" fill="currentColor"/></symbol>
<symbol id="i-user" viewBox="0 0 24 24"><circle cx="12" cy="8" r="4"/><path d="M4.5 20.5a7.5 7.5 0 0 1 15 0"/></symbol>
<symbol id="i-chip" viewBox="0 0 24 24"><rect x="6" y="6" width="12" height="12" rx="3.2"/><path d="M9.5 2.8v3.2M14.5 2.8v3.2M9.5 18v3.2M14.5 18v3.2M2.8 9.5H6M2.8 14.5H6M18 9.5h3.2M18 14.5h3.2"/><circle cx="12" cy="12" r="1.5" fill="currentColor"/></symbol>
<symbol id="i-pulse" viewBox="0 0 24 24"><path d="M3 12.5h4l2.2-6.5 4.2 12 2.3-5.5H21"/></symbol>
<symbol id="i-sun" viewBox="0 0 24 24"><circle cx="12" cy="12" r="4"/><path d="M12 2.5v2.3M12 19.2v2.3M2.5 12h2.3M19.2 12h2.3M5.3 5.3l1.6 1.6M17.1 17.1l1.6 1.6M5.3 18.7l1.6-1.6M17.1 6.9l1.6-1.6"/></symbol>
<symbol id="i-moon" viewBox="0 0 24 24"><path d="M20.3 14.6A8.6 8.6 0 0 1 9.4 3.7a8.6 8.6 0 1 0 10.9 10.9z"/></symbol>
<symbol id="i-vol0" viewBox="0 0 24 24"><path d="M4 9.5h3.6L12.5 5v14l-4.9-4.5H4z"/></symbol>
<symbol id="i-vol1" viewBox="0 0 24 24"><path d="M4 9.5h3.6L12.5 5v14l-4.9-4.5H4zM16 9.2a4.2 4.2 0 0 1 0 5.6M18.6 6.4a8 8 0 0 1 0 11.2"/></symbol>
</defs></svg>
<div class="app">
<aside class="side">
<header class="top"><div class="brand"><svg class="logo" viewBox="0 0 44 44" aria-hidden="true"><defs><linearGradient id="lg" x1="0" y1="0" x2="1" y2="1"><stop offset="0" style="stop-color:var(--pk)"/><stop offset="1" style="stop-color:var(--pk3)"/></linearGradient></defs><rect width="44" height="44" rx="14" fill="url(#lg)"/><g class="e"><rect x="10" y="12" width="8" height="14" rx="4" fill="var(--on)"/><rect x="26" y="12" width="8" height="14" rx="4" fill="var(--on)"/></g><path d="M16.5 32q5.5 4.2 11 0" stroke="var(--on)" stroke-width="2.8" fill="none" stroke-linecap="round"/></svg>
<h1 id="ttl">ARVIS<small>Control Center</small></h1></div><span class="pill"><i class="dot" id="dot"></i><span id="pt">Offline</span></span><button id="th" aria-label="Theme"></button></header>
<nav><button data-p="home" class="on"><svg class="i"><use href="#i-home"/></svg>Home</button><button data-p="anim"><svg class="i"><use href="#i-smile"/></svg>Animations</button><button data-p="set"><svg class="i"><use href="#i-sliders"/></svg>Settings</button></nav>
<div id="ft">arvis.local</div>
</aside>
<main class="main">

<section class="pane on" id="home">
<div class="ph"><h2>Control center</h2><p>Everything ARVIS is doing, live from your pocket.</p></div>
<div class="cols">
<div class="col">
<div class="card hero o1"><div class="hh"><span class="live"><i></i>LIVE</span><span class="mono">128 &times; 64 OLED</span></div><div class="dev"><canvas class="oled" id="scr" width="128" height="64"></canvas></div><div class="stat" id="info">Connecting...</div></div>
<div class="card o2"><div class="ch"><i class="ic"><svg class="i"><use href="#i-smile"/></svg></i><div><h2>Quick emotions</h2><p class="h">Tap a face to make ARVIS react</p></div></div><div class="mg q" id="mg"></div></div>
<div class="card o3"><div class="ch"><i class="ic"><svg class="i"><use href="#i-tv"/></svg></i><div><h2>Screens</h2><p class="h">Jump to a screen on the robot</p></div></div><div class="tiles" id="scrs"></div>
<div class="seg w"><button data-tap="1">Tap</button><button data-tap="2">Double</button><button data-tap="3">Triple</button><button data-tap="4">Self-test</button><button id="zero">Re-zero</button></div></div>
<div class="card o3" id="fmc"><div class="ch"><i class="ic"><svg class="i"><use href="#i-radio"/></svg></i><div><h2>FM Radio</h2><p class="h">Streams over the internet to ARVIS's speaker</p></div><span class="badge" id="rdb">Off</span></div>
<div style="text-align:center;margin-bottom:14px"><div id="rdn" style="font-weight:800;font-size:24px">-</div><div id="rds" style="color:var(--mut);font-size:13px"></div></div>
<div class="seg w" style="justify-content:center;margin-top:0"><button type="button" id="rdprev">&laquo; Prev</button><button type="button" id="rdp">Play</button><button type="button" id="rdnext">Next &raquo;</button></div>
<label>Station<select id="rdl"></select></label>
<label>Own stream address (MP3 or AAC)</label><div class="field" style="margin-top:6px"><input id="rdu" maxlength="200" placeholder="http://..."><button type="button" class="b go" id="rdgo" style="border-radius:14px">Play</button></div>
<div class="sl" style="margin-top:18px"><div class="slh"><span>Radio volume</span><b id="rdvv">10</b></div><div class="slr"><i><svg class="i"><use href="#i-vol0"/></svg></i><input id="rdv" type="range" min="0" max="15" value="10"><i><svg class="i"><use href="#i-vol1"/></svg></i></div></div></div>
</div>
<div class="col">
<div class="card o5"><div class="ch"><i class="ic"><svg class="i"><use href="#i-alarm"/></svg></i><div><h2>Alarm</h2><p class="h">Rings on the robot at this time</p></div><span class="badge" id="alb">No alarm</span></div>
<div class="al"><input id="al" type="time"><button class="b go" id="alset">Set</button><button class="b" id="aloff">Off</button></div></div>
<div class="card o6"><div class="ch"><i class="ic"><svg class="i"><use href="#i-check"/></svg></i><div><h2>Tasks</h2><p class="h">Shown on the robot's task screen</p></div><span class="badge" id="tkc">0</span></div>
<ul class="t" id="tl"></ul><div class="field"><input id="tk" placeholder="Add a task..." maxlength="40"><button class="send" id="tkadd" aria-label="Add"><svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round"><path d="M12 5v14M5 12h14"/></svg></button></div>
<div style="margin-top:12px"><button class="b warn" id="tkclr">Clear all</button></div></div>
<div class="card o7"><div class="ch"><i class="ic"><svg class="i"><use href="#i-image"/></svg></i><div><h2>Wallpapers</h2><p class="h">Three photos max, dithered for the 1-bit OLED</p></div></div>
<label class="sw" style="margin-top:0"><span>Show wallpapers instead of the face<small>Tap the sensor to flip to the next photo</small></span><input type="checkbox" id="wp-on"></label>
<label>Change every<select id="wp-iv"><option value="0">Off</option><option value="10">10 s</option><option value="30">30 s</option><option value="60">1 min</option><option value="300">5 min</option></select></label>
<div class="wps" id="wps"></div>
<div class="wpedit" id="wpedit" hidden><div class="ch" style="margin-bottom:0"><div><h2 id="wpt">Slot 1</h2></div><button class="b" id="wpx" type="button">Close</button></div><canvas id="wpe" width="128" height="64"></canvas>
<div class="seg" id="wpfit" style="margin-top:0"><button data-f="cover" class="on" type="button">Cover</button><button data-f="stretch" type="button">Stretch</button><button data-f="contain" type="button">Fit</button></div>
<div class="seg" id="wpst"><button data-s="dither" class="on" type="button">Dither</button><button data-s="solid" type="button">Solid B&amp;W</button></div>
<label class="sw"><span>Invert</span><input type="checkbox" id="wpinv"></label>
<div class="sl"><div class="slh"><span>Zoom</span></div><div class="slr"><input id="wpz" type="range" min="100" max="250" value="100"></div></div>
<div class="sl"><div class="slh"><span>Move X</span></div><div class="slr"><input id="wpx2" type="range" min="-50" max="50" value="0"></div></div>
<div class="sl"><div class="slh"><span>Move Y</span></div><div class="slr"><input id="wpy" type="range" min="-50" max="50" value="0"></div></div>
<div class="sl"><div class="slh"><span>Brightness</span></div><div class="slr"><input id="wpb" type="range" min="-60" max="60" value="0"></div></div>
<div class="sl"><div class="slh"><span>Contrast</span></div><div class="slr"><input id="wpc" type="range" min="-50" max="80" value="0"></div></div>
<div class="sl" id="wpthw" hidden><div class="slh"><span>Threshold</span></div><div class="slr"><input id="wpth" type="range" min="5" max="95" value="50"></div></div>
<button class="b go" id="wpsave" type="button" style="width:100%;margin-top:18px;padding:14px">Save to slot</button></div></div>
</div>
</div>
</section>

<section class="pane" id="anim">
<div class="ph"><h2>Expressions</h2><p>Tap one to loop it on the robot, or let ARVIS play them all.</p></div>
<div class="acols">
<div class="aside">
<div class="card pv"><div class="dev"><canvas class="oled" id="scr2" width="128" height="64"></canvas></div>
<div class="pvt"><span class="mono">Now showing</span><b id="now">-</b><small>Tap an expression below to loop it on the robot.</small></div></div>
<div class="card pvc"><label class="sw" style="margin-top:0"><span>Auto-play all<small>ARVIS cycles through every animation</small></span><input type="checkbox" id="auto"></label>
<div class="seg" id="aspd"><button data-s="0" type="button">Chill</button><button data-s="1" type="button">Normal</button><button data-s="2" type="button">Fast</button></div></div>
</div>
<div id="gal"></div>
</div>
</section>

<section class="pane" id="set">
<div class="ph"><h2>Settings</h2><p>Tune ARVIS to your space.</p></div>
<form id="sf"><div class="cols">
<div class="col">
<div class="card o1"><div class="ch"><i class="ic"><svg class="i"><use href="#i-wifi"/></svg></i><div><h2>Wi-Fi</h2><p class="h">Network ARVIS is connected to</p></div></div><div class="kv" id="wf"></div><div style="margin-top:16px"><button type="button" class="b" id="wsetup">Change Wi-Fi</button></div></div>
<div class="card o2"><div class="ch"><i class="ic"><svg class="i"><use href="#i-sliders"/></svg></i><div><h2>Comfort</h2><p class="h">Changes apply instantly</p></div></div>
<div class="sl"><div class="slh"><span>Brightness</span><b id="brv">75%</b></div><div class="slr"><i><svg class="i" style="opacity:.5"><use href="#i-sun"/></svg></i><input id="br" type="range" min="5" max="100" step="5"><i><svg class="i"><use href="#i-sun"/></svg></i></div></div>
<div class="sl"><div class="slh"><span>Speaker volume</span><b id="vov">50%</b></div><div class="slr"><i><svg class="i"><use href="#i-vol0"/></svg></i><input id="vo" type="range" min="5" max="100" step="5"><i><svg class="i"><use href="#i-vol1"/></svg></i></div></div>
<hr><label>Sleep after<select id="slp"><option value="1">1 min</option><option value="2">2 min</option><option value="5">5 min</option><option value="10">10 min</option><option value="30">30 min</option><option value="0">Never</option></select></label>
<label class="sw"><span>Sound effects<small>Every expression plays its own little robot sound</small></span><input type="checkbox" id="so"></label>
<label class="sw"><span>24-hour clock<small>Off shows 12-hour time with AM/PM</small></span><input type="checkbox" id="h24"></label>
<label class="sw"><span>Touch sensor input<small>Off ignores the touch pad (BOOT button still works). Turns back on after a restart</small></span><input type="checkbox" id="touch"></label>
<div class="stat" id="tt" style="text-align:left;text-transform:none;letter-spacing:0">Touch test: open this page and touch the pad.</div>
<div style="margin-top:10px"><button type="button" class="b" id="tcal">Recalibrate touch (hands off the pad)</button></div></div>
</div>
<div class="col">
<div class="card o3"><div class="ch"><i class="ic"><svg class="i"><use href="#i-user"/></svg></i><div><h2>About me</h2><p class="h">Name, city and time zone</p></div></div>
<label style="margin-top:0">Robot name<input id="nm" maxlength="16"></label>
<label>City (for weather)</label><div class="field" style="margin-top:6px"><input id="city" maxlength="40" placeholder="City"><button type="button" class="b go" id="cfind" style="border-radius:14px">Find</button></div>
<select id="cres" style="display:none"></select><div class="stat" id="cgeo" style="text-align:left;text-transform:none;letter-spacing:0">Search by city, or edit the coordinates.</div>
<div class="two"><label>Latitude<input id="lat" type="number" step="any" min="-90" max="90"></label><label>Longitude<input id="lon" type="number" step="any" min="-180" max="180"></label></div>
<label>Time zone<select id="tz"></select></label></div>
<div class="card o4"><div class="ch"><i class="ic"><svg class="i"><use href="#i-chip"/></svg></i><div><h2>AI</h2><p class="h" id="kst"></p></div></div><label style="margin-top:0">Gemini API key<input id="ky" type="password" autocomplete="off" placeholder="Leave empty to keep the saved key"></label><label>TinyFish search key<input id="sk" type="password" autocomplete="off" placeholder="Leave empty to keep the saved key"></label></div>
<button class="b go o5" style="width:100%;padding:16px;font-size:16px;border-radius:20px" type="submit">Save settings</button>
<div class="card o6"><div class="ch"><i class="ic"><svg class="i"><use href="#i-pulse"/></svg></i><div><h2>Device</h2><p class="h">Health of this ARVIS</p></div></div><div class="kv" id="dv"></div></div>
<div class="card o6"><div class="ch"><i class="ic"><svg class="i"><use href="#i-chip"/></svg></i><div><h2>Factory reset</h2><p class="h">Erases Wi-Fi, login, API keys, tasks, wallpapers and all settings</p></div></div><button type="button" class="b warn" id="freset" style="width:100%;padding:14px">Reset everything</button></div>
</div>
</div></form>
</section>
</main></div><div id="toast"></div>
<script>
(()=>{
const $=s=>document.querySelector(s),$$=s=>[...document.querySelectorAll(s)];
const H={'X-ARVIS':'1'};
const rq=(m,u,b,js)=>{const k=new AbortController(),to=setTimeout(()=>k.abort(),5000);
return fetch(u,{method:m,body:b,signal:k.signal,headers:Object.assign({},H,js?{'Content-Type':'application/json'}:{})}).then(r=>{clearTimeout(to);if(!r.ok)throw 0;return(r.headers.get('content-type')||'').includes('json')?r.json():r}).catch(e=>{clearTimeout(to);throw e})};
let tt;const toast=m=>{const t=$('#toast');t.textContent=m;t.classList.add('on');clearTimeout(tt);tt=setTimeout(()=>t.classList.remove('on'),2200)};
async function send(fn,ok){try{await fn();if(ok)toast(ok);return true}catch(e){toast('Could not reach ARVIS');return false}}
const js=(o)=>JSON.stringify(o),post=(o)=>rq('POST','/api/settings',js(o),1);
const fill=e=>e.style.setProperty('--v',(e.value-e.min)/(e.max-e.min)*100+'%');
const fillAll=()=>$$('input[type=range]').forEach(fill);
document.addEventListener('input',e=>{if(e.target.type==='range')fill(e.target)});
/* theme */
const root=document.documentElement;let sv=null;try{sv=localStorage.getItem('arvis-t')}catch(e){}
root.dataset.t=sv||(matchMedia('(prefers-color-scheme:dark)').matches?'dark':'light');
const thIcon=()=>{$('#th').innerHTML='<svg class="i"><use href="#i-'+(root.dataset.t=='dark'?'sun':'moon')+'"/></svg>'};thIcon();
$('#th').onclick=()=>{root.dataset.t=root.dataset.t=='dark'?'light':'dark';thIcon();try{localStorage.setItem('arvis-t',root.dataset.t)}catch(e){}};
/* oled painter (1024-byte frame, page layout like the SSD1306 buffer) */
const ON=[214,246,255],OFF=[10,20,32];
function bitsTo(cv,bits,on,off){const g=cv.getContext('2d'),im=g.createImageData(128,64),d=im.data;
for(let y=0;y<64;y++)for(let x=0;x<128;x++){const v=(bits[(y>>3)*128+x]>>(y&7))&1,o=(y*128+x)*4,c=v?on:off;d[o]=c[0];d[o+1]=c[1];d[o+2]=c[2];d[o+3]=255}g.putImageData(im,0,0)}
/* data */
const IDS=['happy','excited','love','thinking','sad','angry','scared','relaxed','dizzy','sleepy','listening','speaking','wake','wink','laugh','star','curious','cool','shy','surprised','cry','sneaky','confused','yawn','fly','petted','squish','sneeze','peek','eat','dance','party','boba','rain','love_letter','workout','gamer','physics'];
const CATS=[['Emotions',[['wake','Wake Up'],['happy','Happy'],['excited','Excited'],['love','Heart Eyes'],['wink','Wink & Kiss'],['laugh','Laughing'],['star','Star Sparkle'],['curious','Curious'],['cool','Cool'],['shy','Shy'],['surprised','Surprised'],['scared','Scared'],['angry','Grumpy'],['cry','Boo-hoo'],['sad','Sad'],['relaxed','Relaxed'],['dizzy','Dizzy'],['sleepy','Sleepy Zzz']]],
['Reactions',[['sneaky','Sneaky'],['thinking','Thinking'],['confused','Confused'],['yawn','Yawn'],['fly','Fly Watching'],['petted','Petting Hand'],['squish','Squish'],['sneeze','Sneeze'],['peek','Edge Peek']]],
['Cutscenes',[['eat','Yummy Cookie'],['dance','Dancing'],['party','Party'],['boba','Boba Sip'],['rain','Rain'],['love_letter','Love Letter'],['workout','Workout']]],
['Arcade',[['gamer','Pro Gamer'],['physics','Physics Eyes']]]];
const NAMES={listening:'Listening',speaking:'Speaking'};CATS.forEach(c=>c[1].forEach(m=>NAMES[m[0]]=m[1]));
const QUICK=['wake','happy','love','wink','laugh','star'];
const SCR=[['face','smile','Face'],['clock','clock','Clock'],['weather','cloud','Weather'],['fm','radio','FM'],['timer','hourglass','Timer'],['stopwatch','stopwatch','Stopwatch'],['tasks','check','Tasks'],['games','game','Games'],['menu','menu','Menu']];
const SN={};SCR.forEach(s=>SN[s[0]]=s[2]);
const S={mood:'happy',screen:'face',mode:'none',speed:1,tasks:[],wp:{on:false,active:0,count:0,slots:[0,0,0],iv:0}};
let online=false,filled=false,tab='home',FR={},galDone=0,thRun=false;
const fmt12=t=>{if(!t||t.length!=5)return 'No alarm';const h=+t.slice(0,2),m=t.slice(3);return (h%12||12)+':'+m+(h<12?' AM':' PM')};
/* tabs */
$$('nav button').forEach(b=>b.onclick=()=>{tab=b.dataset.p;window.scrollTo(0,0);$$('nav button').forEach(x=>x.classList.toggle('on',x==b));$$('.pane').forEach(p=>p.classList.toggle('on',p.id==tab));
if(tab=='anim')loadGallery();if(tab=='set'){loadSettings();ttStart()}poll()});
/* cards */
function moodCard(id,label){const b=document.createElement('button');b.className='mood';b.dataset.id=id;b.type='button';b.innerHTML='<canvas width="128" height="64"></canvas>';b.append(label);
b.onclick=()=>send(()=>rq('POST','/api/mood?id='+id+'&hold='+(tab==='anim'?1:0)),label).then(ok=>{if(ok){S.mood=id;if(tab==='anim')S.mode='loop';render()}});
if(FR[id])bitsTo(b.firstChild,FR[id],ON,OFF);else{const g=b.firstChild.getContext('2d');g.fillStyle='rgb(10,20,32)';g.fillRect(0,0,128,64)}return b}
async function thumbs(){if(thRun)return;thRun=true;
for(const c of $$('.mood canvas')){const id=c.parentNode.dataset.id,i=IDS.indexOf(id);if(i<0||FR[id])continue;
try{const r=await rq('GET','/api/frame?id='+i+'&t=1300');const a=new Uint8Array(await r.arrayBuffer());
if(a.length===1024){FR[id]=a;$$('.mood').forEach(m=>{if(m.dataset.id===id)bitsTo(m.firstChild,a,ON,OFF)})}}catch(e){}
await new Promise(r=>setTimeout(r,60))}thRun=false}
function build(){
$('#mg').replaceChildren(...QUICK.map(id=>moodCard(id,NAMES[id])));
SCR.forEach(([i,e,n])=>{const b=document.createElement('button');b.className='tile';b.type='button';b.dataset.id=i;b.innerHTML='<svg class="i"><use href="#i-'+e+'"/></svg><span></span>';b.lastChild.textContent=n;
b.onclick=()=>send(()=>rq('POST','/api/screen?id='+i),null).then(ok=>{if(ok){S.screen=i;render()}});$('#scrs').append(b)});
thumbs()}
function loadGallery(){if(galDone)return;galDone=1;const g=$('#gal');g.className='gal';
CATS.forEach(([n,l])=>{const h=document.createElement('div');h.className='mcat';h.textContent=n;const gr=document.createElement('div');gr.className='mg';l.forEach(([id,lb])=>gr.append(moodCard(id,lb)));const sc=document.createElement('div');sc.className='card';sc.append(h,gr);g.append(sc)});
render();thumbs()}
const kv=(box,rows)=>{box.innerHTML='';rows.forEach(([k,v])=>{const a=document.createElement('b'),b=document.createElement('span');a.textContent=k;b.textContent=v;box.append(a,b)})};
function render(){
$$('.mood').forEach(b=>b.classList.toggle('on',b.dataset.id===S.mood));
$$('.tile').forEach(b=>b.classList.toggle('on',b.dataset.id===S.screen));
const mn=NAMES[S.mood]||S.mood;$('#info').textContent=(SN[S.screen]||S.screen)+' \u00b7 '+mn;$('#now').textContent=mn;
if(S.name){$('#ttl').firstChild.textContent=S.name;document.title=S.name+' Control Center'}
if(document.activeElement!==$('#auto'))$('#auto').checked=S.mode==='all';
$$('#aspd button').forEach(b=>b.classList.toggle('on',+b.dataset.s===S.speed));
$('#tkc').textContent=(S.tasks||[]).length;
const tkKey=JSON.stringify(S.tasks||[]);
if(tkKey!==window.__tk){window.__tk=tkKey;
if((S.tasks||[]).length)$('#tl').replaceChildren(...S.tasks.map((x,i)=>{const l=document.createElement('li'),t=document.createElement('span'),b=document.createElement('button');t.textContent=x;b.type='button';b.className='tkx';b.textContent='\u00d7';b.title='Delete this task';b.setAttribute('aria-label','Delete task: '+x);
b.onclick=()=>{l.style.opacity='.4';send(()=>rq('POST','/api/task',js({del:i,text:x}),1),'Task deleted').then(ok=>{if(!ok)l.style.opacity='';poll()})};l.append(t,b);return l}));
else{const l=document.createElement('div');l.className='empty';l.textContent='No tasks yet';$('#tl').replaceChildren(l)}}
$('#wp-on').checked=!!S.wp.on;if(document.activeElement!==$('#wp-iv'))$('#wp-iv').value=String(S.wp.iv||0);
$$('.wpslot').forEach((el,i)=>{el.querySelector('span').textContent=S.wp.slots[i]?'Saved':'Empty'});
$('#kst').textContent=S.key?'API key saved':'No API key yet. ARVIS needs one to talk.';
kv($('#wf'),[['Network',S.ssid||'-'],['IP address',S.ip||'-']]);
const hl=[['Battery',S.bat<0||S.bat==null?'n/a':S.bat+'%']];String(S.health||'').split(' \u00b7 ').forEach(p=>{const m=p.match(/^(Uptime|Free heap|Wi-Fi|Last reset)\s+(.*)$/);if(m)hl.push([m[1],m[2]])});kv($('#dv'),hl);
$('#ft').textContent=(S.name||'arvis')+' - '+(S.ip||'arvis.local')}
/* state + live screen */
async function poll(){try{const d=await rq('GET','/api/state');Object.assign(S,d);online=true;$('#dot').classList.add('on');$('#pt').textContent='Online';
if(!filled){filled=true;build();await loadSettings()}render();wpSync()}catch(e){online=false;$('#dot').classList.remove('on');$('#pt').textContent='Offline'}}
async function frame(){if(!online||document.hidden||tab==='set'){setTimeout(frame,600);return}
try{const r=await rq('GET','/api/liveframe');const b=new Uint8Array(await r.arrayBuffer());if(b.length===1024)bitsTo($(tab==='anim'?'#scr2':'#scr'),b,ON,OFF)}catch(e){}
setTimeout(frame,450)}
/* home */
$$('[data-tap]').forEach(b=>b.onclick=()=>send(()=>rq('POST','/api/action?id=tap&v='+b.dataset.tap),null));
$('#zero').onclick=()=>send(()=>rq('POST','/api/action?id=zero'),'Keep ARVIS still...');
$('#alset').onclick=()=>{const v=$('#al').value;if(!v)return;send(()=>post({alarm:v}),'Alarm set').then(ok=>{if(ok)$('#alb').textContent=fmt12(v)})};
$('#aloff').onclick=()=>send(()=>post({alarm:''}),'Alarm off').then(ok=>{if(ok){$('#al').value='';$('#alb').textContent='No alarm'}});
const addT=()=>{const v=$('#tk').value.trim();if(!v)return;send(()=>rq('POST','/api/task',js({add:v}),1),null).then(ok=>{if(ok){$('#tk').value='';poll()}})};
$('#tkadd').onclick=addT;$('#tk').onkeydown=e=>{if(e.key=='Enter'){e.preventDefault();addT()}};
$('#tkclr').onclick=()=>send(()=>rq('POST','/api/task',js({clear:1}),1),'Tasks cleared').then(poll);
/* animations */
$('#auto').onchange=()=>send(()=>rq('POST','/api/action?id=mode&v='+($('#auto').checked?'all':'none')),null).then(ok=>{if(ok){S.mode=$('#auto').checked?'all':'none'}});
$$('#aspd button').forEach(b=>b.onclick=()=>send(()=>rq('POST','/api/action?id=speed&v='+b.dataset.s),null).then(ok=>{if(ok){S.speed=+b.dataset.s;render()}}));
/* settings */
const tzs=[-12,-11,-10,-9.5,-9,-8,-7,-6,-5,-4,-3.5,-3,-2,-1,0,1,2,3,3.5,4,4.5,5,5.5,5.75,6,6.5,7,8,8.75,9,9.5,10,10.5,11,12,12.75,13,14];
const p2=n=>String(n).padStart(2,'0');
function tzStr(h){const n=-h,a=Math.abs(n),H=Math.floor(a),M=Math.round((a-H)*60),ah=Math.abs(h),hh=Math.floor(ah),mm=Math.round((ah-hh)*60);
return '<'+(h>=0?'+':'-')+p2(hh)+(mm?p2(mm):'')+'>'+(n<0?'-':'')+H+(M?':'+p2(M):'')}
tzs.forEach(h=>{const o=document.createElement('option');o.value=tzStr(h);o.textContent='UTC'+(h>=0?'+':'-')+Math.floor(Math.abs(h))+(Math.abs(h)%1?':'+p2(Math.round(Math.abs(h)%1*60)):'');$('#tz').append(o)});
let brT;$('#br').oninput=()=>{$('#brv').textContent=$('#br').value+'%';clearTimeout(brT);brT=setTimeout(()=>post({brightness:+$('#br').value}).catch(()=>{}),150)};
$('#vo').oninput=()=>{$('#vov').textContent=$('#vo').value+'%'};
$('#vo').onchange=()=>send(()=>post({volume:+$('#vo').value}),null);
$('#slp').onchange=()=>send(()=>post({sleep:+$('#slp').value}),null);
$('#so').onchange=()=>send(()=>post({sfx:$('#so').checked}),null);
$('#h24').onchange=()=>send(()=>post({h24:$('#h24').checked}),null);
$('#touch').onchange=()=>send(()=>post({touch:$('#touch').checked}),null);
$('#tcal').onclick=()=>send(()=>rq('POST','/api/action?id=touch_cal'),'Recalibrating - keep your hand off the pad');
let ttRun=false;function ttStart(){if(ttRun)return;ttRun=true;(function l(){if(tab!=='set'){ttRun=false;return}
rq('GET','/api/touch').then(d=>{$('#tt').textContent='Pad: '+(d.pad?'PRESSED':'idle')+' \u00b7 BOOT button: '+(d.boot?'pressed':'idle')+' \u00b7 Pad input '+(d.on?'ON':'OFF')+' \u00b7 raw '+d.raw+', idle '+d.idle}).catch(()=>{}).finally(()=>setTimeout(l,700))})()}
async function loadSettings(){try{const s=await rq('GET','/api/settings');
$('#nm').value=s.name;$('#city').value=s.city;$('#lat').value=s.lat;$('#lon').value=s.lon;
$('#br').value=s.brightness;$('#brv').textContent=s.brightness+'%';$('#vo').value=s.volume;$('#vov').textContent=s.volume+'%';
$('#slp').value=String(s.sleep);$('#so').checked=s.sfx!==false;$('#h24').checked=!!s.h24;$('#touch').checked=!!s.touch;
if(![...$('#tz').options].some(o=>o.value==s.tz)){const o=document.createElement('option');o.value=s.tz;o.textContent='Custom: '+s.tz;$('#tz').append(o)}$('#tz').value=s.tz;
$('#al').value=s.alarm||'';$('#alb').textContent=fmt12(s.alarm);fillAll()}catch(e){toast('Could not load settings')}}
const offOf=z=>{try{const m=new Date().toLocaleString('en-US',{timeZone:z,timeZoneName:'longOffset'}).match(/GMT([+-])(\d+)(?::(\d+))?/);if(!m)return 0;return(m[1]=='-'?-1:1)*(+m[2]+(m[3]?+m[3]/60:0))}catch(e){return null}};
$('#cfind').onclick=async()=>{const q=$('#city').value.trim();if(!q)return;$('#cgeo').textContent='Searching...';
try{const j=await(await fetch('https://geocoding-api.open-meteo.com/v1/search?count=5&name='+encodeURIComponent(q))).json(),r=j.results||[],s=$('#cres');
if(!r.length){$('#cgeo').textContent='No city found.';return}
s.style.display='block';s.replaceChildren(...r.map((c,i)=>{const o=document.createElement('option');o.value=i;o.textContent=[c.name,c.admin1,c.country].filter(Boolean).join(', ');return o}));
const pick=()=>{const c=r[s.value];$('#city').value=c.name;$('#lat').value=c.latitude.toFixed(4);$('#lon').value=c.longitude.toFixed(4);$('#cgeo').textContent='Picked: '+c.latitude.toFixed(2)+', '+c.longitude.toFixed(2);
const h=c.timezone?offOf(c.timezone):null;if(h!==null&&tzs.includes(h))$('#tz').value=tzStr(h)};
s.onchange=pick;pick()}catch(e){$('#cgeo').textContent='Search needs internet on this phone.'}};
$('#sf').onsubmit=async e=>{e.preventDefault();
const o={name:$('#nm').value,city:$('#city').value,tz:$('#tz').value,lat:$('#lat').value,lon:$('#lon').value};
if($('#ky').value.trim())o.key=$('#ky').value.trim();
if($('#sk').value.trim())o.skey=$('#sk').value.trim();
if(await send(()=>post(o),'Saved')){$('#ky').value='';$('#sk').value='';poll()}};
$('#wsetup').onclick=()=>{if(confirm('ARVIS will restart and open the ARVIS-Setup Wi-Fi so you can pick another network. Continue?'))rq('POST','/api/setup_mode').then(()=>toast('Restarting into setup mode...')).catch(()=>toast('Restarting into setup mode...'))};
$('#freset').onclick=async()=>{if(!confirm('Reset EVERYTHING?\n\nWi-Fi, username, password, API keys, tasks, wallpapers and all settings will be erased. This cannot be undone.'))return;
const b=$('#freset');b.disabled=true;b.textContent='Resetting...';
try{await rq('POST','/api/factory_reset');b.textContent='Reset done';alert('ARVIS is restarting. Connect to the ARVIS-Setup Wi-Fi to set up Wi-Fi, username and password again.')}
catch(e){b.disabled=false;b.textContent='Reset everything';toast('Reset failed. Check the connection.')}};
/* wallpapers */
const BAY=[[0,32,8,40,2,34,10,42],[48,16,56,24,50,18,58,26],[12,44,4,36,14,46,6,38],[60,28,52,20,62,30,54,22],[3,35,11,43,1,33,9,41],[51,19,59,27,49,17,57,25],[15,47,7,39,13,45,5,37],[63,31,55,23,61,29,53,21]];
const E={slot:-1,bmp:null,fit:'cover',zoom:100,ox:0,oy:0,br:0,ct:0,style:'dither',inv:false,thr:50},srcs=[null,null,null],loaded=[false,false,false];
$('#wps').innerHTML=[0,1,2].map(i=>'<div class="wpslot" data-i="'+i+'"><canvas width="128" height="64"></canvas><span>Empty</span><label class="wpb">Photo<input type="file" accept="image/*" hidden></label><button class="wpb" type="button">Remove</button></div>').join('');
function wpSync(){$$('.wpslot').forEach((el,i)=>{if(S.wp.slots[i]&&!loaded[i]){loaded[i]=true;rq('GET','/api/wallpaper?slot='+i).then(r=>r.arrayBuffer()).then(b=>{b=new Uint8Array(b);if(b.length===1024)bitsTo(el.querySelector('canvas'),b,ON,OFF)}).catch(()=>{loaded[i]=false})}
if(!S.wp.slots[i]){loaded[i]=false;const g=el.querySelector('canvas').getContext('2d');g.fillStyle='rgb(10,20,32)';g.fillRect(0,0,128,64)}})}
function bits(){const c=document.createElement('canvas');c.width=128;c.height=64;const g=c.getContext('2d',{willReadFrequently:true});g.fillStyle='#000';g.fillRect(0,0,128,64);
if(E.bmp){const bw=E.bmp.width,bh=E.bmp.height;let w,h;if(E.fit==='stretch'){w=128;h=64}else{const s=E.fit==='cover'?Math.max(128/bw,64/bh):Math.min(128/bw,64/bh);w=bw*s;h=bh*s}
w*=E.zoom/100;h*=E.zoom/100;g.imageSmoothingQuality='high';g.drawImage(E.bmp,64+E.ox*1.28-w/2,32+E.oy*.64-h/2,w,h)}
const px=g.getImageData(0,0,128,64).data,out=new Uint8Array(1024),con=1+E.ct/100,bri=E.br/255;
for(let y=0;y<64;y++)for(let x=0;x<128;x++){const o=(y*128+x)*4;let v=(.2126*px[o]+.7152*px[o+1]+.0722*px[o+2])/255;v=Math.min(1,Math.max(0,(v-.5)*con+.5+bri));if(E.inv)v=1-v;
const on=E.style==='solid'?v*100>=E.thr:v>(BAY[y&7][x&7]+.5)/64;if(on)out[(y>>3)*128+x]|=1<<(y&7)}return out}
function edraw(){if(E.slot<0)return;const b=bits();bitsTo($('#wpe'),b,ON,OFF);bitsTo($$('.wpslot')[E.slot].querySelector('canvas'),b,ON,OFF);return b}
function sliders(){$('#wpz').value=E.zoom;$('#wpx2').value=E.ox;$('#wpy').value=E.oy;$('#wpb').value=E.br;$('#wpc').value=E.ct;$('#wpth').value=E.thr;$('#wpthw').hidden=E.style!=='solid';$('#wpinv').checked=E.inv;
$$('#wpst button').forEach(x=>x.classList.toggle('on',x.dataset.s===E.style));$$('#wpfit button').forEach(x=>x.classList.toggle('on',x.dataset.f===E.fit));fillAll()}
function openEd(i){E.slot=i;E.bmp=srcs[i];Object.assign(E,{fit:'cover',zoom:100,ox:0,oy:0,br:0,ct:0,style:'dither',inv:false});$('#wpt').textContent='Slot '+(i+1);sliders();edraw();$('#wpedit').hidden=false;$('#wpedit').scrollIntoView({behavior:'smooth',block:'nearest'})}
$$('.wpslot').forEach(el=>{const i=+el.dataset.i;el.querySelector('input').onchange=async e=>{const f=e.target.files[0];if(!f)return;try{srcs[i]=await createImageBitmap(f);openEd(i)}catch(x){toast('Could not read that photo')}e.target.value=''};
el.querySelector('button').onclick=()=>send(()=>rq('POST','/api/wallpaper?slot='+i+'&del=1'),'Removed').then(()=>{loaded[i]=false;poll()});
el.querySelector('canvas').onclick=()=>{if(srcs[i])openEd(i)}});
$('#wpx').onclick=()=>{E.slot=-1;$('#wpedit').hidden=true;loaded[0]=loaded[1]=loaded[2]=false;poll()};
[['#wpz','zoom'],['#wpx2','ox'],['#wpy','oy'],['#wpb','br'],['#wpc','ct'],['#wpth','thr']].forEach(([s,k])=>$(s).oninput=()=>{E[k]=+$(s).value;edraw()});
$('#wpinv').onchange=()=>{E.inv=$('#wpinv').checked;edraw()};
$$('#wpfit button').forEach(b=>b.onclick=()=>{E.fit=b.dataset.f;sliders();edraw()});$$('#wpst button').forEach(b=>b.onclick=()=>{E.style=b.dataset.s;sliders();edraw()});
$('#wpsave').onclick=async()=>{if(E.slot<0)return;const b=bits();let s='';for(let i=0;i<b.length;i++)s+=String.fromCharCode(b[i]);
const ok=await send(()=>rq('POST','/api/wallpaper?slot='+E.slot,btoa(s)).then(()=>0),'Saved to slot '+(E.slot+1));if(ok){loaded[E.slot]=false;poll()}};
$('#wp-on').onchange=()=>send(()=>rq('POST','/api/action?id='+($('#wp-on').checked?'wallpaper_on':'wallpaper_off')),null).then(poll);
$('#wp-iv').onchange=()=>send(()=>rq('POST','/api/action?id=wp_iv&v='+$('#wp-iv').value),null);
/* FM radio (internet streams) */
const R={list:[],busy:false};
async function rdPoll(){if(R.busy||document.hidden||tab!=='home')return;R.busy=true;
try{Object.assign(R,await rq('GET','/api/radio'));rdRender()}catch(e){}R.busy=false}
function rdRender(){
const n=R.list.length+(R.custom?1:0),l=$('#rdl');
if(l.options.length!==n){l.replaceChildren(...R.list.map((s,i)=>new Option((s.f?s.f+'  ':'')+s.n,i)));if(R.custom)l.append(new Option('Own stream address',R.list.length))}
if(document.activeElement!==l)l.value=String(R.station);
$('#rdn').textContent=R.name;$('#rds').textContent=R.error||(R.on?R.state:'Press Play');$('#rds').style.color=R.error?'var(--er)':'';
$('#rdb').textContent=R.state;$('#rdp').textContent=R.on?'Stop':'Play';$('#rdp').classList.toggle('on',R.on);
const u=$('#rdu');if(document.activeElement!==u&&!u.value)u.value=R.custom||'';
const v=$('#rdv');if(document.activeElement!==v){v.value=R.vol;$('#rdvv').textContent=R.vol;fill(v)}}
const rdCmd=(id,v,body)=>send(()=>rq('POST','/api/radio?id='+id+(v===undefined?'':'&v='+v),body),null).then(ok=>{if(ok)setTimeout(rdPoll,300)});
$('#rdp').onclick=()=>rdCmd(R.on?'off':'on');
$('#rdprev').onclick=()=>rdCmd('next',-1);
$('#rdnext').onclick=()=>rdCmd('next',1);
$('#rdl').onchange=()=>{rdCmd('play',$('#rdl').value);$('#rdl').blur()};
const rdOwn=()=>{const u=$('#rdu').value.trim();if(!/^https?:\/\/\S+$/.test(u)){toast('Enter an http:// or https:// address');return}rdCmd('url',undefined,u)};
$('#rdgo').onclick=rdOwn;$('#rdu').onkeydown=e=>{if(e.key=='Enter'){e.preventDefault();rdOwn()}};
$('#rdv').oninput=()=>{$('#rdvv').textContent=$('#rdv').value};
$('#rdv').onchange=()=>{rdCmd('vol',$('#rdv').value);$('#rdv').blur()};
rdPoll();setInterval(rdPoll,2000);
fillAll();poll();setInterval(poll,2500);frame();
})();
</script></body></html>)HTML";
