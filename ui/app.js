// FCP NASTRO - pannello a bobine. Parla con il plugin attraverso window.nastro (WebEditor del plugin):
//   pannello -> plugin: send({type:'set', id, value}) / {type:'begin'|'end', id} (gesti per l'automazione della DAW)
//                       {type:'ui', data} (memorie A-D, preset, VU, SCOPE) / {type:'order', in, out} (ordine dei canali)
//   plugin -> pannello: onEvent({type:'params', values}) / {type:'meters', m} / {type:'ui', data} / {type:'layout', key, channels}
//                       / {type:'audio', sr, il, ir, ol, or} (campioni per NASTRO SCOPE)
// Aperto da solo in un browser (senza window.nastro) mostra una prova con misure finte.
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
'use strict';

// ---------------------------------------------------------------- parametri (stessi id e intervalli di Nastro.cpp)
const P = {
  active: { min: 0, max: 1, def: 1, steps: 2 },
  machine: { min: 0, max: 6, def: 0, steps: 7 },
  speed: { min: 0, max: 2, def: 1, steps: 3 },
  tapeType: { min: 0, max: 2, def: 1, steps: 3 },
  drive: { min: -12, max: 18, def: 0, unit: 'dB' },
  bias: { min: -100, max: 100, def: 0, unit: '%', centre: 0 },
  mix: { min: 0, max: 100, def: 100, unit: '%' },
  noise: { min: 0, max: 200, def: 0, unit: '%' },
  wow: { min: 0, max: 200, def: 100, unit: '%' },
  econo: { min: 0, max: 1, def: 0, steps: 2 },
  autoGain: { min: 0, max: 1, def: 1, steps: 2 },
  input: { min: -24, max: 24, def: 0, unit: 'dB', centre: 0 },
  output: { min: -24, max: 24, def: 0, unit: 'dB', centre: 0 },
  eqOn: { min: 0, max: 1, def: 0, steps: 2 },
  eqModel: { min: 0, max: 2, def: 0, steps: 3 },
  eqPos: { min: 0, max: 1, def: 0, steps: 2 },
  eqHpf: { min: 10, max: 400, def: 10, unit: 'Hz', log: true },
  eqLowGain: { min: -15, max: 15, def: 0, unit: 'dB', centre: 0 },
  eqLowFreq: { min: 30, max: 450, def: 100, unit: 'Hz', log: true },
  eqMidGain: { min: -15, max: 15, def: 0, unit: 'dB', centre: 0 },
  eqMidFreq: { min: 200, max: 8000, def: 1500, unit: 'Hz', log: true },
  eqMidQ: { min: 0.3, max: 4, def: 0.8, log: true },
  eqHighGain: { min: -15, max: 15, def: 0, unit: 'dB', centre: 0 },
  eqHighFreq: { min: 1500, max: 16000, def: 8000, unit: 'Hz', log: true },
  compOn: { min: 0, max: 1, def: 0, steps: 2 },
  compPos: { min: 0, max: 1, def: 0, steps: 2 },
  compMode: { min: 0, max: 1, def: 0, steps: 2 },
  compThresh: { min: -40, max: 0, def: -18, unit: 'dB' },
  compRatio: { min: 1, max: 20, def: 3, unit: ':1', log: true },
  compAttack: { min: 0.1, max: 100, def: 10, unit: 'ms', log: true },
  compRelease: { min: 20, max: 2000, def: 200, unit: 'ms', log: true },
  compMakeup: { min: 0, max: 24, def: 0, unit: 'dB' },
  compMix: { min: 0, max: 100, def: 100, unit: '%' },
};
const V = {};
for (const k in P) V[k] = P[k].def;

// macchine (stesso ordine di Machines.cpp): nome, velocita' di riferimento, carattere
const MACHINES = [
  { name: 'Swiss 1/2" 2-track', ips: 15, d: ['Tight and clean, gentle bump near 58 Hz, open top: the classic mix-bus machine', 'Compatto e pulito, bump leggero intorno ai 58 Hz, acuti aperti: la classica macchina del mix bus'] },
  { name: 'American 2" 24-track', ips: 15, d: ['Very clean until pushed, bump near 64 Hz, open top: glue on drums and bass', 'Pulitissimo finché non lo spingi, bump intorno ai 64 Hz, acuti aperti: colla su batteria e basso'] },
  { name: 'Vintage 1" 8-track', ips: 15, d: ['Warm, top rounded above 13 kHz, flat lows, more hiss: sixties colour', 'Caldo, acuti arrotondati sopra i 13 kHz, bassi piatti, più fruscio: colore anni sessanta'] },
  { name: 'Mastering 1/2" 2-track', ips: 30, d: ['30 ips: deep bump near 37 Hz, extended top, the lowest hiss: for mastering', '30 ips: bump profondo intorno ai 37 Hz, acuti estesi, il fruscio più basso: per il mastering'] },
  { name: 'Studio 2" 16-track', ips: 15, d: ['Big round low end near 32 Hz, saturates first when pushed: the tracking machine', 'Bassi grandi e rotondi intorno ai 32 Hz, satura per primo se spinto: la macchina da ripresa'] },
  { name: 'Semi-pro 1/4" 4-track', ips: 7.5, d: ['7.5 ips home studio: strong low bump, more wow and hiss', '7,5 ips da home studio: bump forte sui bassi, più wow e fruscio'] },
  { name: 'Cassette 4-track', ips: 1.875, d: ['Cassette: highs rolled off above 9 kHz, wobble, early saturation', 'Cassetta: acuti tagliati sopra 9 kHz, oscillazione, saturazione precoce'] },
];
const SPEED_K = [0.5, 1, 2];
const TAPES = ['VINTAGE', 'CLASSIC', 'HIGH OUTPUT'];
const EQS = ["A '76", "B '79", "C '82"];
const ipsText = v => ({ 0.9375: '15/16', 1.875: '1⅞', 3.75: '3¾', 7.5: '7½' }[v] || String(v));
const curIps = () => MACHINES[V.machine].ips * SPEED_K[V.speed];

// manopola (0..1) <-> valore
function toNorm(id, v) {
  const p = P[id];
  let n;
  if (p.log) n = Math.log(v / p.min) / Math.log(p.max / p.min);
  else if (p.centre !== undefined) n = v <= p.centre ? 0.5 * (v - p.min) / (p.centre - p.min) : 0.5 + 0.5 * (v - p.centre) / (p.max - p.centre);
  else n = (v - p.min) / (p.max - p.min);
  return Math.min(1, Math.max(0, n));
}
function fromNorm(id, n) {
  const p = P[id];
  n = Math.min(1, Math.max(0, n));
  if (p.log) return p.min * Math.pow(p.max / p.min, n);
  if (p.centre !== undefined) return n <= 0.5 ? p.min + (p.centre - p.min) * n / 0.5 : p.centre + (p.max - p.centre) * (n - 0.5) / 0.5;
  return p.min + (p.max - p.min) * n;
}
function fmt(id, v) {
  const p = P[id];
  if (id === 'eqHpf' && v < 10.5) return 'OFF';
  if (id === 'bias') return Math.abs(v) < 0.5 ? 'CAL' : (v > 0 ? 'OVER ' : 'UNDER ') + Math.round(Math.abs(v)) + ' %';
  if (p.unit === 'Hz') return v >= 1000 ? (v / 1000).toFixed(v >= 10000 ? 1 : 2) + ' kHz' : Math.round(v) + ' Hz';
  if (p.unit === 'dB') return (v > 0.04 ? '+' : '') + v.toFixed(1) + ' dB';
  if (p.unit === '%') return Math.round(v) + ' %';
  if (p.unit === 'ms') return (v < 10 ? v.toFixed(1) : Math.round(v)) + ' ms';
  if (p.unit === ':1') return v.toFixed(1) + ' : 1';
  return v.toFixed(2);
}

// ---------------------------------------------------------------- lingua: inglese di default, italiano a scelta (tasto EN/IT nel piede).
// I comandi restano in inglese; cambiano aiuto, menu, descrizioni dei preset e suggerimenti. Scelta nel file condiviso "lang".
let IT = false;
const HELP = {
  machine: ['Tape machine model: each one is matched to measurements of real machines (frequency response, head bump, saturation, wow).', 'Modello di registratore: ognuno è tarato su misure di macchine vere (risposta in frequenza, head bump, saturazione, wow).'],
  speed: ['Tape speed. Half: low bump an octave lower, earlier saturation, darker top. Double: tighter low end, extended top, cleaner.', 'Velocità del nastro. Half: bump dei bassi un’ottava più in basso, satura prima, acuti più scuri. Double: bassi più asciutti, acuti estesi, più pulito.'],
  tapeType: ['Tape formula. Vintage saturates earlier and softer, High Output takes more level before compressing.', 'Tipo di nastro. Vintage satura prima e più morbido, High Output regge più livello prima di comprimere.'],
  input: ['Level into the machine (before EQ and compressor in Pre Tape).', 'Livello in ingresso alla macchina (prima di EQ e compressore in Pre Tape).'],
  drive: ['Level on tape: 0 dB = 0 VU at -18 dBFS. Higher = more saturation and tape compression. With Auto Gain the output level stays the same.', 'Livello sul nastro: 0 dB = 0 VU a -18 dBFS. Più alto = più saturazione e compressione del nastro. Con Auto Gain il volume d\'uscita resta uguale.'],
  bias: ['Recording bias. Under: brighter, more distortion. Over: cleaner and darker. CAL is the calibrated value.', 'Bias di registrazione. Under: più brillante, più distorsione. Over: più pulito e più scuro. CAL è il valore tarato.'],
  wow: ['Transport instability (wow and flutter). 100 % = the machine as measured, 0 % = perfectly stable.', 'Instabilità del trasporto (wow e flutter). 100 % = la macchina come misurata, 0 % = perfettamente stabile.'],
  noise: ['Tape hiss. 100 % = the hiss of the machine; 0 % = silent (default).', 'Fruscio del nastro. 100 % = il fruscio della macchina; 0 % = silenzioso (default).'],
  mix: ['SOURCE (only the electronics) to TAPE. Latency stays the same at every setting.', 'Da SOURCE (solo l\'elettronica) a TAPE. La latenza resta uguale a ogni posizione.'],
  output: ['Output level.', 'Livello d\'uscita.'],
  econo: ['Lighter on the CPU: no hysteresis loop, same frequency response and saturation curve.', 'Più leggero sulla CPU: niente ciclo d\'isteresi, stessa risposta in frequenza e curva di saturazione.'],
  autoGain: ['Drive changes the colour, not the volume.', 'Il Drive cambia il colore, non il volume.'],
  active: ['On/off for A/B comparisons (the latency stays the same). Space bar or B.', 'Acceso/spento per i confronti A/B (la latenza resta uguale). Barra spaziatrice o B.'],
  eqOn: ['Console EQ on/off.', 'EQ da console acceso/spento.'],
  eqModel: ["Three console EQ models. A '76: proportional Q, slight transformer colour. B '79: broad shelves, two-stage HPF. C '82: gentle and transparent.", "Tre modelli di EQ da console. A '76: Q proporzionale, leggero colore del trasformatore. B '79: shelf larghi, HPF a due stadi. C '82: dolce e trasparente."],
  eqPos: ['Pre Tape: the EQ feeds the tape (boosts saturate more). Post Tape: it shapes the playback.', 'Pre Tape: l\'EQ va sul nastro (le esaltazioni saturano di più). Post Tape: modella la riproduzione.'],
  eqHpf: ['High-pass filter (OFF at the left end).', 'Filtro passa-alto (OFF tutto a sinistra).'],
  eqLowGain: ['Low shelf gain.', 'Guadagno dello shelf dei bassi.'], eqLowFreq: ['Low shelf frequency.', 'Frequenza dello shelf dei bassi.'],
  eqMidGain: ['Mid bell gain.', 'Guadagno della campana dei medi.'], eqMidFreq: ['Mid bell frequency.', 'Frequenza della campana dei medi.'],
  eqMidQ: ['Mid bell width: higher Q = narrower.', 'Larghezza della campana dei medi: Q più alto = più stretta.'],
  eqHighGain: ['High shelf gain.', 'Guadagno dello shelf degli acuti.'], eqHighFreq: ['High shelf frequency.', 'Frequenza dello shelf degli acuti.'],
  compOn: ['Compressor on/off.', 'Compressore acceso/spento.'],
  compMode: ['Compressor: RMS detector, soft knee. Limiter: peak detector, fast attack.', 'Compressor: rilevatore RMS, soft knee. Limiter: rilevatore di picco, attack veloce.'],
  compPos: ['Pre Tape: the tape saturates what the compressor gives it. Post Tape: the compressor controls the tape output.', 'Pre Tape: il nastro satura quello che gli dà il compressore. Post Tape: il compressore controlla l\'uscita del nastro.'],
  compThresh: ['Threshold.', 'Soglia (threshold).'], compRatio: ['Ratio.', 'Rapporto (ratio).'], compAttack: ['Attack.', 'Attacco (attack).'],
  compRelease: ['Release.', 'Rilascio (release).'], compMakeup: ['Makeup gain.', 'Guadagno di compensazione (makeup).'],
  compMix: ['Parallel compression: dry/compressed mix.', 'Compressione parallela: miscela tra segnale asciutto e compresso.'],
  vu: ['VU meters. TAPE: level on tape (0 VU = -18 dBFS with Drive 0). OUT: output level. GR: tape (left) and compressor (right) gain reduction. The SAT light shows tape saturation.', 'VU meter. TAPE: livello sul nastro (0 VU = -18 dBFS con Drive 0). OUT: livello d\'uscita. GR: riduzione del nastro (sinistra) e del compressore (destra). La spia SAT mostra la saturazione del nastro.'],
  gr: ['Compressor gain reduction.', 'Riduzione di guadagno del compressore.'],
  mTape: ['TAPE vs IN: how much the tape raises or lowers each band compared with the input (head bump, high-frequency loss), up to 6 dB.', 'TAPE vs IN: quanto il nastro alza o abbassa ogni banda rispetto all\'ingresso (bump dei bassi, perdita degli acuti), fino a 6 dB.'],
  mSat: ['Tape saturation: how much the tape is compressing the peaks.', 'Saturazione del nastro: quanto il nastro sta comprimendo i picchi.'],
  mPeak: ['Output peak, held for 1.5 s.', 'Picco d\'uscita, tenuto per 1,5 s.'],
  mCorr: ['Output stereo correlation (+1 mono, 0 wide, below 0 phase problems), balance and width.', 'Correlazione stereo dell\'uscita (+1 mono, 0 largo, sotto 0 problemi di fase), bilanciamento e larghezza.'],
  mLat: ['Latency NASTRO adds (the DAW compensates it).', 'Latenza che NASTRO aggiunge (la DAW la compensa).'],
  mCount: ['Tape counter: minutes and seconds of tape that ran. RESET sets it to zero.', 'Contatore del nastro: minuti e secondi di nastro passati. RESET lo azzera.'],
  scopeView: ['DISPLAY: STEREO goniometer and correlation, WAVE 10 s waveform, SPECTRO 60 s spectrogram, SONO detailed 10 s sonogram.', 'DISPLAY: STEREO goniometro e correlazione, WAVE forma d\'onda di 10 s, SPECTRO spettrogramma di 60 s, SONO sonogramma dettagliato di 10 s.'],
  scopeSrc: ['What the scope shows: IN the original, OUT the processed signal, DELTA only what the tape adds or takes away.', 'Cosa mostra lo scope: IN l\'originale, OUT il segnale processato, DELTA solo quello che il nastro aggiunge o toglie.'],
};
const help = id => (HELP[id] ? HELP[id][IT ? 1 : 0] : '');

// ---------------------------------------------------------------- preset
// Di fabbrica: FC_PRESETS (presets-data.js, generato da presets.json come Presets.h del motore).
// Dell'utente: lista [{name, values}] nel file condiviso "presets" (uguale per tutte le istanze del plugin).
const T = (en, it) => IT ? it : en;
let USER_PRESETS = [];
function allPresets() {  // ordine delle frecce: Init, fabbrica per gruppo, poi i tuoi
  const a = [{ name: 'Init', p: {} }];
  for (const g of FC_PRESETS) for (const it of g.items) a.push(it);
  for (const u of USER_PRESETS) a.push({ name: u.name, values: u.values, user: true });
  return a;
}

// ---------------------------------------------------------------- ponte con il plugin (o prova nel browser)
const H = window.nastro || (() => {
  const ls = [];
  return { plugin: false, send: () => {}, onEvent: f => ls.push(f), _emit: e => ls.forEach(f => f(e)) };
})();
const UI = { slot: 0, slots: [null, null, null, null], preset: 'Init', vu: 'tape', scope: true, scopeView: 'spectro', scopeSrc: 'out' };
const send = m => { try { H.send(m); } catch (e) {} };
const saveUi = () => send({ type: 'ui', data: UI });
// file condiviso (preset dell'utente): nel plugin H.store / H.storeSet, nel browser localStorage
const store = async k => { try { return H.store ? await H.store(k) : localStorage.getItem('nastro.' + k); } catch (e) { return null; } };
const storeSet = (k, v) => { try { if (H.storeSet) H.storeSet(k, v); else localStorage.setItem('nastro.' + k, v); } catch (e) {} };
async function loadUserPresets() {
  try { const j = JSON.parse(await store('presets') || '[]'); USER_PRESETS = Array.isArray(j) ? j.filter(x => x && x.name && x.values) : []; } catch (e) { USER_PRESETS = []; }
}
const saveUserPresets = () => storeSet('presets', JSON.stringify(USER_PRESETS));

// ---------------------------------------------------------------- comandi
const el = (t, c, html) => { const e = document.createElement(t); if (c) e.className = c; if (html != null) e.innerHTML = html; return e; };
const A0 = -135, A1 = 135;  // corsa della manopola in gradi
const widgets = {};
const gesture = (id, fn) => { send({ type: 'begin', id }); fn(); send({ type: 'end', id }); };
const hover = (node, id) => { node.addEventListener('mouseenter', () => showHelp(id)); node.addEventListener('mouseleave', () => showHelp(null)); };

// manopola nera con cappello d'alluminio e indice crema; anello colorato per i moduli
function knobPad(size) { return size < 50 ? 15 : 20; }
function knobSvg(size, labels, ring) {
  const R = size / 2, pad = knobPad(size), W = size + pad * 2, c = W / 2, id = 'k' + size + (ring ? ring.slice(1) : '');
  let s = `<svg width="${W}" height="${W}" viewBox="0 0 ${W} ${W}"><defs>
    <radialGradient id="sk${id}" cx="45%" cy="30%" r="75%"><stop offset="0" stop-color="#4a4d54"/><stop offset=".6" stop-color="#1d1f23"/><stop offset="1" stop-color="#0b0c0e"/></radialGradient>
    <radialGradient id="cp${id}" cx="40%" cy="30%" r="80%"><stop offset="0" stop-color="#f4f5f6"/><stop offset=".5" stop-color="#c3c7cc"/><stop offset="1" stop-color="#7d8288"/></radialGradient></defs>`;
  const nt = labels.ticks || 11;
  for (let i = 0; i < nt; i++) {
    const a = (A0 + (A1 - A0) * i / (nt - 1) - 90) * Math.PI / 180, major = !labels.minor || i % labels.minor === 0;
    const r1 = R + 3, r2 = R + (major ? (pad < 20 ? 7 : 10) : (pad < 20 ? 5 : 7));
    s += `<line x1="${c + r1 * Math.cos(a)}" y1="${c + r1 * Math.sin(a)}" x2="${c + r2 * Math.cos(a)}" y2="${c + r2 * Math.sin(a)}" stroke="currentColor" stroke-opacity=".75" stroke-width="${major ? 1.5 : 1}" stroke-linecap="round"/>`;
  }
  for (const [pos, txt] of labels.text || []) {
    const a = (A0 + (A1 - A0) * pos - 90) * Math.PI / 180, r = R + (pad < 20 ? 13 : 17);
    s += `<text x="${c + r * Math.cos(a)}" y="${c + r * Math.sin(a) + 3}" text-anchor="middle" font-size="${size > 70 ? 8.5 : pad < 20 ? 6.5 : 7.5}" font-weight="700" font-family="Helvetica Neue, Arial" fill="currentColor">${txt}</text>`;
  }
  s += `<circle cx="${c}" cy="${c + 2.5}" r="${R}" fill="rgba(0,0,0,.45)" filter="blur(2.5px)"/>`;
  s += `<g class="rot"><circle cx="${c}" cy="${c}" r="${R}" fill="url(#sk${id})"/>`;
  for (let i = 0; i < 48; i++) {
    const a = i * 7.5 * Math.PI / 180;
    s += `<line x1="${c + (R - 1) * Math.cos(a)}" y1="${c + (R - 1) * Math.sin(a)}" x2="${c + (R - 4.5) * Math.cos(a)}" y2="${c + (R - 4.5) * Math.sin(a)}" stroke="rgba(255,255,255,.09)" stroke-width="1.2"/>`;
  }
  if (ring) s += `<circle cx="${c}" cy="${c}" r="${R * 0.62}" fill="none" stroke="${ring}" stroke-width="${size > 60 ? 3 : 2.2}"/>`;
  s += `<circle cx="${c}" cy="${c}" r="${R * 0.52}" fill="url(#cp${id})"/>`;
  s += `<line x1="${c}" y1="${c - R * 0.12}" x2="${c}" y2="${c - R + 3}" stroke="#f1e6d2" stroke-width="${size > 70 ? 3.5 : 2.5}" stroke-linecap="round"/>`;
  s += `<line x1="${c}" y1="${c - R * 0.12}" x2="${c}" y2="${c - R * 0.5}" stroke="#2a2c30" stroke-width="${size > 70 ? 2 : 1.5}" stroke-linecap="round"/></g></svg>`;
  return s;
}

function knob(id, name, size, labels, ring) {
  const w = el('div', 'kw');
  w.innerHTML = knobSvg(size, labels, ring) + `<div class="klabel">${name}</div><div class="kval"></div>`;
  const rot = w.querySelector('.rot'), val = w.querySelector('.kval'), svg = w.querySelector('svg');
  const c = size / 2 + knobPad(size);
  const draw = () => {
    rot.setAttribute('transform', `rotate(${A0 + (A1 - A0) * toNorm(id, V[id])} ${c} ${c})`);
    if (!val.querySelector('input')) val.textContent = fmt(id, V[id]);
  };
  let drag = null;
  svg.addEventListener('pointerdown', e => {
    svg.setPointerCapture(e.pointerId);
    drag = { y: e.clientY, n: toNorm(id, V[id]) };
    send({ type: 'begin', id }); tip(e, id);
  });
  svg.addEventListener('pointermove', e => {
    if (!drag) return;
    const sens = e.shiftKey || e.metaKey ? 0.0008 : 0.004;
    drag.n = Math.min(1, Math.max(0, drag.n + (drag.y - e.clientY) * sens));
    drag.y = e.clientY;
    setParam(id, fromNorm(id, drag.n), true); tip(e, id);
  });
  const up = () => { if (drag) { drag = null; send({ type: 'end', id }); tip(null); } };
  svg.addEventListener('pointerup', up); svg.addEventListener('pointercancel', up);
  svg.addEventListener('dblclick', () => gesture(id, () => setParam(id, P[id].def, true)));
  svg.addEventListener('wheel', e => {
    e.preventDefault();
    const n = toNorm(id, V[id]) - Math.sign(e.deltaY) * (e.shiftKey || e.metaKey ? 0.002 : 0.012);
    gesture(id, () => setParam(id, fromNorm(id, n), true));
  }, { passive: false });
  hover(w, id);
  val.title = T('Click to type a value', 'Clic per scrivere il valore');
  val.addEventListener('click', () => editValue(id, val));
  widgets[id] = draw;
  draw();
  return w;
}

// testo scritto -> valore: "2.8k", "2800", "2,8 kHz", "-3 dB", "off", "cal"
function parseValue(id, text) {
  const t = String(text).trim().toLowerCase().replace(',', '.');
  const p = P[id];
  if (t === 'off') return p.min;
  if (t === 'cal') return 0;
  const m = t.match(/^\s*([-+]?\d*\.?\d+)\s*(k)?/);
  if (!m) return null;
  let v = parseFloat(m[1]);
  if (/^under/.test(t)) v = -Math.abs(v);
  if (m[2] || (p.unit === 'Hz' && /khz/.test(t))) v *= 1000;
  return isFinite(v) ? v : null;
}
function editValue(id, val) {
  if (val.querySelector('input')) return;
  const inp = document.createElement('input');
  inp.className = 'kedit'; inp.spellcheck = false;
  const v = V[id], p = P[id];
  inp.value = p.unit === 'Hz' && v >= 1000 ? (v / 1000).toFixed(2).replace(/\.?0+$/, '') + 'k' : String(Math.round(v * 100) / 100);
  val.textContent = ''; val.append(inp); inp.focus(); inp.select();
  let done = false;
  const finish = ok => {
    if (done) return; done = true;
    const x = ok ? parseValue(id, inp.value) : null;
    inp.remove();
    if (x !== null) gesture(id, () => setParam(id, x, true));
    if (widgets[id]) widgets[id]();
  };
  inp.addEventListener('keydown', e => { e.stopPropagation(); if (e.key === 'Enter') finish(true); else if (e.key === 'Escape') finish(false); });
  inp.addEventListener('blur', () => finish(true));
}

// pulsanti a scelta (velocita', nastro, modello di EQ, Pre/Post...)
function segs(id, labels) {
  const s = el('div', 'segs');
  const bs = labels.map((t, i) => {
    const b = el('button', '', t);
    b.onclick = () => gesture(id, () => setParam(id, P[id].min + i, true));
    s.append(b);
    return b;
  });
  const draw = () => bs.forEach((b, i) => b.classList.toggle('on', Math.round(V[id] - P[id].min) === i));
  widgets[id] = draw; draw(); hover(s, id);
  s.relabel = ls => ls.forEach((t, i) => { bs[i].innerHTML = t; });
  return s;
}
// interruttore con LED
function sw(id, name) {
  const s = el('div', 'sw', `<i class="led"></i><span>${name}</span>`);
  s.onclick = () => gesture(id, () => setParam(id, V[id] > 0.5 ? 0 : 1, true));
  const draw = () => s.querySelector('.led').classList.toggle('on', V[id] > 0.5);
  widgets[id] = draw; draw(); hover(s, id);
  return s;
}
const grp = (title, cls, ...kids) => { const g = el('div', 'grp ' + (cls || '')); if (title) g.append(el('div', 'stitle', title)); g.append(...kids); return g; };
const row = (...kids) => { const r = el('div', 'krow'); r.append(...kids); return r; };
const S = (txt, n) => ({ ticks: n || 11, text: txt });

// ---------------------------------------------------------------- costruzione del pannello
let speedSegs = null;
function build() {
  // elettronica: macchina, registrazione, trasporto, riproduzione, interruttori
  const elec = document.getElementById('elec');
  const mach = grp('MACHINE', 'mach');
  const mw = el('div', 'mwin');
  const prev = el('button', 'arrow', '&#9664;'), next = el('button', 'arrow', '&#9654;');
  const mname = el('div', 'mname', '<b></b><small></small>');
  prev.onclick = () => gesture('machine', () => setParam('machine', (V.machine + 6) % 7, true));
  next.onclick = () => gesture('machine', () => setParam('machine', (V.machine + 1) % 7, true));
  mname.onclick = machineMenu;
  mw.append(prev, mname, next); hover(mw, 'machine');
  widgets.machine = () => { mname.querySelector('b').textContent = MACHINES[V.machine].name.toUpperCase(); refreshSpeed(); DECK.dirty = true; };
  const sp = el('div', 'mrow'); sp.append(el('span', '', 'SPEED'), speedSegs = segs('speed', ['', '', '']));
  const tp = el('div', 'mrow'); tp.append(el('span', '', 'TAPE'), segs('tapeType', TAPES));
  mach.append(mw, sp, tp);
  const ovl = el('div', 'ovlbox', '<i class="led red" id="ovlLed"></i>OVL');
  const sws = el('div', 'sws'); sws.append(sw('autoGain', 'AUTO GAIN'), sw('econo', 'ECONO'), ovl);
  elec.append(
    mach,
    grp('RECORD', '', row(
      knob('input', 'INPUT', 54, S([[0, '-24'], [0.5, '0'], [1, '+24']], 9)),
      knob('drive', 'DRIVE', 84, S([[0, '-12'], [0.4, '0'], [0.6, '+6'], [1, '+18']])),
      knob('bias', 'BIAS', 54, S([[0, 'UND'], [0.5, 'CAL'], [1, 'OVR']], 9)))),
    grp('TRANSPORT', '', row(
      knob('wow', 'WOW & FLUTTER', 54, S([[0, '0'], [0.5, '100'], [1, '200']], 9)),
      knob('noise', 'NOISE', 54, S([[0, '0'], [0.5, '100'], [1, '200']], 9)))),
    grp('REPRODUCE', '', row(
      knob('mix', 'MIX', 54, S([[0, 'SRC'], [1, 'TAPE']], 9)),
      knob('output', 'OUTPUT', 54, S([[0, '-24'], [0.5, '0'], [1, '+24']], 9)))),
    grp('', '', sws));
  widgets.speed && null;

  // modulo EQ
  const RAME = '#C8693A', AMBRA = '#F2A23A';
  const eq = document.getElementById('eqMod');
  const eqSide = el('div', 'mside');
  const eqT = el('div', 'mtitle', 'EQ'); eqT.append(sw('eqOn', 'ON'));
  eqSide.append(eqT, segs('eqModel', EQS), segs('eqPos', ['PRE', 'POST']));
  const eqG = el('div', 'mgrid');
  const k = (id, n, lab) => knob(id, n, 38, lab, RAME);
  const hpf = k('eqHpf', 'HPF', S([[0, 'OFF'], [1, '400']], 7)); hpf.classList.add('span');
  const q = k('eqMidQ', 'MID Q', S([[0, '.3'], [1, '4']], 7)); q.classList.add('span');
  const g15 = S([[0, '-15'], [0.5, '0'], [1, '+15']], 7);
  eqG.append(hpf, k('eqLowGain', 'LOW', g15), k('eqLowFreq', 'LOW FREQ', S([[0, '30'], [1, '450']], 7)),
    k('eqMidGain', 'MID', g15), k('eqMidFreq', 'MID FREQ', S([[0, '200'], [1, '8k']], 7)), q,
    k('eqHighGain', 'HIGH', g15), k('eqHighFreq', 'HIGH FREQ', S([[0, '1.5k'], [1, '16k']], 7)));
  eq.append(eqSide, eqG);

  // modulo COMP
  const cp = document.getElementById('compMod');
  const cpSide = el('div', 'mside');
  const cpT = el('div', 'mtitle', 'COMP'); cpT.append(sw('compOn', 'ON'));
  cpSide.append(cpT, segs('compMode', ['COMP', 'LIMIT']), segs('compPos', ['PRE', 'POST']));
  const cpG = el('div', 'mgrid');
  const kc = (id, n, lab) => knob(id, n, 38, lab, AMBRA);
  cpG.append(kc('compThresh', 'THRESHOLD', S([[0, '-40'], [1, '0']], 9)), kc('compRatio', 'RATIO', S([[0, '1'], [1, '20']], 7)),
    kc('compAttack', 'ATTACK', S([[0, '.1'], [1, '100']], 7)), kc('compRelease', 'RELEASE', S([[0, '20'], [1, '2k']], 7)),
    kc('compMakeup', 'MAKEUP', S([[0, '0'], [1, '+24']], 7)), kc('compMix', 'MIX', S([[0, 'DRY'], [1, 'WET']], 7)));
  const gr = el('div', 'gr'); gr.append(el('b', '', 'GR'));
  for (const v of GR_STEPS) { const l = el('div', 'grl'); l.append(el('span', '', v), el('i', '')); gr.append(l); }
  hover(gr, 'gr');
  cp.append(cpSide, cpG, gr);
  widgets.eqOn = (f => () => { f(); eq.classList.toggle('off', V.eqOn < 0.5); })(widgets.eqOn);
  widgets.compOn = (f => () => { f(); cp.classList.toggle('off', V.compOn < 0.5); })(widgets.compOn);
  widgets.tapeType = (f => () => { f(); DECK.dirty = true; })(widgets.tapeType);
  widgets.speed = (f => () => { f(); DECK.dirty = true; })(widgets.speed);

  // testata: accensione, memorie, preset, meter IN/OUT
  const ab = document.getElementById('activeBtn');
  ab.onclick = () => gesture('active', () => setParam('active', V.active > 0.5 ? 0 : 1, true));
  hover(ab, 'active');
  widgets.active = () => { ab.classList.toggle('on', V.active > 0.5); document.getElementById('powerLed').classList.toggle('on', V.active > 0.5); };
  const mem = document.getElementById('mem');
  ['A', 'B', 'C', 'D'].forEach((n, i) => { const b = el('button', 'mbtn', `${n}<i></i>`); b.onclick = () => selectSlot(i); mem.append(b); });
  document.querySelectorAll('.arrow[data-step]').forEach(a => a.onclick = () => stepPreset(+a.dataset.step));
  document.getElementById('presetName').onclick = presetMenu;
  const lv = document.getElementById('levels');
  for (const n of ['IN', 'OUT']) {
    const r = el('div', 'lrow2'); r.append(el('b', '', n));
    const sg = el('div', 'seg');
    for (let i = 0; i < 32; i++) { const db = LV_DB(i); sg.append(el('i', db >= 0 ? 'r' : db >= -9 ? 'y' : '')); }
    r.append(sg, el('em', '', '-inf')); lv.append(r);
  }
  const sc = el('div', 'lscale'); sc.innerHTML = '<span>-48</span><span>-36</span><span>-24</span><span>-12</span><span>-6</span><span>0</span>'; lv.append(sc);
  // VU: livello sul nastro o d'uscita
  const vs = document.getElementById('vusel');
  [['TAPE', 'tape'], ['OUT', 'out'], ['GR', 'gr']].forEach(([t, k2]) => {
    const b = el('button', '', t);
    b.onclick = () => { UI.vu = k2; refreshVuSel(); saveUi(); DECK.dirty = true; };
    vs.append(b);
  });
  hover(vs, 'vu');
  buildMeterRow();
  for (const id in widgets) widgets[id]();
  refreshSlots(); refreshVuSel();
}
const GR_STEPS = [1, 2, 3, 4, 6, 8, 10, 12, 15, 20].reverse();
function refreshVuSel() { document.querySelectorAll('#vusel button').forEach((b, i) => b.classList.toggle('on', ['tape', 'out', 'gr'][i] === UI.vu)); }
function refreshSpeed() {
  if (!speedSegs) return;
  const ips = MACHINES[V.machine].ips;
  speedSegs.relabel(SPEED_K.map(k => ipsText(ips * k) + ' <small>IPS</small>'));
}
function machineMenu() {
  closeMenus();
  const m = el('div', 'menu');
  m.append(el('div', 'mh', T('Tape machine', 'Registratore')));
  MACHINES.forEach((mc, i) => {
    const it = el('div', 'mi' + (i === V.machine ? ' cur' : ''), `${esc(mc.name)} · ${ipsText(mc.ips)} ips<small>${esc(mc.d[IT ? 1 : 0])}</small>`);
    it.onclick = e => { e.stopPropagation(); closeMenus(); gesture('machine', () => setParam('machine', i, true)); };
    m.append(it);
  });
  const r = document.querySelector('.mname').getBoundingClientRect();
  placeAt(m, r.left, r.bottom + 6);
  m.style.top = Math.max(6, r.top - m.offsetHeight - 6) + 'px';
}

const LV_DB = i => -48 + 51 * i / 31;
const LV = { in: { v: -90, hold: -90, t: 0 }, out: { v: -90, hold: -90, t: 0 } };

// ---------------------------------------------------------------- stato
function setParam(id, v, fromUser) {
  const p = P[id];
  if (!p) return;
  v = Math.min(p.max, Math.max(p.min, Number(v)));
  if (p.steps) v = Math.round(v);
  V[id] = v;
  if (widgets[id]) widgets[id]();
  if (fromUser) { send({ type: 'set', id, value: v }); markPresetEdited(); }
}
function markPresetEdited() { showPresetName(true); }
function applyValues(vals, fromUser = true) {
  for (const k in P) {
    if (k === 'active') continue;  // il confronto A/B non cambia con i preset
    const v = vals[k] !== undefined ? vals[k] : P[k].def;
    if (fromUser) send({ type: 'begin', id: k });
    setParam(k, v, fromUser);
    if (fromUser) send({ type: 'end', id: k });
  }
}
function showPresetName(edited) { document.getElementById('presetName').textContent = UI.preset + (edited ? ' *' : ''); }
function loadPreset(pr) {
  applyValues(pr.values || pr.p || {});
  UI.preset = pr.name; showPresetName(); saveUi();
}
function stepPreset(d) {
  const a = allPresets(), i = Math.max(0, a.findIndex(p => p.name === UI.preset));
  loadPreset(a[(i + d + a.length) % a.length]);
}
const esc = t => String(t).replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
function closeMenus() { document.querySelectorAll('.menu,.sub').forEach(m => m.remove()); }
function placeAt(m, x, y, alt) {  // dentro la finestra; se non c'e' posto a destra va a sinistra
  document.body.append(m);
  if (x + m.offsetWidth > innerWidth - 6) x = alt !== undefined ? alt - m.offsetWidth : innerWidth - 6 - m.offsetWidth;
  if (y + m.offsetHeight > innerHeight - 6) y = Math.max(6, innerHeight - 6 - m.offsetHeight);
  m.style.left = Math.max(6, x) + 'px'; m.style.top = Math.max(6, y) + 'px';
}
function presetMenu() {
  closeMenus();
  const m = el('div', 'menu'), cur = UI.preset;
  const item = (html, cls, onClick) => { const d = el('div', 'mi ' + (cls || ''), html); if (onClick) d.onclick = e => { e.stopPropagation(); onClick(); }; return d; };
  const presetItem = pr => item(esc(pr.name) + (pr.d ? `<small>${esc(pr.d[IT ? 1 : 0])}</small>` : ''), pr.name === cur ? 'cur' : '', () => { closeMenus(); loadPreset(pr); });
  const fly = (rw, fill) => {  // sottomenu al passaggio del mouse
    rw.classList.add('fly');
    rw.addEventListener('mouseenter', () => {
      document.querySelectorAll('.sub').forEach(x => x.remove()); m.querySelectorAll('.mi.open').forEach(x => x.classList.remove('open'));
      rw.classList.add('open');
      const sb = el('div', 'sub'); fill(sb);
      const r = rw.getBoundingClientRect(); placeAt(sb, r.right + 2, r.top - 6, r.left - 2);
    });
  };
  m.addEventListener('mouseover', e => { const r = e.target.closest('.mi'); if (r && !r.classList.contains('fly')) { document.querySelectorAll('.sub').forEach(x => x.remove()); m.querySelectorAll('.mi.open').forEach(x => x.classList.remove('open')); } });
  m.append(item('Init<small>' + T('Starting values', 'Valori di partenza') + '</small>', cur === 'Init' ? 'cur' : '', () => { closeMenus(); loadPreset({ name: 'Init', p: {} }); }));
  m.append(el('div', 'msep'));
  // Feliciano Chiriaco: i preferiti, divisi per gruppo
  const fc = item('<b>Feliciano Chiriaco</b>', 'fc');
  fly(fc, sb => { for (const g of FC_PRESETS) { const best = g.items.filter(x => x.fc); if (!best.length) continue; sb.append(el('div', 'mh', esc(g.name[IT ? 1 : 0]))); best.forEach(pr => sb.append(presetItem(pr))); } });
  m.append(fc, el('div', 'msep'));
  // menu generale: gli altri preset per gruppo
  for (const g of FC_PRESETS) {
    const rest = g.items.filter(x => !x.fc); if (!rest.length) continue;
    const rw = item(esc(g.name[IT ? 1 : 0]));
    fly(rw, sb => rest.forEach(pr => sb.append(presetItem(pr))));
    m.append(rw);
  }
  m.append(el('div', 'msep'));
  // i tuoi preset
  const mine = item(T('My presets', 'I miei preset') + (USER_PRESETS.length ? `<span class="cnt">${USER_PRESETS.length}</span>` : ''));
  fly(mine, sb => {
    if (!USER_PRESETS.length) sb.append(el('div', 'mempty', T('No presets saved yet', 'Nessun preset salvato')));
    USER_PRESETS.forEach((u, i) => {
      const r = item(esc(u.name), u.name === cur ? 'cur' : '', () => { closeMenus(); loadPreset(u); });
      const x = el('em', 'del', '×'); x.title = T('Delete this preset', 'Elimina questo preset');
      x.onclick = e => {  // secondo clic per confermare (i dialoghi del browser non sempre esistono dentro la DAW)
        e.stopPropagation();
        if (!x.classList.contains('ask')) { x.classList.add('ask'); x.textContent = T('Delete?', 'Elimina?'); return; }
        USER_PRESETS.splice(i, 1); saveUserPresets(); presetMenu();
      };
      r.append(x); sb.append(r);
    });
  });
  m.append(mine);
  // salva le impostazioni attuali come preset
  const sv = el('div', 'msave');
  sv.innerHTML = `<input maxlength="40" placeholder="${T('Name of the new preset', 'Nome del nuovo preset')}"><button>${T('Save', 'Salva')}</button>`;
  const inp = sv.querySelector('input');
  inp.value = UI.preset !== 'Init' && USER_PRESETS.some(u => u.name === UI.preset) ? UI.preset : '';
  const doSave = () => {
    const n = inp.value.trim(); if (!n) { inp.focus(); return; }
    if (n === 'Init' || allPresets().some(p => !p.user && p.name === n)) { inp.value = ''; inp.placeholder = T('Name used by a factory preset', 'Nome usato da un preset di fabbrica'); inp.focus(); return; }
    const k = USER_PRESETS.findIndex(x => x.name === n);
    const btn = sv.querySelector('button');
    if (k >= 0 && btn.dataset.ask !== n) { btn.dataset.ask = n; btn.textContent = T('Replace?', 'Sostituisci?'); return; }
    const pr = { name: n, values: snapshot().values };
    if (k >= 0) USER_PRESETS[k] = pr; else USER_PRESETS.push(pr);
    USER_PRESETS.sort((a, b) => a.name.localeCompare(b.name));
    saveUserPresets(); UI.preset = n; showPresetName(); saveUi(); closeMenus();
  };
  sv.querySelector('button').onclick = e => { e.stopPropagation(); doSave(); };
  inp.oninput = () => { const b = sv.querySelector('button'); delete b.dataset.ask; b.textContent = T('Save', 'Salva'); };
  inp.onkeydown = e => { e.stopPropagation(); if (e.key === 'Enter') doSave(); if (e.key === 'Escape') closeMenus(); };
  sv.onclick = e => e.stopPropagation();
  m.append(sv);
  const r = document.getElementById('presetName').getBoundingClientRect();
  placeAt(m, r.left, r.bottom + 6);
}
document.addEventListener('pointerdown', e => { if (!(e.target.closest && e.target.closest('.menu,.sub,#presetName,.mname'))) closeMenus(); });
function snapshot() { const s = {}; for (const k in P) if (k !== 'active') s[k] = V[k]; return { values: s, preset: UI.preset }; }
function selectSlot(i) {
  if (i === UI.slot) return;
  UI.slots[UI.slot] = snapshot();  // la memoria attuale si salva da sola
  UI.slot = i;
  const s = UI.slots[i];
  if (s) { applyValues(s.values); UI.preset = s.preset || 'Init'; showPresetName(); }
  refreshSlots(); saveUi();
}
function refreshSlots() { document.querySelectorAll('.mbtn').forEach((b, i) => b.classList.toggle('on', i === UI.slot)); }

// ---------------------------------------------------------------- aiuto e valore durante il trascinamento
const tipEl = document.getElementById('tip');
function tip(e, id) {
  if (!e) { tipEl.classList.remove('show'); return; }
  tipEl.textContent = fmt(id, V[id]);
  tipEl.style.left = e.clientX + 16 + 'px'; tipEl.style.top = e.clientY - 10 + 'px';
  tipEl.classList.add('show');
}
function showHelp(id) { document.getElementById('help').textContent = id ? help(id) : ' '; }

// ---------------------------------------------------------------- piastra: bobine che girano, testine, due VU a lancetta
// Coordinate in px CSS del canvas (1280 x 310), disegnato a 2x. Lo sfondo fisso si ridisegna solo se cambia la macchina.
const DECK = {
  ctx: null, bg: null, dirty: true, angL: 0, angR: 0.7, prog: 0.18, spin: 0, lastSig: -1e9, pinch: 0,
  vu: [{ pos: 0, sat: 0 }, { pos: 0, sat: 0 }],
  L: { x: 228, y: 150 }, R: { x: 1052, y: 150 }, FL: 134, HUB: 34, PMIN: 44, PMAX: 122,
  vuBox: [{ x: 452, y: 16, w: 180, h: 128 }, { x: 648, y: 16, w: 180, h: 128 }],
};
const VU_LIN = v => (Math.pow(10, v / 20) - 0.1) / (Math.pow(10, 3 / 20) - 0.1);  // scala VU: lineare in tensione da -20 a +3
function vuGeom(b) { const r = b.h * 0.98, cx = b.x + b.w / 2, cy = b.y + b.h + 26; return { r, cx, cy, span: 0.8 }; }
function deckBackground() {
  const c = DECK.bg || (DECK.bg = document.createElement('canvas'));
  c.width = 2560; c.height = 620;
  const g = c.getContext('2d');
  g.setTransform(2, 0, 0, 2, 0, 0);
  g.clearRect(0, 0, 1280, 310);
  // piatti delle bobine (incavo nella piastra)
  for (const P0 of [DECK.L, DECK.R]) {
    const rg = g.createRadialGradient(P0.x, P0.y, 10, P0.x, P0.y, DECK.FL + 12);
    rg.addColorStop(0, '#0b0c0e'); rg.addColorStop(0.92, '#121317'); rg.addColorStop(1, 'rgba(0,0,0,0)');
    g.fillStyle = rg; g.beginPath(); g.arc(P0.x, P0.y, DECK.FL + 12, 0, 2 * Math.PI); g.fill();
  }
  // VU: cornice, quadrante crema retroilluminato, scala
  DECK.vuBox.forEach((b, k) => {
    g.fillStyle = '#08090a'; roundRect(g, b.x - 7, b.y - 7, b.w + 14, b.h + 14, 9); g.fill();
    g.strokeStyle = 'rgba(255,255,255,.08)'; g.lineWidth = 1; roundRect(g, b.x - 6.5, b.y - 6.5, b.w + 13, b.h + 13, 8.5); g.stroke();
    const bg = g.createRadialGradient(b.x + b.w / 2, b.y + b.h * 1.15, 10, b.x + b.w / 2, b.y + b.h * 0.8, b.w * 0.85);
    bg.addColorStop(0, '#fff6e2'); bg.addColorStop(0.55, '#f8deaa'); bg.addColorStop(1, '#e5a650');
    g.fillStyle = bg; roundRect(g, b.x, b.y, b.w, b.h, 4); g.fill();
    const { r, cx, cy, span } = vuGeom(b);
    const ang = v => -Math.PI / 2 - span + 2 * span * VU_LIN(v);
    g.save(); roundRect(g, b.x, b.y, b.w, b.h, 4); g.clip();
    g.strokeStyle = '#2b2118'; g.lineWidth = 1.4;
    g.beginPath(); g.arc(cx, cy, r - 22, ang(-20), ang(0)); g.stroke();
    g.strokeStyle = '#b3261a'; g.lineWidth = 4;
    g.beginPath(); g.arc(cx, cy, r - 20, ang(0), ang(3)); g.stroke();
    g.font = '700 10px Helvetica Neue, Arial'; g.textAlign = 'center';
    for (const v of [-20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3]) {
      const a = ang(v), red = v > 0, major = [-20, -10, -7, -5, -3, 0, 3].includes(v);
      g.strokeStyle = red ? '#b3261a' : '#2b2118'; g.lineWidth = major ? 1.8 : 1.1;
      g.beginPath(); g.moveTo(cx + (r - 24) * Math.cos(a), cy + (r - 24) * Math.sin(a)); g.lineTo(cx + (r - (major ? 12 : 16)) * Math.cos(a), cy + (r - (major ? 12 : 16)) * Math.sin(a)); g.stroke();
      if (major) { g.fillStyle = red ? '#b3261a' : '#2b2118'; g.fillText(v > 0 ? '+' + v : String(Math.abs(v)), cx + (r - 3) * Math.cos(a), cy + (r - 3) * Math.sin(a) + 3); }
    }
    g.fillStyle = '#2b2118'; g.font = '800 15px Helvetica Neue, Arial'; g.fillText('VU', cx, b.y + b.h - 34);
    g.font = '700 7.5px Helvetica Neue, Arial'; g.fillStyle = '#5a4630';
    g.fillText(UI.vu === 'gr' ? (k ? 'COMP GR' : 'TAPE GR') : (UI.vu === 'out' ? 'OUTPUT ' : 'TAPE ') + (k ? 'R' : 'L'), cx, b.y + b.h - 20);
    g.textAlign = 'left'; g.fillText('SAT', b.x + 8, b.y + b.h - 8);
    g.restore();
  });
  // riga della macchina, incisa
  g.textAlign = 'center'; g.font = '700 9.5px Helvetica Neue, Arial'; g.fillStyle = '#9a9fa5';
  const mc = MACHINES[V.machine];
  const txt = `${mc.name.toUpperCase()}   ·   ${ipsText(curIps())} IPS   ·   ${TAPES[V.tapeType]} TAPE`;
  g.save(); g.font = '700 9.5px Helvetica Neue, Arial';
  const tl = txt.split('').join(String.fromCharCode(8202));
  g.fillText(tl, 640, 166); g.restore();
  // testine sotto il coperchio
  g.fillStyle = '#1a1b1f'; roundRect(g, 446, 254, 388, 54, 10); g.fill();
  const base = g.createLinearGradient(0, 284, 0, 308); base.addColorStop(0, '#d4d7db'); base.addColorStop(1, '#8e9297');
  g.fillStyle = base; roundRect(g, 452, 286, 376, 20, 6); g.fill();
  g.fillStyle = '#3a3d42'; g.font = '800 8px Helvetica Neue, Arial'; g.textAlign = 'center';
  g.fillText('E R A S E', 560, 300); g.fillText('R E C', 630, 300); g.fillText('P L A Y', 700, 300);
  for (const hx of [560, 630, 700]) {
    const hg = g.createLinearGradient(hx - 17, 0, hx + 17, 0); hg.addColorStop(0, '#2b2d32'); hg.addColorStop(0.5, '#7b8087'); hg.addColorStop(1, '#2b2d32');
    g.fillStyle = hg; roundRect(g, hx - 17, 268, 34, 16, 5); g.fill();
    g.fillStyle = '#e8ebee'; g.fillRect(hx - 0.6, 268, 1.2, 4);
  }
  DECK.dirty = false;
}
function roundRect(g, x, y, w, h, r) { g.beginPath(); g.moveTo(x + r, y); g.arcTo(x + w, y, x + w, y + h, r); g.arcTo(x + w, y + h, x, y + h, r); g.arcTo(x, y + h, x, y, r); g.arcTo(x, y, x + w, y, r); g.closePath(); }
function tangent(cx, cy, r, px, py, side) {  // punto di tangenza dalla guida (px, py) al pacco del nastro
  const dx = px - cx, dy = py - cy, d = Math.hypot(dx, dy), th = Math.atan2(dy, dx), al = Math.acos(Math.min(1, r / d)), a = th + side * al;
  return [cx + r * Math.cos(a), cy + r * Math.sin(a)];
}
function drawReel(g, cx, cy, pack, ang) {
  // pacco del nastro (ossido color rame scuro) con anelli
  const pg = g.createRadialGradient(cx, cy, DECK.HUB, cx, cy, pack);
  pg.addColorStop(0, '#2a1a12'); pg.addColorStop(0.7, '#3d2619'); pg.addColorStop(1, '#4f3220');
  g.fillStyle = pg; g.beginPath(); g.arc(cx, cy, pack, 0, 2 * Math.PI); g.fill();
  g.strokeStyle = 'rgba(255,190,140,.05)'; g.lineWidth = 1;
  for (let rr = DECK.HUB + 8; rr < pack; rr += 7) { g.beginPath(); g.arc(cx, cy, rr, 0, 2 * Math.PI); g.stroke(); }
  // flangia d'alluminio con tre finestre
  g.save(); g.translate(cx, cy); g.rotate(ang);
  const R = DECK.FL;
  g.beginPath(); g.arc(0, 0, R, 0, 2 * Math.PI);
  for (let k = 0; k < 3; k++) {
    const a0 = k * 2 * Math.PI / 3 + 0.38, a1 = a0 + 2 * Math.PI / 3 - 0.76, r1 = R - 14, r0 = 50;
    g.moveTo(r0 * Math.cos(a0), r0 * Math.sin(a0));
    g.arc(0, 0, r0, a0, a1);
    g.arc(0, 0, r1, a1, a0, true);
    g.closePath();
  }
  const fg = g.createLinearGradient(-R, -R, R, R);
  fg.addColorStop(0, 'rgba(214,218,222,.93)'); fg.addColorStop(0.45, 'rgba(150,155,161,.93)'); fg.addColorStop(0.55, 'rgba(196,200,205,.93)'); fg.addColorStop(1, 'rgba(110,115,121,.93)');
  g.fillStyle = fg; g.fill('evenodd');
  g.strokeStyle = 'rgba(0,0,0,.5)'; g.lineWidth = 1; g.stroke();
  // riflessi circolari della tornitura
  g.strokeStyle = 'rgba(255,255,255,.1)';
  for (const rr of [R - 4, R - 9, 44]) { g.beginPath(); g.arc(0, 0, rr, 0, 2 * Math.PI); g.stroke(); }
  // mozzo
  g.fillStyle = '#16171b'; g.beginPath(); g.arc(0, 0, 26, 0, 2 * Math.PI); g.fill();
  g.fillStyle = '#5c6168'; g.beginPath(); g.arc(0, 0, 13, 0, 2 * Math.PI); g.fill();
  g.fillStyle = '#16171b';
  for (let k = 0; k < 3; k++) { const a = k * 2 * Math.PI / 3; g.beginPath(); g.arc(19 * Math.cos(a), 19 * Math.sin(a), 4, 0, 2 * Math.PI); g.fill(); }
  g.fillStyle = '#c9cdd1'; g.beginPath(); g.arc(0, 0, 5, 0, 2 * Math.PI); g.fill();
  g.restore();
}
function deckDraw(dt, t) {
  const cv = document.getElementById('reels'), g = DECK.ctx || (DECK.ctx = cv.getContext('2d'));
  if (DECK.dirty || !DECK.bg) deckBackground();
  g.setTransform(1, 0, 0, 1, 0, 0);
  g.clearRect(0, 0, cv.width, cv.height);
  g.drawImage(DECK.bg, 0, 0);
  g.setTransform(2, 0, 0, 2, 0, 0);
  // motore: gira quando arriva segnale (nella prova del browser sempre), con inerzia
  if (METERS.inPeakDb > -80) DECK.lastSig = t;
  const run = V.active > 0.5 && (!H.plugin || t - DECK.lastSig < 1.5) ? 1 : 0;
  DECK.spin += (run - DECK.spin) * Math.min(1, dt * (run ? 1.6 : 0.9));
  const v = (14 + curIps() * 3.2) * DECK.spin;  // velocita' del nastro in px/s
  DECK.prog += dt * v / 40000; if (DECK.prog > 1) DECK.prog -= 1;
  const A = DECK.PMAX * DECK.PMAX + DECK.PMIN * DECK.PMIN;
  const rs = Math.sqrt(DECK.PMAX * DECK.PMAX - DECK.prog * (DECK.PMAX * DECK.PMAX - DECK.PMIN * DECK.PMIN)), rt = Math.sqrt(A - rs * rs);
  DECK.angL += dt * v / rs; DECK.angR += dt * v / rt; DECK.pinch += dt * v / 11;
  // nastro: dalla bobina di sinistra alla guida, sopra le testine, alla bobina di destra
  const gl = [404, 270], gr = [876, 270], ty = 268;
  const a = tangent(DECK.L.x, DECK.L.y, rs, gl[0] - 9, gl[1], -1), b = tangent(DECK.R.x, DECK.R.y, rt, gr[0] + 9, gr[1], 1);
  g.strokeStyle = '#4a2e1d'; g.lineWidth = 3.2; g.lineCap = 'round';
  g.beginPath(); g.moveTo(a[0], a[1]); g.lineTo(gl[0] - 9, gl[1]); g.arc(gl[0], gl[1], 9, Math.PI, Math.PI / 2, true); g.lineTo(gr[0], ty - 0 + 9);
  g.arc(gr[0], gr[1], 9, Math.PI / 2, 0, true); g.lineTo(b[0], b[1]); g.stroke();
  g.strokeStyle = 'rgba(255,200,150,.12)'; g.lineWidth = 1;
  g.beginPath(); g.moveTo(gl[0], ty + 7.5); g.lineTo(gr[0], ty + 7.5); g.stroke();
  drawReel(g, DECK.L.x, DECK.L.y, rs, DECK.angL);  // dopo il nastro: le flange lo coprono
  drawReel(g, DECK.R.x, DECK.R.y, rt, DECK.angR);
  // guide, capstan e rullo pressore
  for (const p of [gl, gr]) {
    const rg = g.createRadialGradient(p[0] - 3, p[1] - 3, 1, p[0], p[1], 10); rg.addColorStop(0, '#f4f5f6'); rg.addColorStop(1, '#6d7278');
    g.fillStyle = rg; g.beginPath(); g.arc(p[0], p[1], 8, 0, 2 * Math.PI); g.fill();
    g.fillStyle = '#1c1d21'; g.beginPath(); g.arc(p[0], p[1], 2.2, 0, 2 * Math.PI); g.fill();
  }
  g.fillStyle = '#0d0e10'; g.beginPath(); g.arc(790, 264, 13, 0, 2 * Math.PI); g.fill();
  g.strokeStyle = '#2c2e33'; g.lineWidth = 2; g.beginPath(); g.arc(790, 264, 9, 0, 2 * Math.PI); g.stroke();
  g.fillStyle = '#8e9297'; g.beginPath(); g.arc(790 + 6 * Math.cos(DECK.pinch), 264 + 6 * Math.sin(DECK.pinch), 1.6, 0, 2 * Math.PI); g.fill();
  const cg = g.createRadialGradient(788, 282, 0.5, 790, 284, 5); cg.addColorStop(0, '#ffffff'); cg.addColorStop(1, '#7d8288');
  g.fillStyle = cg; g.beginPath(); g.arc(790, 284, 4.5, 0, 2 * Math.PI); g.fill();
  // lancette dei VU (balistica di 300 ms) e spia SAT
  DECK.vuBox.forEach((bx, k) => {
    const st = DECK.vu[k];
    // GR: la lancetta parte da 0 VU e scende con la riduzione (sinistra nastro, destra compressore)
    const db = UI.vu === 'gr' ? -(k ? (V.compOn > 0.5 ? grShow : 0) : tapeShow)
      : UI.vu === 'out' ? (METERS.outVu ? METERS.outVu[k] + 21.01 : -40) : (METERS.tapeVu ? METERS.tapeVu[k] : -40);
    const target = Math.max(-0.08, Math.min(1.08, VU_LIN(Math.max(-30, db))));
    st.pos += (target - st.pos) * Math.min(1, dt / 0.3);
    const { r, cx, cy, span } = vuGeom(bx), an = -Math.PI / 2 - span + 2 * span * st.pos;
    g.save(); roundRect(g, bx.x, bx.y, bx.w, bx.h, 4); g.clip();
    g.strokeStyle = 'rgba(0,0,0,.22)'; g.lineWidth = 2;
    g.beginPath(); g.moveTo(cx + 2 + 40 * Math.cos(an), cy + 3 + 40 * Math.sin(an)); g.lineTo(cx + 2 + (r - 10) * Math.cos(an), cy + 3 + (r - 10) * Math.sin(an)); g.stroke();
    g.strokeStyle = '#141414'; g.lineWidth = 1.6;
    g.beginPath(); g.moveTo(cx + 40 * Math.cos(an), cy + 40 * Math.sin(an)); g.lineTo(cx + (r - 10) * Math.cos(an), cy + (r - 10) * Math.sin(an)); g.stroke();
    // spia SAT: si accende quando il nastro comprime piu' di 1 dB (tenuta 300 ms)
    if (METERS.tapeGr > 1) st.sat = 0.3; else st.sat = Math.max(0, st.sat - dt);
    g.fillStyle = st.sat > 0 ? '#ff4a2e' : '#6b2a1a';
    g.beginPath(); g.arc(bx.x + 34, bx.y + bx.h - 11, 3.4, 0, 2 * Math.PI); g.fill();
    if (st.sat > 0) { g.fillStyle = 'rgba(255,74,46,.35)'; g.beginPath(); g.arc(bx.x + 34, bx.y + bx.h - 11, 8, 0, 2 * Math.PI); g.fill(); }
    // vetro
    const gl2 = g.createLinearGradient(0, bx.y, 0, bx.y + bx.h); gl2.addColorStop(0, 'rgba(255,255,255,.35)'); gl2.addColorStop(0.4, 'rgba(255,255,255,0)');
    g.fillStyle = gl2; g.fillRect(bx.x, bx.y, bx.w, bx.h);
    g.restore();
  });
}

// ---------------------------------------------------------------- misure
const METERS = { inPeakDb: -240, outPeakDb: -240, outRmsDb: -240, tapeVu: [-40, -40], outVu: [-60, -60], compGr: 0, tapeGr: 0, latency: 144, sr: 48000, overload: false, locked: false };
let grShow = 0, tapeShow = 0;
function showMeters(dt) {
  const ov = document.getElementById('ovlLed');
  if (METERS.overload) { ov.classList.add('on'); clearTimeout(ov._t); ov._t = setTimeout(() => ov.classList.remove('on'), 600); }
  grShow = Math.max(METERS.compGr || 0, grShow - dt * 25);
  tapeShow = Math.max(METERS.tapeGr || 0, tapeShow - dt * 25);
  document.querySelectorAll('.gr .grl i').forEach((s, i) => s.classList.toggle('on', V.compOn > 0.5 && grShow >= GR_STEPS[i] - 0.25));
  const now = performance.now();
  document.querySelectorAll('.lrow2').forEach((rw, k) => {
    const L = k ? LV.out : LV.in, db = k ? METERS.outPeakDb : METERS.inPeakDb;
    L.v = db > L.v ? db : L.v - 0.6;  // ricaduta di circa 36 dB/s
    if (db >= L.hold || now - L.t > 1500) { L.hold = db; L.t = now; }
    const hi = L.hold;
    rw.querySelectorAll('i').forEach((s, i) => { s.classList.toggle('on', LV_DB(i) <= L.v); s.classList.toggle('hold', i > 0 && LV_DB(i) <= hi && LV_DB(i + 1) > hi && LV_DB(i) > L.v); });
    rw.querySelector('em').textContent = hi < -89 ? '-inf' : (hi > 0 ? '+' : '') + hi.toFixed(1);
  });
}

let last = performance.now();
function frame(t) {
  requestAnimationFrame(frame);  // prima di tutto: il ciclo continua anche se una vista da' errore
  const dt = Math.min(0.1, Math.max(0, (t - last) / 1000)); last = t;
  if (!H.plugin) { fakeMeters(t / 1000); scopePush(...demoAudio(dt, V)); }
  deckDraw(dt, t / 1000); showMeters(dt); meterRow(dt);
  if (UI.scope) scDraw();
}
function fakeMeters(s) {  // prova nel browser: una frase musicale finta
  const beat = Math.pow(Math.max(0, Math.sin(s * Math.PI * 2 * 1.1)), 6), body = 0.5 + 0.5 * Math.sin(s * 0.7);
  const lv = -8 + 6 * beat + 3 * body + V.input + V.drive;
  METERS.tapeVu = [lv, lv - 1.2 + Math.sin(s * 3)];
  METERS.tapeGr = Math.max(0, (lv - 6) * 0.4);
  METERS.inPeakDb = -14 + 6 * beat + 3 * body + V.input;
  METERS.compGr = V.compOn > 0.5 ? Math.max(0, (METERS.inPeakDb - V.compThresh) * (1 - 1 / V.compRatio)) : 0;
  METERS.outPeakDb = METERS.inPeakDb + V.output - METERS.compGr;
  METERS.outVu = [METERS.outPeakDb - 6, METERS.outPeakDb - 7];
}

// ---------------------------------------------------------------- riga dei meter (come la riga bassa di HOMER e SISSY)
// TAPE vs IN: quanto il nastro alza o abbassa ogni banda rispetto all'ingresso (bump dei bassi, perdita degli acuti),
// dagli stessi campioni dello scope; SATURATION: compressione del nastro, riduzione del compressore, picco d'uscita;
// CORRELATION, BALANCE e WIDTH dell'uscita; READOUT: guadagno automatico, latenza, velocita'; TAPE COUNTER.
const BANDS = [['LOW', 20, 200], ['MID', 200, 2000], ['HIGH', 2000, 8000], ['AIR', 8000, 20000]];
const MR = { band: [0, 0, 0, 0], t: 0, width: 0, count: 0 };
const BAR_SPEC = { barTape: [0, 12, 9], barComp: [0, 20, 15], barHead: [-30, 0, -1] };  // da, a, rosso da
function buildMeterRow() {
  const lad = document.getElementById('ladder');
  BANDS.forEach(([n]) => {
    const c = el('div', 'col');
    for (let i = 0; i < 11; i++) c.append(el('i', i === 5 ? 'z' : i < 5 ? 'dn' : ''));
    c.append(el('b', '', n)); lad.append(c);
  });
  for (const id in BAR_SPEC) {
    const [a, b, r] = BAR_SPEC[id], sg = document.querySelector('#' + id + ' .hseg');
    for (let i = 0; i < 30; i++) sg.append(el('i', a + (b - a) * (i + 1) / 30 > r ? 'r' : ''));
  }
  const cn = document.getElementById('counter');
  for (const c of '0000:00') cn.append(el('span', c === ':' ? 'sep' : '', c));
  document.getElementById('counterReset').onclick = () => { MR.count = 0; };
  for (const [sel, id] of [['#ladder', 'mTape'], ['#barTape', 'mSat'], ['#barComp', 'gr'], ['#barHead', 'mPeak'], ['.corr', 'mCorr'],
    ['#balRead', 'mCorr'], ['#widthRead', 'mCorr'], ['#matchRead', 'autoGain'], ['#latRead', 'mLat'], ['#ipsRead', 'speed'], ['#counter', 'mCount'], ['#counterReset', 'mCount']])
    hover(document.querySelector(sel), id);
}
function bandAnalysis() {  // FFT dell'ingresso e dell'uscita (ultimi 2048 campioni, finestra di Hann), energia per banda
  if (SC.filled < SC.N) return null;
  const N = SC.N, res = { i: [0, 0, 0, 0], o: [0, 0, 0, 0] }, re = new Float32Array(N), im = new Float32Array(N);
  let mm = 0, ss = 0;
  for (const side of ['i', 'o']) {
    const L = SC.ring[side + 'l'], R = SC.ring[side + 'r'];
    for (let k = 0; k < N; k++) { const p = (SC.pos + k) % N; re[k] = 0.5 * (L[p] + R[p]) * SC.win[k]; im[k] = 0;
      if (side === 'o') { const m = L[p] + R[p], d = L[p] - R[p]; mm += m * m; ss += d * d; } }
    fft(re, im);
    BANDS.forEach(([, f0, f1], b) => {
      const k0 = Math.max(1, Math.round(f0 * N / SC.sr)), k1 = Math.min(N / 2 - 1, Math.round(f1 * N / SC.sr));
      let e = 0; for (let k = k0; k <= k1; k++) e += re[k] * re[k] + im[k] * im[k];
      res[side][b] = e;
    });
  }
  res.width = mm + ss > 1e-12 ? ss / (mm + ss) : 0;
  return res;
}
function meterRow(dt) {
  // TAPE vs IN, dieci volte al secondo, con una media che segue in circa 300 ms
  MR.t += dt;
  if (MR.t >= 0.1) {
    MR.t = 0;
    const a = bandAnalysis();
    if (a) {
      for (let b = 0; b < 4; b++) {
        const d = a.i[b] > 1e-9 && a.o[b] > 1e-9 ? 10 * Math.log10(a.o[b] / a.i[b]) : 0;
        MR.band[b] += (Math.max(-12, Math.min(12, d)) - MR.band[b]) * 0.3;
      }
      MR.width += (a.width * 100 - MR.width) * 0.3;
    }
  }
  document.querySelectorAll('#ladder .col').forEach((c, b) => {
    const v = MR.band[b], n = Math.round(Math.min(5, Math.abs(v) / 1.2));  // un LED ogni 1,2 dB, fino a 6 dB
    c.querySelectorAll('i').forEach((led, i) => led.classList.toggle('on', i === 5 || (v > 0 ? i > 5 && i <= 5 + n : i < 5 && i >= 5 - n)));
  });
  const bars = { barTape: tapeShow, barComp: V.compOn > 0.5 ? grShow : 0, barHead: LV.out.hold };
  for (const id in bars) {
    const [a, b] = BAR_SPEC[id], v = bars[id], q = (v - a) / (b - a) * 30;
    document.querySelectorAll('#' + id + ' .hseg i').forEach((led, i) => led.classList.toggle('on', i < q));
    document.querySelector('#' + id + ' em').textContent = id === 'barHead' ? (v < -89 ? '-inf' : (v > 0 ? '+' : '') + v.toFixed(1)) : v.toFixed(1);
  }
  const c = SC.last.corr, d = document.getElementById('corrDot');
  d.style.left = (5 + (Math.max(-1, Math.min(1, c)) + 1) / 2 * 90) + '%'; d.classList.toggle('bad', c < 0);
  const bal = SC.last.bal;
  document.getElementById('balRead').textContent = 'BALANCE ' + (Math.abs(bal) < 0.05 ? '0.0' : (bal > 0 ? 'R ' : 'L ') + Math.abs(bal).toFixed(1)) + ' dB';
  document.getElementById('widthRead').textContent = 'WIDTH ' + MR.width.toFixed(0) + ' %';
  document.getElementById('matchRead').textContent = 'AUTO GAIN ' + (V.autoGain > 0.5 ? (V.drive > 0 ? '-' : V.drive < 0 ? '+' : '') + Math.abs(V.drive).toFixed(1) + ' dB' : 'OFF');
  document.getElementById('latRead').textContent = T('LATENCY ', 'LATENZA ') + ((H.plugin && METERS.sr ? METERS.latency / METERS.sr : 144 / 48000) * 1000).toFixed(1) + ' ms';
  document.getElementById('ipsRead').textContent = ipsText(curIps()) + ' IPS · ' + TAPES[V.tapeType];
  // contatore: avanza con il nastro (le bobine girano), in minuti e secondi di nastro
  MR.count += dt * DECK.spin;
  const sec = Math.floor(MR.count), txt = String(Math.floor(sec / 60) % 10000).padStart(4, '0') + ':' + String(sec % 60).padStart(2, '0');
  document.querySelectorAll('#counter span').forEach((sp, i) => { if (sp.textContent !== txt[i]) sp.textContent = txt[i]; });
}

// ---------------------------------------------------------------- eventi del plugin
H.onEvent(ev => {
  if (!ev || !ev.type) return;
  if (ev.type === 'params') { for (const k in ev.values) if (P[k]) setParam(k, ev.values[k], false); }
  else if (ev.type === 'meters') Object.assign(METERS, ev.m);
  else if (ev.type === 'audio') scopePush(ev.il, ev.ir, ev.ol, ev.or, ev.sr);
  else if (ev.type === 'ui' && ev.data) {
    Object.assign(UI, ev.data);
    UI.preset = UI.preset || 'Init'; UI.vu = ['out', 'gr'].includes(UI.vu) ? UI.vu : 'tape';
    showPresetName(); refreshSlots(); refreshVuSel(); applyScopeUi(); DECK.dirty = true;
  } else if (ev.type === 'layout') { Object.assign(IO, ev); showIo(); }
});

// ---------------------------------------------------------------- formato e ordine dei canali (protocollo multicanale)
// Dentro NASTRO l'ordine e' SMPTE/ITU; IN e OUT dicono in che ordine arrivano e devono uscire i canali.
const IO = { key: 'stereo', channels: 2, inOrder: 'smpte', outOrder: 'smpte',
  orders: [{ key: 'smpte', name: 'SMPTE / ITU' }, { key: 'film', name: 'Film / Pro Tools' }, { key: 'dts', name: 'DTS' }, { key: 'aac', name: 'AAC / MPEG' }] };
const ORDER_SEQ = {
  smpte: ['L R C LFE Ls Rs', 'L R C LFE Ls Rs Lrs Rrs'], film: ['L C R Ls Rs LFE', 'L C R Ls Rs Lrs Rrs LFE'],
  dts: ['L R Ls Rs C LFE', 'L R Ls Rs C LFE Lrs Rrs'], aac: ['C L R Ls Rs LFE', 'C L R Ls Rs Lrs Rrs LFE'] };
const ORDER_SHORT = { smpte: 'SMPTE', film: 'FILM', dts: 'DTS', aac: 'AAC' };
function showIo() {
  const multi = [6, 8, 12].includes(IO.channels);
  const b = document.getElementById('ioBtn');
  b.textContent = multi ? `IN ${ORDER_SHORT[IO.inOrder] || 'SMPTE'} · OUT ${ORDER_SHORT[IO.outOrder] || 'SMPTE'}` : 'I/O ' + (IO.channels === 1 ? 'MONO' : IO.channels === 2 ? 'STEREO' : IO.channels + ' CH');
  b.classList.toggle('on', multi && (IO.inOrder !== 'smpte' || IO.outOrder !== 'smpte'));
  b.title = T('Multichannel format: channel order at the input and at the output (5.1, 7.1, 7.1.4)', 'Formato multicanale: ordine dei canali in ingresso e in uscita (5.1, 7.1, 7.1.4)');
}
function ioMenu(e) {
  closeMenus();
  const m = el('div', 'menu io');
  const multi = [6, 8, 12].includes(IO.channels);
  m.append(el('div', 'mh', T('Channels: ', 'Canali: ') + IO.channels + ' · ' + String(IO.key).toUpperCase()));
  if (!multi) m.append(el('div', 'mempty', T('The channel order matters with 5.1, 7.1 and 7.1.4 tracks. Mono, stereo and quad need no choice.',
    'L\'ordine dei canali conta con tracce 5.1, 7.1 e 7.1.4. Mono, stereo e quad non richiedono scelte.')));
  const seq = k => ORDER_SEQ[k][IO.channels === 6 ? 0 : 1] + (IO.channels === 12 ? ' Ltf Rtf Ltr Rtr' : '');
  const cols = el('div', 'iocols'); m.append(cols);
  for (const [side, label] of [['inOrder', T('INPUT order', 'Ordine INGRESSO')], ['outOrder', T('OUTPUT order', 'Ordine USCITA')]]) {
    const col = el('div', 'iocol'); cols.append(col);
    col.append(el('div', 'mh', label));
    for (const o of IO.orders) {
      const it = el('div', 'mi' + (IO[side] === o.key ? ' cur' : '') + (multi ? '' : ' dis'), `${IO[side] === o.key ? '● ' : ''}${o.name}<small>${multi ? seq(o.key) : ''}</small>`);
      if (multi) it.onclick = () => { IO[side] = o.key; showIo(); send({ type: 'order', in: IO.inOrder, out: IO.outOrder }); closeMenus(); };
      col.append(it);
    }
  }
  const r = e.currentTarget.getBoundingClientRect();
  placeAt(m, r.left, r.top - 8);
  m.style.top = Math.max(6, r.top - m.offsetHeight - 6) + 'px';
}
document.getElementById('ioBtn').onclick = ioMenu;

// ---------------------------------------------------------------- scala: il pannello sta sempre intero nella finestra
function fit() {
  const st = document.getElementById('stage');
  const s = Math.min(st.clientWidth / 1378, st.clientHeight / (UI.scope ? 1182 : 944));
  document.getElementById('rack').style.transform = `translate(-50%, -50%) scale(${s})`;
}
window.addEventListener('resize', fit);
if (window.ResizeObserver) new ResizeObserver(fit).observe(document.getElementById('stage'));
document.addEventListener('keydown', e => {
  if (e.target.tagName === 'INPUT') return;
  if (e.key === ' ' || e.key === 'b') { e.preventDefault(); gesture('active', () => setParam('active', V.active > 0.5 ? 0 : 1, true)); }
});

// ---------------------------------------------------------------- unita' NASTRO SCOPE (si chiude per un pannello piu' piccolo)
let SCOPE = null;
function applyScopeUi() {
  if (!SCOPE) return;
  document.getElementById('rack').classList.toggle('noscope', !UI.scope);
  document.getElementById('scopeBtn').classList.toggle('on', !!UI.scope);
  SCOPE.setView(UI.scopeView || 'spectro'); SCOPE.setSrc(UI.scopeSrc || 'out');
  fit();
}
function buildScope() {
  SCOPE = scBuild();
  document.getElementById('scopeBtn').onclick = () => { UI.scope = !UI.scope; applyScopeUi(); saveUi(); };
  hover(document.getElementById('scopeSel'), 'scopeView'); hover(document.getElementById('scopeSrc'), 'scopeSrc');
  applyScopeUi();
}

function applyLang() {
  document.querySelectorAll('.mbtn').forEach((b, i) => b.title = T('Memory ', 'Memoria ') + 'ABCD'[i] + T(': saved automatically when you switch', ': si salva da sola quando passi a un\'altra'));
  document.getElementById('presetName').title = T('Presets: click for the menu, save your own', 'Preset: clic per il menu, salva i tuoi');
  document.querySelector('.mname').title = T('Choose the tape machine', 'Scegli il registratore');
  document.getElementById('scopeBtn').title = T('Show or hide the NASTRO SCOPE unit: stereo, waveform, spectrogram, sonogram', 'Mostra o nasconde l\'unità NASTRO SCOPE: stereo, forma d\'onda, spettrogramma, sonogramma');
  const lb = document.getElementById('langBtn');
  lb.innerHTML = `<b class="${IT ? '' : 'on'}">EN</b> <b class="${IT ? 'on' : ''}">IT</b>`;
  lb.title = T('Language of help and menus', 'Lingua di aiuto e menu');
  document.documentElement.lang = IT ? 'it' : 'en';
  closeMenus(); showHelp(null); showIo();
}
async function loadLang() { const l = await store('lang'); IT = l === 'it'; applyLang(); }
document.getElementById('langBtn').onclick = () => { IT = !IT; storeSet('lang', IT ? 'it' : 'en'); applyLang(); };

build();
buildScope();
applyLang();
loadLang();
fit();
loadUserPresets();
requestAnimationFrame(frame);
