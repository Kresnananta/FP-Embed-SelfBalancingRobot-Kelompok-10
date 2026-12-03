#pragma once
#include <pgmspace.h>

// Antarmuka Web Remote Control (Virtual Joystick + Live PID Tuning)
// Disajikan langsung dari Flash ESP32 (PROGMEM) di http://192.168.4.1
static const char WEB_UI_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>SBR Controller</title>
<style>
  *{box-sizing:border-box;user-select:none;-webkit-user-select:none}
  body{margin:0;padding:12px;font-family:system-ui,-apple-system,sans-serif;background:#0f172a;color:#e2e8f0;text-align:center}
  h2{margin:4px 0 8px;font-size:1.15rem;color:#38bdf8}
  .bar{display:flex;justify-content:center;gap:10px;flex-wrap:wrap;margin-bottom:10px;font-size:.85rem}
  .pill{background:#1e293b;padding:5px 10px;border-radius:99px;border:1px solid #334155}
  .ok{color:#4ade80}.err{color:#f87171}
  .joy-wrap{display:flex;justify-content:center;margin:8px 0 14px}
  canvas{background:#1e293b;border:2px solid #334155;border-radius:50%;touch-action:none}
  .card{max-width:420px;margin:0 auto;background:#1e293b;border:1px solid #334155;border-radius:12px;padding:12px;text-align:left}
  .row{display:grid;grid-template-columns:105px 1fr 64px;align-items:center;gap:8px;margin:7px 0;font-size:.85rem}
  input[type=range]{width:100%;accent-color:#38bdf8}
  input[type=number]{width:100%;background:#0f172a;color:#fff;border:1px solid #475569;border-radius:6px;padding:4px;font-size:.82rem}
  .btns{display:flex;gap:8px;margin-top:12px}
  button{flex:1;padding:10px;border:none;border-radius:8px;font-weight:600;cursor:pointer;font-size:.85rem}
  .b-apply{background:#0284c7;color:#fff}
  .b-save{background:#16a34a;color:#fff}
  .b-rst{background:#475569;color:#fff}
</style>
</head>
<body>
  <h2>Self-Balancing Robot Remote</h2>
  <div class="bar">
    <span class="pill">WS: <b id="ws" class="err">Offline</b></span>
    <span class="pill">Sudut: <b id="ang">0.0</b>&deg;</span>
    <span class="pill">Target: <b id="tgt">0.0</b>&deg;</span>
    <span class="pill">Status: <b id="st">STOP</b></span>
  </div>

  <div class="joy-wrap">
    <canvas id="joy" width="220" height="220"></canvas>
  </div>

  <div class="card">
    <div class="row"><label>Target (&deg;)</label><input id="r_t" type="range" min="-15" max="15" step="0.1"><input id="n_t" type="number" step="0.1"></div>
    <div class="row"><label>Kp</label><input id="r_p" type="range" min="0" max="80" step="0.5"><input id="n_p" type="number" step="0.5"></div>
    <div class="row"><label>Ki</label><input id="r_i" type="range" min="0" max="400" step="5"><input id="n_i" type="number" step="5"></div>
    <div class="row"><label>Kd</label><input id="r_d" type="range" min="0" max="5" step="0.05"><input id="n_d" type="number" step="0.05"></div>
    <div class="row"><label>PWM Base</label><input id="r_b" type="range" min="0" max="120" step="1"><input id="n_b" type="number" step="1"></div>
    <div class="row"><label>Kt Trim</label><input id="r_k" type="range" min="0" max="80" step="1"><input id="n_k" type="number" step="1"></div>
    <div class="btns">
      <button class="b-apply" onclick="sendPid()">Apply</button>
      <button class="b-save" onclick="wsSend('S')">Save Flash</button>
      <button class="b-rst" onclick="wsSend('R')">Reset</button>
    </div>
  </div>

<script>
const ids=['t','p','i','d','b','k'];
ids.forEach(k=>{
  const r=document.getElementById('r_'+k), n=document.getElementById('n_'+k);
  r.oninput=()=>{n.value=r.value; sendPid();};
  n.onchange=()=>{r.value=n.value; sendPid();};
});

let ws, joyX=0, joyY=0, dragging=false;
function connect(){
  ws=new WebSocket('ws://'+location.hostname+':81/');
  ws.onopen=()=>{document.getElementById('ws').textContent='Online';document.getElementById('ws').className='ok';wsSend('G');};
  ws.onclose=()=>{document.getElementById('ws').textContent='Offline';document.getElementById('ws').className='err';setTimeout(connect,1000);};
  ws.onmessage=(e)=>{
    const p=e.data.split(',');
    if(p[0]==='C' && p.length>=7){
      ids.forEach((k,idx)=>{document.getElementById('r_'+k).value=p[idx+1];document.getElementById('n_'+k).value=p[idx+1];});
    } else if(p[0]==='T' && p.length>=6){
      document.getElementById('ang').textContent=p[1];
      document.getElementById('tgt').textContent=p[2];
      const st=document.getElementById('st');
      st.textContent=p[5]==='1'?'BALANCE':'FALL/STOP';
      st.className=p[5]==='1'?'ok':'err';
    }
  };
}
function wsSend(msg){ if(ws && ws.readyState===1) ws.send(msg); }
function sendPid(){
  const vals=ids.map(k=>document.getElementById('n_'+k).value||0);
  wsSend('P,'+vals.join(','));
}

// Virtual Joystick Canvas
const cv=document.getElementById('joy'), ctx=cv.getContext('2d');
const cx=cv.width/2, cy=cv.height/2, maxR=78;
function drawJoy(){
  ctx.clearRect(0,0,cv.width,cv.height);
  ctx.strokeStyle='#334155';ctx.lineWidth=2;
  ctx.beginPath();ctx.moveTo(cx,15);ctx.lineTo(cx,cv.height-15);ctx.moveTo(15,cy);ctx.lineTo(cv.width-15,cy);ctx.stroke();
  ctx.beginPath();ctx.arc(cx,cy,maxR,0,Math.PI*2);ctx.stroke();
  ctx.fillStyle='#38bdf8';
  ctx.beginPath();ctx.arc(cx+joyX*maxR, cy-joyY*maxR, 28, 0, Math.PI*2);ctx.fill();
}
function updateJoy(clientX, clientY){
  const rect=cv.getBoundingClientRect();
  let dx=(clientX-rect.left)-cx, dy=cy-(clientY-rect.top);
  const dist=Math.hypot(dx,dy);
  if(dist>maxR){dx=dx/dist*maxR; dy=dy/dist*maxR;}
  joyX=+(dx/maxR).toFixed(2);
  joyY=+(dy/maxR).toFixed(2);
  drawJoy();
  wsSend('J,'+joyY+','+joyX);
}
function resetJoy(){ dragging=false; joyX=0; joyY=0; drawJoy(); wsSend('J,0,0'); }

cv.addEventListener('pointerdown',e=>{dragging=true;cv.setPointerCapture(e.pointerId);updateJoy(e.clientX,e.clientY);});
cv.addEventListener('pointermove',e=>{if(dragging)updateJoy(e.clientX,e.clientY);});
cv.addEventListener('pointerup',resetJoy);
cv.addEventListener('pointercancel',resetJoy);

setInterval(()=>{ if(ws && ws.readyState===1) wsSend('J,'+joyY+','+joyX); }, 120);
drawJoy();
connect();
</script>
</body>
</html>
)rawliteral";
