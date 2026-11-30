#pragma once

static const char EVDCTRL_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Enkelvoud Dashboard</title>
  <style>
    :root {
      --text-main: #fff;
      --text-muted: #cbd5e1;
      --accent-primary: #00d2ff;
      --accent-secondary: #8e2de2;
      --glass-bg: linear-gradient(135deg, rgba(255,255,255,0.12) 0%, rgba(255,255,255,0.02) 100%);
      --glass-border-light: rgba(255,255,255,0.3);
      --glass-border-dim: rgba(255,255,255,0.05);
      --danger: #ef4444;
      --success: #10b981;
      --warn: #fbbf24;
    }
    * { margin: 0; padding: 0; box-sizing: border-box; font-family: 'Inter', sans-serif; }

    #top-loading-bar {
      position: fixed; top: 0; left: 0; right: 0; height: 3px;
      background: linear-gradient(90deg, #00d2ff, #8e2de2);
      box-shadow: 0 0 8px rgba(0,210,255,0.6);
      transform-origin: left center; transform: scaleX(0);
      opacity: 0; transition: transform .25s ease, opacity .3s ease;
      z-index: 9999; pointer-events: none;
    }
    #top-loading-bar.active { opacity: 1; transform: scaleX(0.3); transition: transform .1s ease, opacity .1s ease; }
    #top-loading-bar.done   { opacity: 0; transform: scaleX(1); transition: transform .2s ease, opacity .3s ease .2s; }

    body {
      background-color: #050510; color: var(--text-main);
      min-height: 100vh; display: flex; justify-content: center; align-items: flex-start;
      overflow-x: hidden; overflow-y: auto; -webkit-overflow-scrolling: touch;
      position: relative; padding: 20px;
    }

    .galaxy-bg { position: fixed; top: 0; left: 0; width: 100vw; height: 100vh; overflow: hidden; z-index: 1; pointer-events: none; }
    .orb { position: absolute; border-radius: 50%; filter: blur(70px); opacity: 0.75; will-change: transform; }
    .orb-1 { width: 400px; height: 400px; background: #4a00e0; top: -100px; left: -100px; animation: float-a 18s infinite ease-in-out alternate; }
    .orb-2 { width: 500px; height: 500px; background: #8e2de2; bottom: -150px; right: -100px; animation: float-b 22s infinite ease-in-out alternate; animation-delay: -6s; }
    .orb-3 { width: 300px; height: 300px; background: #00d2ff; top: 40%; left: 45%; animation: float-c 15s infinite ease-in-out alternate; animation-delay: -9s; }
    @keyframes float-a { 0%{transform:translate(0,0) scale(1);} 50%{transform:translate(120px,-90px) scale(1.15);} 100%{transform:translate(-40px,60px) scale(.95);} }
    @keyframes float-b { 0%{transform:translate(0,0) scale(1);} 50%{transform:translate(-140px,80px) scale(1.1);} 100%{transform:translate(60px,-40px) scale(.9);} }
    @keyframes float-c { 0%{transform:translate(-50%,-50%) scale(1);} 50%{transform:translate(calc(-50% + 100px),calc(-50% - 70px)) scale(1.2);} 100%{transform:translate(calc(-50% - 50px),calc(-50% + 50px)) scale(.85);} }

    .stars, .stars::before, .stars::after { position: absolute; inset: 0; background-repeat: repeat; animation: twinkle 3.6s infinite ease-in-out; }
    .stars { background-image: radial-gradient(1px 1px at 20px 30px,#fff,transparent), radial-gradient(1px 1px at 40px 70px,#fff,transparent), radial-gradient(1.5px 1.5px at 90px 40px,#fff,transparent); background-size: 200px 200px; opacity:.55; }
    .stars::before { content:''; background-image: radial-gradient(1.5px 1.5px at 50px 160px,#fff,transparent), radial-gradient(1px 1px at 130px 80px,#fff,transparent), radial-gradient(2px 2px at 160px 120px,#fff,transparent); background-size: 250px 250px; opacity:.35; animation-duration: 5.2s; animation-delay: -1.4s; }
    .stars::after { content:''; background-image: radial-gradient(1px 1px at 15px 90px,#fff,transparent), radial-gradient(1px 1px at 110px 20px,#fff,transparent), radial-gradient(1.5px 1.5px at 70px 200px,#fff,transparent); background-size: 180px 180px; opacity:.45; animation-duration: 6.5s; animation-delay: -3.1s; }
    @keyframes twinkle { 0%,100%{opacity:.2;} 50%{opacity:.85;} }

    .dashboard-container {
      position: relative; z-index: 10; width: 100%; max-width: 900px;
      background: var(--glass-bg);
      backdrop-filter: blur(20px) saturate(180%); -webkit-backdrop-filter: blur(20px) saturate(180%);
      border-radius: 24px;
      border-top: 1px solid var(--glass-border-light); border-left: 1px solid var(--glass-border-light);
      border-bottom: 1px solid var(--glass-border-dim); border-right: 1px solid var(--glass-border-dim);
      box-shadow: 0 25px 50px rgba(0,0,0,0.5), inset 0 0 15px rgba(255,255,255,0.05);
      overflow: clip; display: flex; flex-direction: column; margin: 20px 0;
    }

    .top-bar { display: flex; align-items: center; padding: 14px 30px 6px; gap: 14px; flex-wrap: wrap; }
    .brand { flex: 0 0 auto; min-width: 0; }
    .page-title { font-size: 1.6rem; font-weight: 700; letter-spacing: 0.5px; background: linear-gradient(to right,#00d2ff,#8e2de2); -webkit-background-clip: text; -webkit-text-fill-color: transparent; text-shadow: 0 2px 10px rgba(0,210,255,0.3); }
    .page-title { cursor: pointer; user-select: none; display: flex; align-items: center; gap: 8px; }
    .page-title svg { color: var(--text-muted); opacity: .5; transition: opacity .2s, color .2s; fill: currentColor; }
    .page-title:hover svg { opacity: 1 !important; color: #fff; }

    .menu-bar { display: flex; gap: 10px; align-items: center; flex-wrap: wrap; flex: 1 1 auto; padding: 0; }
    .nav-btn { background: rgba(255,255,255,0.03); border: 1px solid rgba(255,255,255,0.1); color: var(--text-muted); padding: 10px 20px; border-radius: 30px; font-size: .9rem; font-weight: 500; cursor: pointer; transition: all .3s ease; display: flex; align-items: center; gap: 8px; backdrop-filter: blur(5px); }
    .nav-btn:hover { background: rgba(255,255,255,0.1); color: var(--text-main); }
    .nav-btn.active { background: linear-gradient(135deg, rgba(255,255,255,0.2), rgba(255,255,255,0.05)); color: #fff; border-top: 1px solid rgba(255,255,255,0.6); border-left: 1px solid rgba(255,255,255,0.6); box-shadow: 0 0 15px rgba(142,45,226,0.4); text-shadow: 0 1px 5px rgba(0,210,255,0.5); }
    .nav-btn-primary { background: linear-gradient(135deg, rgba(0,210,255,0.35), rgba(142,45,226,0.35)); color: #fff; border-color: rgba(255,255,255,0.28); box-shadow: 0 0 12px rgba(0,210,255,0.3); }
    .nav-btn-primary:hover { background: linear-gradient(135deg, rgba(0,210,255,0.55), rgba(142,45,226,0.55)); }

    .tab-content { display: none; padding: 24px 30px; animation: fadeIn 0.4s ease forwards; }
    .tab-content.active { display: block; }
    @keyframes fadeIn { from{opacity:0; transform:translateY(10px);} to{opacity:1; transform:translateY(0);} }

    .section-title { font-size: 1.2rem; margin-bottom: 20px; font-weight: 600; letter-spacing: .5px; background: linear-gradient(to right,#00d2ff,#8e2de2); -webkit-background-clip: text; -webkit-text-fill-color: transparent; text-shadow: 0 2px 10px rgba(0,210,255,0.2); }

    .grid-2 { display: grid; grid-template-columns: 1fr 1fr; gap: 20px; }
    .control-card { background: rgba(255,255,255,0.03); border: 1px solid rgba(255,255,255,0.1); border-top: 1px solid rgba(255,255,255,0.2); border-radius: 16px; padding: 20px; box-shadow: inset 0 2px 10px rgba(255,255,255,0.02); }
    .data-label { font-size: 0.8rem; color: var(--text-muted); text-transform: uppercase; letter-spacing: 1px; margin-bottom: 8px; }
    .data-value { font-size: 1.4rem; font-weight: 600; text-shadow: 0 1px 5px rgba(0,0,0,0.5); }
    .muted { color: var(--text-muted); font-size: 0.85rem; }

    .checkbox { display: flex; gap: 10px; align-items: center; cursor: pointer; }
    .checkbox input[type=checkbox] { width: 18px; height: 18px; accent-color: var(--accent-primary); flex: 0 0 auto; margin: 0; }
    .check { display: flex; align-items: center; gap: 10px; min-height: 44px; cursor: pointer; }
    .check input[type=checkbox] { width: 20px; height: 20px; accent-color: var(--accent-primary); flex: 0 0 auto; }

    .btn { background: rgba(255,255,255,0.05); border: 1px solid rgba(255,255,255,0.2); color: var(--text-main); padding: 10px 18px; border-radius: 8px; font: inherit; font-size: .92rem; font-weight: 600; cursor: pointer; min-height: 44px; transition: all .2s ease; text-decoration: none; display: inline-block; }
    .btn:hover { background: rgba(255,255,255,0.15); }
    .btn:active { transform: translateY(1px); }
    .btn:disabled { opacity: .5; cursor: default; }
    .btn-sm { padding: 8px 14px; font-size: .85rem; min-height: 38px; }

    .grid { display: grid; grid-template-columns: 1fr; gap: 20px; }
    @media (min-width: 720px) { .grid { grid-template-columns: 1fr 1fr; gap: 20px; } .grid.single { grid-template-columns: 1fr; } }

    .field { margin-top: 14px; }
    .field:first-child { margin-top: 0; }
    .field > label { display: block; color: var(--text-muted); font-size: .82rem; margin-bottom: 6px; text-transform: uppercase; letter-spacing: .5px; }
    input[type=text], input[type=password], input[type=number] {
      width: 100%; padding: 11px 12px; background: rgba(0,0,0,.42); border: 1px solid rgba(255,255,255,0.12);
      border-radius: 10px; color: var(--text-main); font: inherit; font-size: 16px; min-height: 44px; transition: all .2s ease;
    }
    input[type=text]:focus, input[type=password]:focus, input[type=number]:focus { outline: none; border-color: var(--accent-primary); box-shadow: 0 0 0 3px rgba(0,210,255,.18); }

    .btn-glass { background: rgba(255,255,255,0.05); border: 1px solid rgba(255,255,255,0.2); color: var(--text-main); padding: 8px 16px; border-radius: 8px; cursor: pointer; text-decoration: none; display: inline-block; }
    .btn-glass:hover { background: rgba(255,255,255,0.15); }
    .btn-glass:disabled { opacity: .4; cursor: not-allowed; }
    .btn-mute-active { background: var(--danger) !important; border-color: var(--danger) !important; color: #fff !important; box-shadow: 0 0 10px var(--danger); }

    /* ---- Zones controls (quiet mode) ---------------------------------- */
    .zones-controls { padding: 16px 30px 4px; display: flex; flex-direction: column; gap: 14px; }
    .zones-volume-row { display: flex; gap: 12px; align-items: center; }

    .mode-select {
      appearance: none; -webkit-appearance: none;
      background: rgba(255,255,255,0.06); border: 1px solid rgba(255,255,255,0.14);
      color: var(--text-main); padding: 8px 30px 8px 14px; border-radius: 20px;
      font-size: .82rem; font-weight: 600; cursor: pointer; line-height: 1.2;
      background-image: url("data:image/svg+xml;utf8,<svg xmlns='http://www.w3.org/2000/svg' width='10' height='6' viewBox='0 0 10 6'><path d='M0 0l5 6 5-6z' fill='%23cbd5e1'/></svg>");
      background-repeat: no-repeat; background-position: right 11px center;
    }
    .mode-select:focus { outline: none; border-color: var(--accent-primary); }
    .mode-select option { background:#111116; color:#f6f6f8; }

    /* [zone-action-bar] PC parity: pill buttons with inline icons. */
    .zone-action-bar { display: flex; gap: 10px; align-items: center; margin: 2px 0 14px; flex-wrap: nowrap; padding: 0 30px; }
    .zone-action-bar .btn-glass { display: inline-flex; align-items: center; gap: 8px; }
    .zone-action-bar .btn-glass.active { background: rgba(255,255,255,0.16); border-color: rgba(255,255,255,0.28); color: #fff; }
    .zone-action-bar .btn-glass svg { flex: 0 0 auto; }
    .zone-action-bar .btn-glass svg { width: 17px; height: 17px; stroke: currentColor; fill: none; stroke-width: 1.6; stroke-linecap: round; stroke-linejoin: round; }
    /* [press-state] Press feedback belongs to the pill that was pressed. The
       old hover rule also fired on touch (the finger sits on the button for
       the whole press), so a held EQ / Quiet / Mute all was left painted by
       :hover and looked unresponsive. Press is its own state now, hover only
       applies on devices that really hover, and touch-action stops the WebView
       from turning a tap into a scroll gesture (which swallows the click). */
    .zone-action-bar .btn-glass { touch-action: manipulation; -webkit-tap-highlight-color: transparent; user-select: none; -webkit-user-select: none; }
    .zone-action-bar .btn-glass:active, .zone-action-bar .btn-glass.is-pressed { background: rgba(255,255,255,0.22); border-color: rgba(255,255,255,0.34); transform: scale(.97); }
    @media (hover: hover) and (pointer: fine) {
      .zone-action-bar .btn-glass:hover { background: rgba(255,255,255,0.12); }
    }
    /* [active-pill] A pill that is ON must be obvious at arm's length: Quiet
       Mode and an enabled equalizer turn green with a glow, not a faint grey
       tint. Placed after the :active/.is-pressed rules so a press on an
       already-on pill still reads as a press. */
    .zone-action-bar .btn-glass.active {
      background: rgba(16,185,129,0.22);
      border-color: rgba(16,185,129,0.75);
      color: #7cf2c2;
      box-shadow: 0 0 0 1px rgba(16,185,129,0.35) inset, 0 0 12px rgba(16,185,129,0.35);
      font-weight: 650;
    }
    .zone-action-bar .btn-glass.active svg { stroke: #7cf2c2; }
    /* Equalizer panel: the band sliders need a visible thumb on a phone. */
    .eq-slider { -webkit-appearance: none; appearance: none; background: transparent; }
    .eq-slider::-webkit-slider-runnable-track { width: 6px; background: rgba(255,255,255,0.18); border-radius: 3px; }
    .eq-slider::-webkit-slider-thumb { -webkit-appearance: none; width: 20px; height: 20px; border-radius: 50%; background: #8e2de2; border: 2px solid #fff; margin-left: -7px; }
    .eq-slider::-moz-range-thumb { width: 20px; height: 20px; border-radius: 50%; background: #8e2de2; border: 2px solid #fff; }
    /* [button-tones] A soft outline marks "on" - no hard glow.
       EQ is green, Quiet and Mute all are red because they take sound away. */
    #eqToggleBtn.active, #eqBtn.active {
      background: rgba(16,185,129,0.10);
      border-color: rgba(16,185,129,0.55);
      color: #7cf2c2;
      box-shadow: 0 0 10px rgba(16,185,129,0.22);
    }
    #quietAllBtn.active, #muteAllBtn.active {
      background: rgba(239,68,68,0.12);
      border-color: rgba(239,68,68,0.55);
      color: #fca5a5;
      box-shadow: 0 0 10px rgba(239,68,68,0.22);
    }
    /* [pill-row-fits-phone] One row, never a wrapped second line: the four
       pills divide the bar evenly and shrink their padding, icon and label
       with the viewport. Below 420 px the label font drops far enough that
       "Add Room" and "Mute all" still fit next to each other, which is what
       the wrapped row looked like it was trying to do before. */
    /* [layout-parity] Compact pills, left aligned, exactly like the PC
       dashboard. They no longer stretch across the bar; on a narrow phone
       the row may wrap rather than squeeze the labels. */
    .zone-action-bar { flex-wrap: wrap; padding: 0; }
    .zone-action-bar .btn-glass { flex: 0 0 auto; white-space: nowrap; }
    /* EQ preset selector, shared vocabulary with the PC dashboard. */
    #eqPresetSelect {
      background: rgba(0,0,0,0.35); border: 1px solid var(--hair);
      border-radius: 10px; color: var(--text-main);
      padding: 7px 10px; font: inherit; font-size: .8rem; min-height: 34px;
    }
    #eqPresetSelect:focus { outline: none; border-color: var(--accent-primary); }
    /* [source-is-input-selector] BT / USB / AUX pills, PC pill styling. */
    .zone-toolbar { display: flex; justify-content: space-between; align-items: center; margin-bottom: 20px; }
    .zone-toolbar .section-title { margin: 0; }
    .zone-container { display: grid; grid-template-columns: repeat(auto-fill, minmax(260px, 1fr)); gap: 20px; }
    .zone-box { background: rgba(255,255,255,0.04); border: 1px solid rgba(255,255,255,0.1); border-radius: 16px; padding: 18px; min-height: 200px; display: flex; flex-direction: column; transition: all 0.3s ease; }
    .zone-box.drag-over { border-color: var(--accent-primary); background: rgba(0,210,255,0.08); }
    .zone-header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 12px; border-bottom: 1px solid rgba(255,255,255,0.1); padding-bottom: 8px; gap: 6px; }
    .zone-header input { background: transparent; border: none; color: #fff; font-size: 1.1rem; font-weight: 600; width: 60%; }
    .zone-header input:focus { outline: 1px solid var(--accent-primary); border-radius: 4px; padding: 2px; }
    /* [zone-header-controls] Volume and mute sit between the room name and
       Del, so a room reads left to right: name | volume | mute | Del. */
    .zone-hdr-ctl { display: flex; align-items: center; gap: 6px; flex: 0 0 auto; }
    .zone-header .zone-vol { width: 72px; flex: 0 0 auto; }
    .zone-header .zone-vol::-webkit-slider-thumb { width: 12px; height: 12px; }
    .zone-vol-val { font-size: .7rem; color: var(--text-muted); font-variant-numeric: tabular-nums; min-width: 30px; text-align: right; }
    .zone-header .zone-mute-btn { width: 30px; height: 30px; padding: 0; border-radius: 10px; display: inline-flex; align-items: center; justify-content: center; }
    .zone-header .zone-mute-btn svg { width: 15px; height: 15px; stroke: currentColor; fill: none; stroke-width: 1.8; stroke-linecap: round; stroke-linejoin: round; }
    .zone-header .zone-mute-btn .ico-off { display: none; }
    .zone-header .zone-mute-btn.btn-mute-active .ico-on { display: none; }
    .zone-header .zone-mute-btn.btn-mute-active .ico-off { display: block; }
    .zone-header .zone-del-btn { padding: 4px 9px; font-size: .72rem; border-color: rgba(255,107,129,.55); color: var(--danger); }
    .zone-header .zone-del-btn:hover { border-color: rgba(255,107,129,.9); }

    /* [node-chip-line] One thin row per node, reading left to right as
       name | IP | latency | version - identical to the PC dashboard. The gear
       and the move/remove buttons stay on the right. */
    .node-chip { background: rgba(255,255,255,0.08); border: 1px solid rgba(255,255,255,0.15); border-radius: 10px; padding: 5px 8px; margin-bottom: 6px; cursor: grab; transition: background 0.2s; display: flex; justify-content: space-between; align-items: center; gap: 8px; }
    .node-chip:active { cursor: grabbing; }
    .node-chip:hover { background: rgba(255,255,255,0.12); }
    .node-meta { display: flex; align-items: baseline; gap: 7px; min-width: 0; font-size: 0.78rem; line-height: 1.5; white-space: nowrap; overflow: hidden; }
    .node-meta strong { font-weight: 600; font-size: 0.8rem; color: var(--text-main); overflow: hidden; text-overflow: ellipsis; }
    .node-meta .node-sep { color: rgba(255,255,255,0.22); }
    .node-ip { color: var(--text-muted); font-variant-numeric: tabular-nums; display: none; }
    .node-chip:hover .node-ip { display: inline; }
    .node-sep-ip { display: none; }
    .node-chip:hover .node-sep-ip { display: inline; }
    .node-lat { color: var(--text-muted); font-variant-numeric: tabular-nums; min-width: 42px; }
    .node-lat.warn { color: #ffb020; }
    .node-lat.bad  { color: var(--danger); }
    .node-ver { color: var(--text-muted); font-size: 0.72rem; }
    .gear { flex: 0 0 auto; width: 26px; height: 26px; border-radius: 50%; display: flex; align-items: center; justify-content: center; background: rgba(255,255,255,0.06); border: 1px solid rgba(255,255,255,0.15); color: var(--accent-primary); font-size: 0.95rem; text-decoration: none; cursor: pointer; transition: all 0.2s; }
    .gear:hover { background: rgba(0,210,255,0.15); color: #fff; transform: scale(1.08); }
    .node-chip.offline { opacity: 0.5; filter: grayscale(0.75); }
    .node-chip.offline:hover { background: rgba(255,255,255,0.06); transform: none; }
    .node-chip.offline .node-meta strong { font-weight: 500; }
    .gear.disabled, .node-chip.offline .gear { pointer-events: none; cursor: not-allowed; opacity: 0.35; color: var(--text-muted); background: rgba(255,255,255,0.03); border-color: rgba(255,255,255,0.08); transform: none; }

    /* ---- Sub-tabs inside Advanced ------------------------------------- */
    .sub-tab-bar { display: flex; gap: 6px; margin-bottom: 20px; flex-wrap: wrap; padding: 4px; background: rgba(0,0,0,0.25); border-radius: 30px; border: 1px solid rgba(255,255,255,0.08); }
    .sub-tab-btn { background: transparent; border: 1px solid transparent; color: var(--text-muted); padding: 8px 18px; border-radius: 24px; font-size: .85rem; font-weight: 600; cursor: pointer; transition: all .2s ease; }
    .sub-tab-btn:hover { color: var(--text-main); }
    .sub-tab-btn.active { background: linear-gradient(135deg, rgba(0,210,255,0.28), rgba(142,45,226,0.28)); color: #fff; border-color: rgba(255,255,255,0.2); box-shadow: 0 0 10px rgba(0,210,255,0.2); }
    .sub-panel { display: none; }
    .sub-panel.active { display: block; animation: fadeIn 0.3s ease forwards; }

    /* ---- Compact telemetry pills (Advanced > Status) ------------------ */
    .telemetry-bar { display: flex; flex-wrap: wrap; gap: 6px; margin-bottom: 16px; }
    .tel-pill { background: rgba(255,255,255,0.05); border: 1px solid rgba(255,255,255,0.1); border-radius: 10px; padding: 6px 12px; font-size: .78rem; color: var(--text-muted); font-variant-numeric: tabular-nums; }
    .tel-pill b { color: var(--text-main); font-weight: 700; margin-right: 4px; }
    .tel-pill.warn b { color: var(--warn); }
    .tel-pill.crit b { color: var(--danger); }

    /* [pills-in-header] Load pills sit under the server name in the top bar. */
    #header-stat-row { margin: 6px 0 0; gap: 6px; }
    #header-stat-row .stat-pill { padding: 3px 9px; font-size: 0.68rem; }
    /* [link-wire-health] one row per wire in the link popup */
    #link-pill { cursor: pointer; }
    /* [wire-grid] A grid keeps the four columns aligned and lets only the
       detail text wrap inside its own cell - the flex version dropped the
       detail onto a new line under the name. */
    .wire-row { display: grid; grid-template-columns: 18px 92px 200px 1fr;
      gap: 10px; align-items: baseline; padding: 7px 0;
      border-bottom: 1px solid var(--hair); font-size: .85rem; }
    .wire-row:last-child { border-bottom: 0; }
    .wire-dot { text-align: center; font-weight: 700; }
    .wire-dot.ok  { color: var(--success); }
    .wire-dot.bad { color: var(--danger); }
    .wire-dot.unknown { color: var(--warn); }
    .wire-name { font-weight: 600; white-space: nowrap; }
    .wire-pins { color: var(--text-muted); font-variant-numeric: tabular-nums;
      white-space: nowrap; }
    .wire-detail { color: var(--text-muted); font-size: .78rem; }
    @media (max-width: 560px) {
      .wire-row { grid-template-columns: 18px 1fr; }
      .wire-pins { grid-column: 2; }
      .wire-detail { grid-column: 2; }
    }

    /* ---- Stat pills row (CPU/RAM/PSRAM) ------------------------------ */
    .stat-row { display: flex; gap: 8px; flex-wrap: wrap; margin-bottom: 16px; }
    .stat-pill { background: rgba(255,255,255,0.06); border: 1px solid rgba(255,255,255,0.12); color: var(--text-muted); padding: 4px 12px; border-radius: 12px; font-size: .72rem; font-weight: 600; font-variant-numeric: tabular-nums; letter-spacing: .5px; white-space: nowrap; }
    .stat-pill.warn { color: var(--warn); border-color: rgba(251,191,36,0.4); }
    .stat-pill.crit { color: var(--danger); border-color: rgba(239,68,68,0.5); }

    /* ---- Encoding section ---------------------------------------------- */
    .enc-card { background: rgba(255,255,255,0.03); border: 1px solid rgba(255,255,255,0.1); border-top: 1px solid rgba(255,255,255,0.2); border-radius: 16px; padding: 20px; margin-bottom: 20px; }
    .enc-card h3 { font-size: 1rem; margin-bottom: 12px; color: var(--text-main); font-weight: 600; }
    .enc-target-row { display: flex; align-items: center; gap: 14px; padding: 6px 0 12px; border-bottom: 1px solid rgba(255,255,255,0.08); margin-bottom: 12px; }
    .enc-target-row .enc-label { font-size: .85rem; color: var(--text-muted); white-space: nowrap; }
    .enc-target-row input[type=range] { flex: 1 1 auto; -webkit-appearance: none; height: 6px; background: rgba(255,255,255,0.2); border-radius: 3px; outline: none; }
    .enc-target-row input[type=range]::-webkit-slider-thumb { -webkit-appearance: none; width: 18px; height: 18px; border-radius: 50%; background: #fff; cursor: pointer; border: 2px solid var(--accent-secondary); box-shadow: 0 0 15px rgba(0,210,255,0.8); }
    .enc-target-row .enc-target-val { font-size: 1rem; font-weight: 700; color: var(--accent-primary); font-variant-numeric: tabular-nums; min-width: 80px; text-align: right; }
    /* [enc-flat-list] One surface, hairline rows: settings are listed, not
       each wrapped in its own box. */
    .enc-list { padding: 4px 18px; }
    .enc-list .enc-target-row { margin-bottom: 0; padding: 11px 0; border-bottom: 1px solid rgba(255,255,255,0.06); }
    .enc-list .enc-target-row:last-child { border-bottom: 0; }
    .enc-field { display: flex; align-items: center; gap: 10px; padding: 11px 0; border-bottom: 1px solid rgba(255,255,255,0.06); }
    .enc-field:last-child { border-bottom: 0; }
    .enc-field .enc-label { flex: 1 1 auto; color: var(--text-muted); font-size: .85rem; }
    /* [enc-always-editable] No lock buttons: every field is a live control. */
    .enc-field .enc-input { flex: 0 0 auto; width: auto; min-width: 130px; max-width: 55%; padding: 7px 10px; background: rgba(0,0,0,0.42); border: 1px solid rgba(255,255,255,0.2); border-radius: 8px; color: var(--text-main); font: inherit; font-size: .88rem; }
    .enc-field select.enc-input { cursor: pointer; }
    .enc-field input[type="range"] { flex: 1 1 auto; min-width: 80px; }
    .enc-hint { font-size: .78rem; color: var(--text-muted); margin-top: 8px; line-height: 1.5; }

    /* ---- Analyze/Record modal ----------------------------------------- */
    .rec-overlay { position: fixed; inset: 0; z-index: 200; display: none; align-items: center; justify-content: center; background: rgba(0,0,0,0.75); padding: 20px; }
    .rec-overlay.open { display: flex; }
    .rec-panel { width: 100%; max-width: 460px; background: linear-gradient(135deg, rgba(30,25,55,0.97), rgba(15,10,30,0.97)); border: 1px solid rgba(255,255,255,0.15); border-radius: 20px; padding: 24px; box-shadow: 0 25px 60px rgba(0,0,0,0.6); }
    .rec-panel h3 { font-size: 1.1rem; margin-bottom: 14px; color: var(--text-main); }
    .rec-progress-bar { height: 8px; background: rgba(255,255,255,0.1); border-radius: 4px; overflow: hidden; margin: 16px 0; }
    .rec-progress-fill { height: 100%; width: 0%; background: linear-gradient(to right, #00d2ff, #8e2de2); transition: width .3s ease; }
    .rec-progress-text { font-size: .9rem; color: var(--text-muted); font-variant-numeric: tabular-nums; }
    .rec-result-panel { width: 100%; max-width: 720px; max-height: 90vh; display: flex; flex-direction: column; }
    .rec-result-textarea { flex: 1 1 auto; width: 100%; min-height: 300px; max-height: 60vh; padding: 12px; background: rgba(0,0,0,0.5); border: 1px solid rgba(255,255,255,0.15); border-radius: 10px; color: #cbd5e1; font-family: ui-monospace, 'SF Mono', Menlo, Consolas, monospace; font-size: .72rem; line-height: 1.4; resize: vertical; }
    .rec-result-actions { display: flex; gap: 10px; margin-top: 14px; justify-content: flex-end; }

    /* ---- Modal dialog (server name editor) ----------------------------- */
    .ota-modal { position: fixed; inset: 0; z-index: 1000; display: none; align-items: center; justify-content: center; padding: 20px; }
    .ota-modal.open { display: flex; }
    .ota-modal-backdrop { position: absolute; inset: 0; background: rgba(0,0,0,0.65); backdrop-filter: blur(6px); -webkit-backdrop-filter: blur(6px); }
    .ota-modal-panel { position: relative; width: 100%; max-width: 540px; background: linear-gradient(135deg, rgba(30,25,55,0.97), rgba(15,10,30,0.97)); border-top: 1px solid var(--glass-border-light); border-left: 1px solid var(--glass-border-light); border-bottom: 1px solid var(--glass-border-dim); border-right: 1px solid var(--glass-border-dim); border-radius: 20px; box-shadow: 0 25px 60px rgba(0,0,0,0.6), inset 0 0 20px rgba(255,255,255,0.03); overflow: hidden; display: flex; flex-direction: column; max-height: 90vh; }
    .ota-modal-header { display: flex; align-items: center; justify-content: space-between; padding: 16px 20px 4px; }
    .ota-close { background: transparent; border: none; color: var(--text-muted); font-size: 1.6rem; line-height: 1; cursor: pointer; padding: 0 4px; }
    .ota-close:hover { color: #fff; }
    .ota-modal-body { padding: 8px 24px 4px; overflow-y: auto; }
    .ota-modal-footer { display: flex; justify-content: flex-end; gap: 10px; padding: 16px 24px 20px; }
    .btn-primary { background: linear-gradient(135deg,#00d2ff,#8e2de2); border: none; color: #fff; padding: 9px 24px; border-radius: 8px; cursor: pointer; font-weight: 600; font-size: .88rem; box-shadow: 0 0 18px rgba(0,210,255,0.35); }
    .btn-primary:disabled { opacity: 0.35; cursor: not-allowed; box-shadow: none; filter: grayscale(0.6); }
    .btn-primary:hover:not(:disabled) { filter: brightness(1.1); }

    /* ---- Sticky shell -------------------------------------------------- */
    .sticky-shell { position: sticky; top: 0; z-index: 30; background: linear-gradient(180deg, rgba(10,10,22,0.96) 0%, rgba(10,10,22,0.88) 70%, rgba(10,10,22,0.78) 100%); backdrop-filter: blur(16px) saturate(180%); -webkit-backdrop-filter: blur(16px) saturate(180%); border-bottom: 1px solid rgba(255,255,255,0.08); }

    .log-controls { display: flex; gap: 8px; align-items: center; margin-top: 16px; }
    .log-controls .muted { font-size: .8rem; }

    @media (max-width: 600px) {
      body { padding: 8px; padding-bottom: 140px; }
      .dashboard-container { margin: 10px 0; border-radius: 18px; }
      .top-bar { padding: 10px 16px 4px; gap: 8px; }
      .page-title { font-size: 1.25rem; }
      .menu-bar { padding: 0; gap: 6px; }
      .nav-btn { padding: 8px 14px; font-size: 0.82rem; gap: 5px; }
      .mode-select { font-size: 0.8rem; padding: 6px 30px 6px 12px; }
      .tab-content { padding: 16px 18px; }
      .grid-2 { grid-template-columns: 1fr; gap: 14px; }
      .zone-container { grid-template-columns: 1fr; gap: 14px; }
      .zones-controls { padding: 12px 16px 4px; }
      .stat-row { padding: 0 16px 8px; gap: 6px; }
      .stat-pill { padding: 3px 9px; font-size: 0.68rem; }
      .ota-modal { padding: 8px; }
      .ota-modal-panel { max-width: 100%; }
      .ota-modal-body { padding: 8px 18px 4px; }
      .ota-modal-footer { padding: 14px 18px 18px; }
      .rec-result-panel { max-width: 100%; }
      .rec-result-textarea { font-size: .65rem; }
    }

    @media (prefers-reduced-motion: reduce) {
      .nav-btn, .mode-btn, .btn-glass, .control-card, .zone-box, .node-chip, .gear, .tab-content, input, select, .checkbox, .ota-modal, .ota-modal-panel, .ota-close, .btn-primary, .sub-tab-btn, .rec-progress-fill {
        transition: none !important; animation: none !important;
      }
    }

    /* ---- Toast Notifications ---- */
    #toast {
      position: fixed;
      bottom: 24px;
      left: 50%;
      transform: translateX(-50%) translateY(100px);
      background: linear-gradient(135deg, rgba(30,30,45,0.95), rgba(15,15,25,0.95));
      color: var(--text-main);
      padding: 12px 24px;
      border-radius: 12px;
      border: 1px solid rgba(255,255,255,0.15);
      font-size: 0.9rem;
      font-weight: 600;
      box-shadow: 0 10px 30px rgba(0,0,0,0.5);
      opacity: 0;
      transition: transform 0.3s cubic-bezier(0.175, 0.885, 0.32, 1.275), opacity 0.3s ease;
      pointer-events: none;
      z-index: 9999;
      white-space: nowrap;
    }
    #toast.show {
      transform: translateX(-50%) translateY(0);
      opacity: 1;
    }
    #toast.show.ok {
      border-color: var(--success);
      box-shadow: 0 0 15px rgba(16, 185, 129, 0.2);
    }
    #toast.show.err {
      border-color: var(--danger);
      box-shadow: 0 0 15px rgba(239, 68, 68, 0.2);
    }
    /* ==================================================================
       CLEAN THEME - soft glass panel, hairline rows, quiet glows.
       Overrides the original candy-glass look; layout rules are untouched.
       ================================================================== */
    :root {
      --text-main: #f4f5fb;
      --text-muted: #b3b9d1;
      --accent-primary: #9db6ff;
      --accent-secondary: #b48cff;
      --glass-bg: linear-gradient(180deg, rgba(255,255,255,0.10), rgba(255,255,255,0.04));
      --glass-border-light: rgba(255,255,255,0.14);
      --glass-border-dim: rgba(255,255,255,0.10);
      --panel: rgba(18,18,34,0.55);
      --card: rgba(255,255,255,0.055);
      --hair: rgba(255,255,255,0.10);
      --hair-strong: rgba(255,255,255,0.16);
      --danger: #ff6b81;
      --success: #4ade80;
      --warn: #fbbf24;
    }

    body { background: #07070f; padding: 28px 20px; }

    /* Calmer backdrop: two slow, blurred glows instead of orbs + stars */
    .stars { display: none !important; }
    .orb { filter: blur(120px); opacity: .42; animation-duration: 40s; }
    .orb-1 { background: #4b2bff; width: 460px; height: 460px; top: -160px; left: -120px; }
    .orb-2 { background: #8a4bff; width: 520px; height: 520px; bottom: -200px; right: -140px; }
    .orb-3 { background: #1f8fff; width: 380px; height: 380px; opacity: .30; }

    .dashboard-container {
      max-width: 920px;
      border-radius: 30px;
      border: 1px solid var(--hair-strong);
      background: var(--glass-bg);
      backdrop-filter: blur(28px) saturate(140%);
      -webkit-backdrop-filter: blur(28px) saturate(140%);
      box-shadow: 0 40px 90px rgba(0,0,0,.55), inset 0 1px 0 rgba(255,255,255,.16);
    }

    /* Header + pill navigation ------------------------------------------------ */
    .top-bar { padding: 22px 26px 14px; gap: 16px; align-items: center; }
    .page-title {
      font-size: 1.35rem; font-weight: 650; letter-spacing: -0.02em;
      background: none; -webkit-text-fill-color: currentColor; color: #fff;
      text-shadow: none;
    }
    .page-title svg { opacity: .35; }
    .node-sub { color: var(--text-muted) !important; letter-spacing: .01em; }

    /* [menu-no-pillbox] The menu bar used to be one rounded capsule with every
       button floating inside it. It is now just a row of separate pills, the
       same as the PC dashboard: no border, no fill, no radius on the bar. */
    .menu-bar { margin-left: auto; }
    /* [source-is-a-menu-select] The input picker wears the nav-btn pill, so it
       reads as part of the menu and not as a form control. */
    .nav-select {
      display: inline-flex; align-items: center; gap: 7px;
      background: rgba(255,255,255,0.03); border: 1px solid rgba(255,255,255,0.1);
      border-radius: 30px; padding: 8px 12px 8px 15px; cursor: pointer;
      color: var(--text-muted); font-size: .86rem; font-weight: 550;
      transition: background .18s ease, color .18s ease;
    }
    .nav-select:hover { background: rgba(255,255,255,0.08); color: #fff; }
    .nav-select svg { width: 17px; height: 17px; stroke: currentColor; fill: none; stroke-width: 1.6; stroke-linecap: round; stroke-linejoin: round; flex: 0 0 auto; }
    .nav-select-label { color: var(--text-muted); }
    .nav-select select {
      appearance: none; -webkit-appearance: none; border: none; background: transparent;
      color: inherit; font: inherit; cursor: pointer; padding: 0 14px 0 0; margin: 0;
      background-image: url("data:image/svg+xml;utf8,<svg xmlns='http://www.w3.org/2000/svg' width='10' height='6' viewBox='0 0 10 6'><path d='M0 0l5 6 5-6z' fill='%23cbd5e1'/></svg>");
      background-repeat: no-repeat; background-position: right center;
    }
    .nav-select select:focus { outline: none; }
    .nav-select option { background:#111116; color:#f6f6f8; }

    /* Surfaces --------------------------------------------------------------- */
    .control-card, .zone-box, .enc-card, .rec-panel, .ota-modal-panel {
      background: var(--card);
      border: 1px solid var(--hair);
      border-radius: 20px;
      box-shadow: none;
      backdrop-filter: blur(14px);
      -webkit-backdrop-filter: blur(14px);
    }
    .zone-box { padding: 18px; border-radius: 22px; }
    .zone-container { grid-template-columns: repeat(auto-fit, minmax(320px, 1fr)); gap: 16px; }
    .zone-action-bar { display: flex; gap: 10px; align-items: center; margin: 2px 0 14px; }
    /* The servers card used to be inset 30px further than the room cards. */
    .zones-controls { padding-left: 0; padding-right: 0; }
    .zone-action-bar .btn-glass { display: inline-flex; align-items: center; gap: 8px; }
    .zone-action-bar .btn-glass.active {
      background: rgba(16,185,129,0.22);
      border-color: rgba(16,185,129,0.75);
      color: #7cf2c2;
      box-shadow: 0 0 0 1px rgba(16,185,129,0.35) inset, 0 0 12px rgba(16,185,129,0.35);
      font-weight: 650;
    }
    .zone-action-bar .btn-glass svg { width: 17px; height: 17px; stroke: currentColor;
      fill: none; stroke-width: 1.6; stroke-linecap: round; stroke-linejoin: round; }
    /* the room name is a heading, not a form field */
    .zone-header input[type="text"] { background: transparent; border: none; padding: 2px 0; font-weight: 600; font-size: 1rem; }
    .data-label .stat-pill { text-transform: none; letter-spacing: 0; }
    .menu-bar .nav-btn svg { stroke-linecap: round; stroke-linejoin: round; }
    .control-card { padding: 16px 18px; }
    .tab-content { padding: 6px 26px 26px; }

    .section-title {
      font-size: 1.05rem; font-weight: 600; letter-spacing: -0.01em;
      background: none; -webkit-background-clip: border-box;
      -webkit-text-fill-color: currentColor; color: #fff; text-shadow: none;
    }
    .sticky-shell {
      background: linear-gradient(180deg, rgba(255,255,255,0.05), rgba(255,255,255,0.02));
      backdrop-filter: blur(18px); -webkit-backdrop-filter: blur(18px);
      border-bottom: 1px solid var(--hair);
    }
    .data-label {
      font-size: .74rem; text-transform: uppercase; letter-spacing: .12em;
      color: var(--text-muted); font-weight: 600;
    }
    .muted { color: var(--text-muted); }

    /* Rows ------------------------------------------------------------------- */
    .enc-field { border-bottom: 1px solid var(--hair); padding: 12px 0; }
    .enc-field:last-child { border-bottom: none; }
    .enc-target-row { gap: 14px; }
    .node-chip {
      background: rgba(255,255,255,0.05); border: 1px solid var(--hair);
      border-radius: 10px; padding: 5px 8px;
    }
    .node-chip:hover { background: rgba(255,255,255,0.09); transform: none; }
    .zone-header { gap: 8px; flex-wrap: wrap; border-bottom: 1px solid var(--hair); padding-bottom: 10px; }
    .zone-header > input[type="text"] {
      flex: 1 1 110px; width: auto; min-width: 0;
      background: transparent; border: none; font-size: 1rem; font-weight: 600;
      color: var(--text-main); padding: 4px 0;
    }

    /* Controls --------------------------------------------------------------- */
    .btn-glass, .btn {
      background: rgba(255,255,255,0.07);
      border: 1px solid var(--hair);
      border-radius: 999px;
      color: var(--text-main);
      padding: 8px 16px; font-size: .85rem; font-weight: 550;
      transition: background .18s ease, border-color .18s ease;
    }
    .btn-glass:hover, .btn:hover { background: rgba(255,255,255,0.12); border-color: var(--hair-strong); }
    .btn-primary {
      background: linear-gradient(135deg, #9db6ff, #b48cff);
      border: none; border-radius: 999px; color: #0b0a16;
      font-weight: 650; padding: 9px 18px;
      box-shadow: 0 6px 20px rgba(150,140,255,.28);
    }
    .btn-primary:hover { filter: brightness(1.06); }
    .btn-primary:disabled, .btn:disabled, .btn-glass:disabled { opacity: .45; cursor: default; }

    select, input[type="text"], input[type="number"], input[type="file"] {
      background: rgba(0,0,0,0.25);
      border: 1px solid var(--hair);
      border-radius: 12px;
      color: var(--text-main);
      padding: 8px 12px;
      font-size: .88rem;
    }
    select:focus, input:focus { outline: none; border-color: var(--accent-primary); }

    input[type="range"] {
      -webkit-appearance: none; appearance: none;
      height: 6px; border-radius: 999px;
      background: rgba(255,255,255,0.14);
      accent-color: var(--accent-secondary);
    }
    input[type="range"]::-webkit-slider-thumb {
      -webkit-appearance: none; appearance: none;
      width: 18px; height: 18px; border-radius: 50%;
      background: #fff; border: none;
      box-shadow: 0 2px 8px rgba(0,0,0,.45);
      cursor: pointer;
    }
    input[type="range"]::-moz-range-thumb {
      width: 16px; height: 16px; border-radius: 50%;
      background: #fff; border: none; cursor: pointer;
    }

    .stat-pill, .tel-pill {
      background: rgba(255,255,255,0.06);
      border: 1px solid var(--hair);
      border-radius: 10px;
    }

    /* Modals ----------------------------------------------------------------- */
    .ota-modal-backdrop { background: rgba(4,4,10,0.62); backdrop-filter: blur(8px); -webkit-backdrop-filter: blur(8px); }
    .ota-modal-panel {
      background: linear-gradient(180deg, rgba(30,30,52,0.94), rgba(16,16,30,0.96));
      border: 1px solid var(--hair-strong);
      border-radius: 24px;
      box-shadow: 0 30px 80px rgba(0,0,0,.6);
    }
    .ota-modal-header { padding: 18px 22px 6px; }
    .ota-modal-body { padding: 10px 22px 6px; }
    .ota-modal-footer { padding: 14px 22px 20px; }

    #toast {
      background: rgba(20,20,36,0.95);
      border: 1px solid var(--hair-strong);
      border-radius: 14px;
      box-shadow: 0 12px 30px rgba(0,0,0,.5);
    }

    .rec-overlay { background: rgba(4,4,10,0.65); backdrop-filter: blur(8px); -webkit-backdrop-filter: blur(8px); }
    .rec-panel { border-radius: 22px; }

    @media (max-width: 640px) {
      .top-bar { padding: 16px 16px 10px; }
      .menu-bar { margin-left: 0; width: 100%; }
      /* [menu-no-pillbox] Six pills overflow 390 px; keep them compact so the
         row wraps into two lines instead of scrolling Update off-screen. */
      .menu-bar .nav-btn { padding: 8px 11px; font-size: .8rem; gap: 5px; }
      .menu-bar .nav-btn svg { width: 15px; height: 15px; }
      .nav-select { padding: 7px 10px 7px 11px; font-size: .8rem; gap: 5px; }
      .nav-select svg { width: 15px; height: 15px; }
      .tab-content { padding: 4px 16px 18px; }
      .zone-box, .control-card { border-radius: 18px; }
    }

/* ===== ESP-only components (source row, OTA wizard, telemetry) ===== */


    .master-label { font-size: 0.85rem; color: var(--text-muted); text-transform: uppercase; letter-spacing: 1px; white-space: nowrap; }

    .master-label b { color: var(--text-main); margin-left: 6px; }

    @media (min-width: 720px) {
 .grid.single { grid-template-columns: 1fr; }
}

    .zones-mode-row { display: flex; gap: 10px; align-items: center; flex-wrap: wrap; }

    .zones-volume-row #volume {
      flex: 1 1 auto; -webkit-appearance: none;
      height: 6px; background: rgba(255,255,255,0.2);
      border-radius: 3px; outline: none;
      box-shadow: inset 0 1px 3px rgba(0,0,0,0.5);
    }

    .zones-volume-row #volume::-webkit-slider-thumb {
      -webkit-appearance: none; width: 18px; height: 18px; border-radius: 50%;
      background: #fff; cursor: pointer; border: 2px solid var(--accent-secondary);
      box-shadow: 0 0 15px rgba(0,210,255,0.8);
    }

    .zones-volume-row #volume::-moz-range-thumb {
      width: 18px; height: 18px; border-radius: 50%; background: #fff; cursor: pointer;
      border: 2px solid var(--accent-secondary); box-shadow: 0 0 15px rgba(0,210,255,0.8);
    }

    .zones-volume-row .icon-btn { flex: 0 0 auto; }

    .ota-steps { display: flex; gap: 8px; align-items: center; }

    .ota-step-dot { width: 8px; height: 8px; border-radius: 50%; background: rgba(255,255,255,0.15); transition: all .3s ease; }

    .ota-step-dot.active { width: 22px; border-radius: 4px; background: var(--accent-primary); box-shadow: 0 0 10px var(--accent-primary); }

    .ota-step-dot.done { background: var(--success); }

    .ota-step { display: none; }

    .ota-step.active { display: block; animation: fadeIn .3s ease forwards; }

    .ota-step h3 { font-size: 1.15rem; margin-bottom: 10px; font-weight: 700; background: linear-gradient(to right,#00d2ff,#8e2de2); -webkit-background-clip: text; -webkit-text-fill-color: transparent; }

    .ota-step p { font-size: .88rem; color: var(--text-muted); margin-bottom: 12px; line-height: 1.45; }

    .ota-step code { background: rgba(255,255,255,0.08); padding: 1px 6px; border-radius: 4px; font-size: .82rem; color: var(--text-main); }

    .ota-progress-bar { height: 6px; background: rgba(255,255,255,0.1); border-radius: 3px; margin-top: 14px; overflow: hidden; }

    .ota-progress-fill { height: 100%; width: 0%; background: linear-gradient(to right,#00d2ff,#8e2de2); transition: width .4s ease; }

    .ota-current-wrap { margin-top: 18px; padding-top: 16px; border-top: 1px solid rgba(255,255,255,0.08); display: none; }

    .ota-current-wrap.visible { display: block; }

    .ota-current-wrap .checkbox span { font-size: .88rem; }

    .ota-current-wrap b { color: var(--accent-primary); margin-left: 4px; }

    .ota-target-row { background: rgba(255,255,255,0.03); border: 1px solid rgba(255,255,255,0.08); border-radius: 10px; padding: 12px 14px; margin-bottom: 14px; transition: opacity .2s, filter .2s; }

    .ota-target-row.disabled { opacity: .32; filter: grayscale(.6); }

    .ota-target-row .checkbox span { font-size: .88rem; }

    .ota-target-row .checkbox input[type=checkbox]:disabled { cursor: not-allowed; }

    .ota-server-meta { font-size: .76rem; color: var(--text-muted); margin-top: 6px; margin-left: 28px; font-family: 'SF Mono', ui-monospace, Menlo, Consolas, monospace; }

    .ota-targets-list { max-height: 260px; overflow-y: auto; transition: opacity .2s, filter .2s; }

    .ota-targets-list.disabled { opacity: .32; filter: grayscale(.6); pointer-events: none; }

    .ota-section-label { font-size: .72rem; text-transform: uppercase; letter-spacing: 1.2px; color: var(--text-muted); margin: 4px 0 8px; }

    .ota-node-header { display: flex; justify-content: space-between; align-items: center; gap: 12px; }

    .ota-select-all { margin: 0; gap: .4rem; text-transform: none; letter-spacing: 0; font-size: .75rem; font-weight: 600; color: var(--text-muted); cursor: pointer; user-select: none; }

    .ota-select-all input { width: 15px; height: 15px; margin: 0; accent-color: var(--accent-primary); cursor: pointer; }

    .ota-select-all input:disabled { cursor: not-allowed; opacity: .4; }

    .ota-select-all input:disabled + span { opacity: .4; }

    .ota-node-item { display: flex; align-items: center; gap: 12px; padding: 10px 14px; margin-bottom: 8px; background: rgba(255,255,255,0.03); border: 1px solid rgba(255,255,255,0.08); border-radius: 10px; cursor: pointer; transition: background .2s, border-color .2s; font-size: .88rem; }

    .ota-node-item:hover { background: rgba(255,255,255,0.06); border-color: rgba(255,255,255,0.15); }

    .ota-node-item input[type=checkbox] { width: 16px; height: 16px; accent-color: var(--accent-primary); flex: 0 0 auto; margin: 0; }

    .ota-node-item input[type=checkbox]:disabled { cursor: not-allowed; }

    .ota-node-body { flex: 1 1 auto; min-width: 0; }

    .ota-node-name { font-weight: 600; font-size: .9rem; color: var(--text-main); overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }

    .ota-node-ip { font-size: .76rem; color: var(--text-muted); font-family: 'SF Mono', ui-monospace, Menlo, Consolas, monospace; margin-top: 2px; }

    .ota-node-ver { flex: 0 0 auto; font-size: .78rem; color: var(--text-muted); text-align: right; font-family: 'SF Mono', ui-monospace, Menlo, Consolas, monospace; }

    .ota-node-ver .new { color: var(--accent-primary); font-weight: 600; }

    .ota-spinner { width: 18px; height: 18px; border: 2px solid rgba(255,255,255,0.2); border-top-color: var(--accent-primary); border-radius: 50%; animation: busySpin .8s linear infinite; display: inline-block; vertical-align: middle; }

    @keyframes busySpin { to { transform: rotate(360deg); } }

    .ok-tick { color: var(--success); font-size: 1.2rem; font-weight: bold; }

    .bad-x { color: var(--danger); font-size: 1.2rem; font-weight: bold; }


    /* ---- OTA wizard live log pane ------------------------------------- */
    .ota-log-wrap { margin-top: 12px; border-top: 1px solid rgba(255,255,255,0.08); padding-top: 10px; display: none; }

    .ota-log-wrap.visible { display: block; }

    .ota-log-header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 6px; }

    .ota-log-header span { font-size: .74rem; text-transform: uppercase; letter-spacing: 1px; color: var(--text-muted); }

    .ota-log-toggle { background: rgba(255,255,255,0.06); border: 1px solid rgba(255,255,255,0.14); color: var(--text-muted); padding: 3px 10px; border-radius: 6px; font: inherit; font-size: .72rem; cursor: pointer; min-height: 26px; }

    .ota-log-toggle:hover { background: rgba(255,255,255,0.14); color: var(--text-main); }

    .ota-log-pre { margin: 0; padding: 10px 12px; max-height: 180px; overflow-y: auto; background: rgba(0,0,0,0.45); border: 1px solid rgba(255,255,255,0.08); border-radius: 8px; font-family: ui-monospace, 'SF Mono', Menlo, Consolas, monospace; font-size: .72rem; line-height: 1.45; white-space: pre-wrap; word-break: break-all; color: #cbd5e1; }

    .ota-log-pre .lg-e { color: #f87171; }

    .ota-log-pre .lg-w { color: #fbbf24; }

    .ota-log-pre .lg-i { color: #cbd5e1; }


    /* ---- Wi-Fi scan modal (node-parity overlay/modal) ---------------- */
    .wifi-modal { position: fixed; inset: 0; z-index: 60; display: none; align-items: flex-end; justify-content: center; background: rgba(0,0,0,.7); }

    .wifi-modal.open { display: flex; }

    .wifi-modal-panel { position: relative; width: 100%; max-width: 460px; background: linear-gradient(135deg, rgba(30,30,45,.95), rgba(15,15,25,.95)); border: 1px solid rgba(255,255,255,0.15); border-radius: 20px 20px 0 0; padding: 18px 18px calc(18px + env(safe-area-inset-bottom)); backdrop-filter: blur(20px); -webkit-backdrop-filter: blur(20px); overflow: hidden; display: flex; flex-direction: column; max-height: 80vh; }

    .wifi-modal-header { display: flex; align-items: center; justify-content: space-between; gap: 12px; }

    .wifi-modal-body { max-height: 46vh; overflow-y: auto; margin: 12px 0 0; border: 1px solid rgba(255,255,255,0.1); border-radius: 10px; }

    .wifi-net { display: flex; justify-content: space-between; align-items: center; gap: 12px; width: 100%; text-align: left; padding: 14px 12px; background: none; border: 0; border-bottom: 1px solid rgba(255,255,255,0.08); color: var(--text-main); font: inherit; cursor: pointer; min-height: 48px; transition: background .15s ease; }

    .wifi-net:last-child { border-bottom: 0; }

    .wifi-net:hover { background: rgba(255,255,255,0.05); }

    .wifi-net .rssi { color: var(--text-muted); font-size: .82rem; flex: 0 0 auto; }

    .top-actions { display: flex; align-items: center; gap: 8px; flex: 0 0 auto; flex-wrap: nowrap; margin-left: auto; }

    .icon-btn { width: 40px; height: 40px; padding: 0; border-radius: 50%; background: rgba(255,255,255,0.06); border: 1px solid rgba(255,255,255,0.14); color: var(--text-main); display: inline-flex; align-items: center; justify-content: center; cursor: pointer; text-decoration: none; font-size: 1.15rem; line-height: 1; transition: background .2s ease, border-color .2s ease; flex: 0 0 auto; }

    .icon-btn:hover { background: rgba(255,255,255,0.14); }

    .icon-btn.active { background: linear-gradient(135deg,#00d2ff,#8e2de2); border-color: transparent; color: #fff; box-shadow: 0 0 14px rgba(0,210,255,0.45); }

    .icon-btn.danger { color: var(--danger); border-color: rgba(239,68,68,0.5); }


    .volume-float { display: none; }



    @media (max-width: 600px) {

      .control-row #volume, .control-row .master-label { display: none; }
}


    @media (prefers-reduced-motion: reduce) {

      .nav-btn, .mode-btn, .btn-glass, .control-card, .zone-box, .node-chip, .gear, .tab-content, input, select, .checkbox, .ota-modal, .ota-modal-panel, .ota-step, .ota-progress-fill, .ota-step-dot, .ota-close, .btn-primary, .ota-node-item, .ota-target-row, .sub-tab-btn, .rec-progress-fill {
        transition: none !important; animation: none !important;
      }
}

    .page-title, .brand-title {
      background: none; -webkit-text-fill-color: currentColor; color: #fff;
      text-shadow: none; font-weight: 650; letter-spacing: -0.02em;
    }

    .control-card, .zone-box, .enc-card, .ota-modal-panel {
      background: rgba(255,255,255,0.055);
      border: 1px solid var(--hair);
      border-radius: 20px;
      box-shadow: none;
      backdrop-filter: blur(14px); -webkit-backdrop-filter: blur(14px);
    }

    select, input[type="text"], input[type="number"], input[type="file"], textarea {
      background: rgba(0,0,0,0.25); border: 1px solid var(--hair);
      border-radius: 12px; color: var(--text-main);
    }

    /* [advanced-accordion] One open section at a time in Advanced. */
    .menu-bar-inline { margin: 0; flex: 1 1 auto; justify-content: flex-end; }
    .acc-sec { border: 1px solid rgba(255,255,255,0.10); border-radius: 14px;
      margin-bottom: 10px; background: rgba(255,255,255,0.03); overflow: hidden; }
    .acc-head { width: 100%; display: flex; align-items: center;
      justify-content: space-between; gap: 10px; padding: 12px 16px;
      background: transparent; border: 0; color: var(--text-main);
      font-size: .95rem; font-weight: 600; cursor: pointer; text-align: left; }
    .acc-head:hover { background: rgba(255,255,255,0.06); }
    .acc-arrow { display: inline-block; transition: transform .25s ease; opacity: .7; }
    .acc-sec.open .acc-arrow { transform: rotate(180deg); }
    .acc-body { display: none; padding: 0 16px 14px; }
    .acc-sec.open .acc-body { display: block; }
    /* The moved Network panel keeps its own layout, just without the tab padding. */
    #acc-net-body .tab-content, #acc-net-body > div { padding: 0; }
</style>
</head>
<body>
  <div id="top-loading-bar" aria-hidden="true"></div>
  <div class="galaxy-bg" aria-hidden="true">
    <div class="orb orb-1"></div><div class="orb orb-2"></div><div class="orb orb-3"></div>
    <div class="stars"></div>
  </div>

  <div class="dashboard-container">
    <div class="sticky-shell">
      <div class="top-bar">
        <div class="brand">
          <h1 class="page-title" id="server-title" onclick="openNameModal()" title="Click to edit server name">
            <span id="server-title-text">Enkelvoud</span>
            <svg viewBox="0 0 24 24" width="18" height="18">
              <path d="M3 17.25V21h3.75L17.81 9.94l-3.75-3.75L3 17.25zM20.71 7.04c.39-.39.39-1.02 0-1.41l-2.34-2.34c-.39-.39-1.02-.39-1.41 0l-1.83 1.83 3.75 3.75 1.83-1.83z"/>
            </svg>
          </h1>
          <div class="node-sub" id="server-version" style="color:var(--text-muted);font-size:0.78rem;margin-top:2px;">firmware —</div>
          <!-- [pills-in-header] System load moved out of Advanced > Status so it
               is visible on every tab. IDs unchanged: refreshStatus() paints them. -->
          
        </div>

        <nav class="menu-bar menu-bar-inline">
          <button type="button" class="nav-btn active" onclick="openTab(event, 'tab-zones')">
            <svg viewBox="0 0 24 24"><rect x="3" y="3" width="7" height="7" rx="2"/><rect x="14" y="3" width="7" height="7" rx="2"/><rect x="3" y="14" width="7" height="7" rx="2"/><rect x="14" y="14" width="7" height="7" rx="2"/></svg>
            Zones
          </button>
          <label class="nav-select" title="Input: Bluetooth, USB or AUX">
            <svg viewBox="0 0 24 24"><path d="M4 10v4h3l4 3V7L7 10H4z"/><path d="M15.5 8.5a5 5 0 010 7"/><path d="M18 6a8.5 8.5 0 010 12"/></svg>
            <span class="nav-select-label">Source</span>
            <select id="source-select" aria-label="Input">
              <option value="BT">BT</option>
              <option value="USB">USB</option>
              <option value="AUX">AUX</option>
            </select>
          </label>
          <button type="button" class="nav-btn" id="nav-dlna-toggle" onclick="toggleDlnaNav()"
                  aria-pressed="false" title="DLNA advertisement: click to toggle on/off">
            <svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="2"/><path d="M7.5 7.5a6.4 6.4 0 000 9"/><path d="M16.5 7.5a6.4 6.4 0 010 9"/><path d="M4.5 4.5a10.6 10.6 0 000 15"/><path d="M19.5 4.5a10.6 10.6 0 010 15"/></svg>
            DLNA
          </button>
          <button type="button" class="nav-btn" onclick="openTab(event, 'tab-advanced')">
            <svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 00.33 1.82l.06.06a2 2 0 010 2.83 2 2 0 01-2.83 0l-.06-.06a1.65 1.65 0 00-1.82-.33 1.65 1.65 0 00-1 1.51V21a2 2 0 01-2 2 2 2 0 01-2-2v-.09A1.65 1.65 0 009 19.4a1.65 1.65 0 00-1.82.33l-.06.06a2 2 0 01-2.83 0 2 2 0 010-2.83l.06-.06a1.65 1.65 0 00.33-1.82 1.65 1.65 0 00-1.51-1H3a2 2 0 01-2-2 2 2 0 012-2h.09A1.65 1.65 0 004.6 9a1.65 1.65 0 00-.33-1.82l-.06-.06a2 2 0 010-2.83 2 2 0 012.83 0l.06.06a1.65 1.65 0 001.82.33H9a1.65 1.65 0 001-1.51V3a2 2 0 012-2 2 2 0 012 2v.09a1.65 1.65 0 001 1.51 1.65 1.65 0 001.82-.33l.06-.06a2 2 0 012.83 0 2 2 0 010 2.83l-.06.06a1.65 1.65 0 00-.33 1.82V9a1.65 1.65 0 001.51 1H21a2 2 0 012 2 2 2 0 01-2 2h-.09a1.65 1.65 0 00-1.51 1z"/></svg>
            Advanced
          </button>
        </nav>

        <div class="top-actions">
          <button type="button" class="nav-btn" id="net-revert-btn"
                  style="display:none" title="Revert network changes">Revert</button>
          <button type="button" class="nav-btn nav-btn-primary" id="net-save-btn"
                  style="display:none" title="Save network settings">Save</button>
        </div>
      </div>
    </div>

    <!-- ======================= TAB: ZONES ======================= -->
    <div id="tab-zones" class="tab-content active">
      <!-- [layout-parity] Same order as the PC dashboard: Servers card,
           Discovered nodes, action bar (Add Room / EQ / Quiet / Mute all),
           then the rooms. No "Zone Architecture" heading. -->
      <div class="zones-controls" style="padding-bottom: 0;">
        <div class="control-card" style="margin-bottom: 16px;">
          <button type="button" class="acc-head" onclick="toggleServerList()" style="padding:6px 0;">
            <span style="font-size:.8rem;font-weight:600;color:var(--text-muted);">Servers</span>
            <span class="acc-arrow" id="srv-arrow">&#9662;</span>
          </button>
          <div id="serverListWrap">
            <div id="serverList" style="display:flex;flex-direction:column;gap:6px;"></div>
            <div class="muted" id="srv-state" style="font-size:0.75rem;margin-top:6px;"></div>
          </div>
        </div>
      </div>
      <div class="control-card" id="discoveredCard" style="display:none; margin: 0 0 16px;">
        <div class="data-label" style="margin-bottom:8px;">Discovered nodes &mdash; drag into a room to assign (muted until then)</div>
        <div id="discoveredContainer" style="display:flex; flex-wrap:wrap; gap:8px;"></div>
      </div>
      <div class="zone-action-bar">
        <!-- [action-bar-pc] Same four plain pills as the PC dashboard: text
             only, one icon on EQ. No per-pill SVG labels, so the bar keeps
             the PC's width and rhythm on both phone and desktop. -->
        <button type="button" class="btn-glass" onclick="createNewZone()">
          + Add Room
        </button>
        <button type="button" class="btn-glass" id="eqBtn" title="10-band equalizer">
          <svg viewBox="0 0 24 24"><path d="M6 20V10M12 20V4M18 20V13"/><path d="M4 10h4M10 4h4M16 13h4"/></svg>
          EQ
        </button>
        <button type="button" class="btn-glass" id="quietAllBtn"
                onclick="toggleQuietMode()" aria-pressed="false"
                title="Quiet Mode for every room: band-passed, quieter stream">
          Quiet
        </button>
        <button type="button" class="btn-glass" id="muteAllBtn"
                onclick="muteAllZones()"
                title="Mute every room at once - unmute any room on its own afterwards">
          Mute all
        </button>
      </div>
      <div class="zone-container" id="zonesContainer">
        <div class="control-card"><p class="muted">Loading zone map...</p></div>
      </div>
    </div>

    <!-- ======================= TAB: NETWORK ===================== -->
    <div id="tab-settings" class="tab-content">
      <input type="hidden" id="net-server-name" name="server_name" value="">
      <h2 class="section-title">Wi-Fi</h2>
      <div class="control-card">
        <div class="field">
          <label for="net-ssid">Network name</label>
          <div style="display:flex;gap:8px">
            <input type="text" id="net-ssid" name="ssid" autocomplete="on" autocapitalize="off" spellcheck="false">
            <button type="button" class="btn btn-sm" id="net-scan-btn" style="flex:0 0 auto">Scan</button>
          </div>
        </div>
        <div class="field">
          <label for="net-pass">Password</label>
          <input type="password" id="net-pass" name="password" autocomplete="off">
        </div>
      </div>

      <div class="control-card">
        <label class="check">
          <input type="checkbox" id="net-use-static" name="use_static_ip">
          <span>Use a static IP</span>
        </label>
        <div id="net-static-fields" hidden>
          <div class="grid" style="margin-top:12px">
            <div class="field"><label for="net-ip">IP address</label>
              <input type="text" id="net-ip" name="ip" inputmode="decimal" autocomplete="on"></div>
            <div class="field"><label for="net-gw">Gateway</label>
              <input type="text" id="net-gw" name="gateway" inputmode="decimal" autocomplete="on"></div>
            <div class="field"><label for="net-sn">Subnet mask</label>
              <input type="text" id="net-sn" name="subnet" inputmode="decimal" autocomplete="on"></div>
            <div class="field"><label for="net-dns">DNS server</label>
              <input type="text" id="net-dns" name="dns" inputmode="decimal" autocomplete="on"></div>
          </div>
        </div>
      </div>

      <div class="control-card" id="net-test-card" style="display:none;">
        <div class="data-label">Connection Test</div>
        <div class="data-value" id="net-test-state" style="font-size:1rem;">—</div>
      </div>
    </div>

    <!-- [source-is-a-menu-select] There is no Source tab: the input picker in
         the menu is the whole feature. -->

    <!-- ======================= TAB: DLNA ======================= -->
    


    <!-- ======================= TAB: ADVANCED ====================
         [advanced-is-encoding] Status and Source were removed: the load pills
         live in the header, node latency in Zones, logs behind Analyze, and
         Source is its own page. Advanced is the encoder, laid out like the PC
         server's Encoding page. -->
    <div id="tab-advanced" class="tab-content">
      <!-- [advanced-accordion] One section open at a time; Monitoring starts
           open so both boards' load is visible the moment the tab opens. -->
      
      <section class="acc-sec" id="acc-enc">
        <button type="button" class="acc-head" onclick="accToggle('enc')">
          <span>Encoding</span><span class="acc-arrow">&#9662;</span>
        </button>
        <div class="acc-body" id="acc-enc-body">
          <div class="stat-row" id="header-stat-row" aria-label="System load">
            <span class="stat-pill" id="stat-core0" title="Core 0 CPU load">C0-%</span>
            <span class="stat-pill" id="stat-core1" title="Core 1 CPU load">C1-%</span>
            <span class="stat-pill" id="stat-ps" title="8 MB PSRAM used on this board">PSRAM %</span>
        <span class="stat-pill" id="stat-ram" title="Internal heap used (max = largest contiguous free block)">RAM-%</span>
            <span class="stat-pill" id="stat-dma" title="DMA-capable free bytes" style="display:none">DMA-%</span>
        <!-- [cdr-resource-pills] The coder board (EVDCDR) reports its own
             core load and heap in every STATUS frame; these pills show them
             next to this board's so both sides of the split are visible. -->
        <span class="stat-pill" id="cdr-core0" style="display:none" title="Coder board (EVDCDR) core 0 CPU load">CDR C0 n/a</span>
        <span class="stat-pill" id="cdr-core1" style="display:none" title="Coder board (EVDCDR) core 1 CPU load">CDR C1 n/a</span>
        <span class="stat-pill" id="cdr-psram" style="display:none" title="Coder board 8 MB PSRAM used">CDR PSRAM n/a</span>
        <span class="stat-pill" id="cdr-ram" style="display:none" title="Coder board (EVDCDR) internal heap used">CDR RAM n/a</span>
        <span class="stat-pill" id="cdr-offline" style="display:none" title="The coder board is not answering on the link. Check its power and the 3-wire link (pin-to-pin 4-4, 5-5, 6-6, plus GND).">CDR offline</span>
        <span class="stat-pill" id="link-pill" style="display:none" title="Coder board link: click for a wire-by-wire check">Link</span>
            <!-- [no-ps-pill] PS% removed: PSRAM is not part of the audio or heap
                 budget the operator acts on, and it cost a slot the C0/C1/RAM/
                 DMA pills need on a phone. -->
          </div>


      <div id="adv-encoding" class="sub-panel active">
        <!-- [encoding-pc-layout] Same shape as the PC dashboard's Advanced
             tab: one flat list of settings rows, then Save / Revert / Load
             Defaults. No per-field cards, no lock buttons, no hints - every
             row is a live control, exactly like EnkelvoudPC. -->
        <div class="enc-card enc-list">
          <div class="enc-field">
            <span class="enc-label" title="Playback preset: Off / Music / Movie. Each mode keeps its own encoder preset.">Mode</span>
            <select id="mode-select" class="enc-input" aria-label="Playback mode">
              <option value="off">Off</option>
              <option value="music">Music</option>
              <option value="movie">Movie</option>
            </select>
          </div>

          <div class="enc-target-row">
            <span class="enc-label">Target Bitrate</span>
            <input type="range" id="enc-bitrate" min="32" max="192" step="8" value="96">
            <span class="enc-target-val" id="enc-bitrate-val">96 kbps</span>
          </div>

          <div class="enc-target-row">
            <span class="enc-label">Buffer (ms)</span>
            <!-- [buffer-latency-floor] min matches AUDIO_BUFFER_MIN_MS (EVDState.h).
                Values below 20 are rejected by /api/config -> 400. Regenerate
                EVDCTRL_GZ.h after editing this attribute. -->
            <input type="range" id="buffer-latency" min="20" max="300" step="5" value="150">
            <span class="enc-target-val" id="buffer-latency-val">150 ms</span>
          </div>

          <div class="enc-field">
            <span class="enc-label">Complexity (0–10)</span>
            <input type="number" class="enc-input" id="enc-complexity-in" min="0" max="10" step="1" value="4">
          </div>
          <div class="enc-field">
            <span class="enc-label">Variable Bitrate (VBR)</span>
            <select class="enc-input" id="enc-vbr-in">
              <option value="1">On</option>
              <option value="0">Off</option>
            </select>
          </div>
          <div class="enc-field">
            <span class="enc-label">VBR Constraint (bound peak)</span>
            <select class="enc-input" id="enc-vbrConstraint-in">
              <option value="1">On</option>
              <option value="0">Off</option>
            </select>
          </div>
          <div class="enc-field">
            <span class="enc-label">Signal Type</span>
            <select class="enc-input" id="enc-signal-in">
              <option value="music">Music</option>
              <option value="voice">Voice</option>
              <option value="auto">Auto</option>
            </select>
          </div>
          <div class="enc-field">
            <span class="enc-label">Application</span>
            <select class="enc-input" id="enc-application-in">
              <option value="audio">Audio</option>
              <option value="voip">VoIP</option>
              <option value="lowdelay">Low Delay (Not for Music)</option>
            </select>
          </div>
          <div class="enc-field">
            <span class="enc-label" title="24 kHz saves server CPU and bandwidth but discards content above 12 kHz and costs node CPU on resampling.">Encoder / Node Decoder Rate</span>
            <select id="enc-sampleRate-in" class="enc-input" aria-label="Opus sample rate">
              <option value="48000">48 kHz (default, full quality)</option>
              <option value="24000">24 kHz (lower CPU on nodes)</option>
            </select>
          </div>
        </div>

        <div style="display:flex;gap:10px;margin-top:16px;">
          <button type="button" class="btn btn-primary" id="enc-save" style="flex:2;">Save</button>
          <button type="button" class="btn" id="enc-revert" style="flex:1;" title="Discard unsaved changes for this mode">Revert</button>
          <button type="button" class="btn" id="enc-defaults" style="flex:0 0 auto;" title="Load factory defaults for this mode">Load Defaults</button>
        </div>
      </div>
  
        </div>
      </section>
      
      <section class="acc-sec" id="acc-net">
        <button type="button" class="acc-head" onclick="accToggle('net')">
          <span>Network</span><span class="acc-arrow">&#9662;</span>
        </button>
        <div class="acc-body" id="acc-net-body"></div>
      </section>
<div class="zone-action-bar" style="margin-top:6px;">
        <button type="button" class="btn-glass" onclick="openUpdateWizard()" title="Upload firmware and pick targets">Update</button>
        <button type="button" class="btn-glass" id="acc-ana-btn" title="Record up to 10 minutes of diagnostics">Analyse</button>
      </div>
      
      
    </div>
</div>

  <!-- ===================== Link wire-check modal ===================== -->
  <div id="linkModal" class="ota-modal" aria-hidden="true">
    <div class="ota-modal-backdrop" onclick="closeLinkModal()"></div>
    <div class="ota-modal-panel" role="dialog" aria-modal="true" aria-labelledby="linkModalTitle">
      <div class="ota-modal-header">
        <h3 id="linkModalTitle" style="font-size:1.05rem;">Coder board link</h3>
        <button type="button" class="ota-close" onclick="closeLinkModal()" aria-label="Close">&times;</button>
      </div>
      <div class="ota-modal-body">
        <p class="muted" id="linkLead" style="font-size:.85rem;margin-bottom:10px;"></p>
        <div id="linkWires"></div>
        <p class="enc-hint" style="margin-top:12px;">
          The harness is pin-to-pin: <b>CDR 4 &harr; CTR 4</b>,
          <b>5 &harr; 5</b>, <b>6 &harr; 6</b>, plus a shared <b>GND</b>.
          Roles are opposite on the same numbers - the CDR drives 5 (its TX)
          and listens on 4, so this board listens on 5 and drives 4.
          <b>6</b> carries the READY beacon (optional, but it is what lets this
          check test the link without any data).
        </p>
      </div>
      <div class="ota-modal-footer">
        <button type="button" class="btn-glass" onclick="closeLinkModal()">Close</button>
      </div>
    </div>
  </div>

  <!-- ===================== OTA wizard modal (unchanged) ===================== -->
  <div id="otaModal" class="ota-modal" aria-hidden="true">
    <div class="ota-modal-backdrop" onclick="otaCancel()"></div>
    <div class="ota-modal-panel" role="dialog" aria-modal="true" aria-labelledby="otaModalTitle">
      <div class="ota-modal-header">
        <div class="ota-steps" aria-hidden="true">
          <span class="ota-step-dot" data-step="1"></span>
          <span class="ota-step-dot" data-step="2"></span>
          <span class="ota-step-dot" data-step="3"></span>
          <span class="ota-step-dot" data-step="4"></span>
        </div>
        <button type="button" class="ota-close" onclick="otaCancel()" aria-label="Close">&times;</button>
      </div>
      <div class="ota-modal-body">
        <section class="ota-step" data-step="1">
          <h3 id="otaModalTitle">Mute audio before updating</h3>
          <p>Audio will be muted on this server and on every selected player node while the update runs.</p>
          <label class="checkbox" style="margin-top:6px;">
            <input type="checkbox" id="otaRestoreMute" checked style="width:auto;">
            <span>Restore previous mute state when finished</span>
          </label>
        </section>
        <section class="ota-step" data-step="2">
          <h3>Select bin file</h3>
          <p>Choose <code>node_&lt;version&gt;.bin</code> for players, <code>server_&lt;version&gt;.bin</code> for this server, or <code>source_&lt;version&gt;.bin</code> for the source board.</p>
          
          <!-- ... Existing file picker code ... -->
          <input type="file" id="otaFiles" accept=".bin" style="display:none">
          <button type="button" class="btn-glass" id="otaPickFiles">Choose file…</button>
          
          <div id="otaUploadBar" class="ota-progress-bar" style="display:none;margin-top:16px;"><div class="ota-progress-fill" id="otaUploadBarFill"></div></div>
          <div id="otaUploadMsg" class="muted" style="margin-top:12px;">No file uploaded yet.</div>
          
          <!-- NEW: SPOOL STORAGE DIAGNOSTICS -->
          <div id="otaSpoolStats" style="margin-top: 14px; font-size: 0.8rem; color: var(--text-muted); font-family: ui-monospace, monospace;"></div>
          <div id="otaSpoolList" style="margin-top: 6px; max-height: 160px; overflow-y: auto; font-size: 0.75rem; font-family: ui-monospace, monospace; background: rgba(0,0,0,0.3); border: 1px solid rgba(255,255,255,0.1); border-radius: 8px; padding: 8px;"></div>
        </section>
        <section class="ota-step" data-step="3">
          <h3>Select targets</h3>
          <p id="otaTargetHint">--</p>
          <div id="otaServerRow" class="ota-target-row">
            <label class="checkbox"><input type="checkbox" id="otaDoServer" style="width:auto;"><span>Update <b>this server</b> (currently v<b id="otaServerVer">--</b>)</span></label>
            <div id="otaServerFile" class="ota-server-meta"></div>
          </div>
          <div id="otaSourceRow" class="ota-target-row">
            <label class="checkbox">
              <input type="checkbox" id="otaDoSource" style="width:auto;">
              <span>Update <b>source board</b> over UART</span>
            </label>
            <div id="otaSourceFile" class="ota-server-meta"></div>
          </div>
          <div id="otaCdrRow" class="ota-target-row">
            <label class="checkbox">
              <input type="checkbox" id="otaDoCdr" style="width:auto;">
              <span>Update <b>coder board</b> (over the inter-board link)</span>
            </label>
            <div id="otaCdrFile" class="ota-server-meta"></div>
            <button type="button" class="btn-glass" id="otaCdrBtn" onclick="otaCdrStart()"
                    style="margin-top:6px;">Send to coder board</button>
            <div id="otaCdrStatus" class="muted" style="margin-top:6px;font-size:.75rem;">idle</div>
          </div>
          <div class="ota-section-label ota-node-header">
            <span>Player nodes</span>
            <label class="checkbox ota-select-all"><input type="checkbox" id="otaSelectAll"><span>Select all</span></label>
          </div>
          <div id="otaNodeList" class="ota-targets-list"></div>
        </section>
        <section class="ota-step" data-step="4">
          <h3>Applying update</h3>
          <div id="otaNodeStatusList" class="ota-targets-list" style="max-height: 300px;"></div>
        </section>
        <div class="ota-log-wrap" id="otaLogWrap">
          <div class="ota-log-header">
            <span>Update log</span>
            <button type="button" class="ota-log-toggle" id="otaLogToggle">Hide</button>
          </div>
          <pre class="ota-log-pre" id="otaLogPre">(waiting for log lines…)</pre>
        </div>
      </div>
      <div class="ota-modal-footer">
        <button type="button" class="btn-glass" id="otaBackBtn" onclick="otaBack()">Back</button>
        <button type="button" class="btn-primary" id="otaNextBtn" onclick="otaNext()">OK</button>
      </div>
    </div>
  </div>

  <!-- ===================== Wi-Fi scan modal ===================== -->
  <div id="wifiScanModal" class="wifi-modal" aria-hidden="true">
    <div class="wifi-modal-panel" role="dialog" aria-modal="true" aria-label="Available networks">
      <div class="wifi-modal-header">
        <strong>Available networks</strong>
        <button type="button" class="btn btn-sm" onclick="closeWifiScan()">Close</button>
      </div>
      <div id="wifiScanList" class="wifi-modal-body">
        <div class="muted" style="padding:18px 20px;">Scanning…</div>
      </div>
    </div>
  </div>

  <!-- ===================== Server name modal ===================== -->
  <div id="nameModal" class="ota-modal" aria-hidden="true">
    <div class="ota-modal-backdrop" onclick="closeNameModal()"></div>
    <div class="ota-modal-panel" role="dialog" aria-modal="true" aria-label="Edit Server Name">
      <div class="ota-modal-header">
        <strong style="font-size:1rem;">Edit Server Name</strong>
        <button type="button" class="ota-close" onclick="closeNameModal()" aria-label="Close">&times;</button>
      </div>
      <div class="ota-modal-body">
        <p style="margin-bottom:12px;">Letters and numbers only. Becomes the <strong>.local</strong> address.</p>
        <div class="field">
          <label for="edit-name-input">Server name</label>
          <input type="text" id="edit-name-input" maxlength="32" pattern="[A-Za-z0-9]+"
                 autocomplete="off" autocapitalize="off" spellcheck="false"
                 onbeforeinput="if (event.data && /[^A-Za-z0-9]/.test(event.data)) event.preventDefault()">
        </div>
      </div>
      <div class="ota-modal-footer">
        <button type="button" class="btn-glass" onclick="closeNameModal()">Cancel</button>
        <button type="button" class="btn-primary" onclick="saveName()">Save Name</button>
      </div>
    </div>
  </div>

  <!-- ===================== Recording modals ===================== -->
  <div id="recordProgressOverlay" class="rec-overlay" aria-hidden="true">
    <div class="rec-panel">
      <h3>Recording Diagnostics</h3>
      <p class="muted" style="font-size:.85rem;line-height:1.5;">
        Capturing CPU/RAM, queue depths, drop counters, log lines every second.
        Auto-finishes after 10&nbsp;min &mdash; click <b>Finish Now</b> at any time to
        end the capture and generate the report immediately.
      </p>
      <div class="rec-progress-bar"><div class="rec-progress-fill" id="recordProgressFill"></div></div>
      <p class="rec-progress-text" id="recordProgressText">0.0s / 600s</p>
      <div style="display:flex;gap:10px;margin-top:16px;justify-content:flex-end;">
        <button type="button" class="btn-primary" id="recordFinishNowBtn">Finish Now</button>
      </div>
    </div>
  </div>

  <div id="recordResultOverlay" class="rec-overlay" aria-hidden="true">
    <div class="rec-panel rec-result-panel">
      <h3>Diagnostic Recording Complete</h3>
      <p class="muted" style="font-size:.82rem;margin-bottom:10px;">
        Copy or download. Paste the file for analysis.
      </p>
      <textarea class="rec-result-textarea" id="recordResultText" readonly></textarea>
      <div class="rec-result-actions">
        <button type="button" class="btn-glass" onclick="closeRecordResult()">Close</button>
        <button type="button" class="btn-glass" onclick="copyRecordResult()">Copy</button>
        <button type="button" class="btn-primary" onclick="downloadRecordResult()">Download .txt</button>
      </div>
    </div>
  </div>

  <!-- ===================== Equalizer (10-band, server-side) =============== -->
  <!-- [eq-modal] Same bands, range and endpoint as the PC dashboard's EQ:
       /api/audio/eq carries {"enabled","gains"[10],"bands"[10]}. -->
  <div id="eqModal" class="ota-modal" aria-hidden="true">
    <div class="ota-modal-backdrop" onclick="closeEqModal()"></div>
    <div class="ota-modal-panel" role="dialog" aria-modal="true" aria-label="Equalizer" style="max-width:640px;">
      <div class="ota-modal-header">
        <strong style="font-size:1rem;">10-band Equalizer</strong>
        <button type="button" class="ota-close" onclick="closeEqModal()" aria-label="Close">&times;</button>
      </div>
      <div class="ota-modal-body">
        <div class="log-controls" style="align-items:center;gap:10px;margin-bottom:4px;flex-wrap:wrap;">
          <button type="button" class="btn-glass" id="eqToggleBtn">Equalizer</button>
          <!-- [eq-presets] Same eight names on the PC dashboard. Picking one
               loads its curve; touching any band afterwards turns the
               selection into "Custom" and saves that as the custom curve. -->
          <label style="display:flex;align-items:center;gap:6px;font-size:.78rem;color:var(--text-muted);">
            Preset
            <select id="eqPresetSelect" aria-label="Equalizer preset curve">
              <option value="custom">Custom</option>
              <option value="flat">Flat</option>
              <option value="pop">Pop</option>
              <option value="rock">Rock</option>
              <option value="jazz">Jazz</option>
              <option value="classical">Classical</option>
              <option value="edm">EDM</option>
              <option value="vocal">Vocal</option>
            </select>
          </label>
          <button type="button" class="btn-glass" id="eqFlatBtn" style="padding:4px 10px;font-size:.75rem;">Flat</button>
          <span class="muted" id="eqStatus" style="font-size:.78rem;"></span>
        </div>
        <div id="eqBands" style="display:flex;gap:8px;justify-content:space-between;overflow-x:auto;padding:8px 0;"></div>
      </div>
      <div class="ota-modal-footer">
        <button type="button" class="btn-primary" onclick="closeEqModal()">Done</button>
      </div>
    </div>
  </div>

  <div id="toast" role="status" aria-live="polite"></div>

  <script>
    (function(){
    "use strict";

    var $ = function(id){ return document.getElementById(id); };
    var sanitizeName = function(s){ return (s||'').replace(/[^A-Za-z0-9]/g,''); };
    var setText = function(id, text){ var el = $(id); if (el && el.textContent !== text) el.textContent = text; };
    var updateText = function(id, text){ var el = $(id); if (el && el.innerHTML !== text) el.innerHTML = text; };

    // ---- Toast ----------------------------------------------------------
    var toastTimer;
    function toast(msg, kind) {
      var t = $('toast');
      if (!t) return;
      t.textContent = msg;
      t.className = 'show ' + (kind || '');
      clearTimeout(toastTimer);
      toastTimer = setTimeout(function(){ t.className = ''; }, 2600);
    }

    // ---- Global loading bar ---------------------------------------------
    var __loadingCount = 0;
    function showLoading() { __loadingCount++; var b = $('top-loading-bar'); if (!b) return; b.classList.remove('done'); b.classList.add('active'); }
    function hideLoading() {
      __loadingCount = Math.max(0, __loadingCount - 1); if (__loadingCount > 0) return;
      var b = $('top-loading-bar'); if (!b) return;
      b.classList.remove('active'); b.classList.add('done');
      setTimeout(function(){ if (__loadingCount === 0) b.classList.remove('done'); }, 500);
    }

    async function api(path, method, data, opts) {
      method = method || 'GET'; opts = opts || {};
      var fetchOpts = { method: method, headers: {} };
      if (data) { fetchOpts.headers['Content-Type'] = 'application/json'; fetchOpts.body = JSON.stringify(data); }
      if (!opts.silent) showLoading();
      try {
        var res = await fetch(path, fetchOpts);
        return await res.json();
      } catch (e) { return { ok: false }; }
      finally { if (!opts.silent) hideLoading(); }
    }

    // ---- Global state ---------------------------------------------------
    var isMuted       = false;
    var isQuietMode   = false;
    var currentTabId  = 'tab-zones';
    // [subtab-default-is-encoding] Advanced has exactly one panel and it is
    // marked `active` in the markup, so the tracked sub-tab must say the same.
    // It used to say 'adv-status' (a panel that no longer exists), which
    // silently disabled every `currentSubTab === 'adv-encoding'` reload path.
    var currentSubTab = 'adv-encoding';
    var playbackMode  = 'off';
    var currentSource = 'BT';
    var zonesData     = [];
    var zonesKey      = '';
    var playersData   = [];
    var playersKey    = '';
    var serversData   = [];
    var serversKey    = '';
    // [node-latency-map] ip -> latencyMs from /api/stats; painted on the zone
    // chips. Zones re-render only when /api/state changes, so a latency tick
    // repaints the chips itself (see paintNodeLatency).
    var nodeLatency   = {};
    var dlnaEnabled   = null;
    var activeDrags   = { buffer: false };
    var pendingDefaultSourceSave = null;
    var pendingModeSave = null;
    var pendingModeSaveTimer = null;
    var setModeSeq = 0;

    // ====================================================================
    //  Tab navigation
    // ====================================================================
    window.openTab = function (evt, tabId) {
      currentTabId = tabId;
      document.querySelectorAll('.tab-content').forEach(function(el){ el.classList.remove('active'); });
      document.querySelectorAll('.menu-bar .nav-btn').forEach(function(el){ el.classList.remove('active'); });
      var panel = $(tabId);
      if (panel) panel.classList.add('active');
      if (evt && evt.currentTarget) evt.currentTarget.classList.add('active');

      if (tabId === 'tab-settings') loadNetworkState();
      if (tabId === 'tab-dlna')     loadDlnaState();
      if (tabId === 'tab-zones')    { refreshStatus(); fetchHeavyStats(); }

      var showNetActions = (tabId === 'tab-settings');
      var saveB = $('net-save-btn'), revB = $('net-revert-btn');
      if (saveB) saveB.style.display = showNetActions ? '' : 'none';
      if (revB)  revB.style.display  = showNetActions ? '' : 'none';
    };

    window.openSubTab = function (subtabId) {
      currentSubTab = subtabId;
      document.querySelectorAll('.sub-panel').forEach(function(el){ el.classList.remove('active'); });
      document.querySelectorAll('.sub-tab-btn').forEach(function(el){ el.classList.remove('active'); });
      var panel = $(subtabId);
      if (panel) panel.classList.add('active');
      var btn = document.querySelector('.sub-tab-btn[data-subtab="' + subtabId + '"]');
      if (btn) btn.classList.add('active');

      if (subtabId === 'adv-encoding') loadEncoderSettings();
    };

    // ====================================================================
    //  Mode / source / volume
    // ====================================================================
    async function setMode(m) {
      var seq = ++setModeSeq;

      // [mode-switch-flush] (unchanged — captures in-flight encoder edits
      // into the OLD mode's preset before we leave it)
      if (encSendTimer) {
        clearTimeout(encSendTimer);
        encSendTimer = null;
        try {
          await fetch('/api/audio/encoding', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify(encBuildPayload())
          });
        } catch (e) { /* best-effort; mode switch takes priority */ }
      }
      if (seq !== setModeSeq) return;

      var sel = $('mode-select');
      if (sel && sel.value !== m) sel.value = m;
      playbackMode = m;

      // [pending-mode-save-fix]
      // Optimistically lock the dropdown across the round-trip. Without
      // this, the very next encApplyFromResponse() (called by the
      // loadEncoderSettings() below) reverts the select to whatever the
      // server still reports — which is exactly the "music → snaps back
      // to movie" bug. refreshStatus() already honours this flag; the
      // encoder-form path (Patch 3) is what was missing the guard.
      pendingModeSave = m;
      if (pendingModeSaveTimer) clearTimeout(pendingModeSaveTimer);
      pendingModeSaveTimer = setTimeout(function(){
        if (pendingModeSave === m && seq === setModeSeq) {
          // Server never confirmed within 10 s. Give up and re-sync
          // so the UI shows reality rather than a stuck optimistic state.
          pendingModeSave = null;
          pendingModeSaveTimer = null;
          refreshStatus();
        }
      }, 10000);

      var r = await api('/api/config', 'POST', { mode: playbackMode });
      if (seq !== setModeSeq) return;   // superseded by a newer click

      if (!r || !r.ok) {
        // Server refused the switch (validation, preset missing, etc.).
        // Release the lock immediately and revert.
        pendingModeSave = null;
        if (pendingModeSaveTimer) { clearTimeout(pendingModeSaveTimer); pendingModeSaveTimer = null; }
        toast('Mode change rejected by server', 'err');
        refreshStatus();
        return;
      }

      if (currentSubTab === 'adv-encoding') loadEncoderSettings();
    }

    // [quiet-in-action-bar] Quiet and Mute-all are the PC's pill buttons in the
    // Zones action bar now.
    // [quiet-label-fixed] The label never changes. It used to swap to
    // "Quiet ON", which shortened/lengthened the pill and shifted the other
    // three as it toggled. The green `active` fill is the on/off indicator;
    // the tooltip still spells the state out in words.
    function paintQuietButton() {
      var btn = $('quietAllBtn');
      if (!btn) return;
      btn.classList.toggle('active', !!isQuietMode);
      btn.setAttribute('aria-pressed', isQuietMode ? 'true' : 'false');
      btn.title = isQuietMode
        ? 'Quiet Mode is ON for every room \u2014 tap to turn it off'
        : 'Quiet Mode for every room: band-passed, quieter stream';
    }
    // [quiet-actual-state] Optimistic paint first (the button answers the
    // tap immediately), then the server's own quietMode wins: if the POST
    // was refused, or another client changed it, the button snaps back to
    // the truth instead of lying.
    async function toggleQuietMode() {
      var want = !isQuietMode;
      isQuietMode = want;
      paintQuietButton();
      var r = await api('/api/config', 'POST', { quietMode: want });
      if (!r || !r.ok) {
        isQuietMode = !want;
        paintQuietButton();
        toast('Quiet Mode not accepted by server', 'err');
      }
    }
    window.toggleQuietMode = toggleQuietMode;

    // [eq-panel] The 10-band equaliser lives on the server (EVDEq.h) and is
    // reached through /api/audio/eq, the same JSON the PC dashboard uses.
    // Gains are dB per ISO octave band; the server skips a band above its
    // Nyquist, so 16k does nothing at a 24 kHz Opus rate.
    //
    // [eq-presets] The eight curves below are byte-identical to the PC
    // dashboard's EQ_PRESETS (EnkelvoudPC/web/dashboard.html) so a curve
    // picked on one dashboard means the same thing on the other. "Custom" is
    // not a curve: it is whatever the user last dialled in by hand, and any
    // band move while a named preset is selected switches the dropdown to
    // Custom and saves the result as the custom curve.
    var EQ_PRESETS = {
      flat:      [0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
      pop:       [-1, 2, 4, 5, 3, 0, -1, -1, 1, 2],
      rock:      [5, 4, 3, 1, -1, -2, -1, 1, 3, 4],
      jazz:      [3, 2, 1, 2, -1, -1, 0, 1, 2, 3],
      classical: [4, 3, 2, 1, -1, -1, 0, 2, 3, 4],
      edm:       [6, 5, 2, 0, -2, 2, 1, 2, 5, 4],
      vocal:     [-3, -2, -1, 1, 4, 5, 4, 2, -1, -2]
    };
    var EQ_PRESET_LABELS = { flat: 'Flat', pop: 'Pop', rock: 'Rock',
                             jazz: 'Jazz', classical: 'Classical',
                             edm: 'EDM', vocal: 'Vocal', custom: 'Custom' };

    var eqState = { enabled: false, gains: [], bands: [], preset: 'custom',
                    custom: [0, 0, 0, 0, 0, 0, 0, 0, 0, 0] };
    var eqSendTimer = null;
    var eqLoaded = false;

    function eqCurve(name) {
      if (name === 'custom') return (eqState.custom || []).slice();
      var c = EQ_PRESETS[name];
      return c ? c.slice() : null;
    }
    function eqPaintPreset() {
      var sel = $('eqPresetSelect');
      if (sel && sel.value !== eqState.preset) sel.value = eqState.preset;
    }
    function eqPresetNameFromCurve(gains) {
      // Exact match against a named curve, else this is a custom curve.
      var keys = Object.keys(EQ_PRESETS);
      for (var i = 0; i < keys.length; i++) {
        var p = EQ_PRESETS[keys[i]], same = true;
        for (var b = 0; b < 10; b++) {
          if (Math.abs((gains[b] || 0) - p[b]) > 0.01) { same = false; break; }
        }
        if (same) return keys[i];
      }
      return 'custom';
    }

    function eqLabel(hz) {
      return hz >= 1000 ? (hz / 1000) + 'k' : String(hz);
    }
    function eqFormatDb(v) {
      return (v > 0 ? '+' : '') + (Number(v) || 0).toFixed(1) + ' dB';
    }
    function eqPaintToggle() {
      var b = $('eqToggleBtn');
      if (b) {
        b.textContent = 'Equalizer';
        b.classList.toggle('active', !!eqState.enabled);
      }
      var pill = $('eqBtn');
      if (pill) pill.classList.toggle('active', !!eqState.enabled);
    }
    function eqRender() {
      var wrap = $('eqBands');
      if (!wrap) return;
      var html = '';
      eqState.bands.forEach(function(hz, i){
        var g = eqState.gains[i] || 0;
        html +=
          '<div style="display:flex;flex-direction:column;align-items:center;gap:6px;min-width:46px;">' +
            '<span class="muted" id="eq-val-' + i + '" style="font-size:.7rem;font-variant-numeric:tabular-nums;">' + eqFormatDb(g) + '</span>' +
            '<input type="range" class="eq-slider" data-band="' + i + '" min="-12" max="12" step="0.5" value="' + g + '"' +
              ' style="writing-mode:vertical-lr;direction:rtl;width:24px;height:150px;accent-color:#8e2de2;"' +
              ' aria-label="' + hz + ' Hz band">' +
            '<span class="muted" style="font-size:.7rem;">' + eqLabel(hz) + '</span>' +
          '</div>';
      });
      wrap.innerHTML = html;
      Array.prototype.forEach.call(wrap.querySelectorAll('.eq-slider'), function(el){
        el.addEventListener('input', function(){
          var i = parseInt(el.getAttribute('data-band'), 10);
          eqState.gains[i] = parseFloat(el.value);
          var lab = $('eq-val-' + i);
          if (lab) lab.textContent = eqFormatDb(eqState.gains[i]);
          // [preset-becomes-custom] Moving a band while a named curve is
          // selected turns the selection into Custom and saves the hand-made
          // curve as the custom one, which is what the operator just built.
          if (eqState.preset !== 'custom') {
            eqState.preset = 'custom';
            eqState.custom = eqState.gains.slice();
            eqPaintPreset();
          } else {
            eqState.custom = eqState.gains.slice();
          }
          eqScheduleSend();
        });
      });
      eqPaintToggle();
    }
    function eqScheduleSend() {
      if (eqSendTimer) clearTimeout(eqSendTimer);
      eqSendTimer = setTimeout(async function() {
        eqSendTimer = null;
        var body = { gains: eqState.gains, preset: eqState.preset };
        if (eqState.preset === 'custom') body.custom = eqState.custom;
        var r = await api('/api/audio/eq', 'POST', body);
        var st = $('eqStatus');
        if (st) st.textContent = (r && r.ok) ? 'applied' : 'not applied';
      }, 200);
    }
    // [eq-preset-apply] Picking a curve from the dropdown replaces all ten
    // gains and persists both the curve and the selection.
    async function eqApplyPreset(name) {
      var curve = eqCurve(name);
      if (!curve) return;
      eqState.preset = name;
      eqState.gains = curve.slice();
      if (name === 'custom') eqState.custom = curve.slice();
      eqRender();
      eqPaintPreset();
      var st = $('eqStatus');
      if (st) st.textContent = 'applying\u2026';
      var body = { gains: eqState.gains, preset: eqState.preset };
      if (eqState.preset === 'custom') body.custom = eqState.custom;
      var r = await api('/api/audio/eq', 'POST', body);
      if (st) st.textContent = (r && r.ok) ? (EQ_PRESET_LABELS[name] || name) + ' applied' : 'not applied';
    }
    async function eqLoad() {
      var r = await api('/api/audio/eq', 'GET', undefined, { silent: true });
      if (!r || !r.ok) return false;
      eqState.enabled = !!r.enabled;
      eqState.gains = (r.gains || []).slice();
      eqState.bands = (r.bands || []).slice();
      // Older firmware sends no preset/custom: derive them from the curve so
      // the dropdown is never blank or wrong.
      eqState.preset = (r.preset && (r.preset === 'custom' || EQ_PRESETS[r.preset]))
        ? r.preset : eqPresetNameFromCurve(eqState.gains);
      eqState.custom = (r.custom && r.custom.length === 10)
        ? r.custom.slice()
        : (eqState.preset === 'custom' ? eqState.gains.slice() : eqState.custom);
      eqLoaded = true;
      eqRender();
      eqPaintPreset();
      return true;
    }
    window.openEqPanel = async function() {
      var m = $('eqModal');
      if (!m) return;
      m.classList.add('open');
      m.setAttribute('aria-hidden', 'false');
      var st = $('eqStatus');
      if (st) st.textContent = 'loading\u2026';
      var ok = await eqLoad();
      if (st) st.textContent = ok ? '' : 'equalizer unavailable on this server';
    };
    window.closeEqModal = function() {
      var m = $('eqModal');
      if (!m) return;
      m.classList.remove('open');
      m.setAttribute('aria-hidden', 'true');
    };
    (function eqBind() {
      var toggle = $('eqToggleBtn');
      if (toggle) toggle.addEventListener('click', async function(){
        eqState.enabled = !eqState.enabled;
        eqPaintToggle();
        var r = await api('/api/audio/eq', 'POST', { enabled: eqState.enabled });
        if (!r || !r.ok) { eqState.enabled = !eqState.enabled; eqPaintToggle(); }
      });
      var flat = $('eqFlatBtn');
      if (flat) flat.addEventListener('click', function(){
        eqApplyPreset('flat');
      });
      var presetSel = $('eqPresetSelect');
      if (presetSel) presetSel.addEventListener('change', function(){
        eqApplyPreset(presetSel.value);
      });
      // Paint the EQ pill's state on load without opening the panel.
      eqLoad();
    })();

    async function setSource(src) {
      var r = await api('/api/source', 'POST', { source: src });
      if (r && r.ok) {
        currentSource = src;
        if (pendingDefaultSourceSave) clearTimeout(pendingDefaultSourceSave);
        pendingDefaultSourceSave = setTimeout(async function(){
          pendingDefaultSourceSave = null;
          await api('/api/config', 'POST', { defaultSource: currentSource });
        }, 6000);
      } else {
        toast('Source change not accepted', 'err');
      }
      paintSourcePick();
    }

    // [source-is-input-selector] The Source page is a single <select>. This
    // keeps it showing what the server actually reports, so a change made
    // from another phone (or a source-only OTA re-asserting BT) is visible
    // here without a reload.
    function paintSourcePick() {
      var sel = $('source-select');
      if (sel && currentSource && sel.value !== currentSource) sel.value = currentSource;
    }
    window.setSourcePick = function (src) { setSource(src); };

    function syncSourceFromState(s) {
      var src = (s && s.receiverAudio && s.receiverAudio.source) || '';
      if (src && src !== currentSource) {
        currentSource = src;
        paintSourcePick();
      }
      var m = s && s.mode;
      if (!pendingModeSave && m && m !== playbackMode) {
        playbackMode = m;
        var sel = $('mode-select');
        if (sel && sel.value !== m) sel.value = m;
      }
    }

    // [mute-all-is-per-room] Mute all is not a separate master flag: it
    // toggles every room's own `muted` flag, so each room's Mute Room button
    // turns red and any room can be unmuted again on its own. Nothing here
    // touches masterMuted (reserved for the OTA wizard).
    //
    // The paint happens before the round-trip: waiting for the next
    // /api/state poll made the buttons look dead for a second, which read as
    // "Mute all does nothing".
    async function muteAllZones() {
      if (isMuted) { toast('Master mute active (OTA)'); return; }
      if (!zonesData.length) return;
      var allMuted = zonesData.every(function(z){ return z.muted; });
      var wantMute = !allMuted;
      zonesData.forEach(function(z){ z.muted = wantMute; });
      paintRoomMutes();
      paintMuteAllButton();
      var results = await Promise.all(zonesData.map(function(z){
        return api('/api/zones/config', 'POST', { zoneId: z.id, muted: wantMute }, { silent: true });
      }));
      if (results.some(function(r){ return !r || !r.ok; })) {
        toast('Some rooms could not be updated', 'err');
      }
      zonesKey = '';           // force a real re-render from the server
      await refreshStatus();
    }
    window.muteAllZones = muteAllZones;

    // Repaints the per-room Mute Room buttons from zonesData without a full
    // re-render, so a toggle is visible on the next frame. renderZones()
    // stamps data-zone on every card for this.
    function paintRoomMutes() {
      var btns = document.querySelectorAll('#zonesContainer .zone-mute-btn[data-zone]');
      for (var i = 0; i < btns.length; i++) {
        var id = btns[i].getAttribute('data-zone');
        var zone = null;
        (zonesData || []).forEach(function(z){ if (z.id === id) zone = z; });
        if (!zone) continue;
        btns[i].classList.toggle('btn-mute-active', !!zone.muted);
        btns[i].setAttribute('aria-pressed', zone.muted ? 'true' : 'false');
        btns[i].setAttribute('aria-label', zone.muted ? 'Unmute this room' : 'Mute this room');
        btns[i].title = zone.muted ? 'Room is muted - click to unmute' : 'Mute this room';
      }
    }

    // Paints the bulk-mute button. Reflects EITHER server masterMuted
    // (OTA-driven) OR all-zones-muted, so the icon is honest in both states.
    function paintMuteAllButton() {
      var btn = $('muteAllBtn');
      if (!btn) return;
      var allZonesMuted = zonesData.length > 0 && zonesData.every(function(z){ return z.muted; });
      var effectiveMuted = isMuted || allZonesMuted;
      btn.classList.toggle('active', effectiveMuted);
      btn.title = effectiveMuted
        ? (isMuted ? 'Muted (server/OTA)' : 'All rooms muted \u2014 click to unmute all')
        : 'Mute every room (per-room mute is kept)';
    }

    // [node-latency-chip] Per-node latency lives on the node chip in Zones,
    // fed by /api/stats (the same number the old Advanced > Status list
    // showed). The chip is created by renderZones(); a stats tick only
    // rewrites the text so dragging a node does not lose its handle.
    // [node-chip-line] Latency cell, same thresholds as the PC dashboard:
    // amber from 80 ms, red from 250 ms, a dash before the node reports.
    function latClass(ms) { return 'node-lat' + (ms >= 250 ? ' bad' : (ms >= 80 ? ' warn' : '')); }
    function latencyHtml(ms) {
      if (typeof ms !== 'number' || ms < 0) return '<span class="node-lat" title="no stats yet">&mdash;</span>';
      return '<span class="' + latClass(ms) + '" title="reported latency">' + Math.round(ms) + ' ms</span>';
    }
    function paintNodeLatency() {
      var chips = document.querySelectorAll('.node-chip[data-ip]');
      for (var i = 0; i < chips.length; i++) {
        var el = chips[i].querySelector('.node-lat');
        if (!el) continue;
        var ms = nodeLatency[chips[i].getAttribute('data-ip')];
        if (typeof ms === 'number' && ms >= 0) {
          el.textContent = Math.round(ms) + ' ms';
          el.className = latClass(ms);
        } else {
          el.textContent = '\u2014';
          el.className = 'node-lat';
        }
      }
    }
    window.paintNodeLatency = paintNodeLatency;

    // DLNA is a page of its own now; its state is pulled when it is opened
    // and after every toggle.
    async function loadDlnaState() {
      var btn = $('status-dlna-toggle'), state = $('status-dlna-state');
      if (!btn || !state) return;
      var j = await api('/api/dlna', 'GET', null, { silent: true });
      if (!j || !j.ok) { state.textContent = 'unavailable'; return; }
      dlnaEnabled = !!j.enabled;
      paintDlnaState();
    }
    // [dlna-nav-toggle] DLNA is a Quiet-style toggle in the header: it turns the
    // advertisement on/off, it does not open a page.
    function paintDlnaState() {
      var b = $('nav-dlna-toggle');
      if (!b) return;
      b.classList.toggle('active', !!dlnaEnabled);
      b.setAttribute('aria-pressed', dlnaEnabled ? 'true' : 'false');
      b.title = 'DLNA advertisement: ' + (dlnaEnabled ? 'on' : 'off') + ' (click to toggle)';
    }
    window.toggleDlnaNav = async function() {
      var b = $('nav-dlna-toggle');
      if (b) b.disabled = true;
      var j = await api('/api/dlna', 'POST', { enabled: !dlnaEnabled });
      if (j && j.ok) dlnaEnabled = !!j.enabled;
      if (b) b.disabled = false;
      paintDlnaState();
    };
    window.loadDlnaState = loadDlnaState;

    // ====================================================================
    //  Name modal
    // ====================================================================
    window.openNameModal = function () {
      var modal = $('nameModal'), input = $('edit-name-input');
      if (!modal || !input) return;
      var current = ($('server-title-text') && $('server-title-text').textContent || 'Enkelvoud').trim();
      input.value = current;
      modal.classList.add('open');
      modal.setAttribute('aria-hidden', 'false');
      setTimeout(function(){ input.focus(); input.select(); }, 100);
    };
    window.closeNameModal = function () {
      var modal = $('nameModal');
      if (modal) { modal.classList.remove('open'); modal.setAttribute('aria-hidden', 'true'); }
    };
    window.saveName = async function () {
      var input = $('edit-name-input');
      if (!input) return;
      var newName = (input.value || '').replace(/[^A-Za-z0-9]/g, '');
      if (!newName) { alert('Server name is required.'); return; }
      if (newName.length > 32) { alert('Server name must be 32 characters or fewer.'); return; }
      var r = await api('/api/config', 'POST', { serverName: newName });
      if (!r || !r.ok) { alert('Could not save name'); return; }
      setText('server-title-text', newName);
      var hiddenNet = $('net-server-name');
      if (hiddenNet) hiddenNet.value = newName;
      closeNameModal();
      if (confirm('Name saved. Reboot now so the new .local address takes effect?')) {
        fetch('/api/restart', { method: 'POST' }).catch(function(){});
      }
    };
    (function(){
      var nameInput = $('edit-name-input');
      if (!nameInput) return;
      nameInput.addEventListener('keydown', function(e){
        if (e.key === 'Enter') { e.preventDefault(); saveName(); }
      });
    })();

    // ====================================================================
    //  Status refresh / heavy stats
    // ====================================================================
    async function fetchHeavyStats() {
      var s = await api('/api/stats', 'GET', undefined, { silent: true });
      if (!s || !s.ok) return;
      // [ota-heap-safety-client] Server returns {"ok":true,"ota":true}
      // during OTA. The field set is intentionally empty there, so
      // rendering would show undefined/garbage. Hold the panel on its
      // last good snapshot instead.
      if (s.ota) return;
      // [node-latency-map] Advanced > Status was removed. The only thing this
      // poll now feeds is the per-node latency shown on the Zones chips; the
      // rest of the payload stays available to the Analyze recording, which
      // polls /api/stats itself.
      var lat = {};
      (s.nodes || []).forEach(function(n){
        if (n && n.ip && typeof n.latencyMs === 'number') lat[n.ip] = n.latencyMs;
      });
      nodeLatency = lat;
      paintNodeLatency();
      // [dynamic-source-rate] Populate the Transport section with the
      // measured I2S clock, not a hardcoded value. The field is on the
      // Advanced > Encoding panel, so it may not be in the DOM yet; the
      // guard covers that.
      (function(){
        var el = document.getElementById('enc-source-rate');
        if (el && s.sourceSampleRate) {
          el.textContent = s.sourceSampleRate.toLocaleString() + ' Hz';
        }
      })();
    }

    async function refreshStatus() {
      if (document.hidden) return;
      var s = await api('/api/state', 'GET', undefined, { silent: true });
      if (!s || !s.ok) return;
      setText('server-title-text', s.serverName || 'Enkelvoud');
      paintSourcePick();
      paintQuietButton();

      // [mute-state-from-zone-flags] Mute all is the per-room flags, so the
      // bulk button's own state has to come from the zones this call fills
      // in. Without this the button kept the previous call's state (it was
      // painted before s.zones was unpacked), and the next click asked the
      // server for the opposite of what was on screen.
      paintMuteAllButton();

      (function paintLoadPills(){
        // [pills-selector-fix] Removed the '#' prefix. $ is document.getElementById.
        var c0 = $('stat-core0'), c1 = $('stat-core1'), rm = $('stat-ram'), dm = $('stat-dma'),
            ps = $('stat-ps');   // [psram-pill] 8 MB PSRAM used on this board
        
        function setPill(el, text, pct, extraClass) {
          if (!el) return;
          el.textContent = text;
          el.classList.remove('warn', 'crit');
          if (extraClass) el.classList.add(extraClass);
          if (typeof pct === 'number' && pct >= 0) {
            if (pct >= 85) el.classList.add('crit');
            else if (pct >= 65) el.classList.add('warn');
          }
        }
        
        // [cpu-pill-honesty] Show n/a rather than "0 %" when the queue
        // has depth — a system that is clearly serving audio traffic
        // cannot honestly be 0 % busy. This matches the server-side
        // diagnostic in handleApiState(). A truly idle node still
        // reports 0 %.
        var queueBusy = ((s.rawQueueDepth | 0) > 0) || ((s.opusQueueDepth | 0) > 0);
        function cpuLabel(prefix, v) {
          if (typeof v !== 'number' || v < 0) return prefix + ' n/a';
          if (v < 2 && queueBusy) return prefix + ' n/a';
          return prefix + ' ' + v + '%';
        }
        setPill(c0, cpuLabel('C0', s.cpuCore0Pct), s.cpuCore0Pct);
        setPill(c1, cpuLabel('C1', s.cpuCore1Pct), s.cpuCore1Pct);

        // [cdr-resource-pills] Same three numbers for the coder board. The
        // whole group hides when the link is down, so a stale value from a
        // disconnected board never sits next to this board's live one.
        var cd = s.cdrLink || null;
        var cc0 = $('cdr-core0'), cc1 = $('cdr-core1'), crm = $('cdr-ram');
        var coff = $('cdr-offline');
        var cdrUp = !!(cd && cd.online);
        // Offline is its own pill: silently hiding the group made a dead link
        // look like a dashboard that simply has no such feature.
        if (coff) {
          coff.style.display = cdrUp ? 'none' : '';
          if (!cdrUp) setPill(coff, 'CDR offline', 100);
        }
        if (cc0) cc0.style.display = cdrUp ? '' : 'none';
        if (cc1) cc1.style.display = cdrUp ? '' : 'none';
        if (crm) crm.style.display = cdrUp ? '' : 'none';
        // [link-wire-health] Pill + modal. The pill is the manual entry point;
        // the modal also opens once per page load when a wire is down, so the
        // operator is told WHICH cable to look at instead of "link down".
        paintLinkHealth(cd);
        if (cdrUp) {
          var cdC0 = (typeof cd.c0 === 'number') ? cd.c0 : -1;
          var cdC1 = (typeof cd.c1 === 'number') ? cd.c1 : -1;
          setPill(cc0, cpuLabel('CDR C0', cdC0), cdC0);
          setPill(cc1, cpuLabel('CDR C1', cdC1), cdC1);
          var cdHeap = (typeof cd.heapPct === 'number') ? cd.heapPct : -1;
          var cdTxt = (cdHeap >= 0) ? ('CDR RAM ' + cdHeap + '%') : 'CDR RAM n/a';
          if (cc0) cc0.title = 'Coder board (EVDCDR) core 0 CPU';
          if (crm) crm.title = 'Coder board internal heap used' +
                               (cd.heapFree ? (' (' + Math.round(cd.heapFree / 1024) + ' KiB free)') : '');
          setPill(crm, cdTxt, cdHeap);

          // [psram-pill] Coder board 8 MB PSRAM usage, reported in its STATUS
          // frame as "pp". -1 means the board did not report it (old firmware).
          var cps = $('cdr-psram');
          if (cps) {
            if (typeof cd.psramPct === 'number' && cd.psramPct >= 0) {
              cps.style.display = '';
              setPill(cps, 'CDR PSRAM ' + cd.psramPct + '%', cd.psramPct);
            } else {
              cps.style.display = 'none';
            }
          }
        }

        // [ram-pill-fragmentation] Show the largest contiguous free block
        // inline. A "RAM 40 %" pill with a "max 3 KiB" suffix is the
        // exact signature of "looks fine, next malloc will fail". Warn-
        // color when the largest block cannot hold the OTA job task
        // stack (4 KiB) with headroom.
        if (typeof s.heapUsedPct === 'number') {
          var maxAlloc = (typeof s.heapMaxAlloc === 'number') ? s.heapMaxAlloc : -1;
          var peak = (typeof s.heapPeakUsedPct === 'number') ? s.heapPeakUsedPct : -1;
          // [pills-percent-only] Percentages only: the "· max 62.0 KiB" tail
          // made the pill long and mixed units. The max-alloc value still
          // drives the warning colour.
          var extraCls = (maxAlloc >= 0 && maxAlloc < 8192) ? 'warn' : null;
          setPill(rm, 'RAM ' + s.heapUsedPct + '%', s.heapUsedPct, extraCls);
        }

        // [dma-pill] DMA-capable free bytes — the number that gates WiFi
        // and Opus reliability on this SoC. Hidden on firmware that does
        // not send it.
        if (dm) {
          if (typeof s.dmaFreeBytes === 'number') {
            dm.style.display = '';
            var warnDma = (s.dmaFreeBytes < 24576); // < 24 KiB is a red flag
            setPill(dm, 'DMA ' + ((s.dmaFreeBytes / 1024) | 0) + ' KiB',
              warnDma ? 80 : 20);
          } else {
            dm.style.display = 'none';
          }
        }

        if (ps) {
          if (s.psramTotalBytes > 0) {
            ps.style.display = '';
            setPill(ps, 'PSRAM ' + (s.psramUsedPct || 0) + '%', s.psramUsedPct || 0);
          } else {
            ps.style.display = 'none';
          }
        }
      })();

      if (!activeDrags.buffer) {
        var b = s.audioBufferMs;
        var bEl = $('buffer-latency'), bVal = $('buffer-latency-val');
        if (bEl && document.activeElement !== bEl && bEl.value !== String(b)) {
          bEl.value = b;
        }
        if (bVal) bVal.textContent = b + ' ms';
        // [audio-buffer-per-mode-sync] ALWAYS sync encState from the
        // server value when not actively dragging. Previously this only
        // ran inside the `bEl.value !== b` branch, so if the DOM slider
        // already matched the server (e.g. old mode also had 150 ms),
        // encState stayed stale and the next Save wrote the wrong
        // preset's bufferMs.
        if (typeof b === 'number') encState.bufferMs = b;
      }   
      // [pending-mode-save-confirm]
      // The optimistic lock set by setMode() is released here as soon as
      // the poll observes the server has applied the request. Healthy
      // switches clear within ≤ 4 s; the 10 s timeout in setMode() is
      // only the failure fallback.
      var modeJustConfirmed = false;
      if (pendingModeSave && s.mode === pendingModeSave) {
        pendingModeSave = null;
        if (pendingModeSaveTimer) { clearTimeout(pendingModeSaveTimer); pendingModeSaveTimer = null; }
        modeJustConfirmed = true;
      }
      if (modeJustConfirmed && currentSubTab === 'adv-encoding') {
        // [mode-confirm-form-reload] Lock released; re-pull the encoder
        // form so stale field values (complexity/bitrate/VBR) written by
        // the mid-switch encApplyFromResponse() are replaced with the new
        // mode's preset. Guarded by modeJustConfirmed so it fires exactly
        // once per successful mode switch, not on every poll.
        loadEncoderSettings();
      }
      if (!pendingModeSave && s.mode && s.mode !== playbackMode) {
        playbackMode = s.mode;
        var sel = $('mode-select');
        if (sel && sel.value !== s.mode) sel.value = s.mode;
        // [mode-switch-form-reload] A mode change came from elsewhere
        // (another browser tab, an API call, or the 1 s debounce in
        // setMode() finally landing). Reload the encoder form so it does
        // not keep showing the previous mode's values.
        if (currentSubTab === 'adv-encoding') loadEncoderSettings();
      }
      if (s.masterMuted !== isMuted) {
        isMuted = s.masterMuted;
      }
      if (s.quietMode !== undefined && s.quietMode !== isQuietMode) {
        isQuietMode = s.quietMode;
        paintQuietButton();
      }
      if (s.zones) {
        var k = zonesSignature(s.zones);
        if (k !== zonesKey) {
          if (zonesBusy()) {
            zonesRenderPending = true;      // repaint once the gesture ends
          } else {
            zonesKey = k; zonesData = s.zones; renderZones();
          }
        }
      }
      if (s.players) {
        var pk = JSON.stringify(s.players);
        if (pk !== playersKey) { playersKey = pk; playersData = s.players; renderDiscovered(); }
      }
      if (s.servers) {
        var sk = JSON.stringify([s.role, s.leaderId, s.priority, s.servers]);
        if (sk !== serversKey) { serversKey = sk; serversData = s.servers; renderServers(s); }
      }
      paintMuteAllButton();
      syncSourceFromState(s);
      // [eq-pill-truth] Another client may have switched the equalizer on or
      // off; the EQ pill's state is only re-pulled when it disagrees.
      if (eqLoaded && eqState.enabled !== !!(s.eqEnabled)) {
        eqState.enabled = !!s.eqEnabled;
        eqPaintToggle();
      }
    }

    // ====================================================================
    //  Zones rendering
    // ====================================================================
    // [zones-signature] The repaint key deliberately ignores the volatile
    // fields (node "known" flag, version string) so a node going offline does
    // not rebuild the DOM under the user's finger. Room structure, names,
    // volumes, mute states and node membership still trigger a rebuild.
    function zonesSignature(zones) {
      return JSON.stringify((zones || []).map(function (z) {
        var nodes = (z.nodes || []).map(function (n) {
          return (n.ip || '') + '=' + (n.name || '');
        }).join(',');
        return [z.id, z.name, z.volume, z.muted ? 1 : 0, nodes];
      }));
    }

    // [zones-busy-guard] While a slider is being dragged or a field in the
    // room list has focus, a rebuild would throw the widget away mid-gesture.
    // The refresh is deferred until the gesture ends.
    var zonesPointerDown   = false;
    var zonesRenderPending = false;
    function zonesBusy() {
      var cont = $('zonesContainer');
      if (!cont) return false;
      if (zonesPointerDown) return true;
      var ae = document.activeElement;
      if (ae && cont.contains(ae)) {
        var t = (ae.tagName || '').toLowerCase();
        if (t === 'input' || t === 'select' || t === 'textarea') return true;
      }
      return false;
    }
    document.addEventListener('pointerdown', function (e) {
      var c = $('zonesContainer');
      if (c && e.target && c.contains(e.target)) zonesPointerDown = true;
    }, true);
    document.addEventListener('pointerup', function () {
      if (!zonesPointerDown) return;
      zonesPointerDown = false;
      setTimeout(function () {
        if (zonesRenderPending) { zonesRenderPending = false; zonesKey = ''; refreshStatus(); }
      }, 250);
    }, true);

    function renderZones() {
      var container = $('zonesContainer');
      if (!container) return;
      var html = '';
      zonesData.forEach(function(zone){
        var safeName = (zone.name || '').replace(/"/g, '&quot;');
        // [zone-header-controls] name | volume | mute | Del, on one row -
        // byte-identical to the PC dashboard's room card.
        var muteBtn =
          '<button type="button" data-zone="' + zone.id + '" class="btn-glass zone-mute-btn' + (zone.muted ? ' btn-mute-active' : '') + '" ' +
                  'aria-pressed="' + (zone.muted ? 'true' : 'false') + '" ' +
                  'aria-label="' + (zone.muted ? 'Unmute this room' : 'Mute this room') + '" ' +
                  'onclick="toggleZoneMute(\'' + zone.id + '\')" ' +
                  'title="' + (zone.muted ? 'Room is muted - click to unmute' : 'Mute this room') + '">' +
            '<svg class="ico-on" viewBox="0 0 24 24" aria-hidden="true"><path d="M4 9v6h4l5 4V5L8 9H4z"/><path d="M16.5 8.5a5 5 0 0 1 0 7"/><path d="M19 6a8.5 8.5 0 0 1 0 12"/></svg>' +
            '<svg class="ico-off" viewBox="0 0 24 24" aria-hidden="true"><path d="M4 9v6h4l5 4V5L8 9H4z"/><path d="M17 9l5 6M22 9l-5 6"/></svg>' +
          '</button>';
        html +=
          '<div class="zone-box" ondragover="allowDrop(event)" ondragleave="removeDropStyle(event)" ondrop="dropNode(event, \'' + zone.id + '\')">' +
            '<div class="zone-header">' +
              '<input type="text" value="' + safeName + '" pattern="[A-Za-z0-9]+" maxlength="24" ' +
                     'autocomplete="off" autocapitalize="off" spellcheck="false" ' +
                     'onbeforeinput="if (event.data && /[^A-Za-z0-9]/.test(event.data)) event.preventDefault()" ' +
                     'onchange="updateZoneName(\'' + zone.id + '\', this.value)" ' +
                     (zone.id === 'main' ? 'title="Main room cannot be deleted"' : '') + '>' +
              '<div class="zone-hdr-ctl">' +
                '<input type="range" class="zone-vol" data-zone="' + zone.id + '" min="0" max="100" value="' + zone.volume + '" ' +
                       'aria-label="Room volume" title="Room volume ' + zone.volume + '%" ' +
                       'oninput="zoneVolLive(\'' + zone.id + '\', this.value)" ' +
                       'onchange="updateZoneVolume(\'' + zone.id + '\', this.value)">' +
                '<span class="zone-vol-val" id="zv-' + zone.id + '">' + zone.volume + '%</span>' +
                muteBtn +
                (zone.id !== 'main'
                  ? '<button type="button" class="btn-glass zone-del-btn" onclick="deleteZone(\'' + zone.id + '\')">Del</button>'
                  : '') +
              '</div>' +
            '</div>' +
            '<div style="flex-grow:1;min-height:50px;">';
    var nodes = (zone.nodes && zone.nodes.length) ? zone.nodes.slice() : [];
    // Sort: online (known===true) first, offline (known===false) last.
    // Array.prototype.sort is stable in every supported browser, so online
    // nodes keep their existing order and offline nodes stack at the bottom.
    nodes.sort(function(a, b){
      var aOff = (a.known === false) ? 1 : 0;
      var bOff = (b.known === false) ? 1 : 0;
      return aOff - bOff;
    });
    if (nodes.length > 0) {
      nodes.forEach(function(node){
        var safeNodeName = (node.name || 'Node').replace(/"/g, '&quot;');
        var verTxt = node.version ? 'v' + String(node.version).replace(/[^0-9A-Za-z._-]/g, '') : '&mdash;';
        var isOffline = (node.known === false);
        var chipClass = isOffline ? 'node-chip offline' : 'node-chip';
        var gearHtml = isOffline
          ? '<span class="gear disabled" title="Node offline" aria-disabled="true">&#9881;</span>'
          : '<a class="gear" href="http://' + node.ip + '/" title="Open node settings">&#9881;</a>';
        var delHtml = isOffline
          ? '<button type="button" draggable="false" class="btn-glass" style="flex:0 0 auto;padding:3px 7px;font-size:0.7rem;border-color:var(--danger);color:var(--danger);" title="Remove offline node" onclick="removeOfflineNode(event, \'' + zone.id + '\', \'' + node.ip + '\')">Del</button>'
          : '';
        var displayName = isOffline ? 'Offline' : safeNodeName;
        var unHtml = isOffline
          ? ''
          : '<button type="button" draggable="false" class="btn-glass" style="flex:0 0 auto;padding:3px 7px;font-size:0.7rem;" title="Move back to Discovered (mutes it)" onclick="unassignNode(event, \'' + zone.id + '\', \'' + node.ip + '\')">&#8592;</button>';
        var actionsHtml =
          '<div style="display:flex;align-items:center;gap:6px;flex:0 0 auto;">' +
            delHtml + unHtml + gearHtml +
          '</div>';
        // [node-latency-chip] The node's own latency sits on its chip; the
        // value comes from /api/stats (see paintNodeLatency).
        html +=
          '<div class="' + chipClass + '" data-ip="' + node.ip + '" draggable="true" ondragstart="dragNode(event, \'' + node.ip + '\')">' +
            '<div class="node-meta">' +
              '<strong>' + displayName + '</strong>' +
              '<span class="node-sep node-sep-ip">|</span><span class="node-ip">' + node.ip + '</span>' +
              '<span class="node-sep">|</span>' + latencyHtml(nodeLatency[node.ip]) +
              '<span class="node-sep">|</span><span class="node-ver">' + verTxt + '</span>' +
            '</div>' +
            actionsHtml +
          '</div>';
      });
        } else {
          html += '<p style="font-size:0.8rem;color:var(--text-muted);text-align:center;margin-top:10px;">Drag nodes here</p>';
        }
        html += '</div></div>';
      });
      container.innerHTML = html;
    }

    // --------------------------------------------------------------------
    //  Discovered (unassigned) nodes: muted until dragged into a room
    // --------------------------------------------------------------------
    function renderDiscovered() {
      var card = $('discoveredCard');
      var container = $('discoveredContainer');
      if (!card || !container) return;
      var list = (playersData || []).filter(function(p){ return p.assigned === false; });
      if (!list.length) { card.style.display = 'none'; container.innerHTML = ''; return; }
      card.style.display = '';
      var html = '';
      list.forEach(function(p){
        var name = String(p.name || p.ip).replace(/"/g, '&quot;');
        var verTxt = p.version ? 'v' + String(p.version).replace(/[^0-9A-Za-z._-]/g, '') : '&mdash;';
        // [discovered-name-only] Name only. The IP / latency / version line
        // made the chip wider than the drag target and re-flowed on every
        // stats tick, which is what made the discovered row glitchy.
        html +=
          '<div class="node-chip" data-ip="' + p.ip + '" draggable="true" ondragstart="dragNode(event, \'' + p.ip + '\')" title="Drag into a room to assign">' +
            '<div class="node-meta"><strong>' + name + '</strong></div>' +
          '</div>';
      });
      container.innerHTML = html;
    }

    // ====================================================================
    // ====================================================================
    //  Servers - role, priority, drag order (same card as the PC dashboard)
    // ====================================================================
    function srvEsc(v) {
      return String(v == null ? '' : v).replace(/[&<>"]/g, function(c){
        return {'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c];
      });
    }
    function renderServers(s) {
      var listEl = $('serverList');
      if (!listEl) return;
      var html = '';
      (serversData || []).forEach(function(sv, idx){
        var down = (sv.alive === false) && !sv.self;
        var ip = srvEsc(sv.ip);
        var ipHtml = down
          ? '<span class="muted" style="font-size:.78rem;font-variant-numeric:tabular-nums;">' + ip + '</span>'
          : '<a href="http://' + ip + '/" target="_blank" rel="noopener noreferrer" draggable="false" style="font-size:.78rem;color:var(--accent-primary);text-decoration:none;font-variant-numeric:tabular-nums;">' + ip + '</a>';
        html +=
          '<div class="srv-row" draggable="true" data-id="' + srvEsc(sv.id) + '"' +
          ' ondragstart="srvDragStart(event)" ondragover="srvDragOver(event)"' +
          ' ondragleave="srvDragLeave(event)" ondrop="srvDrop(event)" ondragend="srvDragEnd(event)"' +
          ' style="display:flex;align-items:center;gap:10px;padding:8px 10px;border-radius:10px;background:rgba(255,255,255,0.03);border:1px solid rgba(255,255,255,0.08);cursor:grab;' + (down ? 'opacity:.6;' : '') + '">' +
            '<span class="muted" style="width:16px;text-align:right;">' + (idx + 1) + '</span>' +
            '<strong style="flex:1 1 auto;min-width:0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;">' + srvEsc(sv.name || sv.id) + '</strong>' +
            (sv.self ? '<span class="stat-pill" title="this server">this</span>' : '') +
            (down ? '<span class="stat-pill" style="opacity:.6">down</span>' : '') +
            ipHtml +
            (sv.id === s.leaderId ? '<span class="stat-pill" title="cluster leader">leader</span>' : '') +
          '</div>';
      });
      listEl.innerHTML = html || '<p class="muted">no servers</p>';
    }
    var srvDragId = null;
    window.srvDragStart = function(ev) {
      srvDragId = ev.currentTarget.dataset.id;
      ev.dataTransfer.effectAllowed = 'move';
      ev.dataTransfer.setData('text/plain', srvDragId);
    };
    window.srvDragOver = function(ev) { ev.preventDefault(); ev.currentTarget.style.borderColor = 'var(--accent-primary)'; };
    window.srvDragLeave = function(ev) { ev.currentTarget.style.borderColor = 'rgba(255,255,255,0.08)'; };
    window.srvDragEnd = function(ev) { ev.currentTarget.style.borderColor = 'rgba(255,255,255,0.08)'; };
    window.srvDrop = function(ev) {
      ev.preventDefault();
      ev.currentTarget.style.borderColor = 'rgba(255,255,255,0.08)';
      var targetId = ev.currentTarget.dataset.id;
      var srcId = srvDragId || ev.dataTransfer.getData('text/plain');
      if (!srcId || srcId === targetId) return;
      var order = (serversData || []).map(function(x){ return x.id; });
      var from = order.indexOf(srcId), to = order.indexOf(targetId);
      if (from < 0 || to < 0) return;
      order.splice(from, 1);
      order.splice(to, 0, srcId);
      var st = $('srv-state');
      if (st) st.textContent = 'applying\u2026';
      api('/api/servers/order', 'POST', { order: order }).then(function(r){
        if (st) st.textContent = (r && r.ok) ? 'order applied' : 'apply failed';
        refreshStatus();
      });
    };
    window.zoneVolLive = function(id, v) { var el = $('zv-' + id); if (el) el.textContent = v + '%'; };
    window.dragNode = function(ev, ip) { ev.dataTransfer.setData('text/plain', ip); };
    window.allowDrop = function(ev) { ev.preventDefault(); ev.currentTarget.classList.add('drag-over'); };
    window.removeDropStyle = function(ev) { ev.currentTarget.classList.remove('drag-over'); };
    window.dropNode = async function(ev, zoneId) {
      ev.preventDefault(); ev.currentTarget.classList.remove('drag-over');
      var ip = ev.dataTransfer.getData('text/plain');
      await api('/api/zones/move', 'POST', { ip: ip, zoneId: zoneId });
      refreshStatus();
    };
    window.unassignNode = async function(ev, zoneId, ip) {
      if (ev && ev.stopPropagation) ev.stopPropagation();
      if (!confirm('Move ' + ip + ' back to Discovered? It will be muted until assigned to a room again.')) return;
      var r = await api('/api/zones/remove-node', 'POST', { zoneId: zoneId, ip: ip });
      if (!r || !r.ok) toast('Could not unassign', 'err');
      refreshStatus();
    };
    window.createNewZone = async function() {
      var raw = prompt('New room name (letters and numbers only):', 'Zone' + (zonesData.length + 1));
      if (raw === null) return;
      var name = sanitizeName(raw);
      if (name.length === 0) { alert('Use letters and numbers only.'); return; }
      var r = await api('/api/zones/create', 'POST', { name: name });
      if (r && r.ok) await refreshStatus();
    };
    window.deleteZone = async function(zoneId) {
      if (!confirm('Delete this room? Nodes move back to Main Room.')) return;
      await api('/api/zones/delete', 'POST', { zoneId: zoneId });
      refreshStatus();
    };
    window.updateZoneName = async function(zoneId, name) {
      var clean = sanitizeName(name);
      if (!clean) { refreshStatus(); return; }
      await api('/api/zones/config', 'POST', { zoneId: zoneId, name: clean });
    };
    window.updateZoneVolume = async function(zoneId, volume) {
      await api('/api/zones/config', 'POST', { zoneId: zoneId, volume: parseInt(volume, 10) });
    };
    window.toggleZoneMute = async function(zoneId) {
      var z = zonesData.find(function(x){ return x.id === zoneId; });
      if (!z) return;
      z.muted = !z.muted;
      paintRoomMutes();
      paintMuteAllButton();
      var r = await api('/api/zones/config', 'POST', { zoneId: zoneId, muted: z.muted }, { silent: true });
      if (!r || !r.ok) toast('Room mute not accepted by server', 'err');
      zonesKey = '';
      refreshStatus();
    };

    window.removeOfflineNode = async function(ev, zoneId, ip) {
      if (ev && ev.stopPropagation) ev.stopPropagation();
      if (!confirm('Remove offline node ' + ip + ' from this room?')) return;
      const r = await api('/api/zones/remove-node', 'POST', { zoneId: zoneId, ip: ip });
      if (!r || !r.ok) toast('Remove failed', 'err');
      refreshStatus();
    };

    // ====================================================================
    //  Network tab
    // ====================================================================
    var wifiScanPollTimer = null, wifiScanPollBusy = false;

    async function loadNetworkState() {
      var s = await api('/api/network/state');
      if (!s || !s.ok) return;
      setVal('net-server-name', s.serverName || '');
      setVal('net-ssid',        s.ssid || '');
      // [security-password-not-echoed] Server no longer sends the password.
      // Do NOT setVal('net-pass', '') here: loadNetworkState runs on every
      // Network-tab activation and would wipe any password the user typed
      // before switching tabs. Only set the placeholder; the field is
      // already blank on first render.
      (function(){
        var pEl = $('net-pass');
        if (!pEl) return;
        if (s.passwordSet) pEl.placeholder = '\u2022\u2022\u2022\u2022\u2022\u2022\u2022\u2022 (unchanged if blank)';
        else               pEl.placeholder = 'Set a password';
      })();
      setVal('net-ip',          s.ip || '');
      setVal('net-gw',          s.gateway || '');
      setVal('net-sn',          s.subnet || '255.255.255.0');
      setVal('net-dns',         s.dns || '');
      var chk = $('net-use-static'), box = $('net-static-fields');
      if (chk) chk.checked = !!s.useStatic;
      if (box) box.hidden = !s.useStatic;
    }
    function setVal(id, v) { var el = $(id); if (el && document.activeElement !== el) el.value = v; }

    async function saveNetworkSettings() {
      var btn = $('net-save-btn'), nameEl = $('net-server-name'), ssidEl = $('net-ssid');
      var serverName = (nameEl && nameEl.value || '').trim();
      var ssid = (ssidEl && ssidEl.value || '').trim();
      if (!serverName) { alert('Server name is required.'); return; }
      if (!ssid) { alert('Wi-Fi SSID is required.'); return; }
      if (!/^[A-Za-z0-9]+$/.test(serverName)) { alert('Server name: letters and digits only.'); return; }

      var body = new URLSearchParams();
      body.append('server_name', serverName);
      body.append('ssid', ssid);
      body.append('password', $('net-pass') ? $('net-pass').value || '' : '');
      if ($('net-use-static') && $('net-use-static').checked) {
        body.append('use_static_ip', 'on');
        body.append('ip', $('net-ip') ? $('net-ip').value || '' : '');
        body.append('gateway', $('net-gw') ? $('net-gw').value || '' : '');
        body.append('subnet', $('net-sn') ? $('net-sn').value || '' : '');
        body.append('dns', $('net-dns') ? $('net-dns').value || '' : '');
      }
      var testCard = $('net-test-card'), testTxt = $('net-test-state');
      if (testCard) testCard.style.display = '';
      if (testTxt) { testTxt.textContent = 'Testing connection…'; testTxt.style.color = ''; }
      if (btn) { btn.disabled = true; btn.textContent = 'Testing…'; }

      try {
        var r = await fetch('/save', { method: 'POST', body: body });
        var d = await r.json();
        if (!r.ok || !d.ok) throw new Error(d.error || ('HTTP ' + r.status));
        var st;
        do { await new Promise(function(res){ setTimeout(res, 500); }); st = await (await fetch('/api/network-test')).json(); }
        while (st.state === 'running');
        if (st.state !== 'success') throw new Error(st.error || 'Unable to connect');
        if (testTxt) { testTxt.innerHTML = 'Connected as ' + st.ip + ' — rebooting…'; testTxt.style.color = 'var(--success)'; }
        try { await fetch('/api/restart', { method: 'POST' }); } catch(e){}
        setTimeout(function(){ window.location.href = 'http://' + serverName + '.local/'; }, 8000);
      } catch(e) {
        if (testTxt) { testTxt.textContent = 'Failed: ' + e.message; testTxt.style.color = 'var(--danger)'; }
        if (btn) { btn.disabled = false; btn.textContent = 'Save'; }
      }
    }

    window.closeWifiScan = function() {
      var m = $('wifiScanModal');
      if (m) { m.classList.remove('open'); m.setAttribute('aria-hidden', 'true'); }
      if (wifiScanPollTimer) { clearInterval(wifiScanPollTimer); wifiScanPollTimer = null; }
    };
    window.startWifiScan = async function() {
      var m = $('wifiScanModal'), list = $('wifiScanList');
      if (!m || !list) return;
      m.classList.add('open'); m.setAttribute('aria-hidden', 'false');
      list.innerHTML = '<div class="muted" style="padding:18px 20px;">Scanning…</div>';
      try { await fetch('/api/wifi/scan/start', { cache: 'no-store' }); }
      catch(e) { list.innerHTML = '<div class="muted" style="padding:18px 20px;color:var(--danger);">Could not start scan.</div>'; return; }

      if (wifiScanPollTimer) clearInterval(wifiScanPollTimer);
      wifiScanPollBusy = false;
      var attempts = 0;
      wifiScanPollTimer = setInterval(async function(){
        if (wifiScanPollBusy) return;
        wifiScanPollBusy = true;
        attempts++;
        if (attempts > 40) {
          clearInterval(wifiScanPollTimer); wifiScanPollTimer = null; wifiScanPollBusy = false;
          list.innerHTML = '<div class="muted" style="padding:18px 20px;">Scan timed out.</div>';
          return;
        }
        var s;
        try { s = await (await fetch('/api/wifi/scan/status', { cache: 'no-store' })).json(); }
        catch(e) { wifiScanPollBusy = false; return; }
        if (s.state === 'running') { wifiScanPollBusy = false; return; }
        if (s.state === 'failed') {
          if (Array.isArray(s.networks)) {
            clearInterval(wifiScanPollTimer); wifiScanPollTimer = null; wifiScanPollBusy = false;
            list.innerHTML = '<div class="muted" style="padding:18px 20px;">No networks found.</div>';
            return;
          }
          wifiScanPollBusy = false; return;
        }
        if (!s.networks) { wifiScanPollBusy = false; return; }
        clearInterval(wifiScanPollTimer); wifiScanPollTimer = null; wifiScanPollBusy = false;
        if (!s.networks.length) { list.innerHTML = '<div class="muted" style="padding:18px 20px;">No networks found.</div>'; return; }
        var nets = s.networks.slice().sort(function(a,b){ return b.rssi - a.rssi; });
        list.innerHTML = '';
        nets.forEach(function(n){
          var b = document.createElement('button');
          b.type = 'button'; b.className = 'wifi-net';
          var sEl = document.createElement('span'); sEl.textContent = n.ssid || '(hidden)';
          var rEl = document.createElement('span'); rEl.className = 'rssi'; rEl.textContent = (n.rssi|0) + ' dBm';
          b.appendChild(sEl); b.appendChild(rEl);
          b.addEventListener('click', function(){
            var ssidEl = $('net-ssid'); if (ssidEl) ssidEl.value = n.ssid || '';
            closeWifiScan();
            if ($('net-pass')) $('net-pass').focus();
          });
          list.appendChild(b);
        });
      }, 500);
    };

    // ====================================================================
    //  Log controllers
    // ====================================================================
    function makeLogController(opts) {
      var paused = false;
      var pauseBtn = $(opts.pauseBtnId), clearBtn = $(opts.clearBtnId), stateEl = $(opts.stateId);
      if (stateEl) stateEl.textContent = 'polling';

      async function applyLevel(level) {
        try { await api('/api/log/level', 'POST', { level: level }); } catch(e){}
      }
      if (pauseBtn) {
        pauseBtn.addEventListener('click', function(){
          paused = !paused;
          pauseBtn.textContent = paused ? 'Resume' : 'Pause';
          if (stateEl) stateEl.textContent = paused ? 'paused' : 'polling';
          // [per-tab-pause] Do NOT touch /api/log/level here.
          // gSerialLogLevel is a single server-side global shared by both
          // tabs, so pausing the Status log silenced the Source log too
          // (and vice versa). Pause is now client-side only: stop polling.
          // Server keeps emitting at whatever level the advanced-logging
          // button set. Cost: ring keeps filling while a tab is paused;
          // negligible on a 32-entry ring.
        });
      }
      if (clearBtn && opts.clearFn) clearBtn.addEventListener('click', opts.clearFn);
      setInterval(function(){
        if (paused || document.hidden) return;
        // Recording polls /api/stats and /api/source/info itself. Skip
        // while it's active so the recorder captures a clean heap
        // window without the page's own pollers adding String churn
        // on the same Core 0 task.
        if (recording) return;
        if (opts.tabId && currentTabId !== opts.tabId) return;
        if (opts.subtabId && currentSubTab !== opts.subtabId) return;
        opts.pollFn();
      }, 2000);
    }

    // [node-latency-poll] /api/stats is polled for the per-node latency chips
    // in Zones. Advanced > Status (which used to poll it) is gone.
    makeLogController({
      pollFn:     function(){ fetchHeavyStats(); },
      tabId:      'tab-zones',
      clearFn:    function(){ nodeLatency = {}; paintNodeLatency(); },
      silenceLevels: [0, 1]
    });

    // [source-is-a-menu-select] The Source page (and with it the telemetry, the
    // log viewer and the "disconnect the phone" button) is gone: the input is
    // picked straight from the menu, so there is nothing left to poll here.

    // [logging-only-in-analyze] The "Enable advanced logging" button is gone:
    // Analyze is now the one place that raises the log level, keeps the tail
    // cursor and builds the report. This poller just keeps `lastLogSeq` warm
    // so the recording starts from the newest line instead of replaying the
    // ring, and it stays silent (no visible viewer).
    var lastLogSeq = 0;
    (function(){
      async function pollTailQuiet() {
        if (recording || document.hidden) return;
        try {
          var r = await fetch('/api/log/tail?since=' + lastLogSeq, { cache: 'no-store' });
          var j = await r.json();
          if (j && j.ok && typeof j.nextSeq === 'number') lastLogSeq = j.nextSeq;
        } catch (e) {}
      }
      setInterval(pollTailQuiet, 3000);
    })();

    // DLNA on/off (its own page since the Status panel was removed)
    (function(){
      loadDlnaState();
    })();

    // ====================================================================
    //  Encoder settings
    // ====================================================================
    var encState = {
      targetBitrate: 96,
      bufferMs:      150,      // [audio-buffer-per-mode] tracked here so Save can send it
      // [opus-sample-rate] Effective (pending or current) sample rate, in Hz.
      sampleRate:    48000,
      fields: {
        complexity:    { value: 4   },
        vbr:           { value: true },
        vbrConstraint: { value: true },
        signal:        { value: 'music' },
        application:   { value: 'audio' }
      }
    };

    // [enc-always-editable] Every field is a live control: there is no lock
    // state and no suggestion pass that silently rewrites what was typed.
    // This is the PC dashboard's model, and the reason the panel has no lock
    // buttons any more - the two dashboards now behave and look the same.
    function renderEncFields() {
      var bitrateEl = $('enc-bitrate');
      var bitrateVal = $('enc-bitrate-val');
      if (bitrateEl && document.activeElement !== bitrateEl && bitrateEl.value !== String(encState.targetBitrate)) bitrateEl.value = encState.targetBitrate;
      if (bitrateVal) bitrateVal.textContent = encState.targetBitrate + ' kbps';

      // [audio-buffer-per-mode] Sync the buffer slider from encState.bufferMs.
      var bufEl  = $('buffer-latency');
      var bufVal = $('buffer-latency-val');
      if (bufEl  && document.activeElement !== bufEl) bufEl.value = encState.bufferMs;
      if (bufVal) bufVal.textContent = encState.bufferMs + ' ms';

      // [opus-sample-rate] Sync the sample-rate dropdown.
      var srSel = $('enc-sampleRate-in');
      if (srSel && document.activeElement !== srSel) {
        var srStr = String(encState.sampleRate);
        if (srSel.value !== srStr) srSel.value = srStr;
      }

      for (var field in encState.fields) {
        if (!encState.fields.hasOwnProperty(field)) continue;
        var st = encState.fields[field];
        var inEl = $('enc-' + field + '-in');
        if (!inEl) continue;
        if (inEl.tagName === 'SELECT') {
          inEl.value = (field === 'vbr' || field === 'vbrConstraint') ? (st.value ? '1' : '0') : String(st.value);
        } else if (document.activeElement !== inEl) {
          // Never overwrite a field the operator is typing into.
          inEl.value = String(st.value);
        }
      }
    }

    function loadEncoderSettings() {
      fetch('/api/audio/encoding', { cache: 'no-store' })
        .then(function(r){ return r.ok ? r.json() : null; })
        .then(function(j){ encApplyFromResponse(j); })
        .catch(function(){ renderEncFields(); });
    }

    // [per-mode-encoder-settings]
    // Every slider/select change posts to /api/audio/encoding WITHOUT
    // save:true, so the live encoder tracks the UI immediately but NVS is
    // not touched. Save is the only path that writes to NVS (under the
    // current playback mode). Revert reloads the current mode's preset
    // from NVS. Load Defaults overwrites the current mode's in-RAM preset
    // with factory values — persist it by clicking Save afterwards.
    var encSendTimer = null;
    function encBuildPayload() {
      return {
        bitrate:       encState.targetBitrate * 1000,
        bufferMs:      encState.bufferMs,
        complexity:    encState.fields.complexity.value,
        vbr:           encState.fields.vbr.value,
        vbrConstraint: encState.fields.vbrConstraint.value,
        signal:        encState.fields.signal.value,
        application:   encState.fields.application.value,
        sampleRate:    encState.sampleRate
      };
    }
    function encApplyFromResponse(j) {
      if (!j || !j.ok) return;
      // [pending-mode-save-guard]
      // If the user just switched modes and the server hasn't caught up
      // yet, j.mode is the OLD mode. Do NOT write it back — that's what
      // reverted the dropdown mid-switch. Clear the lock only when the
      // server actually echoes the mode we asked for.
      if (j.mode) {
        var mSel = $('mode-select');
        if (pendingModeSave) {
          if (j.mode === pendingModeSave) {
            pendingModeSave = null;
            if (pendingModeSaveTimer) { clearTimeout(pendingModeSaveTimer); pendingModeSaveTimer = null; }
            if (mSel && mSel.value !== j.mode) mSel.value = j.mode;
          }
          // else: server still stale — leave the user's selection alone.
        } else if (mSel && mSel.value !== j.mode) {
          mSel.value = j.mode;
        }
      }
      if (typeof j.bitrate === 'number') encState.targetBitrate = Math.round(j.bitrate / 1000);
      if (typeof j.bufferMs === 'number') encState.bufferMs = j.bufferMs;   // [audio-buffer-per-mode]
      if (typeof j.complexity === 'number') encState.fields.complexity.value = j.complexity;
      if (typeof j.vbr === 'boolean') encState.fields.vbr.value = j.vbr;
      if (typeof j.vbrConstraint === 'boolean') encState.fields.vbrConstraint.value = j.vbrConstraint;
      if (typeof j.signal === 'string') encState.fields.signal.value = j.signal;
      if (typeof j.application === 'string') encState.fields.application.value = j.application;
      // [opus-sample-rate] Prefer the server's value; fall back to 48 kHz
      // if missing (older server build).
      if (typeof j.sampleRate === 'number') encState.sampleRate = j.sampleRate;
      renderEncFields();
    }
    function encSendRealtime() {
      clearTimeout(encSendTimer);
      encSendTimer = setTimeout(async function(){
        try {
          var r = await fetch('/api/audio/encoding', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify(encBuildPayload())
          });
          if (r.status === 404) { toast('Backend /api/audio/encoding not yet implemented', 'err'); return; }
          if (!r.ok) throw new Error('HTTP ' + r.status);
        } catch(e) { /* slider drag: don't spam toasts */ }
      }, 250);
    }
    async function encSave() {
      try {
        var r = await fetch('/api/audio/encoding', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify(Object.assign({}, encBuildPayload(), { save: true }))
        });
        if (!r.ok) throw new Error('HTTP ' + r.status);
        var j = await r.json();
        if (j && j.ok) toast('Encoder saved for mode: ' + (j.mode || '?'), 'ok');
      } catch(e) { toast('Save failed: ' + e.message, 'err'); }
    }
    async function encRevert() {
      try {
        var r = await fetch('/api/audio/encoding/revert', { method: 'POST' });
        if (!r.ok) throw new Error('HTTP ' + r.status);
        await loadEncoderSettings();
        toast('Reverted to saved preset', 'ok');
      } catch(e) { toast('Revert failed: ' + e.message, 'err'); }
    }
    async function encDefaults() {
      try {
        var r = await fetch('/api/audio/encoding/defaults', { method: 'POST' });
        if (!r.ok) throw new Error('HTTP ' + r.status);
        await loadEncoderSettings();
        toast('Factory defaults loaded (Save to persist)', 'ok');
      } catch(e) { toast('Load Defaults failed: ' + e.message, 'err'); }
    }

    (function(){
      var bitrateEl = $('enc-bitrate');
      if (bitrateEl) bitrateEl.addEventListener('input', function(){
        encState.targetBitrate = parseInt(bitrateEl.value, 10) || 96;
        renderEncFields();
        encSendRealtime();
      });
      // [audio-buffer-live] The buffer slider posts the same way the bitrate
      // one does; without this the range moved but nothing was applied.
      var bufEl = $('buffer-latency');
      if (bufEl) bufEl.addEventListener('input', function(){
        encState.bufferMs = parseInt(bufEl.value, 10) || 150;
        renderEncFields();
        encSendRealtime();
      });
      for (var field in encState.fields) {
        if (!encState.fields.hasOwnProperty(field)) continue;
        (function(f){
          var inEl = $('enc-' + f + '-in');
          if (inEl) inEl.addEventListener('change', function(){
            var v = inEl.value;
            if (f === 'vbr' || f === 'vbrConstraint') v = (v === '1');
            else if (f === 'complexity') {
              var c = parseInt(v, 10);
              if (isNaN(c)) c = 4;
              v = Math.max(0, Math.min(10, c));
            }
            encState.fields[f].value = v;
            renderEncFields();
            encSendRealtime();
          });
        })(field);
      }
      // [opus-sample-rate] Bind the sample rate dropdown. Live preview:
      // encoder is re-created on the next audio frame; Save persists it
      // into the current mode's preset.
      var srSel = $('enc-sampleRate-in');
      if (srSel) srSel.addEventListener('change', function(){
        var v = parseInt(srSel.value, 10);
        if (v !== 48000 && v !== 24000) return;
        encState.sampleRate = v;
        renderEncFields();
        encSendRealtime();
      });
      var saveBtn = $('enc-save');     if (saveBtn) saveBtn.addEventListener('click', encSave);
      var revBtn  = $('enc-revert');   if (revBtn)  revBtn.addEventListener('click', encRevert);
      var defBtn  = $('enc-defaults'); if (defBtn)  defBtn.addEventListener('click', encDefaults);
      renderEncFields();
      // [enc-load-at-boot] Advanced has one panel and it is already visible,
      // so nothing ever calls openSubTab('adv-encoding') on a normal visit.
      // Pull the live settings once, here, at page load.
      loadEncoderSettings();
    })();

    // ====================================================================
    //  Diagnostics Recording (10 min, manual Finish Now supported)
    // ====================================================================
    var recording = false;

    function startRecording() {
      if (recording) return;
      recording = true;
      var overlay   = $('recordProgressOverlay');
      var fill      = $('recordProgressFill');
      var text      = $('recordProgressText');
      var analyze   = $('analyzeBtn');
      var finishBtn = $('recordFinishNowBtn');
      if (analyze)   analyze.disabled = true;
      if (overlay)   overlay.classList.add('open');
      if (fill)      fill.style.width = '0%';

      var REC_DURATION_MS = 600000; // 10 minutes
      var DURATION_MS     = REC_DURATION_MS;
      var DURATION_S      = DURATION_MS / 1000;
      var TICK_MS         = 1000;
      var FETCH_TIMEOUT_MS = 5000;
      if (text) text.textContent = '0.0s / ' + DURATION_S + 's';

      var startTime     = Date.now();
      var samples       = [];
      var allLogs       = [];
      var currentLogSeq = 0;
      var finished      = false;
      var inFlight      = false;   // one fetch set at a time — see tick()

      function fetchJson(url) {
        var ctrl = null;
        try { ctrl = new AbortController(); } catch (_) {}
        var to = ctrl ? setTimeout(function(){ try { ctrl.abort(); } catch(_){} }, FETCH_TIMEOUT_MS) : null;
        var opts = { cache: 'no-store' };
        if (ctrl) opts.signal = ctrl.signal;
        return fetch(url, opts)
          .then(function(r){ if (to) clearTimeout(to); return r.json(); })
          .catch(function(){ if (to) clearTimeout(to); return null; });
      }

      function finish() {
        if (finished) return;
        finished  = true;
        recording = false;
        if (finishBtn) finishBtn.disabled = true;
        if (fill)      fill.style.width = '100%';
        var elapsedS = (Date.now() - startTime) / 1000;
        if (text) text.textContent = elapsedS.toFixed(1) + 's — generating report…';
        setTimeout(function(){
          if (overlay) overlay.classList.remove('open');
          if (analyze) analyze.disabled = false;
          showRecordResult(samples, allLogs);
          refreshStatus();
          if (finishBtn && finishBtn.onclick === boundFinish) finishBtn.onclick = null;
        }, 400);
      }

      var boundFinish = function(){ finish(); };
      if (finishBtn) {
        finishBtn.disabled = false;
        finishBtn.onclick  = boundFinish;
      }

      // Seed log cursor past the ring so we only capture new lines.
      fetchJson('/api/log/tail?since=99999999')
        .then(function(j){ if (j && typeof j.nextSeq === 'number') currentLogSeq = j.nextSeq; });

      function tick() {
        if (finished) return;
        var elapsed = Date.now() - startTime;
        var t = elapsed / 1000;
        if (elapsed >= DURATION_MS) { finish(); return; }
        if (fill) fill.style.width = (elapsed / DURATION_MS * 100) + '%';
        if (text) text.textContent = t.toFixed(1) + 's / ' + DURATION_S + 's — ' + samples.length + ' samples';

        // UI stays alive at 1 Hz regardless of fetch completion.
        if (!finished) setTimeout(tick, TICK_MS);

        // [recording-seq] Bail out if a prior fetch set is still running.
        // Previously Promise.all() launched four concurrent requests per
        // tick; with ~3 KB String per response (×2 for beginResponse's
        // copy) that is ~24 KB peak churn against a heap that then cannot
        // allocate a 1500-byte pbuf for the audio UDP path. Result:
        // "[E][NetworkUdp.cpp:255] endPacket(): could not send data: 12"
        // (ENOMEM). Serial awaits cap the server-side peak to one response
        // String at a time; the inFlight guard prevents the next tick
        // from stacking on top if a fetch is slow.
        if (inFlight) return;
        inFlight = true;

        (async function () {
          var st      = await fetchJson('/api/state');
          var stats   = await fetchJson('/api/stats');
          var logData = await fetchJson('/api/log/tail?since=' + currentLogSeq);
          var srcData = await fetchJson('/api/source/info');
          if (finished) return;

          var wall = new Date().toISOString().substring(11, 23);
          var newLogs = [];
          if (logData && Array.isArray(logData.lines)) {
            for (var i = 0; i < logData.lines.length; i++) {
              newLogs.push(logData.lines[i]);
              allLogs.push({ t: t, wall: wall, line: logData.lines[i] });
            }
            if (typeof logData.nextSeq === 'number') currentLogSeq = logData.nextSeq;
          }
          samples.push({ t: t, wall: wall, state: st, stats: stats,
                         source: srcData, newLogs: newLogs });
        })().catch(function(){
          // Never let a fetch failure kill the recorder.
        }).finally(function(){
          inFlight = false;
        });
      }

      tick();
    }

    // [record-report-fmtNum] Right-aligns a value into a fixed column width.
    // Was called ~20x inside generateRecordReport() but never defined, which
    // threw ReferenceError on the first timeline row and prevented the
    // result overlay from ever opening (progress overlay had already been
    // closed by finish() -> user saw an empty page). Keep this above
    // generateRecordReport().
    function fmtNum(v, w) {
      if (v === undefined || v === null || v === '') return '-'.padStart(w || 1);
      return String(v).padStart(w || 1);
    }

    // ====================================================================
    //  Coder-board link: wire-by-wire health
    // ====================================================================
    // Each row is one physical wire with the evidence behind its verdict:
    //   CDR -> CTR : STATUS frames arrive            (wCdrTx)
    //   CTR -> CDR : the CDR's received-CTRL count rises (wCtrTx)
    //   READY      : the 1 Hz beacon produces edges   (wReady)
    //   GND        : inferred - if both data wires fail, suspect ground first
    var linkPopupShown = false;
    var pageLoadedMs = Date.now();
    var lastCdrLinkState = null;

    // ok = true / false / null (null means "cannot tell from here")
    function wireRow(ok, name, pins, detail) {
      var cls = (ok === null) ? 'unknown' : (ok ? 'ok' : 'bad');
      var mark = (ok === null) ? '?' : (ok ? '\u2713' : '\u2717');
      return '<div class="wire-row">' +
               '<span class="wire-dot ' + cls + '">' + mark + '</span>' +
               '<span class="wire-name">' + name + '</span>' +
               '<span class="wire-pins">' + pins + '</span>' +
               '<span class="wire-detail">' + detail + '</span>' +
             '</div>';
    }

    function renderLinkModal(cd) {
      var lead = $('linkLead');
      var list = $('linkWires');
      if (!list) return;
      cd = cd || lastCdrLinkState || {};
      var wD = !!cd.wCdrTx, wT = !!cd.wCtrTx, wR = !!cd.wReady;
      var anyCdr = !!cd.online;
      var html = '';
      html += wireRow(wD, 'CDR \u2192 CTR', 'CDR GPIO5 \u2192 CTR GPIO5',
                      wD ? 'status frames arriving' : 'no status frames from the coder board');
      html += wireRow(wT, 'CTR \u2192 CDR', 'CTR GPIO4 \u2192 CDR GPIO4',
                      wT ? 'coder board is receiving settings'
                         : (anyCdr ? 'coder board never received a settings frame'
                                   : 'unknown until the coder board answers'));
      html += wireRow(wR, 'READY', 'CDR GPIO6 \u2192 CTR GPIO6',
                      wR ? 'beacon toggling (' + (cd.readyEdges | 0) + ' edges)'
                         : 'no beacon edges on this pin');
      // GND is inferred: both data wires working proves it; both failing
      // points at it; one working leaves it undetermined.
      var gndState = (wD && wT) ? true : ((wD || wT) ? null : false);
      html += wireRow(gndState, 'GND', 'GND \u2194 GND',
                      (gndState === true)  ? 'implied by both data wires working'
                    : (gndState === null)  ? 'not measurable - one data wire works, so it is probably fine'
                                           : 'both data wires fail: check ground before anything else');
      if (cd.linkVerMismatch) {
        html += wireRow(false, 'FIRMWARE', 'link version ' + cd.cdrLinkVer + ' vs ' + cd.linkVer,
                        'the two boards are running different link protocol versions');
      }
      list.innerHTML = html;
      if (lead) {
        if (!anyCdr && !wR) {
          lead.textContent = 'The coder board is not answering at all. Check its power first, then the three wires and ground.';
        } else if (!anyCdr) {
          lead.textContent = 'The coder board is powered (its READY beacon is running) but its data wire is not reaching this board.';
        } else if (!(wD && wT && wR)) {
          lead.textContent = 'The link is up, but not every wire is working. The failing cable(s) are marked below.';
        } else {
          lead.textContent = 'All monitored wires are healthy.';
        }
      }
    }

    window.openLinkModal = function() {
      renderLinkModal(lastCdrLinkState);
      var m = $('linkModal');
      if (m) { m.classList.add('open'); m.setAttribute('aria-hidden', 'false'); }
    };
    window.closeLinkModal = function() {
      var m = $('linkModal');
      if (m) { m.classList.remove('open'); m.setAttribute('aria-hidden', 'true'); }
    };

    function paintLinkHealth(cd) {
      if (!cd) return;
      lastCdrLinkState = cd;
      var pill = $('link-pill');
      var ok = !!cd.wCdrTx && !!cd.wCtrTx;
      // READY is optional hardware: if it has never produced an edge but both
      // data wires work, do not alarm - just say the beacon is absent.
      var alarm = !ok || (!!cd.online && !cd.wReady);
      if (pill) {
        pill.style.display = '';
        pill.textContent = (ok && cd.wReady) ? 'Link OK'
                         : (ok ? 'Link 2/2' : 'Link fault');
        pill.classList.remove('warn', 'crit');
        if (!ok) pill.classList.add('crit');
        else if (!cd.wReady) pill.classList.add('warn');
      }
      // One automatic popup per page load, after a settle window so a booting
      // pair does not greet the operator with a false alarm.
      if (!linkPopupShown && alarm && (Date.now() - pageLoadedMs) > 12000) {
        linkPopupShown = true;
        window.openLinkModal();
      }
    }

    // [cdr-ota-ui] The coder board has no network: its image is streamed over
    // the inter-board link by the server, so it has its own button and status
    // line rather than a row in the node list.
    var cdrOtaTimer = null;
    function otaCdrRender(j) {
      var el = $('otaCdrStatus');
      if (!el) return;
      if (j.active) {
        el.textContent = 'Sending… ' + (j.pct | 0) + '%';
      } else if ((j.pct | 0) >= 100) {
        el.textContent = 'Done - coder board is rebooting';
      } else if ((j.pct | 0) === 101) {
        el.textContent = 'Failed: ' + (j.error || 'unknown error');
      } else {
        el.textContent = 'idle' + (j.cdrOnline === false ? ' (coder board offline)' : '');
      }
    }
    window.otaCdrPoll = function() {
      fetch('/api/ota/cdr/status').then(function(r){ return r.json(); }).then(function(j){
        otaCdrRender(j);
        if (!j.active && cdrOtaTimer) { clearInterval(cdrOtaTimer); cdrOtaTimer = null; }
      }).catch(function(){});
    };
    window.otaCdrStart = function() {
      var btn = $('otaCdrBtn');
      if (btn) btn.disabled = true;
      fetch('/api/ota/cdr/apply', { method: 'POST' }).then(function(r){ return r.json(); }).then(function(j){
        if (!j.ok) {
          var el = $('otaCdrStatus');
          if (el) el.textContent = 'Failed to start: ' + (j.error || 'unknown');
          if (btn) btn.disabled = false;
          return;
        }
        if (cdrOtaTimer) clearInterval(cdrOtaTimer);
        cdrOtaTimer = setInterval(window.otaCdrPoll, 2000);
        window.otaCdrPoll();
      }).catch(function(){
        if (btn) btn.disabled = false;
      });
    };

    function generateRecordReport(samples, allLogs) {
      var lines = [];
      var first = samples[0] || {};
      var nodeName = ($('server-title-text') && $('server-title-text').textContent) || 'Enkelvoud';
      var fwVer = ($('server-version') && $('server-version').textContent) || '?';
      var lastState = samples.length ? samples[samples.length - 1].state : null;
      var lastStats = samples.length ? samples[samples.length - 1].stats : null;

      lines.push('=== Enkelvoud Diagnostic Recording ===');
      // Report actual measured duration and interval rather than the
      // nominal 60.0 s / 1.0 s. Each tick awaits Promise.all of four
      // fetches before scheduling the next setTimeout(1000); the fetch
      // latency adds up, so a 60 s wall-clock window catches ~57 samples
      // and the interval is ~1.05 s. Printing the nominal values made
      // the report internally inconsistent ("Duration 60.0s" next to
      // "Samples: 57"). Derive both from the recorded timestamps so the
      // header is honest regardless of how many ticks the network
      // managed to deliver.
      var recStart = samples.length ? samples[0].t : 0;
      var recEnd   = samples.length ? samples[samples.length - 1].t : 0;
      var recDur   = (recEnd - recStart);
      var recInterval = samples.length > 1
                        ? (recDur / (samples.length - 1))
                        : 0;
      var recStartWall = samples.length ? samples[0].wall : '';
      lines.push('Node:       ' + nodeName);
      lines.push('Version:    ' + fwVer);
      if (lastState && lastState.bootCount) lines.push('Boot count: ' + lastState.bootCount);
      if (lastState && lastState.bootReason) lines.push('Boot reason:' + lastState.bootReason);
      lines.push('Started:    ' + (recStartWall || new Date(Date.now() - 60000).toISOString()));
      // [report-nominal-duration-from-constant]
      // Hardcoding "nominal 60.0s" here means a 10-minute recording opens
      // with a Duration line that claims 60 s was expected. Read the
      // nominal from the same constant startRecording() uses so the two
      // cannot drift apart on the next duration change.
      var _nominalS = (typeof REC_DURATION_MS === 'number' ? REC_DURATION_MS : 600000) / 1000;
      lines.push('Duration:   ' + recDur.toFixed(1) + 's (nominal ' + _nominalS.toFixed(1) + 's)');
      lines.push('Interval:   ' + recInterval.toFixed(3) + 's (nominal 1.000s)');
      lines.push('Samples:    ' + samples.length);
      lines.push('');

      // ---- Source board (from the last /api/source/info poll) ----------
      var lastSrcInfo = samples.length ? samples[samples.length - 1].source : null;
      var lastSrcBoard = (lastStats && lastStats.sourceBoard) || {};
      lines.push('=== Source Board ===');
      if (lastSrcInfo && lastSrcInfo.ok) {
        lines.push('Firmware:    v' + (lastSrcBoard.fw || '?'));
        lines.push('Link:        ' + (lastSrcInfo.link ? 'UP' : 'DOWN') +
                   ' (last heartbeat ' + ((lastSrcInfo.heartbeatAgeMs / 1000).toFixed(1)) + ' s ago)');
        lines.push('BT state:    ' + (lastSrcInfo.btConnected ? 'connected' : 'idle') +
                   '  mac=' + (lastSrcInfo.connectedMac || '(none)') +
                   '  vol=' + (lastSrcInfo.volume | 0) + '/127');
        lines.push('AVRCP:       ' + (lastSrcInfo.avrcConnected ? 'connected' : 'idle'));
        lines.push('Active src:  ' + (lastSrcInfo.activeSource || '?'));
        lines.push('Loop ticks:  ' + (lastSrcBoard.loopTicks | 0) +
                   ' (delta ' + ((lastSrcBoard.loopTicks | 0) - ((samples[0] && samples[0].stats && samples[0].stats.sourceBoard && samples[0].stats.sourceBoard.loopTicks) | 0)) + ' over ' + samples.length + ' s)');
        lines.push('Free heap:   ' + (((lastSrcBoard.heapFree | 0) / 1024).toFixed(0)) + ' KiB');
        lines.push('Uptime:      ' + (lastSrcBoard.uptimeSec | 0) + ' s');
        lines.push('A2DP events: a2dpCg=' + (lastSrcBoard.a2dpConnecting | 0) +
                   '  a2dpC=' + (lastSrcBoard.a2dpConnected | 0) +
                   '  a2dpDg=' + (lastSrcBoard.a2dpDisconnecting | 0) +
                   '  a2dpD=' + (lastSrcBoard.a2dpDisconnected | 0));
        lines.push('Volume:      volEv=' + (lastSrcBoard.volumeEvents | 0) +
                   '  volAp=' + (lastSrcBoard.volumeApplied | 0));
        lines.push('UART:        bytes=' + (lastSrcBoard.uartBytes | 0) +
                   '  lines=' + (lastSrcBoard.uartLines | 0) +
                   '  overflow=' + (lastSrcBoard.uartOverflow | 0) +
                   '  txDropped=' + (lastSrcBoard.uartTxDropped | 0));
        lines.push('Source changes: ' + (lastSrcBoard.sourceChanges | 0));
      } else {
        lines.push('(no /api/source/info response — source board unreachable)');
      }
      lines.push('');

      // ---- EVDCDR encoder board + inter-board link ----------------------
      // [cdr-link-report] The split added a second board and a UART link, so
      // a recording must be able to say whether a stutter came from the LAN,
      // from the nodes, or from the coder board / its cable. Everything here
      // comes from /api/state's cdrLink object (EVDSTS.h).
      lines.push('=== CDR Encoder Board / Link ===');
      var cdrSeen = 0, cdrOn = 0, cdrFirst = null, cdrLast = null;
      var encMin = -1, encMax = -1, encSum = 0, encN = 0;
      var rateChanges = 0, lastSr = -1, offlineEvents = 0, wasOn = null;
      var cdrReboots = 0, lastUp = -1;
      var linkEvents = [];
      var pCrc = -1, pRst = -1, pTxD = -1, pDrop = -1;
      for (var ci = 0; ci < samples.length; ci++) {
        var cl = samples[ci].state && samples[ci].state.cdrLink;
        if (!cl) continue;
        cdrSeen++;
        if (cl.online) cdrOn++;
        if (wasOn === true && !cl.online) offlineEvents++;
        wasOn = !!cl.online;
        if (!cdrFirst) cdrFirst = cl;
        cdrLast = cl;
        var eu = Number(cl.encodeUs) || 0;
        if (eu > 0) {
          encSum += eu; encN++;
          if (encMin < 0 || eu < encMin) encMin = eu;
          if (eu > encMax) encMax = eu;
        }
        var upNow = Number(cl.upMs);
        if (lastUp > 0 && upNow > 0 && upNow < lastUp) cdrReboots++;
        if (upNow > 0) lastUp = upNow;
        var srNow = Number(cl.sr) || 0;
        if (lastSr >= 0 && srNow !== lastSr) rateChanges++;
        lastSr = srNow;
        var cCrc = Number(cl.crcErrors) || 0, cRst = Number(cl.resync) || 0;
        var cTxD = Number(cl.txDrops) || 0, cDrp = Number(cl.drops) || 0;
        if (pCrc >= 0 && (cCrc > pCrc || cRst > pRst || cTxD > pTxD || cDrp > pDrop)) {
          linkEvents.push({ t: samples[ci].t, crc: cCrc, rst: cRst,
                            txd: cTxD, drop: cDrp,
                            c0: (samples[ci].state || {}).cpuCore0Pct });
        }
        pCrc = cCrc; pRst = cRst; pTxD = cTxD; pDrop = cDrp;
      }

      if (!cdrSeen) {
        lines.push('(no cdrLink in /api/state - firmware predates the split)');
      } else {
        var ageMs = Number(cdrLast.ageMs);
        var ageTxt = (ageMs === 4294967295 || ageMs < 0)
                     ? 'never'
                     : (ageMs / 1000).toFixed(1) + ' s ago';
        lines.push('Link:        ' + (cdrLast.online ? 'UP' : 'DOWN') +
                   '  online in ' + (cdrOn * 100.0 / cdrSeen).toFixed(1) + '% of samples' +
                   '  (last status ' + ageTxt + ')');
        if (offlineEvents > 0) {
          lines.push('Offline:     ' + offlineEvents + ' transition(s) during the recording');
        }
        lines.push('Rate:        ' + (Number(cdrLast.sr) || 0) + ' Hz Opus' +
                   '  measured input ' + (Number(cdrLast.inHz) || 0).toFixed(1) + ' Hz' +
                   (rateChanges ? ('  (' + rateChanges + ' rate change(s))') : ''));
        lines.push('Encoder:     complexity ' + (Number(cdrLast.complexity) || 0) +
                   '  bitrate ' + (Number(cdrLast.bitrate) || 0) +
                   '  vbr=' + (Number(cdrLast.vbr) || 0) +
                   ' vbrConstraint=' + (Number(cdrLast.vbrCon) || 0));
        lines.push('Processing:  quiet=' + (Number(cdrLast.quiet) ? 'ON' : 'off') +
                   '  eq=' + (Number(cdrLast.eq) ? 'ON' : 'off') +
                   '  pot=' + (Number(cdrLast.pot) || 0) + '%' +
                   '  volume=' + (Number(cdrLast.master) || 0) + '%');
        if (encN > 0) {
          lines.push('Encode time: avg ' + Math.round(encSum / encN) + ' us' +
                     '  min ' + encMin + '  max ' + encMax +
                     '  (' + encN + ' samples)');
        } else {
          lines.push('Encode time: (no encode samples - CDR was idle)');
        }
        lines.push('CDR uptime:  ' + ((Number(cdrLast.upMs) || 0) / 1000).toFixed(1) + ' s' +
                   (cdrReboots ? ('  (' + cdrReboots + ' reboot(s) during the recording)') : ''));
        lines.push('Frames:      CDR sent ' + (Number(cdrLast.frames) || 0) +
                   '  link RX audio ' + (Number(cdrLast.rxAudio) || 0) +
                   '  ctrl ' + (Number(cdrLast.rxCtrl) || 0));
        lines.push('Link IO:     rxBytes ' + (Number(cdrLast.rxBytes) || 0) +
                   '  rxFrames ' + (Number(cdrLast.rxFrames) || 0) +
                   '  floodFlushes ' + (Number(cdrLast.rxFlushes) || 0));
        // [link-verdict] resync is NOT an error count: it counts bytes that
        // were not part of a frame (line noise, idle glitches), and it is
        // cumulative since boot. Only crc counts corrupted frames. Labelling
        // resync as "link errors" produced a scary but false verdict on a link
        // that was delivering 100 % of its frames.
        lines.push('Link noise:  crc=' + (Number(cdrLast.crcErrors) || 0) +
                   '  strayBytes=' + (Number(cdrLast.resync) || 0) +
                   '  txDrops=' + (Number(cdrLast.txDrops) || 0) +
                   '  encoderDrops=' + (Number(cdrLast.drops) || 0));
        // Deltas across the recording: absolute counters are since boot and
        // say nothing about THIS window.
        if (cdrFirst && cdrLast) {
          var rxbDelta = (Number(cdrLast.rxBytes) || 0) - (Number(cdrFirst.rxBytes) || 0);
          var rstD    = (Number(cdrLast.resync) || 0) - (Number(cdrFirst.resync) || 0);
          var noisePct = (rxbDelta > 0) ? (100 * rstD / rxbDelta) : 0;
          lines.push('Over window: crc +' + ((Number(cdrLast.crcErrors) || 0) - (Number(cdrFirst.crcErrors) || 0)) +
                     '  strayBytes +' + rstD +
                     '  (' + noisePct.toFixed(1) + '% of ' + rxbDelta + ' received)' +
                     '  txDrops +' + ((Number(cdrLast.txDrops) || 0) - (Number(cdrFirst.txDrops) || 0)) +
                     '  encoderDrops +' + ((Number(cdrLast.drops) || 0) - (Number(cdrFirst.drops) || 0)));
        }
        // Verdict, so the reader does not have to interpret the counters.
        var crcDelta = cdrFirst ? ((Number(cdrLast.crcErrors) || 0) - (Number(cdrFirst.crcErrors) || 0)) : 0;
        var rstDelta = cdrFirst ? ((Number(cdrLast.resync) || 0) - (Number(cdrFirst.resync) || 0)) : 0;
        if (cdrReboots > 0) {
          lines.push('Verdict:     CDR rebooted ' + cdrReboots + ' time(s) - power supply or watchdog');
        } else if (!cdrLast.online) {
          var rxB = Number(cdrLast.rxBytes) || 0;
          var rxF = Number(cdrLast.rxFrames) || 0;
          if (rxB === 0) {
            lines.push('Verdict:     no bytes at all on the link RX - CDR unpowered, ' +
                       'or its TX is not wired to this RX');
          } else if (rxF === 0) {
            lines.push('Verdict:     RX received ' + rxB + ' bytes but 0 valid frames - ' +
                       'TX/RX crossed, missing ground, baud mismatch, or mismatched firmware');
          } else {
            lines.push('Verdict:     CDR was reachable earlier but is silent now');
          }
        } else if (offlineEvents > 0) {
          lines.push('Verdict:     CDR dropped offline ' + offlineEvents + ' time(s) - power/link instability');
        } else if (crcDelta > 0) {
          lines.push('Verdict:     ' + crcDelta + ' corrupted frame(s) in ' + Math.round(recDur) +
                     ' s - real link corruption; check ground and wire length at 3 Mbaud');
        } else if (cdrFirst && rstDelta > 0) {
          var rxTot = (Number(cdrLast.rxBytes) || 0) - (Number(cdrFirst.rxBytes) || 0);
          var pct   = (rxTot > 0) ? (100 * rstDelta / rxTot) : 0;
          if (pct > 15) {
            lines.push('Verdict:     line noise - ' + pct.toFixed(1) + '% of received bytes were not frame data (' +
                       rstDelta + ' of ' + rxTot + ') in ' + Math.round(recDur) +
                       ' s; every frame that arrived was intact. Check wire routing near the READY line');
          } else {
            lines.push('Verdict:     link healthy - 0 CRC errors, ' + pct.toFixed(1) +
                       '% stray bytes (tolerated idle-line crosstalk, frames intact)');
          }
        } else if (encN > 0 && (encSum / encN) > 12000) {
          lines.push('Verdict:     CDR encode time is high (' + Math.round(encSum / encN) +
                     ' us avg) - coder board CPU, not the network');
        } else {
          lines.push('Verdict:     link clean (no CRC/resync/drop events in this window)');
        }
        if (linkEvents.length) {
          lines.push('');
          lines.push('Link error events (first 10):');
          for (var ei = 0; ei < linkEvents.length && ei < 10; ei++) {
            lines.push('  t=' + linkEvents[ei].t.toFixed(0) + 's  crc=' + linkEvents[ei].crc +
                       '  resync=' + linkEvents[ei].rst + '  txDrops=' + linkEvents[ei].txd +
                       '  cdrDrops=' + linkEvents[ei].drop + '  c0=' + linkEvents[ei].c0 + '%');
          }
        }
      }
      lines.push('');

      lines.push('=== Column Legend ===');
      lines.push('t      = seconds from start');
      lines.push('c0/c1  = CPU core 0/1 %');
      lines.push('ram/ps = heap/PSRAM used %');
      lines.push('qd/qq  = rawQueue / opusQueue depth');
      lines.push('lat    = avg link-receive -> send, ms (this board only; not capture->play)');
      lines.push('l5/20/100 = late frame counts');
      lines.push('disc   = frames discarded');
      lines.push('conc   = frames concealed (PLC)');
      lines.push('rebuf  = cumulative rebuffers');
      lines.push('corr   = correction samples');
      lines.push('plat   = playout delay current/target (ms)');
      lines.push('bVol   = source-board BT volume (0-127)');
      lines.push('bSt    = source BT state (C=connected / D=idle)');
      lines.push('src    = source active input (BT/AUX/USB)');
      lines.push('');

      lines.push('=== Timeline ===');
      lines.push('t     | wall         | c0  | c1  | ram | ps  | qd/qq  | lat   | l5  | l20 | l100 | disc | conc | rebuf | corr | plat  | bVol | bSt | src');
      lines.push('-'.repeat(150));

      var prevRebuf = -1;
      var rebufEvents = [];
      // [rebuffer-monotonic-max-by-ip]
      // `ss.rebuffers` is the SUM over currently-active nodePerf[] entries.
      // A node whose 20 s perf TTL expires drops out of the sum, so the
      // "cumulative" column decreases (293 -> 98 -> 102 in the 2026-11-13
      // recording). Track per-node maximum-ever instead: a node's own
      // rebuffer counter is monotonic, so max() across all samples is
      // genuinely cumulative, and a TTL expiry no longer erases history.
      var rebufMaxByIp = {};

      for (var i = 0; i < samples.length; i++) {
        var s = samples[i];
        var st = s.state || {};
        var ss = s.stats || {};
        var c0 = st.cpuCore0Pct, c1 = st.cpuCore1Pct;
        var ram = st.heapUsedPct, ps = st.psramUsedPct;
        var qd = ss.rawQueueDepth, qq = ss.opusQueueDepth;
        var lat = ss.avgLatencyMs;
        var l5 = ss.framesLate5to20;
        var l20 = ss.framesLate20to100;
        var l100 = ss.framesLate100to200;
        var disc = ss.framesDiscarded;
        var conc = ss.framesConcealed;
        // [rebuffer-monotonic-max-by-ip] See Anchor A.
        (ss.nodes || []).forEach(function(n){
          var prev = rebufMaxByIp[n.ip] || 0;
          if ((n.rebuffers || 0) > prev) rebufMaxByIp[n.ip] = n.rebuffers;
        });
        var rebuf = 0;
        for (var _ip in rebufMaxByIp) rebuf += rebufMaxByIp[_ip];
        var corr = ss.correctionSamples;
        var plat = (ss.playoutDelayMs !== undefined && ss.playoutDelayTargetMs !== undefined)
                   ? ss.playoutDelayMs + '/' + ss.playoutDelayTargetMs : '-';

        var srcBoard = (ss && ss.sourceBoard) || {};
        var srcBVol = (srcBoard.volume !== undefined) ? srcBoard.volume : '-';
        var srcBtSt = srcBoard.btConnected ? 'C' : 'D';
        var srcActive = srcBoard.activeSource || '-';

        lines.push(
          fmtNum(s.t.toFixed(1), 5) + ' | ' +
          (s.wall || '').padEnd(12) + ' | ' +
          fmtNum(c0, 3) + ' | ' +
          fmtNum(c1, 3) + ' | ' +
          fmtNum(ram, 3) + ' | ' +
          fmtNum(ps, 3) + ' | ' +
          fmtNum(qd, 2) + '/' + fmtNum(qq, 2) + ' | ' +
          String(lat !== undefined ? parseFloat(lat).toFixed(1) : '-').padStart(5) + ' | ' +
          fmtNum(l5, 3) + ' | ' +
          fmtNum(l20, 3) + ' | ' +
          fmtNum(l100, 4) + ' | ' +
          fmtNum(disc, 4) + ' | ' +
          fmtNum(conc, 4) + ' | ' +
          fmtNum(rebuf, 5) + ' | ' +
          fmtNum(corr, 4) + ' | ' +
          plat.padEnd(5) + ' | ' +
          fmtNum(srcBVol, 4) + ' | ' +
          srcBtSt.padEnd(3) + ' | ' +
          srcActive
        );

        if (prevRebuf >= 0 && rebuf > prevRebuf) {
          rebufEvents.push({ t: s.t, wall: s.wall, count: rebuf });
        }
        prevRebuf = rebuf;
      }

      lines.push('');

      if (rebufEvents.length) {
        lines.push('=== Rebuffer Events ===');
        for (var r = 0; r < rebufEvents.length; r++) {
          lines.push('[' + rebufEvents[r].t.toFixed(1) + 's ' + rebufEvents[r].wall + '] rebuffers = ' + rebufEvents[r].count);
        }
        lines.push('');
      }

      // ---- Source-board log ring ---------------------------------------
      lines.push('=== Source Log Ring (newest 50) ===');
      if (lastSrcInfo && lastSrcInfo.log && lastSrcInfo.log.length) {
        for (var sli = 0; sli < lastSrcInfo.log.length; sli++) {
          lines.push(lastSrcInfo.log[sli]);
        }
      } else {
        lines.push('(no source log entries — either fresh boot or UART link quiet)');
      }
      lines.push('');


      lines.push('=== Log Lines ===');
      if (!allLogs.length) {
        lines.push('(no log lines captured — enable Advanced Logging before recording)');
      } else {
        for (var lg = 0; lg < allLogs.length; lg++) {
          var ln = allLogs[lg].line;
          var lvl = ln.level === 'E' ? '[ERROR]' : ln.level === 'W' ? '[WARN ]' : '[INFO ]';
          lines.push('[' + allLogs[lg].t.toFixed(1) + 's ' + allLogs[lg].wall + '] ' + lvl + ' ' + ln.text);
        }
      }
      lines.push('');

      lines.push('=== Last /api/stats Snapshot ===');
      if (lastStats) lines.push(JSON.stringify(lastStats, null, 2));

      return lines.join('\n');
    }

    // [record-report-guard] Open the overlay BEFORE generating the report,
    // and catch any failure so a broken generator shows an error body
    // instead of silently closing the progress panel and leaving the user
    // with nothing (the previous "Finish Now closes the window" symptom).
    function showRecordResult(samples, allLogs) {
      var overlay = $('recordResultOverlay');
      var ta = $('recordResultText');
      var report;
      try {
        report = generateRecordReport(samples, allLogs);
      } catch (e) {
        report = 'Report generation failed: ' +
                 (e && e.message ? e.message : String(e)) +
                 '\n\n' + (e && e.stack ? e.stack : '') +
                 '\n\nRaw sample count: ' + (samples ? samples.length : 0);
        console.error('generateRecordReport failed', e);
      }
      if (ta) ta.value = report;
      if (overlay) overlay.classList.add('open');
    }

    window.closeRecordResult = function() {
      var o = $('recordResultOverlay');
      if (o) o.classList.remove('open');
    };
    window.copyRecordResult = function() {
      var ta = $('recordResultText');
      if (!ta) return;
      ta.select();
      try { document.execCommand('copy'); toast('Copied to clipboard', 'ok'); }
      catch(e) { toast('Copy failed — select and copy manually', 'err'); }
    };
    window.downloadRecordResult = function() {
      var ta = $('recordResultText');
      if (!ta) return;
      var blob = new Blob([ta.value], { type: 'text/plain' });
      var url = URL.createObjectURL(blob);
      var a = document.createElement('a');
      a.href = url;
      a.download = 'enkelvoud-diag-' + new Date().toISOString().replace(/[:.]/g, '-') + '.txt';
      document.body.appendChild(a);
      a.click();
      document.body.removeChild(a);
      setTimeout(function(){ URL.revokeObjectURL(url); }, 1000);
    };

    // ====================================================================
    //  OTA wizard (unchanged)
    // ====================================================================
    (function () {
      var modal = $('otaModal');
      if (!modal) return;
      var steps = modal.querySelectorAll('.ota-step');
      var dots = modal.querySelectorAll('.ota-step-dot');
      var backBtn = $('otaBackBtn'), nextBtn = $('otaNextBtn');
      var filesInput = $('otaFiles'), msgEl = $('otaUploadMsg');
      var uploadBar = $('otaUploadBar'), uploadFill = $('otaUploadBarFill');
      var nodeListEl = $('otaNodeList');
      var serverRow = $('otaServerRow'), serverFileEl = $('otaServerFile');
      var selectAllCb = $('otaSelectAll');
      var TOTAL_STEPS = 4;
      var verifyStartTime = 0;
      window.__otaTargets = null;
      var currentStep = 1, plan = null, pollTimer = null;
      var prevMuted = false, muteApplied = false, restoreMute = true;
      var step4Done = false, selectedKind = null, selectedSpoolFile = null;
      // [ota-log-pane] Live log state. otaLogSeq is the /api/log/tail cursor;
      // otaLogTimer is the 1 s poll interval; otaLogLines caps the pane at
      // OTA_LOG_MAX_LINES to keep the pre from growing unbounded across a
      // long multi-node job. prevLogLevel/logLevelSaved allow us to bump the
      // serial log level to 3 for the wizard session and restore it exactly
      // on close, so the OTA pane gets INFO lines without leaving the whole
      // system verbose forever.
      var otaLogSeq = 0, otaLogTimer = null, otaLogLines = 0;
      var pollOtaLogBusy = false;
      var prevLogLevel = 1, logLevelSaved = false;
      var OTA_LOG_MAX_LINES = 200, OTA_LOG_TICK_MS = 1000;

      function setMsg(t) { if (msgEl) msgEl.textContent = t; }
      function applyMuteUI(m) { isMuted = m; paintMuteAllButton(); }
      async function restoreMuteIfNeeded() {
        if (!muteApplied || !restoreMute) return;
        await api('/api/config', 'POST', { masterMuted: prevMuted });
        applyMuteUI(prevMuted);
        muteApplied = false;
      }
      function pickFileByKind(kind) {
        if (!plan || !plan.files) return null;
        var best = null;
        for (var i = 0; i < plan.files.length; i++) {
          var f = plan.files[i];
          if (f.kind !== kind) continue;
          if (!best || f.version.localeCompare(best.version, undefined, {numeric:true}) > 0) best = f;
        }
        return best;
      }
      function updateStep2() {
        // [ota-spool-selection] Enable Next if a valid spool file is selected.
        var hasSelection = false;
        if (selectedSpoolFile && plan && plan.files) {
          hasSelection = plan.files.some(function(f){ return f.name === selectedSpoolFile; });
        }
        if (currentStep === 2) { 
          nextBtn.disabled = !hasSelection; 
        }
      }
      function setStep(n) {
        currentStep = n;
        steps.forEach(function(s){ s.classList.toggle('active', +s.dataset.step === n); });
        dots.forEach(function(d){ var ds = +d.dataset.step; d.classList.toggle('active', ds === n); d.classList.toggle('done', ds < n); });
        backBtn.style.display = (n > 1 && n < TOTAL_STEPS) ? '' : 'none';
        if (n < TOTAL_STEPS) {
          nextBtn.style.display = ''; nextBtn.disabled = false;
          nextBtn.textContent = n === 1 ? 'OK' : n === 2 ? 'Next' : 'Start update';
        } else {
          nextBtn.style.display = step4Done ? '' : 'none';
          nextBtn.textContent = 'Close';
          nextBtn.disabled = false;
        }
        // [ota-log-pane] Show the log from step 2 (file/upload) onward.
        // Step 1 is just a mute confirmation, so the pane would be noise.
        var logWrap = $('otaLogWrap');
        if (logWrap) logWrap.classList.toggle('visible', n >= 2);
        if (n >= 2 && !otaLogTimer) startOtaLog();
        if (n === 2) { refreshPlan(); updateStep2(); }
        if (n === 3) refreshPlan();
      }

      function otaLogAppend(line) {
        var pre = $('otaLogPre');
        if (!pre) return;
        var cls = line.level === 'E' ? 'lg-e' : line.level === 'W' ? 'lg-w' : 'lg-i';
        var tag = line.level === 'E' ? '[ERR]' : line.level === 'W' ? '[WRN]' : '[INF]';
        var span = document.createElement('span');
        span.className = cls;
        span.textContent = tag + ' ' + String(line.ms).padStart(8, ' ') + ' | ' +
                           String(line.text) + '\n';
        pre.appendChild(span);
        otaLogLines++;
        // Cap the pane so a multi-minute run does not grow the DOM unbounded.
        while (otaLogLines > OTA_LOG_MAX_LINES && pre.firstChild) {
          pre.removeChild(pre.firstChild);
          otaLogLines--;
        }
        pre.scrollTop = pre.scrollHeight;
      }
      function otaLogClear() {
        var pre = $('otaLogPre');
        if (pre) pre.textContent = '(waiting for log lines…)';
        otaLogLines = 0;
        otaLogSeq   = 0;
      }
      async function otaSetLogLevel(level) {
        try {
          await fetch('/api/log/level', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ level: level })
          });
        } catch (e) { /* best-effort; retries not needed */ }
      }
      async function pollOtaLog() {
        if (!otaLogTimer) return;
        if (recording) return;          // do not race the diagnostic recorder's tail poll
        if (pollOtaLogBusy) return;
        pollOtaLogBusy = true;
        try {
          var r = await fetch('/api/log/tail?since=' + otaLogSeq, { cache: 'no-store' });
          var j = await r.json();
          if (j && j.ok && Array.isArray(j.lines)) {
            for (var i = 0; i < j.lines.length; i++) otaLogAppend(j.lines[i]);
            if (typeof j.nextSeq === 'number') otaLogSeq = j.nextSeq;
          }
        } catch (e) { /* 503 / network: retry next tick */ }
        finally { pollOtaLogBusy = false; }
      }
      async function startOtaLog() {
        if (otaLogTimer) return;
        if (!logLevelSaved) {
          try {
            var lr = await fetch('/api/log/level');
            var lj = await lr.json();
            prevLogLevel = (lj && typeof lj.level === 'number') ? lj.level : 1;
          } catch (e) { prevLogLevel = 1; }
          logLevelSaved = true;
        }
        await otaSetLogLevel(3);
        otaLogTimer = setInterval(pollOtaLog, OTA_LOG_TICK_MS);
        await pollOtaLog();            // drain the ring immediately
      }
      async function stopOtaLog() {
        if (otaLogTimer) { clearInterval(otaLogTimer); otaLogTimer = null; }
        if (logLevelSaved) {
          await otaSetLogLevel(prevLogLevel);
          logLevelSaved = false;
        }
      }
      (function bindOtaLogToggle() {
        var t = $('otaLogToggle');
        if (!t) return;
        t.addEventListener('click', function () {
          var pre = $('otaLogPre');
          if (!pre) return;
          var hidden = (pre.style.display === 'none');
          pre.style.display = hidden ? '' : 'none';
          t.textContent = hidden ? 'Hide' : 'Show';
        });
      })();

      window.openUpdateWizard = async function () {
        modal.classList.add('open'); modal.setAttribute('aria-hidden', 'false');
        step4Done = false; muteApplied = false; plan = null;
        selectedKind = null; selectedSpoolFile = null;
        // ...
        otaLogClear();
        if (uploadBar) { uploadBar.style.display = 'none'; uploadFill.style.width = '0%'; }
        window.__otaTargets = null; verifyStartTime = 0; setMsg('No file uploaded yet.');
        try {
          var st = await (await fetch('/api/ota/status')).json();
          if (st && st.inProgress) {
            window.__otaTargets = { server: false, nodes: [], newVersion: '', kind: 'node', resumed: true };
            document.getElementById('otaNodeStatusList').innerHTML = '<div class="ota-node-item"><div class="ota-node-body"><div class="ota-node-name">Update in progress…</div></div></div>';
            setStep(4);
            if (!pollTimer) pollTimer = setInterval(pollStatus, 1000);
            return;
          }
        } catch(e){}
        try { var s = await api('/api/state'); prevMuted = !!(s && s.masterMuted); } catch(e){ prevMuted = isMuted; }
        var cb = $('otaRestoreMute'); if (cb) cb.checked = !prevMuted;
        setStep(1);
      };
      window.otaCancel = async function () {
        modal.classList.remove('open'); modal.setAttribute('aria-hidden', 'true');
        if (pollTimer) { clearInterval(pollTimer); pollTimer = null; }
        await stopOtaLog();
        await restoreMuteIfNeeded(); refreshStatus();
      };
      window.otaBack = function () { if (currentStep > 1 && currentStep < TOTAL_STEPS) setStep(currentStep - 1); };
      window.otaNext = async function () {
        if (currentStep === 1) {
          restoreMute = $('otaRestoreMute').checked;
          try { await api('/api/config', 'POST', { masterMuted: true }); applyMuteUI(true); muteApplied = true; } catch(e){}
          setStep(2);
        } else if (currentStep === 2) {
          if (!selectedSpoolFile) return;
          var f = (plan && plan.files) ? plan.files.find(function(x){ return x.name === selectedSpoolFile; }) : null;
          if (!f) return;
          selectedKind = f.kind;
          setStep(3);
        } else if (currentStep === 3) {
          var nodes = [];
          modal.querySelectorAll('.otaNodeChk:checked').forEach(function(c){ nodes.push(c.value); });
          var doServer = $('otaDoServer').checked;
          var doSource = $('otaDoSource').checked;                           // NEW
          if (!doServer && !doSource && !nodes.length) {                     // CHANGED
            alert('Nothing selected.'); return;
          }

          var pickedNodeFile   = (selectedKind === 'node')   ? selectedSpoolFile : '';
          var pickedServerFile = (selectedKind === 'server') ? selectedSpoolFile : '';
          var pickedSourceFile = (selectedKind === 'source') ? selectedSpoolFile : '';   // NEW

          function verOf(fname, kind) {
            if (!fname || !plan || !plan.files) return '';
            var f = plan.files.find(function(x){ return x.kind === kind && x.name === fname; });
            return f ? f.version : '';
          }
          var newVer = selectedKind === 'node'   ? verOf(pickedNodeFile,   'node')
                     : selectedKind === 'server' ? verOf(pickedServerFile, 'server')
                     : selectedKind === 'source' ? verOf(pickedSourceFile, 'source')  // NEW
                     : '';
          window.__otaTargets = {                                              // CHANGED
            nodes: nodes, server: doServer, source: doSource,
            newVersion: newVer, kind: selectedKind
          };
          verifyStartTime = 0;
          renderStep4List();
          step4Done = false; setStep(4);
          try {
            var ac = new AbortController();
            var to = setTimeout(function(){ ac.abort(); }, 30000);
            var r = await fetch('/api/ota/apply', {
              method: 'POST',
              headers: {'Content-Type':'application/json'},
              body: JSON.stringify({
                server:     doServer,
                source:     doSource,                                          // NEW
                nodes:      nodes,
                nodeFile:   pickedNodeFile,
                serverFile: pickedServerFile,
                sourceFile: pickedSourceFile                                   // NEW
              }),
              signal: ac.signal
            });
            clearTimeout(to);
            if (!r.ok) { alert('Apply failed: HTTP ' + r.status); step4Done = true; nextBtn.style.display = ''; return; }
          } catch(e) {
            alert('Apply failed: ' + (e && e.message || 'unknown'));
            step4Done = true; nextBtn.style.display = '';
            return;
          }
          // [ota-apply-first-poll] Poll once immediately after apply returns
          // so the first target's spinner appears the moment the POST 202
          // lands, instead of waiting a full 1 s interval — which was the
          // visible "1.5 s dead air" between clicking Start update and the
          // first spinner appearing. Falls back to the interval afterwards.
          await pollStatus();
          if (!pollTimer) pollTimer = setInterval(pollStatus, 1000);
        } else if (currentStep === 4) {
          await otaCancel();
        }
      };
      async function uploadFile(file) {
        var m = (file.name || '').match(/^(server|node|source)_[^/]+\.bin$/i);
        if (!m) { setMsg('Filename must be server_<ver>.bin, node_<ver>.bin or source_<ver>.bin.'); return; }
        var kind = m[1].toLowerCase();
        var pickBtn = $('otaPickFiles'); pickBtn.disabled = true;
        uploadBar.style.display = ''; uploadFill.style.width = '0%'; uploadFill.style.background = '';
        setMsg('Uploading ' + file.name + ' …');
        try {
          await new Promise(function(resolve, reject){
            var xhr = new XMLHttpRequest();
            xhr.open('POST', '/api/ota/upload');
            xhr.upload.onprogress = function(e){ if (e.lengthComputable) uploadFill.style.width = ((e.loaded / e.total) * 100).toFixed(0) + '%'; };
            xhr.onload = function(){ (xhr.status >= 200 && xhr.status < 300) ? resolve() : reject(new Error('HTTP ' + xhr.status)); };
            xhr.onerror = function(){ reject(new Error('network error')); };
            var fd = new FormData(); fd.append('fw', file, file.name); xhr.send(fd);
          });
          uploadFill.style.width = '100%';
          setMsg('Uploaded ' + file.name);
          selectedSpoolFile = file.name;
          await pollOtaLog();               // capture the final "stored …" line
          await refreshPlan();
        } catch(e) {
          uploadFill.style.background = 'var(--danger)';
          setMsg('Upload failed: ' + e.message);
          await pollOtaLog();               // capture the last LOGW/LOGE before the error toast
        } finally { pickBtn.disabled = false; updateStep2(); }
      }
      if (filesInput) $('otaPickFiles').onclick = function(){ filesInput.click(); };
      if (filesInput) filesInput.onchange = function(){ var f = filesInput.files && filesInput.files[0]; if (f) uploadFile(f); filesInput.value = ''; };

      function syncSelectAllState() {
        if (!selectAllCb || !nodeListEl) return;
        var enabled = nodeListEl.querySelectorAll('.otaNodeChk:not(:disabled)');
        if (enabled.length === 0) { selectAllCb.checked = false; selectAllCb.indeterminate = false; selectAllCb.disabled = true; return; }
        selectAllCb.disabled = false;
        var nChecked = 0;
        enabled.forEach(function(cb){ if (cb.checked) nChecked++; });
        selectAllCb.checked = (nChecked === enabled.length);
        selectAllCb.indeterminate = (nChecked > 0 && nChecked < enabled.length);
      }
      if (selectAllCb) selectAllCb.addEventListener('change', function(){
        var want = selectAllCb.checked;
        nodeListEl.querySelectorAll('.otaNodeChk:not(:disabled)').forEach(function(cb){ cb.checked = want; });
        syncSelectAllState();
      });
      if (nodeListEl) nodeListEl.addEventListener('change', function(ev){
        if (!ev.target || !ev.target.classList || !ev.target.classList.contains('otaNodeChk')) return;
        syncSelectAllState();
      });

      function render() {
        if (!plan) return;
        var sf = pickFileByKind('server'), nf = pickFileByKind('node');
        var sfSource = pickFileByKind('source');                 // NEW
        var verEl = $('otaServerVer'); if (verEl) verEl.textContent = plan.serverVersion || '--';

        // [ota-selected-spool-file]
        // If the user explicitly picked a file in Step 2, use that one
        // instead of the newest. This matches the radio selection.
        if (selectedSpoolFile && plan.files) {
          var chosen = plan.files.find(function(f){ return f.name === selectedSpoolFile; });
          if (chosen) {
            if (chosen.kind === 'server') sf = chosen;
            else if (chosen.kind === 'node') nf = chosen;
            else if (chosen.kind === 'source') sfSource = chosen;   // NEW
          }
        }

        var serverAllowed = selectedKind === 'server' && !!sf;
        var nodesAllowed = selectedKind === 'node' && !!nf;
        if (serverAllowed) {
          serverRow.classList.remove('disabled');
          $('otaDoServer').disabled = false;
          serverFileEl.textContent = 'Will flash: ' + sf.name + '  (' + (sf.size / 1024).toFixed(0) + ' KiB)';
        } else {
          serverRow.classList.add('disabled');
          var cb = $('otaDoServer'); cb.disabled = true; cb.checked = false;
          serverFileEl.textContent = selectedKind !== 'server' ? 'Server bin not selected' : 'No server bin in spool';
        }

        // NEW: source row (same allow/deny shape as server)
        var sourceRowEl    = $('otaSourceRow');
        var sourceFileEl   = $('otaSourceFile');
        var sourceCb       = $('otaDoSource');
        var sourceAllowed  = selectedKind === 'source' && !!sfSource;
        if (sourceRowEl) {
          if (sourceAllowed) {
            sourceRowEl.style.display = '';
            sourceRowEl.classList.remove('disabled');
            if (sourceCb) { sourceCb.disabled = false; }
            if (sourceFileEl) {
              sourceFileEl.textContent = 'Will flash: ' + sfSource.name +
                                         '  (' + (sfSource.size / 1024).toFixed(0) + ' KiB)';
            }
          } else {
            sourceRowEl.style.display = '';
            sourceRowEl.classList.add('disabled');
            if (sourceCb) { sourceCb.disabled = true; sourceCb.checked = false; }
            if (sourceFileEl) {
              sourceFileEl.textContent = selectedKind !== 'source'
                ? 'Source bin not selected' : 'No source bin in spool';
            }
          }
        }

        var hint = $('otaTargetHint');
        if (selectedKind === 'node') hint.textContent = 'Player node bin selected — only nodes can be flashed.';
        else if (selectedKind === 'server') hint.textContent = 'Server bin selected — only this server can be flashed.';
        else if (selectedKind === 'source') hint.textContent = 'Source bin selected — only the source board can be flashed.';   // NEW
        else hint.textContent = 'Pick a bin first.';
        if (nodesAllowed) nodeListEl.classList.remove('disabled'); else nodeListEl.classList.add('disabled');
        var html = '';
        if (!plan.nodes || !plan.nodes.length) html = '<p class="muted" style="font-size:0.82rem;">No player nodes registered.</p>';
        else {
          plan.nodes.forEach(function(n){
            var canCheck = nodesAllowed && n.reachable;
            var showNewer = nf && nf.version !== 'unknown' && nf.version !== n.version;
            html += '<label class="ota-node-item">' +
              '<input type="checkbox" class="otaNodeChk" value="' + n.ip + '" ' + (canCheck ? '' : 'disabled') + '>' +
              '<div class="ota-node-body"><div class="ota-node-name">' + (n.name || n.ip) + '</div><div class="ota-node-ip">' + n.ip + '</div></div>' +
              '<div class="ota-node-ver">v' + String(n.version).replace(/[^0-9A-Za-z._-]/g, '') + (showNewer ? ' <span class="new">→ v' + String(nf.version).replace(/[^0-9A-Za-z._-]/g, '') + '</span>' : '') + (n.reachable ? '' : '<br><span style="color:var(--danger);">offline</span>') + '</div>' +
              '</label>';
          });
        }
        nodeListEl.innerHTML = html;
        syncSelectAllState();
      }
      async function refreshPlan() {
        var verEl = $('otaServerVer');
        try {
          var ctrl = new AbortController();
          var to = setTimeout(function(){ ctrl.abort(); }, 8000);
          var r = await fetch('/api/ota/plan?_=' + Date.now(), { cache: 'no-store', signal: ctrl.signal });
          clearTimeout(to);
          if (!r.ok) { if (verEl && (verEl.textContent === '--' || verEl.textContent === 'Offline')) verEl.textContent = 'Server ' + r.status; return; }
          plan = await r.json();
          
          // NEW: Render spool diagnostics
          var statsEl = $('otaSpoolStats');
          var listEl = $('otaSpoolList');
          if (plan.totalBytes !== undefined && statsEl) {
            var freeB = plan.totalBytes - plan.usedBytes;
            statsEl.innerHTML = `Spool: <b>${(plan.usedBytes/1024/1024).toFixed(2)} MB</b> used / ${(plan.totalBytes/1024/1024).toFixed(2)} MB (${(freeB/1024/1024).toFixed(2)} MB free)`;
          }
          if (plan.allSpoolFiles && listEl) {
            if (plan.allSpoolFiles.length === 0) {
              listEl.innerHTML = '<span style="color:var(--warn);">Directory is empty.</span>';
            } else {
              // [ota-spool-select-ui] Render a radio button for valid bins so
              // the operator can explicitly select which file to flash.
              function escHtml(s) {
                return String(s).replace(/&/g,'&amp;').replace(/</g,'&lt;')
                                .replace(/>/g,'&gt;').replace(/"/g,'&quot;');
              }
              listEl.innerHTML = plan.allSpoolFiles.map(function(f) {
                var sizeKb = (f.size / 1024).toFixed(0);
                var arg = String(f.name).replace(/\\/g,'\\\\').replace(/'/g,"\\'");
                var shown = escHtml(f.name);
                
                var validFile = (plan.files || []).find(function(vf){ return vf.name === f.name; });
                var radioHtml = '';
                if (validFile) {
                  var checked = (selectedSpoolFile === f.name) ? 'checked' : '';
                  radioHtml = '<input type="radio" name="otaSelectedFile" value="' + arg + '" ' + checked + ' onchange="otaSelectSpoolFile(\'' + arg + '\')" style="margin-right:10px; cursor:pointer; accent-color:var(--accent-primary);">';
                } else {
                  radioHtml = '<span style="display:inline-block; width:22px;"></span>';
                }

                return '<div style="display:flex; justify-content:space-between; align-items:center; border-bottom:1px solid rgba(255,255,255,0.05); padding: 4px 0;">' +
                  '<div style="display:flex; align-items:center; flex:1 1 auto; overflow:hidden;">' +
                    radioHtml +
                    '<span style="overflow:hidden; text-overflow:ellipsis; white-space:nowrap;">' + shown + '</span>' +
                  '</div>' +
                  '<span style="color:var(--accent-primary); margin-left:8px; flex:0 0 auto;">' + sizeKb + ' KiB</span>' +
                  '<button type="button" class="btn-glass" onclick="otaDeleteSpoolFile(\'' + arg + '\')" ' +
                    'style="margin-left:8px; padding:2px 8px; font-size:0.7rem; border-color:var(--danger); color:var(--danger); flex:0 0 auto;" ' +
                    'title="Delete this file from the spool">Del</button>' +
                '</div>';
              }).join('');
            }
          }

          if (currentStep === 2) updateStep2();
          if (currentStep === 3) render();
        } catch(e) {
          if (verEl && (verEl.textContent === '--' || verEl.textContent === 'Offline')) verEl.textContent = (e && e.name === 'AbortError') ? 'Timeout' : 'Offline';
        }
      }

      // [ota-select-spool-file] Called by the radio button in the spool list.
      window.otaSelectSpoolFile = function(name) {
        selectedSpoolFile = name;
        updateStep2();
      };

      // [ota-delete-spool-fn] Global because it is called from an inline
      // onclick in the file list HTML built by refreshPlan(). Refreshes the
      // plan after success so the row disappears without a page reload.
      window.otaDeleteSpoolFile = async function(filename) {
        if (!confirm('Delete ' + filename + ' from the spool?\n\nThis cannot be undone.')) return;
        try {
          var r = await fetch('/api/ota/delete', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ name: filename })
          });
          var j = await r.json();
          if (!r.ok || !j || !j.ok) {
            throw new Error((j && j.error) || ('HTTP ' + r.status));
          }
          toast('Deleted ' + filename, 'ok');
          await refreshPlan();
        } catch (e) {
          toast('Delete failed: ' + (e && e.message ? e.message : e), 'err');
        }
      };


      function renderStep4List() {
        var list = $('otaNodeStatusList'), targets = window.__otaTargets;
        if (!targets) return;
        var html = '';
        if (targets.server) html += '<div class="ota-node-item" id="ota-status-server"><div class="ota-node-body"><div class="ota-node-name">This Server</div></div><div class="ota-node-ver" id="ota-status-icon-server">Waiting…</div></div>';
        if (targets.source) html += '<div class="ota-node-item" id="ota-status-source"><div class="ota-node-body"><div class="ota-node-name">Source board</div><div class="ota-node-ip">UART link</div></div><div class="ota-node-ver" id="ota-status-icon-source">Waiting…</div></div>';   // NEW
        targets.nodes.forEach(function(ip){
          var name = ip;
          if (plan && plan.nodes) { var m = plan.nodes.find(function(n){ return n.ip === ip; }); if (m) name = m.name || ip; }
          var safeIp = ip.replace(/\./g, '-');
          html += '<div class="ota-node-item" id="ota-status-' + safeIp + '"><div class="ota-node-body"><div class="ota-node-name">' + name + '</div><div class="ota-node-ip">' + ip + '</div></div><div class="ota-node-ver" id="ota-status-icon-' + safeIp + '">Waiting…</div></div>';
        });
        list.innerHTML = html;
      }
      async function verifyUpdates() {
        var targets = window.__otaTargets;
        if (!targets) return;
        if (Date.now() - verifyStartTime > 40000) { finishOta(true); return; }
        var state;
        try { state = await (await fetch('/api/state', { cache: 'no-store' })).json(); } catch(e){ return; }
        var allResolved = true;
        if (targets.server) {
          var el = $('ota-status-icon-server');
          if (el && el.innerHTML.indexOf('✔') === -1 && el.innerHTML.indexOf('✖') === -1) {
            if (Date.now() - verifyStartTime > 15000) {
              // [server-verify-by-version] Only mark ✔ when /api/fw actually
              // reports the new version. A failed Update.end() leaves the
              // old firmware running; a plain 15 s timer would falsely
              // report success.
              var fwOk = false;
              try {
                var fw = await (await fetch('/api/fw?_=' + Date.now(),
                                            { cache: 'no-store' })).json();
                if (fw && fw.version && targets.newVersion &&
                    fw.version === targets.newVersion) fwOk = true;
              } catch(_) { /* server mid-reboot */ }
              if (fwOk) {
                el.innerHTML = '<span class="ok-tick">✔</span>';
              } else if (Date.now() - verifyStartTime > 35000) {
                el.innerHTML = '<span class="bad-x">✖</span>';
              } else {
                allResolved = false;
              }
            } else {
              allResolved = false;
            }
          }
        }
        targets.nodes.forEach(function(ip){
          var safeIp = ip.replace(/\./g, '-');
          var el = $('ota-status-icon-' + safeIp);
          if (!el) return;
          if (el.innerHTML.indexOf('✔') !== -1 || el.innerHTML.indexOf('✖') !== -1) return;
          var player = state.players ? state.players.find(function(p){ return p.ip === ip; }) : null;
          if (player && player.version === targets.newVersion) el.innerHTML = '<span class="ok-tick">✔</span>';
          else allResolved = false;
        });
        // NEW: source board timeout net (normally resolved by the
        // completed/failed arrays painted in pollStatus()).
        if (targets.source) {
          var srcEl = $('ota-status-icon-source');
          if (srcEl &&
              srcEl.innerHTML.indexOf('✔') === -1 &&
              srcEl.innerHTML.indexOf('✖') === -1) {
            if (Date.now() - verifyStartTime > 35000) {
              srcEl.innerHTML = '<span class="bad-x">✖</span>';
            } else {
              allResolved = false;
            }
          }
        }

        if (allResolved) finishOta(false);
      }
      async function finishOta(timedOut) {
        if (pollTimer) { clearInterval(pollTimer); pollTimer = null; }
        step4Done = true; nextBtn.style.display = ''; nextBtn.textContent = 'Close';
        var targets = window.__otaTargets;
        var okCount = 0, failCount = 0;
        if (targets && targets.server) {
          var el = $('ota-status-icon-server');
          if (el) { if (el.innerHTML.indexOf('✔') !== -1) okCount++; else if (timedOut) { failCount++; el.innerHTML = '<span class="bad-x">✖</span>'; } else { okCount++; el.innerHTML = '<span class="ok-tick">✔</span>'; } }
        }
        // NEW: source board tally
        if (targets && targets.source) {
          var srcEl = $('ota-status-icon-source');
          if (srcEl) {
            if (srcEl.innerHTML.indexOf('✔') !== -1) okCount++;
            else if (srcEl.innerHTML.indexOf('✖') !== -1) failCount++;
            else if (timedOut) { srcEl.innerHTML = '<span class="bad-x">✖</span>'; failCount++; }
            else              { srcEl.innerHTML = '<span class="ok-tick">✔</span>'; okCount++; }
          }
        }

        if (targets) targets.nodes.forEach(function(ip){
          var safeIp = ip.replace(/\./g, '-');
          var el = $('ota-status-icon-' + safeIp); if (!el) return;
          if (el.innerHTML.indexOf('✔') !== -1) { okCount++; return; }
          if (el.innerHTML.indexOf('✖') !== -1) { failCount++; return; }
          if (timedOut) { el.innerHTML = '<span class="bad-x">✖</span>'; failCount++; }
          else { el.innerHTML = '<span class="ok-tick">✔</span>'; okCount++; }
        });
        await restoreMuteIfNeeded(); refreshStatus();
        setTimeout(function(){
          var msg = 'Update complete.\n';
          if (okCount > 0) msg += '✔ ' + okCount + ' updated\n';
          if (failCount > 0) msg += '✖ ' + failCount + ' failed\n';
          alert(msg);
          otaCancel();
          window.openTab(null, 'tab-zones');
        }, 1000);
      }
      async function pollStatus() {
        var s;
        try {
          var ctrl = new AbortController();
          var to = setTimeout(function(){ ctrl.abort(); }, 4000);
          s = await (await fetch('/api/ota/status', { cache: 'no-store', signal: ctrl.signal })).json();
          clearTimeout(to);
        } catch(e){ return; }
        if (s.inProgress) {
          // [ota-stall-banner] If the server reports the job has made no
          // progress for 120 s, show a banner instead of spinning forever.
          // The wizard keeps polling (a slow but healthy node might recover),
          // but the operator now knows to check the log / reboot if the
          // banner persists.
          var logWrap = $('otaLogWrap');
          var pre     = $('otaLogPre');
          if (s.stalled && pre) {
            // Append once per stall transition (dedup by simple flag).
            if (!pre.dataset.stallBannerShown) {
              pre.dataset.stallBannerShown = '1';
              otaLogAppend({ level: 'E', ms: s.stalledAgeMs,
                             text: 'OTA stalled for ' + Math.round(s.stalledAgeMs/1000) +
                                   's on ' + (s.target || 'unknown') +
                                   '. Audio resumed. REBOOT the server to recover.' });
            }
          } else if (pre) {
            delete pre.dataset.stallBannerShown;
          }
          // [ota-per-node-progress] Paint completions FIRST so a just-finished
          // node shows ✔ the instant the job advances to the next node.
          var completed = Array.isArray(s.completed) ? s.completed : [];
          var failed    = Array.isArray(s.failed)    ? s.failed    : [];
          completed.forEach(function(ip){
            var el = $('ota-status-icon-' + ip.replace(/\./g, '-'));
            if (el && el.innerHTML.indexOf('✔') === -1) {
              el.innerHTML = '<span class="ok-tick">✔</span>';
            }
          });
          failed.forEach(function(ip){
            var el = $('ota-status-icon-' + ip.replace(/\./g, '-'));
            if (el && el.innerHTML.indexOf('✖') === -1) {
              el.innerHTML = '<span class="bad-x">✖</span>';
            }
          });

          var tgt = s.target || '';
          var targetId = '';
          if (tgt === 'server')        targetId = 'ota-status-icon-server';
          else if (tgt === 'source')   targetId = 'ota-status-icon-source';   // NEW
          else if (tgt.indexOf('node ') === 0) {
            var ip = tgt.replace('node ', '');
            targetId = 'ota-status-icon-' + ip.replace(/\./g, '-');
          }

          // Clear any stale spinner that is no longer the current target.
          // A spinner can only legitimately persist on the current target
          // between two polls; anything else is a leftover from the previous
          // node that has already been marked ✔ / ✖ above.
          document.querySelectorAll('.ota-node-ver').forEach(function(el){
            if (el.id === targetId) return;
            if (el.innerHTML.indexOf('spinner') !== -1) el.innerHTML = 'Waiting…';
          });

          // Paint the current target: spinner + live upload percentage.
          // progressPct has always been available in the status payload;
          // it was simply never rendered before.
          if (targetId) {
            var el = $(targetId);
            if (el) {
              var pct = (typeof s.progressPct === 'number' && s.progressPct >= 0)
                        ? s.progressPct : 0;
              el.innerHTML = '<div class="ota-spinner"></div> ' + pct + '%';
            }
          } else if (completed.length === 0 && failed.length === 0) {
            // No target, no completions — this can only happen in the first
            // ~200 ms after apply, before the task has published its target.
            // Paint a "Starting…" indicator on the first node so the list
            // does not sit dead silent at "Waiting…" during that window.
            var list = $('otaNodeStatusList');
            if (list) {
              var first = list.querySelector('.ota-node-ver');
              if (first && first.textContent === 'Waiting…') {
                first.innerHTML = '<div class="ota-spinner"></div> Starting…';
              }
            }
          }
          return;
        }
        if (!verifyStartTime) {
          verifyStartTime = Date.now();
          if (pollTimer) { clearInterval(pollTimer); pollTimer = null; }
          pollTimer = setInterval(verifyUpdates, 2000);
        }
      }
    })();

    // ====================================================================
    //  Target Buffer Latency bindings
    // ====================================================================
    (function(){
      var el = $('buffer-latency');
      var valEl = $('buffer-latency-val');
      if (!el || !valEl) return;
      // [pointer-capture] Without capture, releasing the mouse outside the
      // slider fires pointerup on a sibling element and activeDrags.buffer
      // stays true, silently freezing the slider's server-side refresh
      // until the operator clicks it again. setPointerCapture keeps the
      // up event targeted at the slider on both mouse and touch.
      el.addEventListener('pointerdown', function(e){
        activeDrags.buffer = true;
        try { el.setPointerCapture(e.pointerId); } catch (_) {}
      });
      el.addEventListener('pointerup',     function(){ activeDrags.buffer = false; });
      el.addEventListener('pointercancel', function(){ activeDrags.buffer = false; });
      el.addEventListener('input', function(){
        valEl.textContent = el.value + ' ms';
        // [audio-buffer-per-mode] Keep the form state in sync so the Save
        // button sends the buffer the user is looking at, not the value
        // that was loaded when the tab was first opened.
        encState.bufferMs = parseInt(el.value, 10) || 150;
      });
      el.addEventListener('change', async function(){
        activeDrags.buffer = false;
        // Live preview: apply to the running pipeline immediately so nodes
        // receive the new buffer hint before the user clicks Save.
        // Persistence happens on Save (POST /api/audio/encoding with
        // bufferMs + save:true), which writes enc_<mode>_buf to NVS.
        await api('/api/config', 'POST', { audioBufferMs: parseInt(el.value, 10) });
        refreshStatus();
      });
    })();

    // ====================================================================
    //  Mode + source select bindings
    // ====================================================================
    (function(){
      var modeSel = $('mode-select');
      if (modeSel) modeSel.addEventListener('change', function(){ setMode(modeSel.value); });
      // [source-is-a-menu-select] The input picker in the menu is the only
      // source control: picking BT / USB / AUX there switches the input.
      var srcSel = $('source-select');
      if (srcSel) srcSel.addEventListener('change', function(){ setSource(srcSel.value); });
    })();

    // ====================================================================
    //  Network tab IIFE
    // ====================================================================
    (function(){
      var staticChk = $('net-use-static'), staticBox = $('net-static-fields');
      if (staticChk && staticBox) {
        staticChk.addEventListener('change', function(){ staticBox.hidden = !staticChk.checked; });
      }
      var own = { 'net-gw': true, 'net-sn': true, 'net-dns': true };
      ['net-gw','net-sn','net-dns'].forEach(function(id){
        var el = $(id);
        if (el) el.addEventListener('input', function(){ own[id] = (this.value.trim() === ''); });
      });
      var ipEl = $('net-ip');
      if (ipEl) ipEl.addEventListener('input', function(){
        var p = this.value.trim().split('.');
        if (p.length !== 4) return;
        for (var i = 0; i < 4; i++) if (!/^\d{1,3}$/.test(p[i]) || +p[i] > 255) return;
        var base = p[0] + '.' + p[1] + '.' + p[2] + '.1';
        var gw = $('net-gw'), dns = $('net-dns'), sn = $('net-sn');
        if (own['net-gw'] && gw) gw.value = base;
        if (own['net-dns'] && dns) dns.value = base;
        if (own['net-sn'] && sn) sn.value = '255.255.255.0';
      });
      var wifiModal = $('wifiScanModal');
      if (wifiModal) wifiModal.addEventListener('click', function(e){ if (e.target === wifiModal) closeWifiScan(); });
      var revertBtn = $('net-revert-btn'); if (revertBtn) revertBtn.addEventListener('click', loadNetworkState);
      var scanBtn = $('net-scan-btn'); if (scanBtn) scanBtn.addEventListener('click', startWifiScan);
      var saveBtn = $('net-save-btn'); if (saveBtn) saveBtn.addEventListener('click', saveNetworkSettings);
    })();

    // ====================================================================
    //  Analyse button (the nav button is gone; Advanced > Analyse drives it)
    // ====================================================================
    (function(){
      var btn = $('analyzeBtn');            // kept for older bookmarks
      if (btn) btn.addEventListener('click', startRecording);
      // [analyse-button] startRecording lives inside this closure, so an inline
      // onclick on the Advanced button could never see it; bind here instead.
      var ana = $('acc-ana-btn');
      if (ana) ana.addEventListener('click', startRecording);
      window.startRecording = startRecording;   // also reachable from the console
    })();

    // ====================================================================
    //  [dashboard-cleanup] Advanced accordion, DLNA toggle, server list
    // ====================================================================
    window.accToggle = function (id) {
      var keys = ['enc', 'net'];
      for (var i = 0; i < keys.length; i++) {
        var sec = document.getElementById('acc-' + keys[i]);
        if (!sec) continue;
        if (keys[i] === id) sec.classList.toggle('open');
        else sec.classList.remove('open');      // expanding one minimises the rest
      }
      // [net-on-open] The Network panel used to load its state from openTab();
      // it lives in this accordion now, so load it here and show the header
      // Save/Revert buttons only while it is open.
      var netSec = document.getElementById('acc-net');
      var netOpen = !!(netSec && netSec.classList.contains('open'));
      if (netOpen) loadNetworkState();
      var saveB = $('net-save-btn'), revB = $('net-revert-btn');
      if (saveB) saveB.style.display = netOpen ? '' : 'none';
      if (revB)  revB.style.display  = netOpen ? '' : 'none';
    };

    window.toggleServerList = function () {
      var w = $('serverListWrap'), a = $('srv-arrow');
      if (!w) return;
      var hide = w.style.display !== 'none';
      w.style.display = hide ? 'none' : '';
      if (a) a.style.transform = hide ? 'rotate(180deg)' : '';
    };

    (function () {
      // The Network panel still lives at its old place in the document; move it
      // into Advanced > Network so every setting lives in one tab.
      var net = $('tab-settings'), slot = $('acc-net-body');
      if (net && slot) {
        net.classList.remove('tab-content');
        net.style.display = '';
        slot.appendChild(net);
      }
      paintDlnaState();
    })();

    // ====================================================================
    //  EQ pill
    // ====================================================================
    // [eq-pill-binding] The pill keeps the PC dashboard's markup, which has
    // no onclick= on it, so the handler is attached here. Add Room, Quiet and
    // Mute all keep their inline onclick= and must NOT be bound again (see
    // [action-bar-single-binding] below).
    (function(){
      var btn = $('eqBtn');
      if (btn) btn.addEventListener('click', function(){ window.openEqPanel(); });
    })();

    // ====================================================================
    //  Zones action bar: DO NOT re-bind the pills here
    // ====================================================================
    // [action-bar-single-binding] Add Room, EQ, Quiet and Mute all carry an
    // onclick= in the markup, and the [pill-tap-fallback] block below fires
    // el.click() on a phone tap, so every pill already has exactly one
    // handler. An earlier block here ALSO did el.addEventListener('click',
    // fn), which made one click run the handler twice. For the two toggles
    // that cancelled out:
    //   Mute all -> zonesData says muted, so the 2nd call saw "all muted"
    //               and sent muted:false again -> 4 POSTs, net unmuted;
    //   Quiet    -> quietMode:true then quietMode:false -> never turns on.
    // EQ survived only because re-opening an open panel is idempotent, which
    // is why it looked like the only working pill. Keep one binding.

    // ====================================================================
    //  [pill-tap-fallback] Zones action bar (Add Room / EQ / Quiet / Mute all)
    //  ====================================================================
    //  On the phones this dashboard is used from, a tap on one of those pills
    //  did nothing: the press was delivered, the finger was held down and the
    //  button never activated. A document-level touchend here decides what a
    //  tap is, independently of how the WebView turns touch into a click.
    //
    //  - the pill under the finger is found from the touch point, not from
    //    the event target (a tap that started slightly off still lands);
    //  - movement > 12 px, more than 800 ms held, or a second finger cancels
    //    it, so scrolling and the swipe navigation still work;
    //  - when the WebView does deliver the click, the handler below is
    //    cancelled by the click and the tap runs once, not twice.
    (function pillTapFallback() {
      var TAP_MAX_MOVE = 12, TAP_MAX_MS = 800;
      var pending = null;   // {el, x, y, t, timer}

      function pillAt(x, y) {
        var el = document.elementFromPoint(x, y);
        while (el && el !== document.body) {
          if (el.classList && el.classList.contains('zone-action-bar') && el.classList.contains('btn-glass')) return el;
          el = el.parentElement;
        }
        return null;
      }
      function clearPending() {
        if (!pending) return;
        clearTimeout(pending.timer);
        if (pending.el) pending.el.classList.remove('is-pressed');
        pending = null;
      }
      function fire(el) {
        setTimeout(function(){ el.classList.remove('is-pressed'); }, 160);
        if (typeof el.click === 'function') el.click();
      }

      document.addEventListener('touchstart', function(e){
        clearPending();
        if (!e.touches || e.touches.length !== 1) return;
        var t = e.touches[0];
        var el = pillAt(t.clientX, t.clientY);
        if (!el) return;
        // The press must be visible while the finger is still down; on the
        // phones this runs on, :active is not reliably painted at all.
        el.classList.add('is-pressed');
        pending = {
          el: el, x: t.clientX, y: t.clientY, t: Date.now(),
          timer: setTimeout(clearPending, TAP_MAX_MS + 200)
        };
      }, { passive: true });

      document.addEventListener('touchmove', function(e){
        if (!pending || !e.touches || !e.touches.length) return;
        var t = e.touches[0];
        if (Math.abs(t.clientX - pending.x) > TAP_MAX_MOVE ||
            Math.abs(t.clientY - pending.y) > TAP_MAX_MOVE) clearPending();
      }, { passive: true });

      document.addEventListener('touchend', function(e){
        var p = pending;
        clearPending();
        if (!p) return;
        if (Date.now() - p.t > TAP_MAX_MS) return;
        // A synthetic click from the same tap may still arrive; let it do the
        // work and stay out of the way if it does.
        p.el.addEventListener('click', function(){ clearTimeout(p.timer); }, { once: true });
        p.timer = setTimeout(function(){ fire(p.el); }, 350);
      }, { passive: true });

      document.addEventListener('touchcancel', clearPending, { passive: true });
    })();

    // ====================================================================
    //  Firmware fetch + polling
    // ====================================================================
    fetch('/api/fw').then(function(r){ return r.json(); }).then(function(d){
      var el = $('server-version');
      if (el && d && d.version) el.textContent = 'firmware v' + d.version;
    }).catch(function(){});

    async function pollLoop() {
      var otaModal = $('otaModal');
      var isOtaOpen = otaModal && otaModal.classList.contains('open');
      // Skip polling during recording OR when the OTA wizard is open.
      // This frees up critical heap for the LittleFS flash writes.
      if (!recording && !isOtaOpen) await refreshStatus();
      setTimeout(pollLoop, 4000);
    }
    setTimeout(pollLoop, 150);

    // ====================================================================
    //  Touch swipe navigation
    // ====================================================================
    (function swipeNav() {
      var TAB_ORDER = ['tab-zones', 'tab-dlna', 'tab-settings', 'tab-advanced'];
      var SWIPE_MIN_X = 60, SWIPE_MAX_Y = 100, SWIPE_RATIO = 1.5, SWIPE_MAX_MS = 700, EDGE_GUARD = 24;
      var startX = 0, startY = 0, startT = 0, tracking = false;

      function isInteractive(el) {
        while (el && el !== document.body) {
          var tag = (el.tagName || '').toLowerCase();
          if (tag === 'input' || tag === 'textarea' || tag === 'select' || tag === 'button' || tag === 'a' || tag === 'label') return true;
          if (el.classList) {
            if (el.classList.contains('slider') || el.classList.contains('node-chip') || el.classList.contains('nav-btn') ||
                el.classList.contains('menu-bar') || el.classList.contains('sub-tab-bar') || el.classList.contains('overlay') ||
                el.classList.contains('modal') || el.classList.contains('ota-modal') || el.classList.contains('ota-modal-panel') ||
                el.classList.contains('rec-overlay') || el.classList.contains('zone-action-bar')) return true;
          }
          if (el.getAttribute && el.getAttribute('draggable') === 'true') return true;
          el = el.parentElement;
        }
        return false;
      }
      function navigateToTab(tabId) {
        var btns = document.querySelectorAll('.menu-bar .nav-btn');
        for (var i = 0; i < btns.length; i++) {
          var oc = btns[i].getAttribute('onclick') || '';
          if (oc.indexOf("'" + tabId + "'") !== -1 || oc.indexOf('"' + tabId + '"') !== -1) { btns[i].click(); return; }
        }
        if (typeof window.openTab === 'function') window.openTab(null, tabId);
      }
      document.addEventListener('touchstart', function(e){
        tracking = false;
        if (!e.touches || e.touches.length !== 1) return;
        var t = e.touches[0];
        if (t.clientX < EDGE_GUARD || t.clientX > window.innerWidth - EDGE_GUARD) return;
        if (isInteractive(e.target)) return;
        startX = t.clientX; startY = t.clientY; startT = Date.now(); tracking = true;
      }, { passive: true });
      document.addEventListener('touchend', function(e){
        if (!tracking) return;
        tracking = false;
        if (!e.changedTouches || e.changedTouches.length === 0) return;
        var t = e.changedTouches[0];
        var dx = t.clientX - startX, dy = t.clientY - startY, dt = Date.now() - startT;
        if (dt > SWIPE_MAX_MS) return;
        if (Math.abs(dx) < SWIPE_MIN_X) return;
        if (Math.abs(dy) > SWIPE_MAX_Y) return;
        if (Math.abs(dx) < Math.abs(dy) * SWIPE_RATIO) return;
        var idx = TAB_ORDER.indexOf(currentTabId); if (idx < 0) return;
        var next = dx < 0 ? idx + 1 : idx - 1;
        if (next < 0 || next >= TAB_ORDER.length) return;
        navigateToTab(TAB_ORDER[next]);
      }, { passive: true });
    })();

    })();
  </script>
</body>
</html>
)HTML";