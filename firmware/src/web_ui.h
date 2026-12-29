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
*{box-sizing:border-box}body{margin:0 auto;max-width:480px;padding:10px 10px calc(20px + env(safe-area-inset-bottom));background:var(--bg);color:var(--txt);font:14px/1.4 'Chakra Petch',system-ui,sans-serif}
header{display:flex;align-items:center;gap:6px}h1{flex:1;margin:0;font:800 16px Orbitron,sans-serif;letter-spacing:.12em;color:var(--acc)}
button{font:600 13px 'Chakra Petch',sans-serif;background:#0d1209;color:var(--acc);border:1px solid var(--line);border-radius:6px;padding:9px 12px;cursor:pointer;touch-action:manipulation}
button:active,button.on{background:var(--acc);color:#000}
.ic{display:flex;align-items:center;gap:4px;padding:6px 8px;height:34px}
svg{fill:none;stroke:currentColor;stroke-width:2;stroke-linecap:round;stroke-linejoin:round;height:18px}
.card,details{background:var(--panel);border:1px solid var(--line);border-left:2px solid var(--acc);border-radius:6px;padding:12px;margin-top:8px}
summary{cursor:pointer;font:600 11px Orbitron,sans-serif;letter-spacing:.18em;color:var(--dim)}details[open] summary{margin-bottom:10px}
.row{display:flex;gap:6px;align-items:center;flex-wrap:wrap;margin-top:8px}.row>.g{flex:1;min-width:0}
.big{font:800 40px Orbitron,sans-serif;color:var(--acc);line-height:1}.sub,.mono{font:12px 'Share Tech Mono',monospace;color:var(--dim)}
input{background:#0b0e08;color:var(--txt);border:1px solid var(--line);border-radius:6px;padding:7px;font:13px 'Share Tech Mono',monospace;accent-color:var(--acc)}
input[type=range]{width:100%;padding:0}
.win{height:56px;border:1px solid var(--line);border-top:3px solid var(--dim);margin-top:10px;background:#1b2410;position:relative}
.win i{position:absolute;top:0;bottom:0;width:50%;background:repeating-linear-gradient(90deg,#3d5212 0 6px,#6a8f1c 6px 12px);transition:width .4s}
.win i+i{right:0}
.days{display:flex;gap:2px}.days button{padding:4px 6px;font-size:11px}
.msg{color:var(--warn);font:12px 'Share Tech Mono',monospace;text-align:center;min-height:16px;margin-top:4px}
#batfill{fill:currentColor;stroke:none;transition:width .4s}
.chg #batfill{animation:fill 1.4s steps(4) infinite}@keyframes fill{0%{width:0}100%{width:20px}}
#plug{display:none}.chg #plug{display:block;color:var(--acc)}
dialog{background:var(--panel);color:var(--txt);border:1px solid var(--acc);border-radius:10px;width:min(320px,92vw);padding:14px}
dialog::backdrop{background:#000a}
dl{display:grid;grid-template-columns:auto 1fr;gap:5px 14px;margin:0 0 10px;font:13px 'Share Tech Mono',monospace}dt{color:var(--dim)}dd{margin:0;text-align:right}
</style></head><body>
<header><h1>VERHOBOT</h1>
<button class="ic" id="bat" aria-label="Battery" onclick="info('bat')"><svg id="plug" viewBox="0 0 24 24"><path d="M9 2v6M15 2v6M6 8h12v3a6 6 0 0 1-12 0zM12 17v5"/></svg><svg viewBox="0 0 30 16"><rect x="1" y="2" width="24" height="12" rx="2"/><path d="M28 6v4"/><rect id="batfill" x="3" y="4" width="0" height="8"/></svg></button>
<button class="ic" aria-label="WiFi" onclick="info('net')"><svg viewBox="0 0 24 24"><path id="w3" d="M2 9a15 15 0 0 1 20 0"/><path id="w2" d="M5.5 13a10 10 0 0 1 13 0"/><path id="w1" d="M9 16.5a5 5 0 0 1 6 0"/><path d="M12 20h0"/></svg></button>
<button class="ic" id="stay" aria-label="Stay awake" onclick="act('stay?on='+(S.stay?0:1))"><svg viewBox="0 0 24 24"><path d="M21 13A9 9 0 1 1 11 3a7 7 0 0 0 10 10z"/></svg><span id="sleep" class="mono" style="color:inherit"></span></button>
<button class="ic" aria-label="Robot info" onclick="info('sys')"><svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="10"/><path d="M12 11v6M12 7h0"/></svg></button></header>

<div class="card"><div class="row" style="margin:0"><div class="big" id="pct">--</div><div class="g"></div><div class="sub" id="state"></div></div>
<div class="win"><i id="cl"></i><i id="cr"></i></div>
<div class="row"><button class="g" onclick="act('close')">&#9664; CLOSE</button><button class="g" style="color:var(--bad)" onclick="act('stop')">STOP</button><button class="g" onclick="act('open')">OPEN &#9654;</button></div>
<div class="row"><input type="range" id="go" min="0" max="100" aria-label="Position" onchange="act('move?pct='+this.value)"></div></div>
<div class="msg" id="msg"></div>

<details><summary>SCHEDULE <span id="next"></span></summary><div id="sched"></div><div class="row"><button onclick="addSched()">+ ADD</button><span class="sub">0 = closed, 100 = open</span></div></details>
<details><summary>CALIBRATE</summary>
<div class="row"><button class="g" onpointerdown="act('jog?dir=close&ms=250')">JOG &#9664;</button><button class="g" onpointerdown="act('jog?dir=open&ms=250')">JOG &#9654;</button></div>
<div class="row"><button class="g" onclick="act('setlimit?which=closed')">SET CLOSED</button><button class="g" onclick="act('setlimit?which=open')">SET OPEN</button></div>
<div class="row"><button class="g" onclick="act('calibrate')">AUTO CALIBRATE</button></div><div class="sub">Auto needs an encoder and soft end stops.</div></details>
<details><summary>SETTINGS</summary>
<div class="row"><label><input type="checkbox" id="inv"> Reverse motor</label></div>
<div class="row"><span>Speed</span><input type="range" id="spd" class="g" min="30" max="100"></div>
<div class="row"><span>Awake after button (s)</span><input type="number" id="win" min="20" max="255" style="width:70px"><button onclick="saveSet()">SAVE</button></div>
<div class="row"><input id="ssid" class="g" placeholder="network name"><button onclick="scan()">SCAN</button></div><div id="nets" class="sub"></div>
<div class="row"><input type="password" id="pass" class="g" placeholder="password"><button onclick="saveWifi()">SAVE &amp; REBOOT</button></div>
<div class="row"><button onclick="if(confirm('Reboot now?'))act('reboot')">REBOOT</button></div></details>

<dialog id="dlg" onclick="if(event.target===this)this.close()"><dl id="dl"></dl><button onclick="$('#dlg').close()">CLOSE</button></dialog>

<script>
const $=q=>document.querySelector(q),DAY='SMTWTFS';let S={},built=false,view='',timer;
const esc=t=>String(t).replace(/[&<>"]/g,c=>'&#'+c.charCodeAt(0)+';');
async function api(p){try{return await(await fetch('/api/'+p,{cache:'no-store'})).json()}catch(e){return null}}
function say(t){$('#msg').textContent=t||''}
async function act(p){const r=await api(p);say(r?r.err:'no connection');poll()}
function info(v){view=v;details();$('#dlg').showModal()}
function details(){if(!S.wifi)return;const r={
 bat:[['Voltage',S.vbat.toFixed(2)+' V'],['Level',S.batpct+' %'],['Charger',S.charging?'charging':'not charging'],['Low below',S.low+' V'],['Cutoff',S.cutoff+' V']],
 net:[['Network',S.wifi.ssid],['Mode',S.wifi.mode==='ap'?'setup hotspot':'home Wi-Fi'],['IP',S.ip],['Signal',S.wifi.mode==='ap'?'-':S.rssi+' dBm'],['Time',S.time||'not synced']],
 sys:[['Firmware',S.fw],['Position',S.pos+' / '+S.total+(S.mode==='encoder'?' counts':' ms')],['Mode',S.mode+(S.cal?', calibrated':', not calibrated')],['Encoder',S.encseen?'count '+S.enc:'no pulses seen'],['Woke by',S.wake],['Boots',S.boots],['Uptime',S.up+' s']]}[view];
 $('#dl').innerHTML=r.map(x=>'<dt>'+x[0]+'</dt><dd>'+esc(x[1])+'</dd>').join('')}
function row(i){const e=S.sched[i],d=document.createElement('div'),t=String(e.h).padStart(2,'0')+':'+String(e.m).padStart(2,'0');d.className='row';d.id='r'+i;
 d.innerHTML=`<input type="checkbox" id="en${i}" ${e.en?'checked':''} aria-label="Enabled"><input type="time" id="t${i}" value="${t}"><input type="number" id="p${i}" min="0" max="100" value="${e.p}" style="width:60px" aria-label="Position"><div class="days">${[...DAY].map((c,b)=>`<button class="${e.d>>b&1?'on':''}" data-b="${b}" onclick="this.classList.toggle('on')">${c}</button>`).join('')}</div><button onclick="saveSched(${i})">SAVE</button>`;
 $('#sched').appendChild(d)}
function addSched(){const i=S.sched?S.sched.findIndex((e,i)=>!$('#r'+i)):-1;if(i<0){say('no free slots');return}S.sched[i].en=1;row(i)}
async function saveSched(i){const t=$('#t'+i).value.split(':');let m=0;document.querySelectorAll('#r'+i+' .on').forEach(b=>m|=1<<b.dataset.b);
 const r=await api(`schedule?i=${i}&en=${$('#en'+i).checked?1:0}&h=${+t[0]||0}&m=${+t[1]||0}&d=${m}&p=${$('#p'+i).value||0}`);say(r&&r.ok?'schedule saved':'save failed')}
async function saveSet(){const r=await api(`settings?inv=${$('#inv').checked?1:0}&spd=${$('#spd').value}&win=${$('#win').value}`);say(r&&r.ok?'settings saved':'save failed')}
async function scan(){$('#nets').textContent='scanning...';const r=await api('scan');if(!r){$('#nets').textContent='scan failed';return}
 $('#nets').innerHTML=r.nets.map(n=>`<a href="#" style="color:var(--acc)" data-s="${esc(n.s)}" onclick="$('#ssid').value=this.dataset.s;return false">${esc(n.s)}</a>`).join(' &middot; ')||'no networks found'}
async function saveWifi(){const s=$('#ssid').value;if(!s){say('enter a network name');return}
 await api('wifi?ssid='+encodeURIComponent(s)+'&pass='+encodeURIComponent($('#pass').value));say('saved, rebooting')}
function render(){
 $('#pct').textContent=S.pct+'%';$('#state').textContent=S.state.toUpperCase();
 $('#cl').style.width=$('#cr').style.width=(50-S.pct*.42)+'%';
 if(document.activeElement!==$('#go'))$('#go').value=S.pct;
 const b=$('#bat');b.classList.toggle('chg',!!S.charging);b.style.color=S.vbat<S.cutoff?'var(--bad)':S.vbat<S.low?'var(--warn)':'var(--acc)';
 if(!S.charging)$('#batfill').setAttribute('width',Math.max(2,S.batpct/5));else $('#batfill').setAttribute('width',20);
 const n=S.wifi.mode==='ap'?3:S.rssi>-60?3:S.rssi>-72?2:1;[1,2,3].forEach(i=>$('#w'+i).style.opacity=i<=n?1:.25);
 $('#stay').classList.toggle('on',!!S.stay);$('#sleep').textContent=S.stay?'ON':S.sleepin+'s';
 $('#next').textContent=S.next?'· '+S.next:'';if(S.err)say(S.err);if($('#dlg').open)details();
 if(!built){built=true;S.sched.forEach((e,i)=>{if(e.en)row(i)});$('#inv').checked=!!S.set.inv;$('#spd').value=S.set.spd;$('#win').value=S.set.win;$('#ssid').value=S.wifi.ssid==='-'?'':S.wifi.ssid}}
async function poll(){clearTimeout(timer);const s=await api('status');if(s){S=s;render()}else say('no connection (asleep?)');timer=setTimeout(poll,s&&s.state!=='idle'?400:1500)}
poll();
</script></body></html>)HTML";
