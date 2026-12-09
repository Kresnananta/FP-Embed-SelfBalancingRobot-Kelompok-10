#pragma once
#include <pgmspace.h>

// Antarmuka Web Remote Control Landscape (Tombol Maju/Mundur + Kiri/Kanan + Speed Control + Panel Tuning 2-Kolom)
// Disajikan langsung dari Flash ESP32 (PROGMEM) di http://192.168.4.1
static const char WEB_UI_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no,viewport-fit=cover">
<title>SBR Landscape Remote</title>
<style>
  *{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
  html,body{margin:0;padding:0;height:100%;background:#0b1220;color:#e2e8f0;font-family:system-ui,-apple-system,sans-serif;user-select:none;-webkit-user-select:none;overflow-x:hidden}
  .app{display:flex;flex-direction:column;min-height:100svh;height:100svh;padding:6px 10px;gap:6px}
  /* Header Status Bar */
  .topbar{display:flex;align-items:center;justify-content:space-between;gap:6px;flex-wrap:wrap;background:#131f35;border:1px solid #26354f;border-radius:10px;padding:5px 8px;flex-shrink:0}
  .pills{display:flex;align-items:center;gap:5px;flex-wrap:wrap;font-size:.76rem}
  .pill{background:#0b1220;padding:3px 8px;border-radius:99px;border:1px solid #334155;white-space:nowrap}
  .ok{color:#4ade80}.err{color:#f87171}.accent{color:#38bdf8}
  .nav-btns{display:flex;gap:6px;align-items:center}
  .nav-btn{padding:5px 11px;border:1px solid #38bdf8;border-radius:8px;background:#0c4a6e;color:#e0f2fe;font-weight:700;font-size:.78rem;cursor:pointer;white-space:nowrap}
  .nav-btn.active{background:#0284c7;color:#fff}
  .nav-btn.sub{border-color:#475569;background:#1e293b;color:#cbd5e1}

  /* Main Landscape Drive Cockpit */
  .drive{flex:1;display:grid;grid-template-columns:1fr 1.05fr 1fr;gap:10px;align-items:stretch;min-height:0}
  .pad-col{display:flex;flex-direction:column;gap:8px;min-height:0}
  .pad-row{display:grid;grid-template-columns:1fr 1fr;gap:8px;flex:1;min-height:0}
  .ctrl-btn{flex:1;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:2px;background:#162238;border:2px solid #334155;border-radius:16px;color:#e2e8f0;font-weight:800;font-size:1.05rem;letter-spacing:.03em;cursor:pointer;touch-action:none;transition:transform .06s,background .08s,border-color .08s}
  .ctrl-btn .ico{font-size:1.65rem;line-height:1}
  .ctrl-btn.pressed{background:#0284c7;border-color:#7dd3fc;color:#fff;transform:scale(.97);box-shadow:0 0 18px rgba(56,189,248,.4)}

  /* Center Speed & Quick Control Deck */
  .center-card{display:flex;flex-direction:column;justify-content:space-between;gap:6px;background:#131f35;border:1px solid #26354f;border-radius:14px;padding:10px 12px;min-height:0}
  .spd-head{display:flex;justify-content:space-between;align-items:center;font-size:.82rem;color:#94a3b8}
  .spd-val{font-size:1.1rem;font-weight:800;color:#38bdf8}
  .spd-slider-row{display:grid;grid-template-columns:32px 1fr 32px;gap:6px;align-items:center}
  .presets{display:grid;grid-template-columns:1fr 1fr 1fr;gap:5px}
  .pre{padding:6px 4px;border:1px solid #334155;border-radius:8px;background:#0b1220;color:#cbd5e1;font-size:.74rem;font-weight:700;cursor:pointer}
  .pre.on{background:#0369a1;border-color:#38bdf8;color:#fff}
  .dir-badge{text-align:center;font-size:.8rem;font-weight:700;color:#94a3b8;background:#0b1220;border:1px solid #1e293b;border-radius:8px;padding:5px}
  .stop-btn{padding:10px;border:2px solid #ef4444;border-radius:10px;background:#7f1d1d;color:#fecaca;font-weight:800;font-size:.9rem;letter-spacing:.06em;cursor:pointer}
  .stop-btn:active{background:#dc2626;color:#fff}

  /* Landscape 2-Column Config Panel */
  .cfg{flex:1;display:none;flex-direction:column;gap:8px;background:#131f35;border:1px solid #26354f;border-radius:14px;padding:10px 12px;overflow-y:auto;min-height:0}
  .cfg.show{display:flex}
  .drive.hide{display:none}
  .cfg-grid{display:grid;grid-template-columns:1fr 1fr;gap:6px 14px}
  .row{display:grid;grid-template-columns:76px 1fr 28px 60px 28px;align-items:center;gap:4px;font-size:.78rem}
  input[type=range]{width:100%;accent-color:#38bdf8;margin:0}
  input[type=number]{width:100%;background:#0b1220;color:#fff;border:1px solid #475569;border-radius:6px;padding:4px 2px;font-size:.8rem;text-align:center;user-select:text;-webkit-user-select:text}
  input[type=number]:focus{outline:none;border-color:#38bdf8}
  .step{padding:4px 0;background:#26354f;color:#e2e8f0;border:none;border-radius:6px;font-weight:800;font-size:.88rem;cursor:pointer}
  .step:active{background:#0284c7}
  .cfg-foot{display:flex;align-items:center;gap:8px;flex-wrap:wrap;margin-top:auto;padding-top:4px;border-top:1px solid #26354f}
  .cfg-btns{display:flex;gap:6px;flex:1;min-width:240px}
  .cfg-btns button{flex:1;padding:8px;border:none;border-radius:8px;font-weight:700;cursor:pointer;font-size:.8rem}
  .b-apply{background:#0284c7;color:#fff}
  .b-save{background:#16a34a;color:#fff}
  .b-rst{background:#475569;color:#fff}
  .msg{font-size:.74rem;color:#94a3b8;flex:1;text-align:right;min-width:160px}

  /* Portrait fallback: tetap rapi jika HP belum diputar miring */
  @media (orientation:portrait) and (max-width:600px){
    .app{height:auto;min-height:100svh}
    .drive{grid-template-columns:1fr 1fr;grid-template-rows:auto 1fr}
    .center-card{grid-column:1 / -1;order:-1}
    .ctrl-btn{min-height:84px}
    .cfg-grid{grid-template-columns:1fr}
    .msg{text-align:center}
  }
</style>
</head>
<body>
<div class="app">
  <!-- Top Bar: Telemetry + Quick Switch Config & Fullscreen Landscape -->
  <div class="topbar">
    <div class="pills">
      <span class="pill">WS: <b id="ws" class="err">Offline</b></span>
      <span class="pill">Sudut: <b id="ang">0.0</b>&deg;</span>
      <span class="pill">Target: <b id="tgt">0.0</b>&deg;</span>
      <span class="pill">PWM: <b id="pwm">0/0</b></span>
      <span class="pill">Status: <b id="st">STOP</b></span>
    </div>
    <div class="nav-btns">
      <button id="btnMode" class="nav-btn" onclick="toggleConfig()">&#9881; Konfigurasi</button>
      <button class="nav-btn sub" onclick="goLandscape()">&#9974; Full</button>
    </div>
  </div>

  <!-- VIEW 1: LANDSCAPE DRIVE COCKPIT -->
  <div id="viewDrive" class="drive">
    <!-- Kiri: MAJU / MUNDUR (Jempol Kiri) -->
    <div class="pad-col">
      <button class="ctrl-btn" data-dir="fwd"><span class="ico">&#9650;</span><span>MAJU</span></button>
      <button class="ctrl-btn" data-dir="back"><span class="ico">&#9660;</span><span>MUNDUR</span></button>
    </div>

    <!-- Tengah: Kontrol Kelajuan + Preset + STOP -->
    <div class="center-card">
      <div>
        <div class="spd-head">
          <span>KELAJUAN KONTROL</span>
          <span class="spd-val"><span id="spdLabel">60</span> PWM</span>
        </div>
        <div class="spd-slider-row" style="margin-top:6px">
          <button class="step" onclick="setSpeed(curSpeed-5)">-</button>
          <input id="spdQuick" type="range" min="20" max="95" step="5" value="60" oninput="setSpeed(this.value)">
          <button class="step" onclick="setSpeed(curSpeed+5)">+</button>
        </div>
      </div>

      <div class="presets">
        <button class="pre" id="pre40" onclick="setSpeed(40)">Pelan (40)</button>
        <button class="pre on" id="pre60" onclick="setSpeed(60)">Sedang (60)</button>
        <button class="pre" id="pre80" onclick="setSpeed(80)">Cepat (80)</button>
      </div>

      <div id="dirState" class="dir-badge">ARAH: DIAM</div>
      <button class="stop-btn" onclick="emergencyStop()">STOP GERAK</button>
    </div>

    <!-- Kanan: KIRI / KANAN (Jempol Kanan) -->
    <div class="pad-row">
      <button class="ctrl-btn" data-dir="left"><span class="ico">&#9664;</span><span>KIRI</span></button>
      <button class="ctrl-btn" data-dir="right"><span class="ico">&#9654;</span><span>KANAN</span></button>
    </div>
  </div>

  <!-- VIEW 2: LANDSCAPE 2-COLUMN CONFIGURATION PANEL -->
  <div id="viewCfg" class="cfg">
    <div class="cfg-grid">
      <div class="row"><label>Target (&deg;)</label><input id="r_t" type="range" min="-15" max="15" step="0.1"><button class="step" onclick="nudge('t',-0.1)">-</button><input id="n_t" type="number" inputmode="decimal" step="0.1"><button class="step" onclick="nudge('t',0.1)">+</button></div>
      <div class="row"><label>PWM Base</label><input id="r_b" type="range" min="0" max="120" step="1"><button class="step" onclick="nudge('b',-1)">-</button><input id="n_b" type="number" inputmode="numeric" step="1"><button class="step" onclick="nudge('b',1)">+</button></div>
      <div class="row"><label>Kp</label><input id="r_p" type="range" min="0" max="80" step="0.5"><button class="step" onclick="nudge('p',-0.5)">-</button><input id="n_p" type="number" inputmode="decimal" step="0.5"><button class="step" onclick="nudge('p',0.5)">+</button></div>
      <div class="row"><label>Kt Trim</label><input id="r_k" type="range" min="0" max="80" step="1"><button class="step" onclick="nudge('k',-1)">-</button><input id="n_k" type="number" inputmode="decimal" step="1"><button class="step" onclick="nudge('k',1)">+</button></div>
      <div class="row"><label>Ki</label><input id="r_i" type="range" min="0" max="400" step="5"><button class="step" onclick="nudge('i',-5)">-</button><input id="n_i" type="number" inputmode="decimal" step="5"><button class="step" onclick="nudge('i',5)">+</button></div>
      <div class="row"><label>L/R Trim</label><input id="r_m" type="range" min="-35" max="35" step="1"><button class="step" onclick="nudge('m',-1)">-</button><input id="n_m" type="number" inputmode="decimal" step="1"><button class="step" onclick="nudge('m',1)">+</button></div>
      <div class="row"><label>Kd</label><input id="r_d" type="range" min="0" max="5" step="0.05"><button class="step" onclick="nudge('d',-0.05)">-</button><input id="n_d" type="number" inputmode="decimal" step="0.05"><button class="step" onclick="nudge('d',0.05)">+</button></div>
      <div class="row"><label>Kelajuan</label><input id="r_v" type="range" min="20" max="95" step="5"><button class="step" onclick="nudge('v',-5)">-</button><input id="n_v" type="number" inputmode="numeric" step="5"><button class="step" onclick="nudge('v',5)">+</button></div>
    </div>
    <div class="cfg-foot">
      <div class="cfg-btns">
        <button class="b-apply" onclick="sendPid(true)">Apply</button>
        <button class="b-save" onclick="wsSend('S');flashMsg('Tersimpan ke Flash ESP32!')">Save Flash</button>
        <button class="b-rst" onclick="wsSend('R');flashMsg('Reset ke default config.h')">Reset</button>
      </div>
      <div id="msg" class="msg">Siap tuning — ubah angka lalu tekan Save Flash</div>
    </div>
  </div>
</div>

<script>
const ids=['t','p','i','d','b','k','m','v'];
const prec={t:2,p:2,i:1,d:3,b:0,k:1,m:1,v:0};
let ws, curSpeed=60, inCfg=false;
let joyX=0, joyY=0;
const activePtrs=new Map(); // pointerId -> dir (mendukung multi-touch Maju + Belok bersamaan!)
const activeKeys=new Set();

function flashMsg(t){
  const m=document.getElementById('msg');
  m.textContent=t; m.style.color='#4ade80';
  setTimeout(()=>{m.style.color='#94a3b8';},1600);
}

function toggleConfig(){
  inCfg=!inCfg;
  document.getElementById('viewDrive').classList.toggle('hide', inCfg);
  document.getElementById('viewCfg').classList.toggle('show', inCfg);
  const b=document.getElementById('btnMode');
  b.innerHTML=inCfg ? '&#127918; Kontrol' : '&#9881; Konfigurasi';
  b.classList.toggle('active', inCfg);
  if(inCfg) emergencyStop();
}

function goLandscape(){
  const el=document.documentElement;
  const req=el.requestFullscreen||el.webkitRequestFullscreen;
  if(req && !document.fullscreenElement){
    Promise.resolve(req.call(el)).then(()=>{
      if(screen.orientation && screen.orientation.lock) screen.orientation.lock('landscape').catch(()=>{});
    }).catch(()=>{});
  } else if(document.fullscreenElement && document.exitFullscreen){
    document.exitFullscreen().catch(()=>{});
  }
}

function syncSpeedUI(val){
  curSpeed=Math.max(20, Math.min(95, Math.round(parseFloat(val)||60)));
  document.getElementById('spdLabel').textContent=curSpeed;
  document.getElementById('spdQuick').value=curSpeed;
  document.getElementById('r_v').value=curSpeed;
  document.getElementById('n_v').value=curSpeed;
  [40,60,80].forEach(p=>{
    document.getElementById('pre'+p).classList.toggle('on', curSpeed===p);
  });
}

function setSpeed(val){
  syncSpeedUI(val);
  wsSend('V,'+curSpeed);
}

function nudge(k,delta){
  const n=document.getElementById('n_'+k), r=document.getElementById('r_'+k);
  const v=+(parseFloat(n.value||0)+delta).toFixed(prec[k]);
  n.value=v; r.value=v;
  if(k==='v') syncSpeedUI(v);
  sendPid(true);
}

ids.forEach(k=>{
  const r=document.getElementById('r_'+k), n=document.getElementById('n_'+k);
  r.oninput=()=>{ n.value=r.value; if(k==='v') syncSpeedUI(r.value); sendPid(false); };
  n.onchange=()=>{ r.value=n.value; if(k==='v') syncSpeedUI(n.value); sendPid(true); };
  n.onkeydown=(e)=>{ if(e.key==='Enter'){ r.value=n.value; if(k==='v') syncSpeedUI(n.value); sendPid(true); n.blur(); }};
});

function recomputeDrive(){
  const dirs=new Set([...activePtrs.values(), ...activeKeys]);
  const f=dirs.has('fwd'), b=dirs.has('back'), l=dirs.has('left'), r=dirs.has('right');
  joyY=(f?1:0)-(b?1:0);
  joyX=(r?1:0)-(l?1:0);
  document.querySelectorAll('.ctrl-btn').forEach(btn=>{
    btn.classList.toggle('pressed', dirs.has(btn.dataset.dir));
  });
  const lbl=[];
  if(joyY>0) lbl.push('MAJU'); else if(joyY<0) lbl.push('MUNDUR');
  if(joyX<0) lbl.push('KIRI'); else if(joyX>0) lbl.push('KANAN');
  const ds=document.getElementById('dirState');
  ds.textContent='ARAH: '+(lbl.length?lbl.join(' + '):'DIAM');
  ds.style.color=lbl.length?'#38bdf8':'#94a3b8';
  wsSend('J,'+joyY+','+joyX);
}

function emergencyStop(){
  activePtrs.clear(); activeKeys.clear();
  recomputeDrive();
}

document.querySelectorAll('.ctrl-btn').forEach(btn=>{
  const dir=btn.dataset.dir;
  btn.addEventListener('contextmenu', e=>e.preventDefault());
  btn.addEventListener('pointerdown', e=>{
    e.preventDefault();
    try{ btn.setPointerCapture(e.pointerId); }catch(_){}
    activePtrs.set(e.pointerId, dir);
    recomputeDrive();
  });
  const rel=e=>{
    if(activePtrs.has(e.pointerId)){ activePtrs.delete(e.pointerId); recomputeDrive(); }
  };
  btn.addEventListener('pointerup', rel);
  btn.addEventListener('pointercancel', rel);
  btn.addEventListener('lostpointercapture', rel);
});

const keyMap={ArrowUp:'fwd',KeyW:'fwd',ArrowDown:'back',KeyS:'back',ArrowLeft:'left',KeyA:'left',ArrowRight:'right',KeyD:'right'};
window.addEventListener('keydown', e=>{
  if(document.activeElement && document.activeElement.tagName==='INPUT') return;
  const d=keyMap[e.code];
  if(d && !activeKeys.has(d)){ e.preventDefault(); activeKeys.add(d); recomputeDrive(); }
});
window.addEventListener('keyup', e=>{
  const d=keyMap[e.code];
  if(d && activeKeys.has(d)){ activeKeys.delete(d); recomputeDrive(); }
});
window.addEventListener('blur', emergencyStop);
document.addEventListener('visibilitychange', ()=>{ if(document.hidden) emergencyStop(); });

function connect(){
  ws=new WebSocket('ws://'+location.hostname+':81/');
  ws.onopen=()=>{ document.getElementById('ws').textContent='Online'; document.getElementById('ws').className='ok'; wsSend('G'); };
  ws.onclose=()=>{ document.getElementById('ws').textContent='Offline'; document.getElementById('ws').className='err'; emergencyStop(); setTimeout(connect,1000); };
  ws.onmessage=(e)=>{
    const p=e.data.split(',');
    if(p[0]==='C' && p.length>=8){
      ids.forEach((k,idx)=>{
        const v=(p[idx+1]!==undefined)?p[idx+1]:curSpeed;
        document.getElementById('r_'+k).value=v;
        document.getElementById('n_'+k).value=v;
        if(k==='v') syncSpeedUI(v);
      });
    } else if(p[0]==='T' && p.length>=6){
      document.getElementById('ang').textContent=p[1];
      document.getElementById('tgt').textContent=p[2];
      document.getElementById('pwm').textContent=p[3]+'/'+p[4];
      const st=document.getElementById('st');
      st.textContent=p[5]==='1'?'BALANCE':'FALL (<6°)';
      st.className=p[5]==='1'?'ok':'err';
    }
  };
}
function wsSend(msg){ if(ws && ws.readyState===1) ws.send(msg); }
function sendPid(showNote){
  const vals=ids.map(k=>document.getElementById('n_'+k).value||0);
  wsSend('P,'+vals.join(','));
  if(showNote) flashMsg('Parameter dikirim!');
}

setInterval(()=>{ if(ws && ws.readyState===1) wsSend('J,'+joyY+','+joyX); }, 120);
syncSpeedUI(60);
connect();
</script>
</body>
</html>
)rawliteral";
