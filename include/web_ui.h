#pragma once
#include <pgmspace.h>

// Dihasilkan otomatis dari web-ui-dev/ (index.html + style.css + app.js)
// Disajikan langsung dari Flash ESP32 (PROGMEM) di http://192.168.4.1
static const char WEB_UI_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no,viewport-fit=cover">
  <title>충파-10 // Web Controller</title>
  <link rel="preconnect" href="https://fonts.googleapis.com">
  <link rel="preconnect" href="https://fonts.gstatic.com" crossorigin>
  <link href="https://fonts.googleapis.com/css2?family=JetBrains+Mono:wght@500;600;700&family=Noto+Sans+KR:wght@700;800&family=Plus+Jakarta+Sans:wght@500;600;700;800&display=swap" rel="stylesheet">
  <style>
/* ==========================================================================
   충파-10 — Web Controller Stylesheet
   Branch: development-ui-web
   Palet retro konsol klasik:
   - Rangka Merah Marun (#8B0D1D / #6B0814)
   - Pelat & Aksen Putih Tulang / Ivory (#F6F2EA / #ECE6DA / #DFD8CA)
   - Rel Atas, Layar Instrumen & Tombol Hitam Matte Obsidian (#161416 / #1F1C1E)
   ========================================================================== */

:root {
  /* Burgundy Crimson Chassis */
  --crimson-hi: #a61427;
  --crimson-mid: #8b0d1d;
  --crimson-deep: #6b0814;
  --crimson-well: #560510;

  /* Ivory / Off-White (Putih Tulang) Faceplate & Accents */
  --ivory-hi: #f7f4ec;
  --ivory-mid: #eee8dc;
  --ivory-lo: #ded6c7;
  --ivory-line: #cfc6b6;
  --ivory-bright: #fbf8f1;

  /* Obsidian Rail, Screen & Tactile Caps */
  --obsidian: #151416;
  --obsidian-rail: #191719;
  --obsidian-bay: #221f21;
  --obsidian-tray: #100f11;
  --cap-top: #2c292b;
  --cap-base: #1a181a;
  --cap-hover: #353134;
  --divider-dark: #35302d;
  --divider-ivory: rgba(244, 238, 226, 0.16);

  /* Ink & Semantic States */
  --ink-ivory: #f6f2ea;
  --ink-warm: #cbc3b5;
  --ink-muted: #989083;
  --ink-dark: #181617;

  --ok: #34d399;
  --err: #ff6b63;
  --accent: #f6f2ea;

  /* Typography */
  --font-sans: 'Plus Jakarta Sans', 'Noto Sans KR', 'Segoe UI Variable', 'Malgun Gothic', system-ui, sans-serif;
  --font-mono: 'JetBrains Mono', 'Cascadia Mono', 'Consolas', monospace;

  --ease-out: cubic-bezier(0.23, 1, 0.32, 1);
}

* {
  box-sizing: border-box;
  -webkit-tap-highlight-color: transparent;
}

::selection {
  background: rgba(246, 242, 234, 0.24);
  color: var(--ink-ivory);
}

html {
  -webkit-text-size-adjust: 100%;
  overscroll-behavior: none;
}

html,
body {
  margin: 0;
  padding: 0;
  width: 100%;
  height: 100%;
  background: var(--crimson-mid);
  color: var(--ink-ivory);
  font-family: var(--font-sans);
  -webkit-font-smoothing: antialiased;
  overscroll-behavior: none;
  overflow: hidden;
}

button {
  touch-action: manipulation;
  user-select: none;
  -webkit-user-select: none;
  -webkit-touch-callout: none;
}

.app {
  width: 100%;
  height: 100svh;
  height: 100dvh;
  display: flex;
}

/* ==========================================================================
   Full-Screen Console Shell
   ========================================================================== */
.console-shell {
  width: 100%;
  height: 100%;
  display: flex;
  flex-direction: column;
  background: linear-gradient(180deg, var(--crimson-hi) 0%, var(--crimson-mid) 50%, var(--crimson-deep) 100%);
  overflow: hidden;
}

/* ==========================================================================
   Top Matte-Obsidian Rail (Plain Title | Dead-Center Fixed Telemetry | Icons)
   ========================================================================== */
.topbar {
  display: grid;
  grid-template-columns: 1fr auto 1fr;
  align-items: center;
  gap: 16px;
  padding: max(10px, env(safe-area-inset-top)) max(22px, env(safe-area-inset-right)) 10px max(22px, env(safe-area-inset-left));
  background: linear-gradient(180deg, #1f1c1e 0%, var(--obsidian-rail) 100%);
  border-bottom: 2px solid var(--ivory-line);
  box-shadow: 0 4px 16px rgba(34, 4, 9, 0.32);
  flex-shrink: 0;
  z-index: 2;
}

.brand-slot {
  justify-self: start;
  display: flex;
  align-items: center;
}

/* Teks polos tanpa garis merah atau kotak dekorasi */
.brand-name {
  font-family: var(--font-sans);
  font-size: 1.12rem;
  font-weight: 800;
  letter-spacing: 0.05em;
  color: var(--ivory-hi);
  line-height: 1;
  white-space: nowrap;
}

/* Dead-Center Fixed 5-Slot Telemetry Grid (Zero Layout Shift) */
.pills {
  justify-self: center;
  display: grid;
  grid-template-columns: 112px 110px 110px 136px 134px;
  background: var(--obsidian-bay);
  border: 1px solid var(--divider-dark);
  border-radius: 3px;
  overflow: hidden;
}

.pill {
  display: flex;
  flex-direction: column;
  justify-content: center;
  gap: 3px;
  padding: 6px 12px;
  min-width: 0;
  height: 46px;
  border-right: 1px solid var(--divider-dark);
  overflow: hidden;
}

.pill:last-child {
  border-right: none;
}

.pill-lbl {
  font-size: 0.62rem;
  font-weight: 700;
  letter-spacing: 0.1em;
  color: var(--ink-muted);
  line-height: 1;
  white-space: nowrap;
}

.pill-val {
  display: block;
  font-family: var(--font-mono);
  font-size: 0.88rem;
  font-weight: 600;
  line-height: 1.2;
  font-variant-numeric: tabular-nums;
  white-space: nowrap;
  overflow: hidden;
  text-overflow: clip;
  color: var(--ink-ivory);
}

.ok {
  color: var(--ok);
}

.err {
  color: var(--err);
}

.accent {
  color: var(--accent);
}

/* Right Slot: Icon-Only Borderless Buttons */
.nav-btns {
  justify-self: end;
  display: flex;
  align-items: center;
  gap: 8px;
}

.nav-btn {
  display: inline-flex;
  align-items: center;
  justify-content: center;
  width: 42px;
  height: 42px;
  padding: 0;
  border: none;
  border-radius: 4px;
  background: #292628;
  color: var(--ivory-hi);
  cursor: pointer;
  transition: background-color 140ms var(--ease-out), color 140ms var(--ease-out), transform 110ms var(--ease-out);
}

.nav-btn.sub {
  background: #232022;
  color: var(--ink-warm);
}

.nav-btn.active {
  background: var(--ivory-mid);
  color: var(--ink-dark);
}

.nav-btn:active {
  transform: scale(0.94);
}

.nav-btn:focus-visible,
.ctrl-btn:focus-visible,
.pre:focus-visible,
.step:focus-visible,
.cfg-btns button:focus-visible {
  outline: 2px solid var(--ivory-bright);
  outline-offset: 2px;
}

.btn-svg {
  width: 20px;
  height: 20px;
  fill: none;
  stroke: currentColor;
  stroke-width: 2;
  stroke-linecap: round;
  stroke-linejoin: round;
  flex-shrink: 0;
}

/* ==========================================================================
   Main Full-Screen Crimson Body
   ========================================================================== */
.console-body {
  flex: 1;
  display: flex;
  align-items: center;
  justify-content: center;
  min-height: 0;
  padding: 20px max(24px, env(safe-area-inset-right)) max(20px, env(safe-area-inset-bottom)) max(24px, env(safe-area-inset-left));
}

/* ==========================================================================
   VIEW 1: Balanced Gamepad Cockpit (Sleek, Compact & Practical Proportions)
   ========================================================================== */
.drive {
  width: 100%;
  height: 100%;
  display: grid;
  grid-template-columns: minmax(228px, 25%) minmax(0, 1fr) minmax(228px, 25%);
  gap: 20px;
  align-items: center;
  min-height: 0;
}

.drive.hide {
  display: none;
}

/* Left & Right Controller Wings — Sleek Ivory Faceplates */
.joycon {
  display: flex;
  width: 100%;
  height: min(440px, 100%);
  min-height: 310px;
  padding: 10px;
  background: linear-gradient(180deg, rgba(180, 28, 45, 0.42) 0%, rgba(86, 5, 16, 0.34) 100%);
  border: 1px solid rgba(247, 244, 236, 0.18);
  box-shadow:
    inset 0 1px 0 rgba(255, 224, 224, 0.16),
    0 12px 28px rgba(45, 3, 9, 0.32);
}

.joycon-left {
  border-radius: 26px 6px 6px 26px;
}

.joycon-right {
  border-radius: 6px 26px 26px 6px;
}

/* Warm Ivory / Off-White (Putih Tulang) Satin Faceplate */
.faceplate {
  flex: 1;
  display: flex;
  flex-direction: column;
  justify-content: space-between;
  align-items: center;
  gap: 14px;
  padding: 18px 16px;
  min-height: 0;
  background-color: var(--ivory-mid);
  background-image:
    repeating-linear-gradient(
      0deg,
      rgba(255, 255, 255, 0.14) 0px,
      rgba(255, 255, 255, 0.14) 1px,
      transparent 1px,
      transparent 3px
    ),
    linear-gradient(160deg, var(--ivory-hi) 0%, var(--ivory-mid) 54%, var(--ivory-lo) 100%);
  box-shadow:
    inset 0 1px 0 rgba(255, 255, 255, 0.8),
    inset 0 -2px 0 rgba(145, 134, 118, 0.32),
    0 4px 12px rgba(58, 4, 11, 0.28);
}

.joycon-left .faceplate {
  border-radius: 18px 4px 4px 18px;
}

.joycon-right .faceplate {
  border-radius: 4px 18px 18px 4px;
}

/* Twin Dark Charcoal Pinstripes */
.pinstripes {
  width: 100%;
  height: 8px;
  flex-shrink: 0;
  background: linear-gradient(
    180deg,
    #231f1e 0px,
    #231f1e 2px,
    transparent 2px,
    transparent 6px,
    #231f1e 6px,
    #231f1e 8px
  );
  opacity: 0.78;
}

/* Sleek, Practical Symmetric Control Wells:
   - Left vertical pair: 2 × 98×98px tactile caps
   - Right horizontal pair: 2 × 98×98px tactile caps (exact 90° mirror twin!) */
.pad-col {
  width: min(132px, 100%);
  height: min(236px, 100%);
  display: grid;
  grid-template-rows: minmax(0, 1fr) minmax(0, 1fr);
  gap: 12px;
  padding: 12px;
  background: linear-gradient(180deg, var(--crimson-well) 0%, var(--crimson-deep) 100%);
  border-radius: 16px;
  box-shadow:
    inset 0 4px 10px rgba(32, 2, 6, 0.56),
    0 1px 0 rgba(255, 255, 255, 0.75);
}

.pad-row {
  width: min(236px, 100%);
  height: min(132px, 100%);
  display: grid;
  grid-template-columns: minmax(0, 1fr) minmax(0, 1fr);
  gap: 12px;
  padding: 12px;
  background: linear-gradient(180deg, var(--crimson-well) 0%, var(--crimson-deep) 100%);
  border-radius: 16px;
  box-shadow:
    inset 0 4px 10px rgba(32, 2, 6, 0.56),
    0 1px 0 rgba(255, 255, 255, 0.75);
}

/* Borderless Sculpted Obsidian Gamepad Caps (Crisp Ivory Arrows) */
.ctrl-btn {
  width: 100%;
  height: 100%;
  display: flex;
  align-items: center;
  justify-content: center;
  padding: 0;
  border: none;
  border-radius: 12px;
  background: linear-gradient(180deg, var(--cap-top) 0%, var(--cap-base) 100%);
  color: var(--ivory-hi);
  cursor: pointer;
  touch-action: none;
  box-shadow:
    0 5px 12px rgba(24, 2, 5, 0.45),
    inset 0 1px 0 rgba(255, 255, 255, 0.14);
  transition: transform 80ms var(--ease-out), background 100ms var(--ease-out), color 100ms var(--ease-out), box-shadow 80ms var(--ease-out);
}

.ico-svg {
  width: 34px;
  height: 34px;
  fill: currentColor;
  stroke: none;
}

.ctrl-btn.pressed {
  transform: translateY(2px) scale(0.95);
  background: linear-gradient(180deg, var(--ivory-bright) 0%, var(--ivory-lo) 100%);
  color: var(--crimson-well);
  box-shadow:
    0 1px 3px rgba(24, 2, 5, 0.42),
    inset 0 2px 5px rgba(108, 96, 80, 0.25);
}

/* ==========================================================================
   Center Instrument Box (Compact, Proportional, Zero Excess Top/Bottom Void)
   ========================================================================== */
.center-screen {
  align-self: center;
  width: 100%;
  display: flex;
  background: var(--obsidian);
  border: 2px solid #2c2826;
  border-radius: 4px;
  box-shadow:
    inset 0 0 0 1px var(--divider-ivory),
    0 14px 32px rgba(45, 3, 9, 0.36);
}

.center-card {
  flex: 1;
  display: flex;
  flex-direction: column;
  justify-content: center;
  gap: 24px;
  padding: 24px 30px;
}

.screen-section {
  display: flex;
  flex-direction: column;
  gap: 11px;
}

.section-title {
  font-size: 0.72rem;
  font-weight: 700;
  letter-spacing: 0.11em;
  color: var(--ink-muted);
}

.spd-head {
  display: flex;
  justify-content: space-between;
  align-items: baseline;
  gap: 12px;
}

.spd-val {
  font-family: var(--font-mono);
  font-size: 1.85rem;
  font-weight: 700;
  font-variant-numeric: tabular-nums;
  color: var(--ivory-bright);
  line-height: 1;
  min-width: 96px;
  text-align: right;
}

.spd-val small {
  font-size: 0.78rem;
  font-weight: 600;
  color: var(--ink-warm);
  letter-spacing: 0.08em;
}

.spd-slider-row {
  display: grid;
  grid-template-columns: 38px 1fr 38px;
  gap: 12px;
  align-items: center;
}

/* Segmented Preset Tray */
.presets {
  display: grid;
  grid-template-columns: repeat(3, minmax(0, 1fr));
  gap: 6px;
  padding: 5px;
  background: var(--obsidian-tray);
  border: 1px solid var(--divider-dark);
  border-radius: 4px;
}

.pre {
  padding: 11px 8px;
  border: none;
  border-radius: 3px;
  background: transparent;
  color: var(--ink-warm);
  font-family: var(--font-sans);
  font-size: 0.84rem;
  font-weight: 700;
  font-variant-numeric: tabular-nums;
  cursor: pointer;
  white-space: nowrap;
  transition: background-color 140ms var(--ease-out), color 140ms var(--ease-out), transform 100ms var(--ease-out);
}

.pre.on {
  background: linear-gradient(180deg, var(--crimson-hi) 0%, var(--crimson-mid) 100%);
  color: var(--ink-ivory);
}

.pre:active {
  transform: scale(0.97);
}

/* Direction Status Readout (Fixed height, centered, zero jump) */
.dir-badge {
  display: flex;
  align-items: center;
  justify-content: center;
  height: 48px;
  padding: 0 16px;
  font-family: var(--font-mono);
  font-size: 0.94rem;
  font-weight: 700;
  letter-spacing: 0.08em;
  color: var(--ink-warm);
  background: var(--obsidian-tray);
  border: 1px solid var(--divider-dark);
  border-radius: 3px;
  white-space: nowrap;
  overflow: hidden;
}

/* ==========================================================================
   VIEW 2: Compact & Space-Efficient Configuration Panel
   ========================================================================== */
.cfg {
  display: none;
  flex-direction: column;
  gap: 18px;
  width: 100%;
  max-width: 960px;
  max-height: 100%;
  padding: 24px 28px;
  background: var(--obsidian);
  border: 2px solid #2c2826;
  border-radius: 4px;
  box-shadow:
    inset 0 0 0 1px var(--divider-ivory),
    0 14px 32px rgba(45, 3, 9, 0.36);
  overflow-y: auto;
  overscroll-behavior: contain;
}

.cfg.show {
  display: flex;
}

.cfg-header {
  display: flex;
  align-items: center;
  justify-content: space-between;
  padding-bottom: 12px;
  border-bottom: 1px solid var(--divider-dark);
}

.cfg-title {
  margin: 0;
  font-size: 1.05rem;
  font-weight: 700;
  letter-spacing: -0.01em;
  color: var(--ivory-hi);
}

.cfg-grid {
  display: grid;
  grid-template-columns: 1fr 1fr;
  gap: 14px 28px;
}

.row {
  display: grid;
  grid-template-columns: 88px 1fr 34px 68px 34px;
  align-items: center;
  gap: 8px;
  font-size: 0.85rem;
}

.row label {
  font-weight: 600;
  color: var(--ink-warm);
  white-space: nowrap;
}

/* Sliders & Clean Number Inputs (Native spin arrows removed) */
input[type="range"] {
  -webkit-appearance: none;
  appearance: none;
  width: 100%;
  height: 6px;
  border-radius: 2px;
  background: #2b2728;
  margin: 0;
  cursor: pointer;
}

input[type="range"]::-webkit-slider-thumb {
  -webkit-appearance: none;
  appearance: none;
  width: 17px;
  height: 17px;
  border-radius: 3px;
  background: linear-gradient(180deg, var(--ivory-bright) 0%, var(--ivory-lo) 100%);
  border: none;
  box-shadow: 0 2px 5px rgba(0, 0, 0, 0.55);
  transition: transform 100ms var(--ease-out);
}

input[type="range"]::-moz-range-thumb {
  width: 17px;
  height: 17px;
  border-radius: 3px;
  background: linear-gradient(180deg, var(--ivory-bright) 0%, var(--ivory-lo) 100%);
  border: none;
  box-shadow: 0 2px 5px rgba(0, 0, 0, 0.55);
}

input[type="number"]::-webkit-outer-spin-button,
input[type="number"]::-webkit-inner-spin-button {
  -webkit-appearance: none;
  margin: 0;
}

input[type="number"] {
  -moz-appearance: textfield;
  appearance: textfield;
  width: 100%;
  height: 36px;
  background: var(--obsidian-bay);
  color: var(--ink-ivory);
  border: 1px solid var(--divider-dark);
  border-radius: 3px;
  padding: 4px 6px;
  font-family: var(--font-mono);
  font-size: 0.86rem;
  font-weight: 600;
  font-variant-numeric: tabular-nums;
  text-align: center;
  user-select: text;
  -webkit-user-select: text;
}

input[type="number"]:focus {
  outline: none;
  border-color: var(--ivory-mid);
}

/* Borderless Step & Action Buttons */
.step {
  height: 36px;
  padding: 0;
  background: #292628;
  color: var(--ivory-hi);
  border: none;
  border-radius: 4px;
  font-family: var(--font-mono);
  font-weight: 700;
  font-size: 1rem;
  cursor: pointer;
  transition: background-color 120ms var(--ease-out), color 120ms var(--ease-out), transform 100ms var(--ease-out);
}

.step:active {
  background: var(--ivory-mid);
  color: var(--ink-dark);
  transform: scale(0.95);
}

.cfg-foot {
  display: flex;
  align-items: center;
  justify-content: space-between;
  gap: 16px;
  flex-wrap: wrap;
  padding-top: 14px;
  border-top: 1px solid var(--divider-dark);
}

.cfg-btns {
  display: flex;
  gap: 10px;
  flex: 1;
  min-width: 260px;
  max-width: 440px;
}

.cfg-btns button {
  flex: 1;
  height: 40px;
  padding: 0 16px;
  border: none;
  border-radius: 4px;
  font-family: var(--font-sans);
  font-weight: 700;
  font-size: 0.85rem;
  cursor: pointer;
  transition: filter 120ms var(--ease-out), transform 100ms var(--ease-out);
}

.cfg-btns button:active {
  transform: scale(0.97);
}

.b-apply {
  background: linear-gradient(180deg, var(--ivory-bright) 0%, var(--ivory-lo) 100%);
  color: var(--ink-dark);
}

.b-save {
  background: #1f8a58;
  color: #f0fdf4;
}

.b-rst {
  background: var(--crimson-mid);
  color: var(--ink-ivory);
}

.msg {
  font-size: 0.8rem;
  color: var(--ink-warm);
  flex: 1;
  text-align: right;
  min-width: 200px;
}

/* Hover States gated for Mouse/Trackpad */
@media (hover: hover) and (pointer: fine) {
  .ctrl-btn:hover:not(.pressed) {
    background: linear-gradient(180deg, var(--cap-hover) 0%, #232022 100%);
  }
  .nav-btn:hover:not(.active) {
    background: #373235;
    color: var(--ivory-bright);
  }
  .nav-btn.active:hover {
    background: var(--ivory-bright);
  }
  .pre:hover:not(.on) {
    background: #1f1c1e;
    color: var(--ink-ivory);
  }
  .step:hover {
    background: #373235;
  }
  .cfg-btns button:hover {
    filter: brightness(1.07);
  }
}

/* ==========================================================================
   Responsive Breakpoints
   1) Tablet Landscape (lebar <= 1024px, tinggi > 540px)
   2) Phone Landscape (semua orientasi landscape dengan tinggi <= 540px)
   3) Phone & Tablet Portrait (orientasi portrait <= 900px, atau layar sangat sempit <= 600px)
   ========================================================================== */

/* 1. Tablet Landscape (mis. iPad 1024x768) */
@media (orientation: landscape) and (max-width: 1024px) and (min-height: 541px) {
  .topbar {
    gap: 12px;
    padding: max(8px, env(safe-area-inset-top)) max(14px, env(safe-area-inset-right)) 8px max(14px, env(safe-area-inset-left));
  }

  .pills {
    grid-template-columns: 98px 94px 94px 118px 116px;
  }

  .console-body {
    padding: 14px max(16px, env(safe-area-inset-right)) max(14px, env(safe-area-inset-bottom)) max(16px, env(safe-area-inset-left));
  }

  .drive {
    grid-template-columns: minmax(196px, 25%) minmax(0, 1fr) minmax(196px, 25%);
    gap: 14px;
  }

  .pad-col {
    width: min(116px, 100%);
    height: min(210px, 100%);
  }

  .pad-row {
    width: min(210px, 100%);
    height: min(116px, 100%);
  }
}

/* 2. Phone Landscape (667x375, 800x360, 844x390, 915x412, 932x430, dsb.)
   Single-row topbar + 3-kolom gamepad penuh 100% tinggi layar tanpa terpotong */
@media (orientation: landscape) and (max-height: 540px) {
  .topbar {
    grid-template-columns: 1fr auto 1fr;
    gap: 8px;
    padding: max(5px, env(safe-area-inset-top)) max(10px, env(safe-area-inset-right)) 5px max(10px, env(safe-area-inset-left));
  }

  .brand-name {
    font-size: 0.9rem;
    letter-spacing: 0.04em;
  }

  .pills {
    width: min(492px, calc(100vw - 196px));
    grid-template-columns: minmax(0, 0.96fr) minmax(0, 0.92fr) minmax(0, 0.92fr) minmax(0, 1.14fr) minmax(0, 1.12fr);
  }

  .pill {
    height: 36px;
    padding: 3px 7px;
    gap: 1px;
  }

  .pill-lbl {
    font-size: 0.54rem;
    letter-spacing: 0.07em;
  }

  .pill-val {
    font-size: 0.74rem;
  }

  .nav-btns {
    gap: 6px;
  }

  .nav-btn {
    width: 34px;
    height: 34px;
  }

  .btn-svg {
    width: 17px;
    height: 17px;
  }

  .console-body {
    padding: 8px max(10px, env(safe-area-inset-right)) max(8px, env(safe-area-inset-bottom)) max(10px, env(safe-area-inset-left));
    align-items: stretch;
  }

  .drive {
    height: 100%;
    grid-template-columns: minmax(128px, 24%) minmax(0, 1fr) minmax(156px, 27%);
    gap: 10px;
    align-items: stretch;
  }

  .joycon {
    height: 100%;
    min-height: 0;
    padding: 6px;
  }

  .joycon-left {
    border-radius: 18px 6px 6px 18px;
  }

  .joycon-right {
    border-radius: 6px 18px 18px 6px;
  }

  .faceplate {
    padding: 10px 8px;
    gap: 8px;
    justify-content: space-between;
  }

  .joycon-left .faceplate {
    border-radius: 12px 4px 4px 12px;
  }

  .joycon-right .faceplate {
    border-radius: 4px 12px 12px 4px;
  }

  .pinstripes {
    height: 6px;
    background: linear-gradient(
      180deg,
      #231f1e 0px,
      #231f1e 1.5px,
      transparent 1.5px,
      transparent 4.5px,
      #231f1e 4.5px,
      #231f1e 6px
    );
  }

  .pad-col {
    flex: 1;
    min-height: 0;
    width: min(102px, 100%);
    height: auto;
    max-height: 220px;
    padding: 8px;
    gap: 8px;
    border-radius: 12px;
  }

  .pad-row {
    width: 100%;
    max-width: 212px;
    height: min(106px, 66%);
    min-height: 76px;
    padding: 8px;
    gap: 8px;
    border-radius: 12px;
  }

  .ctrl-btn {
    border-radius: 9px;
  }

  .ico-svg {
    width: 26px;
    height: 26px;
  }

  .center-screen {
    align-self: stretch;
    height: 100%;
    min-height: 0;
  }

  .center-card {
    padding: 14px 18px;
    gap: 24px;
    justify-content: center;
    min-height: 0;
  }

  .screen-section {
    gap: 8px;
  }

  .section-title {
    font-size: 0.62rem;
    letter-spacing: 0.09em;
  }

  .spd-val {
    font-size: 1.3rem;
    min-width: 72px;
  }

  .spd-val small {
    font-size: 0.68rem;
  }

  .spd-slider-row {
    grid-template-columns: 32px 1fr 32px;
    gap: 8px;
  }

  .presets {
    padding: 4px;
    gap: 4px;
  }

  .pre {
    padding: 9px 4px;
    font-size: 0.74rem;
  }

  .dir-badge {
    height: 38px;
    font-size: 0.82rem;
    padding: 0 10px;
  }

  .step {
    height: 32px;
    font-size: 0.9rem;
  }

  /* Config View di HP Landscape */
  .cfg {
    max-width: 100%;
    height: 100%;
    padding: 12px 16px;
    gap: 10px;
  }

  .cfg-header {
    padding-bottom: 8px;
  }

  .cfg-title {
    font-size: 0.92rem;
  }

  .cfg-grid {
    gap: 12px 20px;
    margin: auto 0;
  }

  .row {
    grid-template-columns: 74px 1fr 28px 56px 28px;
    gap: 5px;
    font-size: 0.76rem;
  }

  .row .step {
    height: 28px;
    font-size: 0.86rem;
  }

  input[type="number"] {
    height: 28px;
    font-size: 0.78rem;
    padding: 2px 4px;
  }

  .cfg-foot {
    margin-top: auto;
    padding-top: 10px;
    gap: 10px;
  }

  .cfg-btns {
    min-width: 220px;
    max-width: 360px;
    gap: 8px;
  }

  .cfg-btns button {
    height: 34px;
    font-size: 0.78rem;
    padding: 0 10px;
  }

  .msg {
    font-size: 0.74rem;
    min-width: 160px;
  }
}

/* Penyesuaian ekstra untuk HP Landscape sangat pendek (< 350px saat address bar aktif) */
@media (orientation: landscape) and (max-height: 350px) {
  .topbar {
    padding-top: 4px;
    padding-bottom: 4px;
  }

  .pill {
    height: 32px;
  }

  .nav-btn {
    width: 30px;
    height: 30px;
  }

  .console-body {
    padding-top: 6px;
    padding-bottom: 6px;
  }

  .faceplate {
    padding: 6px;
    gap: 5px;
  }

  .pinstripes {
    height: 4px;
  }

  .center-card {
    padding: 8px 12px;
    gap: 12px;
  }

  .screen-section {
    gap: 5px;
  }

  .pre {
    padding: 6px 4px;
  }

  .step {
    height: 28px;
  }

  .dir-badge {
    height: 30px;
    font-size: 0.76rem;
  }
}

/* 3. Phone & Tablet Portrait (360x740, 375x667, 390x844, 412x915, 430x932, 768x1024)
   Memenuhi penuh 100dvh layar portrait tanpa ruang kosong berlebih atau terpotong */
@media (orientation: portrait) and (max-width: 900px) {
  .topbar {
    grid-template-columns: 1fr auto;
    grid-template-rows: auto auto;
    gap: 8px;
    padding: max(8px, env(safe-area-inset-top)) max(12px, env(safe-area-inset-right)) 8px max(12px, env(safe-area-inset-left));
  }

  .brand-slot {
    grid-column: 1;
    grid-row: 1;
  }

  .brand-name {
    font-size: 1rem;
  }

  .nav-btns {
    grid-column: 2;
    grid-row: 1;
    gap: 6px;
  }

  .nav-btn {
    width: 36px;
    height: 36px;
  }

  .btn-svg {
    width: 18px;
    height: 18px;
  }

  .pills {
    grid-column: 1 / -1;
    grid-row: 2;
    width: 100%;
    grid-template-columns: repeat(6, minmax(0, 1fr));
  }

  .pill {
    grid-column: span 2;
    height: 40px;
    padding: 4px 10px;
    gap: 2px;
    border-bottom: 1px solid var(--divider-dark);
  }

  .pill:nth-child(3) {
    border-right: none;
  }

  .pill:nth-child(4),
  .pill:nth-child(5) {
    grid-column: span 3;
    border-bottom: none;
  }

  .pill-lbl {
    font-size: 0.58rem;
  }

  .pill-val {
    font-size: 0.82rem;
  }

  .console-body {
    padding: 10px max(10px, env(safe-area-inset-right)) max(10px, env(safe-area-inset-bottom)) max(10px, env(safe-area-inset-left));
    align-items: stretch;
  }

  .drive {
    height: 100%;
    min-height: 0;
    grid-template-columns: minmax(0, 1fr) minmax(0, 1fr);
    grid-template-rows: auto minmax(0, 1fr);
    gap: 10px;
    align-items: stretch;
  }

  .center-screen {
    grid-column: 1 / -1;
    order: -1;
    align-self: stretch;
  }

  .center-card {
    padding: 14px 16px;
    gap: 18px;
  }

  .screen-section {
    gap: 8px;
  }

  .spd-val {
    font-size: 1.5rem;
  }

  .spd-slider-row {
    grid-template-columns: 34px 1fr 34px;
    gap: 10px;
  }

  .step {
    height: 34px;
  }

  .pre {
    font-size: 0.76rem;
    padding: 9px 4px;
  }

  .dir-badge {
    height: 40px;
    font-size: 0.86rem;
  }

  .joycon {
    height: 100%;
    min-height: 0;
    padding: 7px;
  }

  .joycon-left {
    border-radius: 18px 6px 6px 18px;
  }

  .joycon-right {
    border-radius: 6px 18px 18px 6px;
  }

  .faceplate {
    padding: 12px 10px;
    gap: 10px;
    justify-content: space-between;
  }

  .joycon-left .faceplate {
    border-radius: 11px 4px 4px 11px;
  }

  .joycon-right .faceplate {
    border-radius: 4px 11px 11px 4px;
  }

  .pad-col {
    flex: 1;
    min-height: 0;
    width: min(116px, 100%);
    height: auto;
    max-height: 224px;
    padding: 10px;
    gap: 10px;
  }

  .pad-row {
    width: 100%;
    max-width: 196px;
    height: min(112px, 56%);
    min-height: 82px;
    padding: 10px;
    gap: 10px;
  }

  .ico-svg {
    width: 28px;
    height: 28px;
  }

  /* Config View di HP Portrait */
  .cfg {
    width: 100%;
    max-width: 100%;
    height: 100%;
    padding: 14px;
    gap: 12px;
    align-self: stretch;
  }

  .cfg-header {
    padding-bottom: 10px;
  }

  .cfg-title {
    font-size: 0.96rem;
  }

  .cfg-grid {
    grid-template-columns: 1fr;
    gap: 10px;
  }

  .row {
    grid-template-columns: 76px 1fr 30px 60px 30px;
    gap: 6px;
    font-size: 0.8rem;
  }

  .row .step {
    height: 32px;
  }

  input[type="number"] {
    height: 32px;
    font-size: 0.82rem;
  }

  .cfg-foot {
    margin-top: auto;
    padding-top: 12px;
    gap: 10px;
  }

  .cfg-btns {
    max-width: 100%;
    min-width: 0;
    width: 100%;
    gap: 8px;
  }

  .cfg-btns button {
    height: 38px;
    font-size: 0.82rem;
    padding: 0 10px;
  }

  .msg {
    text-align: center;
    min-width: 100%;
    font-size: 0.76rem;
  }
}

/* Portrait layar sangat pendek (< 560px) -> izinkan scroll lembut agar tidak pernah terpotong */
@media (orientation: portrait) and (max-height: 560px) {
  html,
  body {
    overflow-y: auto;
  }

  .app,
  .console-shell {
    height: auto;
    min-height: 100dvh;
  }

  .joycon {
    min-height: 210px;
  }
}

@media (prefers-reduced-motion: reduce) {
  * {
    transition-duration: 0.01ms !important;
  }
}
</style>
</head>
<body>
  <div class="app">
    <main class="console-shell" aria-label="충파-10 Web Controller">
      <!-- Top Matte-Obsidian Rail: Plain Title (Left) | Dead-Center Fixed Telemetry | Icon Controls (Right) -->
      <header class="topbar">
        <div class="brand-slot">
          <span class="brand-name">충파-10</span>
        </div>

        <!-- Dead-Center Fixed 5-Slot Telemetry Bar: zero layout shift saat nilai berubah -->
        <div class="pills" role="status" aria-live="off">
          <div class="pill">
            <span class="pill-lbl">WS</span>
            <b id="ws" class="pill-val err">Offline</b>
          </div>
          <div class="pill">
            <span class="pill-lbl">SUDUT</span>
            <span class="pill-val"><b id="ang">0.00</b>&deg;</span>
          </div>
          <div class="pill">
            <span class="pill-lbl">TARGET</span>
            <span class="pill-val"><b id="tgt">0.00</b>&deg;</span>
          </div>
          <div class="pill">
            <span class="pill-lbl">PWM L/R</span>
            <b id="pwm" class="pill-val">0/0</b>
          </div>
          <div class="pill">
            <span class="pill-lbl">STATUS</span>
            <b id="st" class="pill-val">STOP</b>
          </div>
        </div>

        <!-- Icon-only Action Controls (Konfigurasi & Fullscreen) -->
        <div class="nav-btns">
          <button id="btnMode" class="nav-btn" type="button" title="Konfigurasi" aria-label="Konfigurasi" onclick="toggleConfig()">
            <svg class="btn-svg" viewBox="0 0 24 24" aria-hidden="true">
              <circle cx="12" cy="12" r="3"></circle>
              <path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 0 1-4 0v-.09a1.65 1.65 0 0 0-1-1.51 1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 0 1 0-4h.09a1.65 1.65 0 0 0 1.51-1 1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06a1.65 1.65 0 0 0 1.82.33h.08a1.65 1.65 0 0 0 1-1.51V3a2 2 0 0 1 4 0v.09a1.65 1.65 0 0 0 1 1.51h.08a1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82v.08a1.65 1.65 0 0 0 1.51 1H21a2 2 0 0 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1z"></path>
            </svg>
          </button>
          <button class="nav-btn sub" type="button" title="Layar Penuh" aria-label="Layar Penuh" onclick="goLandscape()">
            <svg class="btn-svg" viewBox="0 0 24 24" aria-hidden="true">
              <path d="M8 3H5a2 2 0 0 0-2 2v3m18 0V5a2 2 0 0 0-2-2h-3m0 18h3a2 2 0 0 0 2-2v-3M3 16v3a2 2 0 0 0 2 2h3"></path>
            </svg>
          </button>
        </div>
      </header>

      <!-- Full-Screen Crimson Body -->
      <div class="console-body">
        <!-- VIEW 1: GAMEPAD COCKPIT -->
        <section id="viewDrive" class="drive" aria-label="Panel Kendali Gamepad">
          <!-- Left Wing: Kontrol Maju / Mundur (Vertikal, ringkas & proporsional) -->
          <div class="joycon joycon-left">
            <div class="faceplate">
              <div class="pinstripes" aria-hidden="true"></div>
              <div class="pad-col">
                <button class="ctrl-btn" type="button" data-dir="fwd" aria-label="Maju">
                  <svg class="ico-svg" viewBox="0 0 24 24" aria-hidden="true">
                    <path d="M12 5L4.5 15.5h15L12 5z"></path>
                  </svg>
                </button>
                <button class="ctrl-btn" type="button" data-dir="back" aria-label="Mundur">
                  <svg class="ico-svg" viewBox="0 0 24 24" aria-hidden="true">
                    <path d="M12 19L4.5 8.5h15L12 19z"></path>
                  </svg>
                </button>
              </div>
              <div class="pinstripes" aria-hidden="true"></div>
            </div>
          </div>

          <!-- Center Instrument Box: Kelajuan + Preset + Status Arah (Proporsional tanpa ruang kosong berlebih) -->
          <div class="center-screen">
            <div class="center-card">
              <div class="screen-section speed-section">
                <div class="spd-head">
                  <span class="section-title">KELAJUAN KONTROL</span>
                  <span class="spd-val"><span id="spdLabel">60</span> <small>PWM</small></span>
                </div>
                <div class="spd-slider-row">
                  <button class="step" type="button" aria-label="Kurangi kelajuan" onclick="setSpeed(curSpeed-5)">&minus;</button>
                  <input id="spdQuick" type="range" min="20" max="95" step="5" value="60" aria-label="Kelajuan kontrol" oninput="setSpeed(this.value)">
                  <button class="step" type="button" aria-label="Tambah kelajuan" onclick="setSpeed(curSpeed+5)">+</button>
                </div>
              </div>

              <div class="screen-section preset-section">
                <span class="section-title">PRESET KECEPATAN</span>
                <div class="presets">
                  <button class="pre" id="pre40" type="button" onclick="setSpeed(40)">Pelan (40)</button>
                  <button class="pre on" id="pre60" type="button" onclick="setSpeed(60)">Sedang (60)</button>
                  <button class="pre" id="pre80" type="button" onclick="setSpeed(80)">Cepat (80)</button>
                </div>
              </div>

              <div class="screen-section direction-section">
                <span class="section-title">VEKTOR GERAK</span>
                <div id="dirState" class="dir-badge">ARAH: DIAM</div>
              </div>
            </div>
          </div>

          <!-- Right Wing: Kontrol Kiri / Kanan (Horizontal, ringkas & simetris) -->
          <div class="joycon joycon-right">
            <div class="faceplate">
              <div class="pinstripes" aria-hidden="true"></div>
              <div class="pad-row">
                <button class="ctrl-btn" type="button" data-dir="left" aria-label="Kiri">
                  <svg class="ico-svg" viewBox="0 0 24 24" aria-hidden="true">
                    <path d="M5 12l10.5-7.5v15L5 12z"></path>
                  </svg>
                </button>
                <button class="ctrl-btn" type="button" data-dir="right" aria-label="Kanan">
                  <svg class="ico-svg" viewBox="0 0 24 24" aria-hidden="true">
                    <path d="M19 12L8.5 4.5v15L19 12z"></path>
                  </svg>
                </button>
              </div>
              <div class="pinstripes" aria-hidden="true"></div>
            </div>
          </div>
        </section>

        <!-- VIEW 2: COMPACT 2-COLUMN CONFIGURATION PANEL -->
        <section id="viewCfg" class="cfg" aria-label="Panel Konfigurasi PID">
          <div class="cfg-header">
            <h1 class="cfg-title">Tuning Parameter PID &amp; Motor</h1>
          </div>

          <div class="cfg-grid">
            <div class="row">
              <label for="n_t">Target (&deg;)</label>
              <input id="r_t" type="range" min="-15" max="15" step="0.1" aria-label="Slider Target">
              <button class="step" type="button" onclick="nudge('t',-0.1)">&minus;</button>
              <input id="n_t" type="number" inputmode="decimal" step="0.1">
              <button class="step" type="button" onclick="nudge('t',0.1)">+</button>
            </div>
            <div class="row">
              <label for="n_b">PWM Base</label>
              <input id="r_b" type="range" min="0" max="120" step="1" aria-label="Slider PWM Base">
              <button class="step" type="button" onclick="nudge('b',-1)">&minus;</button>
              <input id="n_b" type="number" inputmode="numeric" step="1">
              <button class="step" type="button" onclick="nudge('b',1)">+</button>
            </div>
            <div class="row">
              <label for="n_p">Kp</label>
              <input id="r_p" type="range" min="0" max="80" step="0.5" aria-label="Slider Kp">
              <button class="step" type="button" onclick="nudge('p',-0.5)">&minus;</button>
              <input id="n_p" type="number" inputmode="decimal" step="0.5">
              <button class="step" type="button" onclick="nudge('p',0.5)">+</button>
            </div>
            <div class="row">
              <label for="n_k">Kt Trim</label>
              <input id="r_k" type="range" min="0" max="80" step="1" aria-label="Slider Kt Trim">
              <button class="step" type="button" onclick="nudge('k',-1)">&minus;</button>
              <input id="n_k" type="number" inputmode="decimal" step="1">
              <button class="step" type="button" onclick="nudge('k',1)">+</button>
            </div>
            <div class="row">
              <label for="n_i">Ki</label>
              <input id="r_i" type="range" min="0" max="400" step="5" aria-label="Slider Ki">
              <button class="step" type="button" onclick="nudge('i',-5)">&minus;</button>
              <input id="n_i" type="number" inputmode="decimal" step="5">
              <button class="step" type="button" onclick="nudge('i',5)">+</button>
            </div>
            <div class="row">
              <label for="n_m">L/R Trim</label>
              <input id="r_m" type="range" min="-35" max="35" step="1" aria-label="Slider L/R Trim">
              <button class="step" type="button" onclick="nudge('m',-1)">&minus;</button>
              <input id="n_m" type="number" inputmode="decimal" step="1">
              <button class="step" type="button" onclick="nudge('m',1)">+</button>
            </div>
            <div class="row">
              <label for="n_d">Kd</label>
              <input id="r_d" type="range" min="0" max="5" step="0.05" aria-label="Slider Kd">
              <button class="step" type="button" onclick="nudge('d',-0.05)">&minus;</button>
              <input id="n_d" type="number" inputmode="decimal" step="0.05">
              <button class="step" type="button" onclick="nudge('d',0.05)">+</button>
            </div>
            <div class="row">
              <label for="n_v">Kelajuan</label>
              <input id="r_v" type="range" min="20" max="95" step="5" aria-label="Slider Kelajuan">
              <button class="step" type="button" onclick="nudge('v',-5)">&minus;</button>
              <input id="n_v" type="number" inputmode="numeric" step="5">
              <button class="step" type="button" onclick="nudge('v',5)">+</button>
            </div>
          </div>

          <div class="cfg-foot">
            <div class="cfg-btns">
              <button class="b-apply" type="button" onclick="sendPid(true)">Apply</button>
              <button class="b-save" type="button" onclick="wsSend('S');flashMsg('Tersimpan ke Flash ESP32!')">Save Flash</button>
              <button class="b-rst" type="button" onclick="wsSend('R');flashMsg('Reset ke default config.h')">Reset</button>
            </div>
            <div id="msg" class="msg">Siap Tuning</div>
          </div>
        </section>
      </div>
    </main>
  </div>

  <script>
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
</script>
</body>
</html>
)rawliteral";
