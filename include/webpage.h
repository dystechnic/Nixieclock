#pragma once
const char PAGE[] PROGMEM = R"HTML(<!doctype html><html lang="nl"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Nixieklok</title><style>
:root{--bg:#241a15;--panel:#32251d;--line:#5a4536;--ink:#eadcc3;--glow:#ff8a2a;--blue:#4aa3ff}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.5 system-ui,sans-serif;padding:16px;max-width:560px;margin:auto}
#tubes{display:flex;justify-content:center;gap:8px;margin:8px 0 16px}
.t{width:64px;height:112px;border:2px solid var(--line);border-radius:32px 32px 6px 6px;display:grid;place-items:center;
font:200 64px/1 "Helvetica Neue",Arial,sans-serif;color:var(--glow);text-shadow:0 0 6px var(--glow),0 0 22px #ff5a00;background:#120c09;box-shadow:inset 0 -18px 24px -14px var(--blue)}
.t:nth-child(2){margin-right:18px}
fieldset{border:1px solid var(--line);background:var(--panel);border-radius:4px;margin:0 0 14px;padding:8px 14px 14px}
legend{font:600 18px Georgia,serif}label{display:flex;justify-content:space-between;gap:12px;align-items:center;margin-top:8px}
input,select,button{font:inherit;color:var(--ink);background:var(--bg);border:1px solid var(--line);border-radius:3px;padding:6px 8px;max-width:55%}
input[type=checkbox]{width:20px;height:20px;accent-color:var(--glow)}input[type=range]{accent-color:var(--glow)}
button{cursor:pointer;max-width:none}button.p{background:var(--glow);color:#1b120c;font-weight:600;width:100%;padding:12px}
.row{display:flex;gap:8px;flex-wrap:wrap}:focus-visible{outline:2px solid var(--blue)}#msg{min-height:1.5em;text-align:center}
</style></head><body><div id="tubes"><div class="t"></div><div class="t"></div><div class="t"></div><div class="t"></div></div>
<p id="msg" role="status"></p>
<div class="row"><button data-c="night">Buizen uit</button><button data-c="day">Buizen aan</button><button data-c="acp">Slotmachine</button></div>
<form id="f"></form>
<fieldset><legend>Tijd handmatig zetten</legend><label><input type="datetime-local" id="dt"><button data-c="time">Zet tijd</button></label></fieldset>
<script>
const G=[["Weergave",[["h24","24-uurs klok","c"],["lzb","Voorloopnul doven","s",["Nooit","Uurtiental","Heel uur bij 00"]],["bright","Helderheid buizen","r",10,100],["colon","Dubbele punt","s",["Uit","Aan","Knipperen"]],["dateEvery","Datum tonen om de … s (0 = uit)","n"]]],
["Nachtstand",[["sched","Volgens schema","c"],["nstart","Buizen uit om","t"],["nend","Buizen aan om","t"],["nleds","Ook LED's uit","c"]]],
["Blauwe verlichting",[["ledOn","LED's aan","c"],["ledAll","Helderheid totaal","r",0,255],["led0","Buis 1","r",0,255],["led1","Buis 2","r",0,255],["led2","Buis 3","r",0,255],["led3","Buis 4","r",0,255],["ledfx","Effect","s",["Vast","Ademen","Golf"]]]],
["Kathodebescherming",[["acpEvery","Slotmachine om de … min (0 = uit)","n"],["acpSec","Duur in seconden","n"],["deep","Diepe reiniging om … uur (-1 = uit)","n"],["map","Cijfercorrectie (10 cijfers)","x"]]],
["Netwerk en tijd",[["ssid","Wifi-naam","x"],["wpass","Wifi-wachtwoord","w"],["host","Apparaatnaam","x"],["tz","Tijdzone (POSIX)","x"],["ntp","NTP-server","x"],["admin","Beheerwachtwoord","w"]]],
["Home Assistant (MQTT)",[["mqtt","Broker-adres","x"],["mport","Poort","n"],["muser","Gebruiker","x"],["mpass","Wachtwoord","w"]]]];
const f=document.getElementById('f'),msg=document.getElementById('msg');
f.innerHTML=G.map(([n,l])=>`<fieldset><legend>${n}</legend>`+l.map(([k,t,y,a,b])=>{
 let e=y=='s'?`<select name="${k}">${a.map((o,i)=>`<option value="${i}">${o}</option>`).join('')}</select>`:
 `<input name="${k}" type="${{c:'checkbox',r:'range',t:'time',n:'number',w:'password',x:'text'}[y]}" ${y=='r'?`min="${a}" max="${b}"`:''} ${y=='w'?'placeholder="ongewijzigd"':''}>`;
 return `<label><span>${t}</span>${e}</label>`}).join('')+'</fieldset>').join('')+'<button class="p">Instellingen opslaan</button>';
const api=(u,b)=>fetch(u,b&&{method:'POST',headers:{'X-Nixie':'1','Content-Type':'application/json'},body:JSON.stringify(b)}).then(r=>{if(!r.ok)throw Error(r.status);return r.json()});
let filled=false;
async function poll(){try{const s=await api('/api/state');
 document.querySelectorAll('.t').forEach((t,i)=>t.textContent=s.night?'':s.shown[i].trim());
 msg.textContent=(s.night?'Nachtstand. ':'')+(s.synced?'':'Tijd nog niet gesynchroniseerd.');
 if(!filled){for(const e of f.elements)if(e.name&&e.type!='password'){const v=s.cfg[e.name];e.type=='checkbox'?e.checked=v:e.value=v}filled=true}
}catch(e){msg.textContent='Geen verbinding met de klok.'}}
f.onsubmit=async ev=>{ev.preventDefault();const o={};for(const e of f.elements){if(!e.name||(e.type=='password'&&!e.value))continue;
 o[e.name]=e.type=='checkbox'?e.checked:(e.type=='number'||e.type=='range'||e.tagName=='SELECT')?+e.value:e.value}
 try{const r=await api('/api/config',o);msg.textContent=r.reboot?'Opgeslagen. De klok herstart.':'Opgeslagen.'}catch(e){msg.textContent='Opslaan mislukt. Controleer de velden (wachtwoord min. 8 tekens).'}};
document.querySelectorAll('[data-c]').forEach(b=>b.onclick=()=>api('/api/cmd',{cmd:b.dataset.c,time:document.getElementById('dt').value}).then(poll));
poll();setInterval(poll,1000);
</script></body></html>)HTML";
