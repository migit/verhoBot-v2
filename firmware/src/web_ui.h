#pragma once
#include <pgmspace.h>

// VerhoBot V2 dashboard - single page, served from flash. Dark HUD theme, acid-lime accent.
static const char INDEX_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#090b08">
<title>VerhoBot V2</title>
<link rel="preconnect" href="https://fonts.googleapis.com"><link rel="preconnect" href="https://fonts.gstatic.com" crossorigin>
<link href="https://fonts.googleapis.com/css2?family=Chakra+Petch:wght@400;600&family=Orbitron:wght@600;800&family=Share+Tech+Mono&display=swap" rel="stylesheet">
<style>
:root{--bg:#090b08;--panel:#10140d;--line:#26301c;--acc:#c8ff2e;--txt:#d7e0cc;--dim:#7d8a6c;--warn:#ff9d3d;--bad:#ff5252}
*{box-sizing:border-box}html,body{margin:0;background:var(--bg);color:var(--txt);font:15px/1.4 'Chakra Petch',system-ui,sans-serif}
body{padding:14px;max-width:760px;margin:0 auto;padding-bottom:60px}
h1{font:800 20px Orbitron,sans-serif;letter-spacing:.12em;margin:4px 0 2px;color:var(--acc)}
h2{font:600 12px Orbitron,sans-serif;letter-spacing:.18em;color:var(--dim);margin:0 0 10px;text-transform:uppercase}
.sub{color:var(--dim);font:12px 'Share Tech Mono',monospace}
.card{background:var(--panel);border:1px solid var(--line);border-radius:6px;padding:14px;margin:12px 0;position:relative}
.card:before{content:"";position:absolute;left:-1px;top:-1px;width:14px;height:14px;border-left:2px solid var(--acc);border-top:2px solid var(--acc)}
.row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}.grow{flex:1}
.mono{font-family:'Share Tech Mono',monospace}
.big{font:800 46px Orbitron,sans-serif;color:var(--acc);line-height:1}
.bar{height:14px;background:#0b0e08;border:1px solid var(--line);border-radius:3px;overflow:hidden;margin:10px 0}
.bar i{display:block;height:100%;width:0;background:linear-gradient(90deg,#6aa300,var(--acc));transition:width .3s}
button{font:600 14px 'Chakra Petch',sans-serif;background:#0d1209;color:var(--acc);border:1px solid var(--acc);border-radius:4px;padding:10px 14px;cursor:pointer;touch-action:manipulation}
button:active{background:var(--acc);color:#000}button.sec{color:var(--txt);border-color:var(--line)}button.bad{color:var(--bad);border-color:var(--bad)}
button.on{background:var(--acc);color:#000}
input[type=text],input[type=password],input[type=number],input[type=time]{background:#0b0e08;color:var(--txt);border:1px solid var(--line);border-radius:4px;padding:8px;font:14px 'Share Tech Mono',monospace;min-width:0}
input[type=range]{width:100%;accent-color:var(--acc)}
.kv{display:grid;grid-template-columns:repeat(2,1fr);gap:6px 12px}.kv div{display:flex;justify-content:space-between;border-bottom:1px dashed var(--line);padding:3px 0}
.kv span:first-child{color:var(--dim)}.pill{padding:2px 8px;border:1px solid var(--line);border-radius:10px;font:12px 'Share Tech Mono',monospace}
.pill.ok{color:var(--acc);border-color:var(--acc)}.pill.warn{color:var(--warn);border-color:var(--warn)}.pill.bad{color:var(--bad);border-color:var(--bad)}
.sched{display:grid;grid-template-columns:auto auto 1fr auto auto;gap:8px;align-items:center;padding:8px 0;border-bottom:1px dashed var(--line)}
.days{display:flex;gap:3px}.days button{padding:5px 7px;font-size:12px}
.msg{min-height:18px;color:var(--warn);font:13px 'Share Tech Mono',monospace;margin-top:6px}
a{color:var(--acc)}
</style></head><body>
<h1>VERHOBOT <span style="color:var(--txt)">V2</span></h1>
<div class="sub" id="sub">connecting...</div>

<div class="card"><h2>Position</h2>
 <div class="row"><div class="big" id="pct">--</div><div class="grow"></div>
  <div style="text-align:right"><div class="mono" id="state">idle</div><div class="sub" id="units"></div></div></div>
 <div class="bar"><i id="fill"></i></div>
 <div class="row"><button onclick="act('close')">&#9664; CLOSE</button><button onclick="act('stop')" class="bad">STOP</button><button onclick="act('open')">OPEN &#9654;</button></div>
 <div style="margin-top:12px"><input type="range" id="go" min="0" max="100" value="50" oninput="$('#gov').textContent=this.value+'%'">
 <div class="row"><span class="mono" id="gov">50%</span><div class="grow"></div><button class="sec" onclick="act('move?pct='+$('#go').value)">GO TO</button></div></div>
 <div class="msg" id="msg"></div></div>

<div class="card"><h2>Status</h2><div class="kv">
 <div><span>Battery</span><span id="bat">-</span></div><div><span>Charger</span><span id="chg">-</span></div>
 <div><span>WiFi</span><span id="wifi">-</span></div><div><span>Time</span><span id="time">-</span></div>
 <div><span>Mode</span><span id="mode">-</span></div><div><span>Encoder</span><span id="enc">-</span></div>
 <div><span>Next event</span><span id="next">-</span></div><div><span>Sleep in</span><span id="sleep">-</span></div></div>
 <div class="row" style="margin-top:10px"><button class="sec" id="stay" onclick="stay()">STAY AWAKE</button><span class="sub" id="fw"></span></div></div>

<div class="card"><h2>Calibration</h2>
 <div class="sub" style="margin-bottom:8px">Auto-calibrate drives CLOSED until the encoder stops, then OPEN until it stops, and stores the travel. Use it only if the curtain has soft end stops, or jog and set the limits by hand.</div>
 <div class="row"><button onclick="act('calibrate')">AUTO CALIBRATE</button></div>
 <div class="row" style="margin-top:8px"><button class="sec" onmousedown="jog('close')" ontouchstart="jog('close')">JOG &#9664;</button><button class="sec" onmousedown="jog('open')" ontouchstart="jog('open')">JOG &#9654;</button>
  <div class="grow"></div><button class="sec" onclick="act('setlimit?which=closed')">SET CLOSED HERE</button><button class="sec" onclick="act('setlimit?which=open')">SET OPEN HERE</button></div></div>

<div class="card"><h2>Schedule</h2><div id="sched"></div>
 <div class="sub" style="margin-top:6px">Times are local time. Days: Sun Mon Tue Wed Thu Fri Sat. Position 0 = closed, 100 = open.</div></div>

<div class="card"><h2>Settings</h2>
 <div class="row"><label><input type="checkbox" id="inv"> Reverse motor direction</label></div>
 <div class="row" style="margin-top:8px"><span>Speed</span><input type="range" id="spd" min="30" max="100" value="80" class="grow" oninput="$('#spdv').textContent=this.value+'%'"><span class="mono" id="spdv">80%</span></div>
 <div class="row" style="margin-top:8px"><span>Awake after button</span><input type="number" id="win" min="20" max="600" value="60" style="width:80px"><span class="sub">seconds</span></div>
 <div class="row" style="margin-top:10px"><button onclick="saveSet()">SAVE SETTINGS</button></div></div>

<div class="card"><h2>WiFi</h2>
 <div class="row"><input type="text" id="ssid" placeholder="network name" class="grow"><button class="sec" onclick="scan()">SCAN</button></div>
 <div id="nets" class="sub" style="margin:6px 0"></div>
 <div class="row"><input type="password" id="pass" placeholder="password" class="grow"><button onclick="saveWifi()">SAVE &amp; REBOOT</button></div></div>

<div class="card"><h2>System</h2><div class="row"><button class="sec" onclick="if(confirm('Reboot now?'))act('reboot')">REBOOT</button>
 <span class="sub" id="diag"></span></div></div>

<script>
const $=s=>document.querySelector(s);let schedBuilt=false,stayOn=false,jt=null;
async function api(p){try{const r=await fetch('/api/'+p,{cache:'no-store'});return await r.json();}catch(e){return null;}}
function say(t){$('#msg').textContent=t||'';}
async function act(p){const r=await api(p);if(r&&r.err)say(r.err);else say('');poll(true);}
function jog(d){act('jog?dir='+d+'&ms=250');}
async function stay(){await api('stay?on='+(stayOn?0:1));poll(true);}
const DAY=['S','M','T','W','T','F','S'];
function buildSched(list){const el=$('#sched');el.innerHTML='';
 list.forEach((e,i)=>{const d=document.createElement('div');d.className='sched';
  const hh=String(e.h).padStart(2,'0'),mm=String(e.m).padStart(2,'0');
  let days='';for(let b=0;b<7;b++)days+=`<button class="sec ${(e.d>>b)&1?'on':''}" data-b="${b}" onclick="this.classList.toggle('on')">${DAY[b]}</button>`;
  d.innerHTML=`<input type="checkbox" id="en${i}" ${e.en?'checked':''}><input type="time" id="t${i}" value="${hh}:${mm}"><div class="days" id="d${i}">${days}</div><input type="number" id="p${i}" min="0" max="100" value="${e.p}" style="width:64px"><button class="sec" onclick="saveSched(${i})">SAVE</button>`;
  el.appendChild(d);});schedBuilt=true;}
async function saveSched(i){const t=$('#t'+i).value.split(':');let m=0;document.querySelectorAll('#d'+i+' button').forEach(b=>{if(b.classList.contains('on'))m|=1<<(+b.dataset.b);});
 const r=await api(`schedule?i=${i}&en=${$('#en'+i).checked?1:0}&h=${+t[0]||0}&m=${+t[1]||0}&d=${m}&p=${$('#p'+i).value||0}`);say(r&&r.ok?'schedule saved':'save failed');}
async function saveSet(){const r=await api(`settings?inv=${$('#inv').checked?1:0}&spd=${$('#spd').value}&win=${$('#win').value}`);say(r&&r.ok?'settings saved':'save failed');}
async function scan(){$('#nets').textContent='scanning...';const r=await api('scan');if(!r){$('#nets').textContent='scan failed';return;}
 $('#nets').innerHTML=r.nets.map(n=>`<a href="#" onclick="$('#ssid').value=this.dataset.s;return false" data-s="${n.s.replace(/"/g,'&quot;')}">${n.s.replace(/</g,'&lt;')}</a> (${n.r} dBm)`).join(' &middot; ')||'no networks found';}
async function saveWifi(){const s=$('#ssid').value;if(!s){say('enter a network name');return;}
 await api('wifi?ssid='+encodeURIComponent(s)+'&pass='+encodeURIComponent($('#pass').value));say('saved - rebooting, reconnect in ~15 s');}
function render(s){
 $('#pct').textContent=s.pct+'%';$('#fill').style.width=s.pct+'%';$('#state').textContent=s.state.toUpperCase();
 $('#units').textContent=s.pos+' / '+s.total+(s.mode==='encoder'?' counts':' ms');
 $('#sub').textContent=(s.wifi.mode==='ap'?'SETUP AP - ':'')+s.wifi.ssid+'  '+s.ip+'  wake: '+s.wake;
 const b=$('#bat');b.innerHTML=s.vbat.toFixed(2)+' V ('+s.batpct+'%) <span class="pill '+(s.vbat<s.cutoff?'bad':s.vbat<s.low?'warn':'ok')+'">'+(s.vbat<s.cutoff?'LOW':s.vbat<s.low?'WEAK':'OK')+'</span>';
 $('#chg').textContent=s.charging?'charging':'not charging';$('#wifi').textContent=s.wifi.mode==='sta'?s.rssi+' dBm':'access point';
 $('#time').textContent=s.time||'not synced';$('#mode').textContent=s.mode+(s.cal?' (calibrated)':' (not calibrated)');
 $('#enc').textContent=s.encseen?('active, count '+s.enc):'no pulses seen';$('#next').textContent=s.next||'-';$('#sleep').textContent=s.stay?'stay awake':(s.sleepin+' s');
 stayOn=!!s.stay;$('#stay').classList.toggle('on',stayOn);$('#fw').textContent='fw '+s.fw;$('#diag').textContent='boots '+s.boots+' - up '+s.up+' s';
 if(s.err)say(s.err);
 if(!schedBuilt){buildSched(s.sched);$('#inv').checked=!!s.set.inv;$('#spd').value=s.set.spd;$('#spdv').textContent=s.set.spd+'%';$('#win').value=s.set.win;$('#ssid').value=s.wifi.ssid==='-'?'':s.wifi.ssid;}
}
let timer=null;async function poll(now){clearTimeout(timer);const s=await api('status');if(s)render(s);else $('#sub').textContent='no connection...';timer=setTimeout(poll,(s&&s.state!=='idle')?400:1500);}
poll();
</script></body></html>)HTML";
