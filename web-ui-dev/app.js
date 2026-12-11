/* ==========================================================================
   SBR Landscape Remote — Client Logic
   Diekstrak dari include/web_ui.h dengan dukungan otomatis Local Preview Mode
   ========================================================================== */

const ids = ['t', 'p', 'i', 'd', 'b', 'k', 'm', 'v'];
const prec = { t: 2, p: 2, i: 1, d: 3, b: 0, k: 1, m: 1, v: 0 };

// Nilai default dari include/config.h (digunakan saat Local Preview tanpa ESP32)
const DEFAULT_PARAMS = {
  t: 0.0,
  p: 24.0,
  i: 65.0,
  d: 0.95,
  b: 24,
  k: 0.0,
  m: 0.0,
  v: 60
};

let ws;
let curSpeed = 60;
let inCfg = false;
let joyX = 0;
let joyY = 0;

const activePtrs = new Map(); // pointerId -> dir (mendukung multi-touch Maju + Belok bersamaan!)
const activeKeys = new Set();

// Deteksi mode preview lokal di laptop (file://, localhost, atau 127.0.0.1)
// Tambahkan ?esp=192.168.4.1 di URL jika ingin uji langsung ke ESP32 dari preview lokal.
const urlParams = new URLSearchParams(window.location.search);
const customEspHost = urlParams.get('esp');
const isLocalPreview =
  !customEspHost &&
  (location.protocol === 'file:' ||
    location.hostname === 'localhost' ||
    location.hostname === '127.0.0.1' ||
    urlParams.has('mock'));

let mockParams = { ...DEFAULT_PARAMS };
let mockTick = 0;

function flashMsg(text) {
  const m = document.getElementById('msg');
  m.textContent = text;
  m.style.color = '#34d399';
  setTimeout(() => {
    m.style.color = '#cbc3b5';
  }, 1600);
}

const ICON_CONFIG =
  '<svg class="btn-svg" viewBox="0 0 24 24" aria-hidden="true">' +
  '<circle cx="12" cy="12" r="3"></circle>' +
  '<path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 0 1-4 0v-.09a1.65 1.65 0 0 0-1-1.51 1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 0 1 0-4h.09a1.65 1.65 0 0 0 1.51-1 1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06a1.65 1.65 0 0 0 1.82.33h.08a1.65 1.65 0 0 0 1-1.51V3a2 2 0 0 1 4 0v.09a1.65 1.65 0 0 0 1 1.51h.08a1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82v.08a1.65 1.65 0 0 0 1.51 1H21a2 2 0 0 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1z"></path>' +
  '</svg>';

const ICON_DRIVE =
  '<svg class="btn-svg" viewBox="0 0 24 24" aria-hidden="true">' +
  '<rect x="2" y="6" width="20" height="12" rx="4"></rect>' +
  '<path d="M6 12h4m-2-2v4m7-1h.01M18 11h.01"></path>' +
  '</svg>';

function toggleConfig() {
  inCfg = !inCfg;
  document.getElementById('viewDrive').classList.toggle('hide', inCfg);
  document.getElementById('viewCfg').classList.toggle('show', inCfg);
  const b = document.getElementById('btnMode');
  b.innerHTML = inCfg ? ICON_DRIVE : ICON_CONFIG;
  b.title = inCfg ? 'Kontrol' : 'Konfigurasi';
  b.setAttribute('aria-label', inCfg ? 'Kontrol' : 'Konfigurasi');
  b.classList.toggle('active', inCfg);
  if (inCfg) emergencyStop();
}

function goLandscape() {
  const el = document.documentElement;
  const req = el.requestFullscreen || el.webkitRequestFullscreen;
  if (req && !document.fullscreenElement) {
    Promise.resolve(req.call(el))
      .then(() => {
        if (screen.orientation && screen.orientation.lock) {
          screen.orientation.lock('landscape').catch(() => {});
        }
      })
      .catch(() => {});
  } else if (document.fullscreenElement && document.exitFullscreen) {
    document.exitFullscreen().catch(() => {});
  }
}

function syncSpeedUI(val) {
  curSpeed = Math.max(20, Math.min(95, Math.round(parseFloat(val) || 60)));
  document.getElementById('spdLabel').textContent = curSpeed;
  document.getElementById('spdQuick').value = curSpeed;
  document.getElementById('r_v').value = curSpeed;
  document.getElementById('n_v').value = curSpeed;
  [40, 60, 80].forEach((p) => {
    document.getElementById('pre' + p).classList.toggle('on', curSpeed === p);
  });
}

function setSpeed(val) {
  syncSpeedUI(val);
  wsSend('V,' + curSpeed);
}

function nudge(k, delta) {
  const n = document.getElementById('n_' + k);
  const r = document.getElementById('r_' + k);
  const v = +(parseFloat(n.value || 0) + delta).toFixed(prec[k]);
  n.value = v;
  r.value = v;
  if (k === 'v') syncSpeedUI(v);
  sendPid(true);
}

ids.forEach((k) => {
  const r = document.getElementById('r_' + k);
  const n = document.getElementById('n_' + k);
  r.oninput = () => {
    n.value = r.value;
    if (k === 'v') syncSpeedUI(r.value);
    sendPid(false);
  };
  n.onchange = () => {
    r.value = n.value;
    if (k === 'v') syncSpeedUI(n.value);
    sendPid(true);
  };
  n.onkeydown = (e) => {
    if (e.key === 'Enter') {
      r.value = n.value;
      if (k === 'v') syncSpeedUI(n.value);
      sendPid(true);
      n.blur();
    }
  };
});

function recomputeDrive() {
  const dirs = new Set([...activePtrs.values(), ...activeKeys]);
  const f = dirs.has('fwd');
  const b = dirs.has('back');
  const l = dirs.has('left');
  const r = dirs.has('right');
  joyY = (f ? 1 : 0) - (b ? 1 : 0);
  joyX = (r ? 1 : 0) - (l ? 1 : 0);

  document.querySelectorAll('.ctrl-btn').forEach((btn) => {
    btn.classList.toggle('pressed', dirs.has(btn.dataset.dir));
  });

  const lbl = [];
  if (joyY > 0) lbl.push('MAJU');
  else if (joyY < 0) lbl.push('MUNDUR');
  if (joyX < 0) lbl.push('KIRI');
  else if (joyX > 0) lbl.push('KANAN');

  const ds = document.getElementById('dirState');
  ds.textContent = 'ARAH: ' + (lbl.length ? lbl.join(' + ') : 'DIAM');
  ds.style.color = lbl.length ? '#f6f2ea' : '#cbc3b5';
  wsSend('J,' + joyY + ',' + joyX);
}

function emergencyStop() {
  activePtrs.clear();
  activeKeys.clear();
  recomputeDrive();
}

document.querySelectorAll('.ctrl-btn').forEach((btn) => {
  const dir = btn.dataset.dir;
  btn.addEventListener('contextmenu', (e) => e.preventDefault());
  btn.addEventListener('pointerdown', (e) => {
    e.preventDefault();
    try {
      btn.setPointerCapture(e.pointerId);
    } catch (_) {}
    activePtrs.set(e.pointerId, dir);
    recomputeDrive();
  });
  const rel = (e) => {
    if (activePtrs.has(e.pointerId)) {
      activePtrs.delete(e.pointerId);
      recomputeDrive();
    }
  };
  btn.addEventListener('pointerup', rel);
  btn.addEventListener('pointercancel', rel);
  btn.addEventListener('lostpointercapture', rel);
});

const keyMap = {
  ArrowUp: 'fwd',
  KeyW: 'fwd',
  ArrowDown: 'back',
  KeyS: 'back',
  ArrowLeft: 'left',
  KeyA: 'left',
  ArrowRight: 'right',
  KeyD: 'right'
};

window.addEventListener('keydown', (e) => {
  if (document.activeElement && document.activeElement.tagName === 'INPUT') return;
  const d = keyMap[e.code];
  if (d && !activeKeys.has(d)) {
    e.preventDefault();
    activeKeys.add(d);
    recomputeDrive();
  }
});

window.addEventListener('keyup', (e) => {
  const d = keyMap[e.code];
  if (d && activeKeys.has(d)) {
    activeKeys.delete(d);
    recomputeDrive();
  }
});

window.addEventListener('blur', emergencyStop);
document.addEventListener('visibilitychange', () => {
  if (document.hidden) emergencyStop();
});

function applyConfigValues(valsByKey) {
  ids.forEach((k) => {
    const v = valsByKey[k] !== undefined ? valsByKey[k] : curSpeed;
    document.getElementById('r_' + k).value = v;
    document.getElementById('n_' + k).value = v;
    if (k === 'v') syncSpeedUI(v);
  });
}

function handleMessage(data) {
  const p = data.split(',');
  if (p[0] === 'C' && p.length >= 8) {
    const map = {};
    ids.forEach((k, idx) => {
      map[k] = p[idx + 1] !== undefined ? p[idx + 1] : curSpeed;
    });
    applyConfigValues(map);
  } else if (p[0] === 'T' && p.length >= 6) {
    document.getElementById('ang').textContent = p[1];
    document.getElementById('tgt').textContent = p[2];
    document.getElementById('pwm').textContent = p[3] + '/' + p[4];
    const st = document.getElementById('st');
    st.textContent = p[5] === '1' ? 'BALANCE' : 'FALL (<6°)';
    st.className = p[5] === '1' ? 'pill-val ok' : 'pill-val err';
  }
}

function startLocalPreviewMock() {
  const wsEl = document.getElementById('ws');
  wsEl.textContent = 'Preview';
  wsEl.className = 'pill-val accent';
  applyConfigValues(mockParams);

  // Simulasi telemetri 10 Hz agar layout & interaksi bisa diuji langsung di laptop
  setInterval(() => {
    mockTick += 0.1;
    const baseTarget = parseFloat(mockParams.t) || 0;
    const lean = joyY * 1.6;
    const sway = Math.sin(mockTick * 2.4) * 0.35;
    const angle = baseTarget + lean + sway;
    const speedScale = curSpeed * joyY;
    const steerScale = 24 * joyX;
    const pwmL = Math.round(Math.max(-255, Math.min(255, speedScale + steerScale + sway * 12)));
    const pwmR = Math.round(Math.max(-255, Math.min(255, speedScale - steerScale + sway * 12)));
    handleMessage(`T,${angle.toFixed(2)},${(baseTarget + lean * 0.5).toFixed(2)},${pwmL},${pwmR},1`);
  }, 100);
}

function connect() {
  if (isLocalPreview) {
    startLocalPreviewMock();
    return;
  }

  const host = customEspHost || location.hostname;
  ws = new WebSocket('ws://' + host + ':81/');
  ws.onopen = () => {
    document.getElementById('ws').textContent = 'Online';
    document.getElementById('ws').className = 'pill-val ok';
    wsSend('G');
  };
  ws.onclose = () => {
    document.getElementById('ws').textContent = 'Offline';
    document.getElementById('ws').className = 'pill-val err';
    emergencyStop();
    setTimeout(connect, 1000);
  };
  ws.onmessage = (e) => handleMessage(e.data);
}

function wsSend(msg) {
  if (isLocalPreview) {
    const p = msg.split(',');
    if (p[0] === 'P' && p.length >= 9) {
      ids.forEach((k, idx) => {
        mockParams[k] = parseFloat(p[idx + 1]) || 0;
      });
    } else if (p[0] === 'V' && p.length >= 2) {
      mockParams.v = parseFloat(p[1]) || 60;
    } else if (p[0] === 'R') {
      mockParams = { ...DEFAULT_PARAMS };
      applyConfigValues(mockParams);
    }
    return;
  }
  if (ws && ws.readyState === 1) ws.send(msg);
}

function sendPid(showNote) {
  const vals = ids.map((k) => document.getElementById('n_' + k).value || 0);
  wsSend('P,' + vals.join(','));
  if (showNote) flashMsg('Parameter dikirim!');
}

setInterval(() => {
  if (!isLocalPreview && ws && ws.readyState === 1) {
    wsSend('J,' + joyY + ',' + joyX);
  }
}, 120);

applyConfigValues(DEFAULT_PARAMS);
connect();
