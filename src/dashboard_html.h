// ============================================================================
//  dashboard_html.h
//  The complete web dashboard (HTML + CSS + JavaScript) stored in flash memory.
//  No internet / CDN needed. main.cpp sends this page when you open http://<ESP32-IP>/
//  The page reads live data from /api/status every 700 ms using fetch().
// ============================================================================
#pragma once
#include <Arduino.h>

static const char DASHBOARD_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Coal Mine Safety Monitoring System</title>
<style>
[hidden]{display:none!important}
:root{
  --bg:#0a101c;--card:#121d31;--line:#22314d;--text:#e6edf7;--muted:#8393ad;
  --green:#39ff88;--amber:#ffb020;--red:#ff3b4e;--cyan:#38d6ff;
  --mono:ui-monospace,SFMono-Regular,Consolas,Menlo,monospace;
}
*{box-sizing:border-box;margin:0;padding:0}
html{-webkit-text-size-adjust:100%}
body{background:radial-gradient(1100px 600px at 75% -10%,#16243d 0%,var(--bg) 62%) fixed;color:var(--text);
  font-family:"Segoe UI",Roboto,Helvetica,Arial,sans-serif;min-height:100vh;padding:0 16px 28px}
header{max-width:1280px;margin:0 auto;display:flex;flex-wrap:wrap;gap:12px;justify-content:space-between;
  align-items:center;padding:18px 0 14px;border-bottom:1px solid var(--line)}
h1{font-size:clamp(1.05rem,2.3vw,1.55rem);letter-spacing:.07em;font-weight:700}
.sub{color:var(--cyan);font-size:.78rem;letter-spacing:.22em;margin-top:5px}
.conn{display:flex;align-items:center;gap:10px;padding:8px 16px;border:1px solid var(--line);border-radius:999px;background:var(--card)}
.conn b{display:block;font-size:.8rem;letter-spacing:.1em}
.conn small{display:block;font-size:.68rem;color:var(--muted);letter-spacing:.08em;margin-top:2px}
.dot{width:11px;height:11px;border-radius:50%;background:var(--muted);flex:none}
.conn[data-s=ok] .dot{background:var(--green);box-shadow:0 0 10px var(--green);animation:blink 1.6s infinite}
.conn[data-s=ok] b{color:var(--green)}
.conn[data-s=lost] .dot{background:var(--red);box-shadow:0 0 10px var(--red)}
.conn[data-s=lost] b{color:var(--red)}
@keyframes blink{50%{opacity:.35}}
.banner{max-width:1280px;margin:14px auto 0;padding:12px 16px;border-radius:10px;background:rgba(255,59,78,.14);
  border:1px solid var(--red);color:var(--red);font-weight:800;letter-spacing:.14em;text-align:center;animation:glow 1.1s infinite;--accent:var(--red)}
main{max-width:1280px;margin:16px auto 0;display:grid;gap:16px;grid-template-columns:repeat(12,minmax(0,1fr))}
.c12{grid-column:span 12}.c8{grid-column:span 8}.c6{grid-column:span 6}.c4{grid-column:span 4}.c3{grid-column:span 3}
.rows2{grid-row:span 2}
.card{--accent:var(--green);position:relative;background:linear-gradient(180deg,#14213a,#101a2e);
  border:1px solid var(--line);border-top:3px solid var(--accent);border-radius:14px;padding:16px;
  transition:border-color .4s,box-shadow .4s}
.card[data-state=warn]{--accent:var(--amber)}
.card[data-state=danger]{--accent:var(--red);animation:glow 1.1s ease-in-out infinite}
.card[data-state=na]{--accent:#5b6b86}
@keyframes glow{0%,100%{box-shadow:0 0 0 0 transparent}50%{box-shadow:0 0 26px -6px var(--accent)}}
.card h2{font-size:.72rem;letter-spacing:.16em;color:var(--muted);font-weight:600;margin-bottom:10px}
.title{font-size:clamp(1.35rem,3.2vw,2.2rem);font-weight:800;letter-spacing:.05em;color:var(--accent)}
.lead{margin-top:6px;color:var(--muted);font-size:.85rem;letter-spacing:.08em}
.msg-head{font-weight:800;letter-spacing:.06em;color:var(--accent);font-size:1.02rem}
.msg-text{color:var(--text);opacity:.85;font-size:.86rem;margin-top:3px;letter-spacing:.04em}
.mainwarn{margin-top:14px;padding-top:12px;border-top:1px dashed var(--line)}
.chip{display:inline-block;padding:3px 11px;border-radius:999px;font-size:.7rem;letter-spacing:.1em;font-weight:700;
  border:1px solid var(--accent);color:var(--accent);background:rgba(255,255,255,.03)}
.note{color:var(--muted);font-size:.72rem;margin-top:10px;line-height:1.4}
/* alert list */
#alertList{list-style:none;display:grid;gap:8px}
#alertList li{display:flex;justify-content:space-between;gap:10px;align-items:center;padding:8px 12px;border-radius:8px;
  background:rgba(255,255,255,.04);border-left:4px solid var(--amber);font-size:.85rem}
#alertList li.danger{border-left-color:var(--red)}
#alertList li.none{border-left-color:var(--green);color:var(--muted)}
#alertList li span{color:var(--muted);font-size:.74rem;white-space:nowrap}
/* sensor cards */
.sensors{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:16px}
.mini .top{display:flex;align-items:center;gap:8px;color:var(--muted);font-size:.72rem;letter-spacing:.12em;font-weight:600}
.mini svg{width:20px;height:20px;fill:none;stroke:var(--accent);stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round;flex:none}
.mini .val{font:700 2.1rem var(--mono);color:var(--accent);margin:8px 0 8px}
.mini .val small{font-size:.9rem;color:var(--muted);margin-left:6px}
/* radar */
.radar-wrap{display:flex;justify-content:center}
#radar{display:block;width:100%;max-width:520px;aspect-ratio:1/1}
.radar-info{display:flex;flex-wrap:wrap;gap:16px;align-items:center;justify-content:center;margin-top:8px}
.dist{font:700 2.8rem var(--mono);color:var(--accent)}
.dist small{font-size:1rem;color:var(--muted);margin-left:6px}
/* gauges */
.gauge canvas{display:block;width:100%;aspect-ratio:16/10}
.gauge .state{display:flex;justify-content:space-between;align-items:center;gap:8px;margin-bottom:4px}
.gauge .msg{text-align:center;min-height:3.1em}
/* gas */
.gas-body{display:flex;gap:18px;align-items:center}
.gas-ico{flex:none;width:96px;height:96px;border-radius:50%;display:grid;place-items:center;border:3px solid var(--accent);
  color:var(--accent);box-shadow:0 0 18px -4px var(--accent)}
.gas-ico svg{width:48px;height:48px;fill:none;stroke:currentColor;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round}
.card[data-state=danger] .gas-ico{animation:pulse .9s ease-out infinite}
@keyframes pulse{0%{box-shadow:0 0 0 0 rgba(255,59,78,.75)}100%{box-shadow:0 0 0 28px rgba(255,59,78,0)}}
.gas-head{font-size:clamp(1.1rem,2.4vw,1.6rem);font-weight:800;letter-spacing:.05em;color:var(--accent)}
/* buzzer */
.buzz-top{display:flex;flex-wrap:wrap;gap:20px;align-items:center;margin-bottom:12px}
.buzz-state{font:800 1.4rem var(--mono);letter-spacing:.08em;color:var(--muted)}
.buzz-state.on{color:var(--red);animation:blink .5s infinite}
.kv{font-size:.85rem;color:var(--muted);letter-spacing:.06em}
.kv b{color:var(--text);font-family:var(--mono)}
#buzzRows{list-style:none;display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:10px}
#buzzRows li{padding:10px 12px;border:1px solid var(--line);border-radius:8px;font-size:.8rem;color:var(--muted);display:flex;flex-direction:column;gap:4px}
#buzzRows li b{font:700 1.15rem var(--mono);color:var(--text)}
#buzzRows li.on{border-color:var(--red);background:rgba(255,59,78,.12);color:var(--text)}
footer{max-width:1280px;margin:22px auto 0;padding-top:14px;border-top:1px solid var(--line);color:var(--muted);font-size:.72rem;text-align:center;letter-spacing:.06em;line-height:1.5}
@media (max-width:1000px){.c8,.c4,.c6{grid-column:span 12}.c3{grid-column:span 6}.rows2{grid-row:auto}.sensors{grid-template-columns:repeat(2,minmax(0,1fr))}}
@media (max-width:640px){.c3{grid-column:span 12}#buzzRows{grid-template-columns:repeat(2,minmax(0,1fr))}.gas-ico{width:72px;height:72px}.gas-ico svg{width:36px;height:36px}}
@media (prefers-reduced-motion:reduce){*{animation:none!important;transition:none!important}}
</style>
</head>
<body>
<header>
  <div>
    <h1>COAL MINE SAFETY MONITORING SYSTEM</h1>
    <div class="sub">ESP32-S3 REAL-TIME MONITORING</div>
  </div>
  <div class="conn" id="conn" data-s="wait">
    <span class="dot"></span>
    <div><b id="connText">CONNECTING&hellip;</b><small id="lastUpdate">LAST UPDATE: --</small></div>
  </div>
</header>

<div class="banner" id="lostBanner" hidden>ESP32 CONNECTION LOST</div>
<noscript><p class="banner">JavaScript is required for the live dashboard.</p></noscript>

<main>
  <!-- OVERALL STATUS -->
  <section class="card c8" id="statusCard" data-state="na">
    <h2>OVERALL SAFETY STATUS</h2>
    <div class="title" id="statusTitle">SYSTEM STATUS: UNKNOWN</div>
    <div class="lead" id="statusSub">WAITING FOR DATA&hellip;</div>
    <div class="mainwarn">
      <div class="msg-head" id="mainHead">&nbsp;</div>
      <div class="msg-text" id="mainText">&nbsp;</div>
    </div>
  </section>

  <!-- ACTIVE ALERT LIST -->
  <section class="card c4" id="alertsCard" data-state="na">
    <h2>ACTIVE ALERTS</h2>
    <ul id="alertList"></ul>
  </section>

  <!-- LIVE SENSOR CARDS -->
  <div class="sensors c12">
    <section class="card mini" id="mDist" data-state="na">
      <div class="top"><svg viewBox="0 0 24 24"><path d="M4 12h3M17 12h3M9 7v10M15 4v16"/></svg>ULTRASONIC DISTANCE</div>
      <div class="val"><span id="vDist">N/A</span><small>cm</small></div>
      <span class="chip" id="sDist">--</span>
    </section>
    <section class="card mini" id="mTemp" data-state="na">
      <div class="top"><svg viewBox="0 0 24 24"><path d="M10 14.5V5a2 2 0 0 1 4 0v9.5a4 4 0 1 1-4 0z"/></svg>TEMPERATURE</div>
      <div class="val"><span id="vTemp">N/A</span><small>&deg;C</small></div>
      <span class="chip" id="sTemp">--</span>
    </section>
    <section class="card mini" id="mHum" data-state="na">
      <div class="top"><svg viewBox="0 0 24 24"><path d="M12 3s6 6.5 6 11a6 6 0 0 1-12 0c0-4.5 6-11 6-11z"/></svg>HUMIDITY</div>
      <div class="val"><span id="vHum">N/A</span><small>%</small></div>
      <span class="chip" id="sHum">--</span>
    </section>
    <section class="card mini" id="mGas" data-state="na">
      <div class="top"><svg viewBox="0 0 24 24"><path d="M12 3c1 4 5 6 5 11a5 5 0 0 1-10 0c0-2 1-3.5 2-4.5 0 2 1 3 2 3 0-4-1-6 1-9.5z"/></svg>GAS (MQ-5)</div>
      <div class="val"><span id="vGas">N/A</span></div>
      <span class="chip" id="sGas">--</span>
    </section>
  </div>

  <!-- RADAR -->
  <section class="card c6 rows2" id="radarCard" data-state="na">
    <h2>ULTRASONIC RADAR</h2>
    <div class="radar-wrap"><canvas id="radar"></canvas></div>
    <div class="radar-info">
      <div class="dist"><span id="distBig">N/A</span><small>cm</small></div>
      <div>
        <div class="msg-head" id="objHead">--</div>
        <div class="msg-text" id="objText">--</div>
      </div>
    </div>
    <p class="note">Visual representation of the single HC-SR04 distance reading. The sweep is an animation only &mdash; the sensor does not provide 360&deg; detection.</p>
  </section>

  <!-- TEMPERATURE GAUGE -->
  <section class="card c3 gauge" id="tempCard" data-state="na">
    <h2>TEMPERATURE GAUGE</h2>
    <canvas id="tempGauge"></canvas>
    <div class="msg"><div class="msg-head" id="tempHead">N/A</div><div class="msg-text" id="tempText">&nbsp;</div></div>
  </section>

  <!-- HUMIDITY GAUGE -->
  <section class="card c3 gauge" id="humCard" data-state="na">
    <h2>HUMIDITY GAUGE</h2>
    <canvas id="humGauge"></canvas>
    <div class="msg"><div class="msg-head" id="humHead">N/A</div><div class="msg-text" id="humText">&nbsp;</div></div>
  </section>

  <!-- GAS PANEL -->
  <section class="card c6" id="gasCard" data-state="na">
    <h2>MQ-5 GAS DETECTION</h2>
    <div class="gas-body">
      <div class="gas-ico"><svg viewBox="0 0 24 24"><path d="M12 3c1 4 5 6 5 11a5 5 0 0 1-10 0c0-2 1-3.5 2-4.5 0 2 1 3 2 3 0-4-1-6 1-9.5z"/></svg></div>
      <div>
        <div class="gas-head" id="gasHead">N/A</div>
        <div class="msg-text" id="gasSub">&nbsp;</div>
        <div class="msg-text" id="gasSub2" style="font-weight:700">&nbsp;</div>
      </div>
    </div>
    <p class="note">Detection uses the module&rsquo;s digital output (threshold set by its potentiometer). This is not a ppm measurement. <span id="gasRaw"></span></p>
  </section>

  <!-- BUZZER -->
  <section class="card c12" id="buzzCard" data-state="na">
    <h2>BUZZER STATUS</h2>
    <div class="buzz-top">
      <div class="buzz-state" id="buzzState">BUZZER OFF</div>
      <div class="kv">ALERT SOURCE: <b id="buzzSource">NONE</b></div>
      <div class="kv">BEEPS: <b id="buzzBeeps">0</b></div>
    </div>
    <ul id="buzzRows">
      <li data-k="OBJECT">Object detection<b>2 beeps</b></li>
      <li data-k="TEMP">Temperature warning<b>3 beeps</b></li>
      <li data-k="HUMIDITY">Humidity warning<b>3 beeps</b></li>
      <li data-k="GAS">Gas detection<b>4 beeps</b></li>
    </ul>
    <p class="note">The buzzer is controlled only by the ESP32 firmware. This page cannot switch it on or off.</p>
  </section>
</main>

<footer>
  EDUCATIONAL PROTOTYPE &mdash; NOT A CERTIFIED MINE SAFETY SYSTEM.<br>
  NEVER USE IT IN AN ACTUAL UNDERGROUND MINE OR IN AN EXPLOSIVE ATMOSPHERE.
  <span id="netInfo"></span>
</footer>

<script>
(function () {
'use strict';

var POLL_MS = 700;
var MONO = 'ui-monospace,Consolas,Menlo,monospace';
var C = {green:'#39ff88', amber:'#ffb020', red:'#ff3b4e', cyan:'#38d6ff', dim:'#1b2a44', text:'#e6edf7', muted:'#8393ad'};
var ORDER = ['GAS', 'TEMP', 'HUMIDITY', 'OBJECT'];                 // priority order
var LABEL = {GAS:'GAS', TEMP:'TEMPERATURE', HUMIDITY:'HUMIDITY', OBJECT:'OBJECT'};
var BEEPS = {GAS:4, TEMP:3, HUMIDITY:3, OBJECT:2};
var limits = {objectCm:10, tempC:50, humidityPct:50};              // replaced by values from the ESP32

var $ = function (id) { return document.getElementById(id); };
var num = function (v) { return (typeof v === 'number' && isFinite(v)) ? v : null; };

var d = null;                 // latest valid data (null = no data / N/A everywhere)
var lastOk = 0, fails = 0, lost = false, everOk = false;
var lastSeq = null, buzzHoldUntil = 0;
var anim = {dist:null, temp:null, hum:null, sweep:0};

// ---------- canvas helper (sharp on phones, resizes automatically) ----------
function makeView(id) {
  var c = $(id), v = {c:c, ctx:c.getContext('2d'), w:0, h:0};
  function apply() {
    var r = c.getBoundingClientRect(), dpr = Math.min(window.devicePixelRatio || 1, 2);
    v.w = r.width; v.h = r.height;
    c.width = Math.max(1, Math.round(r.width * dpr));
    c.height = Math.max(1, Math.round(r.height * dpr));
    v.ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  }
  if (window.ResizeObserver) new ResizeObserver(apply).observe(c);
  window.addEventListener('resize', apply);
  apply();
  return v;
}
var vRadar = makeView('radar'), vTemp = makeView('tempGauge'), vHum = makeView('humGauge');

// ---------- data handling ----------
function normalise(j) {
  if (!j || typeof j !== 'object' || typeof j.status !== 'string') throw new Error('bad JSON');
  if (j.limits && typeof j.limits === 'object') {
    limits.objectCm = num(j.limits.objectCm) || limits.objectCm;
    limits.tempC = num(j.limits.tempC) || limits.tempC;
    limits.humidityPct = num(j.limits.humidityPct) || limits.humidityPct;
  }
  return {
    distance: num(j.distance), temperature: num(j.temperature), humidity: num(j.humidity),
    gas: j.gasDetected === true, gasWarmup: j.gasWarmup === true, gasRaw: num(j.gasRaw),
    object: j.objectDetected === true, tempAlert: j.tempAlert === true, humAlert: j.humidityAlert === true,
    buzzerActive: j.buzzerActive === true,
    buzzerSource: (typeof j.buzzerSource === 'string') ? j.buzzerSource : 'NONE',
    buzzerBeeps: num(j.buzzerBeeps) || 0, buzzerSeq: num(j.buzzerSeq),
    mainAlert: (typeof j.mainAlert === 'string') ? j.mainAlert : 'NONE',
    wifi: (typeof j.wifiMode === 'string') ? j.wifiMode : '', ip: (typeof j.ip === 'string') ? j.ip : ''
  };
}

function activeKeys(x) {
  var a = [];
  if (x.gas) a.push('GAS');
  if (x.tempAlert) a.push('TEMP');
  if (x.humAlert) a.push('HUMIDITY');
  if (x.object) a.push('OBJECT');
  return a;
}

function alertInfo(k) {
  switch (k) {
    case 'GAS':      return ['GAS DETECTED!', 'MQ-5 GAS SENSOR ALERT \u2022 EVACUATE AREA'];
    case 'TEMP':     return ['HIGH TEMPERATURE WARNING!', 'TEMPERATURE EXCEEDS ' + limits.tempC + '\u00B0C'];
    case 'HUMIDITY': return ['HUMIDITY WARNING!', 'HUMIDITY EXCEEDS ' + limits.humidityPct + '%'];
    case 'OBJECT':   return ['OBJECT DETECTED', 'DANGER: OBJECT WITHIN ' + limits.objectCm + ' CM'];
  }
  return ['', ''];
}

function setText(id, t) { var e = $(id); if (e.textContent !== t) e.textContent = t; }
function setState(id, s) { $(id).dataset.state = s; }

// ---------- render the whole page from "d" ----------
function render() {
  var x = d, live = !!x;
  var act = live ? activeKeys(x) : [];

  // header
  $('conn').dataset.s = live ? 'ok' : (lost ? 'lost' : 'wait');
  setText('connText', live ? 'ESP32 CONNECTED' : (lost ? 'ESP32 CONNECTION LOST' : 'CONNECTING\u2026'));
  $('lostBanner').hidden = !lost;
  setText('netInfo', (live && x.ip) ? '  \u2022  ' + x.wifi + ' ' + x.ip : '');

  // overall status
  var dangerous = act.indexOf('GAS') >= 0 || act.indexOf('TEMP') >= 0 || act.indexOf('OBJECT') >= 0;
  setState('statusCard', !live ? 'na' : (act.length ? (dangerous ? 'danger' : 'warn') : 'ok'));
  setText('statusTitle', !live ? 'SYSTEM STATUS: UNKNOWN' : (act.length ? 'SYSTEM STATUS: WARNING' : 'SYSTEM STATUS: SAFE'));
  setText('statusSub', !live ? (lost ? 'ESP32 CONNECTION LOST' : 'WAITING FOR DATA\u2026')
    : (act.length ? 'TRIGGERED BY: ' + act.map(function (k) { return LABEL[k]; }).join(' + ') : 'ALL SENSORS NORMAL'));
  var mk = live ? (ORDER.indexOf(x.mainAlert) >= 0 ? x.mainAlert : (act[0] || '')) : '';
  var mi = mk ? alertInfo(mk) : ['', ''];
  setText('mainHead', mi[0] || '\u00A0');
  setText('mainText', mi[1] || '\u00A0');

  // active alert list
  var ul = $('alertList');
  ul.textContent = '';
  function li(cls, a, b) {
    var e = document.createElement('li'); e.className = cls;
    var s1 = document.createElement('div'); s1.textContent = a;
    var s2 = document.createElement('span'); s2.textContent = b;
    e.appendChild(s1); e.appendChild(s2); ul.appendChild(e);
  }
  if (!live) li('none', 'NO DATA', 'N/A');
  else if (!act.length) li('none', 'NO ACTIVE ALERTS', 'ALL CLEAR');
  else act.forEach(function (k, i) {
    li(k === 'HUMIDITY' ? '' : 'danger', alertInfo(k)[0], (i === 0 ? 'MAIN \u2022 ' : '') + BEEPS[k] + ' BEEPS');
  });
  setState('alertsCard', !live ? 'na' : (act.length ? (dangerous ? 'danger' : 'warn') : 'ok'));

  // distance / radar
  var dist = live ? x.distance : null;
  setText('distBig', dist === null ? 'N/A' : dist.toFixed(1));
  setText('vDist', dist === null ? 'N/A' : dist.toFixed(1));
  if (!live) { setState('radarCard', 'na'); setText('objHead', 'N/A'); setText('objText', 'NO DATA'); }
  else if (x.object) { setState('radarCard', 'danger'); setText('objHead', 'OBJECT DETECTED'); setText('objText', 'DANGER: OBJECT WITHIN ' + limits.objectCm + ' CM'); }
  else if (dist === null) { setState('radarCard', 'na'); setText('objHead', 'NO ECHO / OUT OF RANGE'); setText('objText', 'DISTANCE READING IS N/A'); }
  else { setState('radarCard', 'ok'); setText('objHead', 'NO NEARBY OBJECT'); setText('objText', 'AREA CLEAR (MORE THAN ' + limits.objectCm + ' CM)'); }
  setState('mDist', !live || dist === null ? 'na' : (x.object ? 'danger' : 'ok'));
  setText('sDist', !live ? 'N/A' : (x.object ? 'OBJECT NEAR' : (dist === null ? 'NO ECHO' : 'CLEAR')));

  // temperature
  var t = live ? x.temperature : null;
  var tState = t === null ? 'na' : (x.tempAlert ? 'danger' : (t >= limits.tempC - 10 ? 'warn' : 'ok'));
  setState('tempCard', tState); setState('mTemp', tState);
  setText('vTemp', t === null ? 'N/A' : t.toFixed(0));
  setText('sTemp', t === null ? 'N/A' : (x.tempAlert ? 'HIGH' : (tState === 'warn' ? 'ELEVATED' : 'NORMAL')));
  if (t === null) { setText('tempHead', 'N/A'); setText('tempText', 'SENSOR DATA INVALID'); }
  else if (x.tempAlert) { setText('tempHead', 'HIGH TEMPERATURE WARNING!'); setText('tempText', 'TEMPERATURE EXCEEDS ' + limits.tempC + '\u00B0C'); }
  else { setText('tempHead', tState === 'warn' ? 'TEMPERATURE ELEVATED' : 'TEMPERATURE NORMAL'); setText('tempText', 'LIMIT: ' + limits.tempC + '\u00B0C'); }

  // humidity
  var h = live ? x.humidity : null;
  var hState = h === null ? 'na' : (x.humAlert ? 'warn' : 'ok');
  setState('humCard', hState); setState('mHum', hState);
  setText('vHum', h === null ? 'N/A' : h.toFixed(0));
  setText('sHum', h === null ? 'N/A' : (x.humAlert ? 'HIGH' : 'NORMAL'));
  if (h === null) { setText('humHead', 'N/A'); setText('humText', 'SENSOR DATA INVALID'); }
  else if (x.humAlert) { setText('humHead', 'HUMIDITY WARNING!'); setText('humText', 'HUMIDITY EXCEEDS ' + limits.humidityPct + '%'); }
  else { setText('humHead', 'HUMIDITY NORMAL'); setText('humText', 'LIMIT: ' + limits.humidityPct + '%'); }

  // gas
  if (!live) {
    setState('gasCard', 'na'); setState('mGas', 'na');
    setText('gasHead', 'N/A'); setText('gasSub', 'NO DATA'); setText('gasSub2', '\u00A0');
    setText('vGas', 'N/A'); setText('sGas', 'N/A'); setText('gasRaw', '');
  } else if (x.gasWarmup) {
    setState('gasCard', 'warn'); setState('mGas', 'warn');
    setText('gasHead', 'GAS SENSOR WARMING UP'); setText('gasSub', 'ALERTS ARE DISABLED DURING WARM-UP'); setText('gasSub2', '\u00A0');
    setText('vGas', 'WARM-UP'); setText('sGas', 'WARMING UP');
  } else if (x.gas) {
    setState('gasCard', 'danger'); setState('mGas', 'danger');
    setText('gasHead', 'GAS DETECTED!'); setText('gasSub', 'MQ-5 GAS SENSOR ALERT'); setText('gasSub2', 'EVACUATE AREA');
    setText('vGas', 'GAS'); setText('sGas', 'DETECTED');
  } else {
    setState('gasCard', 'ok'); setState('mGas', 'ok');
    setText('gasHead', 'GAS STATUS: NORMAL'); setText('gasSub', 'NO GAS ALERT'); setText('gasSub2', '\u00A0');
    setText('vGas', 'NORMAL'); setText('sGas', 'NO ALERT');
  }
  if (live && x.gasRaw !== null) setText('gasRaw', 'AO raw value: ' + x.gasRaw + ' (uncalibrated, 0\u20134095).');

  renderBuzzer();
}

// ---------- buzzer panel (keeps "ON" visible a little while so short beeps are not missed) ----------
function renderBuzzer() {
  var now = Date.now(), x = d;
  var on = !!x && now < buzzHoldUntil;
  var src = (x && on) ? x.buzzerSource : 'NONE';
  var el = $('buzzState');
  el.textContent = on ? 'BUZZER ON' : 'BUZZER OFF';
  el.className = 'buzz-state' + (on ? ' on' : '');
  setText('buzzSource', !x ? 'N/A' : (on ? (LABEL[src] || src) : 'NONE'));
  setText('buzzBeeps', !x ? 'N/A' : (on ? String(BEEPS[src] || 0) : '0'));
  setState('buzzCard', !x ? 'na' : (on ? 'danger' : 'ok'));
  var rows = $('buzzRows').children;
  for (var i = 0; i < rows.length; i++) rows[i].className = (on && rows[i].getAttribute('data-k') === src) ? 'on' : '';
}

function updateLastUpdate() {
  var e;
  if (!everOk) e = 'LAST UPDATE: --';
  else {
    var s = Math.round((Date.now() - lastOk) / 1000);
    e = (s <= 2) ? 'LAST UPDATE: LIVE' : 'LAST UPDATE: ' + s + ' S AGO';
  }
  setText('lastUpdate', e);
  renderBuzzer();
}

// ---------- polling with fetch() ----------
function poll() {
  var ctrl = ('AbortController' in window) ? new AbortController() : null;
  var timer = setTimeout(function () { if (ctrl) ctrl.abort(); }, 1500);
  fetch('/api/status', {cache:'no-store', signal: ctrl ? ctrl.signal : undefined})
    .then(function (r) { if (!r.ok) throw new Error('HTTP ' + r.status); return r.json(); })
    .then(function (j) {
      var nd = normalise(j);
      if (nd.buzzerActive || (lastSeq !== null && nd.buzzerSeq !== null && nd.buzzerSeq !== lastSeq)) buzzHoldUntil = Date.now() + 1300;
      lastSeq = nd.buzzerSeq;
      d = nd; lastOk = Date.now(); everOk = true; fails = 0; lost = false;
      render();
    })
    .catch(function (err) {
      fails++;
      if (fails >= 2) {
        lost = true; d = null; anim.dist = anim.temp = anim.hum = null; lastSeq = null; buzzHoldUntil = 0;
        render();
      }
      if (window.console) console.warn('poll failed:', err);
    })
    .then(function () { clearTimeout(timer); setTimeout(poll, POLL_MS); });
}

// ---------- drawing: radar ----------
function drawRadar(v, ts) {
  var ctx = v.ctx, w = v.w, h = v.h;
  if (w < 40) return;
  ctx.clearRect(0, 0, w, h);
  var cx = w / 2, cy = h / 2, R = Math.min(w, h) / 2 - 30;
  var danger = !!d && d.object;
  var rgb = danger ? '255,59,78' : '57,255,136';
  var col = danger ? C.red : C.green;
  var SCALE = 50;

  var g = ctx.createRadialGradient(cx, cy, 0, cx, cy, R);
  g.addColorStop(0, 'rgba(' + rgb + ',0.14)');
  g.addColorStop(1, 'rgba(6,12,24,0.92)');
  ctx.fillStyle = g; ctx.beginPath(); ctx.arc(cx, cy, R, 0, Math.PI * 2); ctx.fill();

  // danger zone (inside the 10 cm ring)
  var rz = limits.objectCm / SCALE * R;
  ctx.fillStyle = danger ? 'rgba(255,59,78,0.20)' : 'rgba(255,176,32,0.07)';
  ctx.beginPath(); ctx.arc(cx, cy, rz, 0, Math.PI * 2); ctx.fill();

  // cross lines
  ctx.strokeStyle = 'rgba(' + rgb + ',0.22)'; ctx.lineWidth = 1;
  ctx.beginPath(); ctx.moveTo(cx - R, cy); ctx.lineTo(cx + R, cy); ctx.moveTo(cx, cy - R); ctx.lineTo(cx, cy + R); ctx.stroke();

  // forward beam of the single sensor (about 15 degrees wide), pointing up
  ctx.fillStyle = 'rgba(' + rgb + ',0.07)';
  ctx.beginPath(); ctx.moveTo(cx, cy); ctx.arc(cx, cy, R, -Math.PI / 2 - 0.13, -Math.PI / 2 + 0.13); ctx.closePath(); ctx.fill();

  // distance rings + labels
  var rings = [5, 10, 20, 30, 50];
  ctx.font = '11px ' + MONO; ctx.textAlign = 'left'; ctx.textBaseline = 'middle';
  for (var i = 0; i < rings.length; i++) {
    var rr = rings[i] / SCALE * R, isLimit = rings[i] === limits.objectCm;
    ctx.beginPath(); ctx.arc(cx, cy, rr, 0, Math.PI * 2);
    ctx.setLineDash(isLimit ? [6, 4] : []);
    ctx.strokeStyle = isLimit ? 'rgba(255,176,32,0.9)' : 'rgba(' + rgb + ',0.38)';
    ctx.lineWidth = isLimit ? 1.5 : 1; ctx.stroke(); ctx.setLineDash([]);
    ctx.fillStyle = isLimit ? C.amber : C.muted;
    ctx.fillText(rings[i] + ' cm', cx + rr * 0.7071 + 4, cy - rr * 0.7071 - 2);
  }

  // sweeping line with fading trail (animation only)
  var a = anim.sweep, slices = 36, step = 0.028;
  for (var s = 0; s < slices; s++) {
    ctx.fillStyle = 'rgba(' + rgb + ',' + (0.26 * (1 - s / slices)).toFixed(3) + ')';
    ctx.beginPath(); ctx.moveTo(cx, cy); ctx.arc(cx, cy, R, a - (s + 1) * step, a - s * step); ctx.closePath(); ctx.fill();
  }
  ctx.strokeStyle = col; ctx.lineWidth = 2; ctx.shadowColor = col; ctx.shadowBlur = 10;
  ctx.beginPath(); ctx.moveTo(cx, cy); ctx.lineTo(cx + Math.cos(a) * R, cy + Math.sin(a) * R); ctx.stroke(); ctx.shadowBlur = 0;

  // sensor at the centre
  ctx.fillStyle = col; ctx.beginPath(); ctx.arc(cx, cy, 4, 0, Math.PI * 2); ctx.fill();

  // object marker (always on the forward axis)
  if (d && anim.dist !== null) {
    var shown = Math.min(anim.dist, SCALE), mr = shown / SCALE * R, mx = cx, my = cy - mr;
    var outside = d.distance !== null && d.distance > SCALE;
    if (danger) {
      var p = (ts % 900) / 900;
      ctx.strokeStyle = 'rgba(255,59,78,' + (0.8 * (1 - p)).toFixed(2) + ')'; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.arc(mx, my, 8 + p * 22, 0, Math.PI * 2); ctx.stroke();
    }
    ctx.shadowColor = col; ctx.shadowBlur = 14;
    if (outside) { ctx.strokeStyle = col; ctx.lineWidth = 2; ctx.beginPath(); ctx.arc(mx, my, 7, 0, Math.PI * 2); ctx.stroke(); }
    else { ctx.fillStyle = col; ctx.beginPath(); ctx.arc(mx, my, 8, 0, Math.PI * 2); ctx.fill(); }
    ctx.shadowBlur = 0;
    if (outside) { ctx.fillStyle = C.muted; ctx.textAlign = 'center'; ctx.fillText('> ' + SCALE + ' cm', mx, my - 16); }
  }
}

// ---------- drawing: semicircular gauge ----------
function drawGauge(v, o) {
  var ctx = v.ctx, w = v.w, h = v.h;
  if (w < 40) return;
  ctx.clearRect(0, 0, w, h);
  var cx = w / 2, cy = h * 0.82, R = Math.min(w / 2 - 40, cy - 34), lw = Math.max(10, R * 0.17);
  var A0 = Math.PI, SPAN = Math.PI;
  function ang(val) { return A0 + SPAN * Math.min(1, Math.max(0, (val - o.min) / (o.max - o.min))); }

  ctx.lineCap = 'butt'; ctx.lineWidth = lw;
  ctx.strokeStyle = C.dim; ctx.beginPath(); ctx.arc(cx, cy, R, A0, A0 + SPAN); ctx.stroke();
  for (var z = 0; z < o.zones.length; z++) {                         // faint coloured zones
    ctx.globalAlpha = 0.28; ctx.strokeStyle = o.zones[z][2];
    ctx.beginPath(); ctx.arc(cx, cy, R, ang(o.zones[z][0]), ang(o.zones[z][1])); ctx.stroke();
  }
  ctx.globalAlpha = 1;

  ctx.font = '11px ' + MONO; ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
  ctx.strokeStyle = C.muted; ctx.fillStyle = C.muted; ctx.lineWidth = 1;
  for (var val = o.min; val <= o.max + 0.001; val += o.step) {      // ticks + labels
    var a = ang(val), c = Math.cos(a), s = Math.sin(a), r1 = R + lw / 2 + 3, r2 = R + lw / 2 + 8;
    ctx.beginPath(); ctx.moveTo(cx + c * r1, cy + s * r1); ctx.lineTo(cx + c * r2, cy + s * r2); ctx.stroke();
    ctx.fillText(String(val), cx + c * (R + lw / 2 + 21), cy + s * (R + lw / 2 + 21));
  }

  if (o.value !== null) {
    var av = ang(o.value);
    ctx.lineWidth = lw; ctx.strokeStyle = o.color; ctx.shadowColor = o.color; ctx.shadowBlur = 14;
    ctx.beginPath(); ctx.arc(cx, cy, R, A0, av); ctx.stroke(); ctx.shadowBlur = 0;
    var n1 = R - lw * 0.9, n2 = R + lw / 2 + 2;                      // needle
    ctx.lineWidth = 3; ctx.strokeStyle = '#ffffff';
    ctx.beginPath(); ctx.moveTo(cx + Math.cos(av) * n1, cy + Math.sin(av) * n1); ctx.lineTo(cx + Math.cos(av) * n2, cy + Math.sin(av) * n2); ctx.stroke();
  }

  ctx.textBaseline = 'alphabetic';
  ctx.fillStyle = o.value === null ? C.muted : o.color;
  ctx.font = '700 ' + Math.round(R * 0.4) + 'px ' + MONO;
  ctx.fillText(o.text, cx, cy - R * 0.14);
  ctx.fillStyle = C.muted; ctx.font = '600 ' + Math.round(R * 0.12) + 'px ' + MONO;
  ctx.fillText(o.label, cx, cy + R * 0.14);
}

// ---------- animation loop ----------
var lastTs = 0;
function frame(ts) {
  var dt = Math.min(0.1, (ts - lastTs) / 1000 || 0.016); lastTs = ts;
  var k = 1 - Math.exp(-dt * 7);
  anim.sweep = (anim.sweep + dt * 1.6) % (Math.PI * 2);

  var tv = d ? d.temperature : null, hv = d ? d.humidity : null, dv = (d && d.distance !== null) ? Math.min(d.distance, 60) : null;
  anim.temp = (tv === null) ? null : (anim.temp === null ? tv : anim.temp + (tv - anim.temp) * k);
  anim.hum  = (hv === null) ? null : (anim.hum === null ? hv : anim.hum + (hv - anim.hum) * k);
  anim.dist = (dv === null) ? null : (anim.dist === null ? dv : anim.dist + (dv - anim.dist) * k);

  drawRadar(vRadar, ts);

  var tc = C.green;
  if (tv !== null) tc = tv > limits.tempC ? C.red : (tv >= limits.tempC - 10 ? C.amber : C.green);
  drawGauge(vTemp, {min:0, max:80, step:10, value:anim.temp, color:tc, label:'TEMPERATURE',
    text: tv === null ? 'N/A' : Math.round(tv) + '\u00B0C',
    zones:[[0, limits.tempC - 10, C.green], [limits.tempC - 10, limits.tempC, C.amber], [limits.tempC, 80, C.red]]});

  var hc = C.green;
  if (hv !== null) hc = hv > 70 ? C.red : (hv > limits.humidityPct ? C.amber : C.green);
  drawGauge(vHum, {min:0, max:100, step:20, value:anim.hum, color:hc, label:'HUMIDITY',
    text: hv === null ? 'N/A' : Math.round(hv) + '%',
    zones:[[0, limits.humidityPct, C.green], [limits.humidityPct, 70, C.amber], [70, 100, C.red]]});

  requestAnimationFrame(frame);
}

render();
setInterval(updateLastUpdate, 250);
requestAnimationFrame(frame);
poll();
})();
</script>
</body>
</html>
)rawliteral";