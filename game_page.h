// Página web de los juegos (HTML + JS), servida desde la memoria flash.
#pragma once

const char GAME_PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Juegos en familia</title>
<style>
  * { box-sizing: border-box; }
  body { margin: 0; font-family: system-ui, sans-serif; background: #f4f1ea; color: #222; }
  main { max-width: 520px; margin: 0 auto; padding: 16px; }
  h1 { font-size: 1.4rem; margin: 4px 0 12px; }
  h2 { font-size: 1.15rem; margin: 0 0 8px; }
  .card { background: #fff; border-radius: 14px; padding: 16px; margin-bottom: 14px;
          box-shadow: 0 1px 3px rgba(0,0,0,.08); }
  button { font: inherit; border: 0; border-radius: 10px; padding: 12px 16px; cursor: pointer;
           background: #2f6fde; color: #fff; touch-action: manipulation; }
  button:disabled { opacity: .5; cursor: default; }
  button.alt { background: #e4e0d6; color: #222; }
  input { font: inherit; width: 100%; padding: 12px; border: 1px solid #ccc; border-radius: 10px; }
  .row { display: flex; gap: 8px; }
  .row > * { flex: 1; }
  .grid2 { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; }
  .big { font-size: 2.2rem; font-weight: 700; text-align: center; margin: 10px 0; }
  .muted { color: #666; font-size: .9rem; }
  .msg { min-height: 1.4em; margin-top: 8px; font-weight: 600; }
  .ok { color: #1d8a3a; } .bad { color: #c0392b; }
  .hidden { display: none !important; }
  table { width: 100%; border-collapse: collapse; }
  td, th { padding: 6px 4px; text-align: left; border-bottom: 1px solid #eee; }
  th:not(:first-child), td:not(:first-child) { text-align: right; }
  tr.me td { font-weight: 700; }
  .menu-list { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; }
  .menu-list button { text-align: left; padding: 12px; }
  .menu-list small { display: block; opacity: .85; font-size: .78rem; margin-top: 2px; }
  #refTap { width: 100%; height: 42vh; border-radius: 16px; font-size: 1.6rem; font-weight: 700; background: #c0392b; }
  #refTap.go { background: #1d8a3a; } #refTap.idle { background: #888; }
  #morseLight { width: 120px; height: 120px; border-radius: 50%; margin: 10px auto; background: #333;
                transition: background .03s; }
  #morseLight.on { background: #ffd23f; box-shadow: 0 0 40px #ffd23f; }
  .morse-table { display: grid; grid-template-columns: repeat(4, 1fr); gap: 4px; font-family: monospace; font-size: .95rem; }
  .log { list-style: none; padding: 0; margin: 8px 0 0; }
  .log li { padding: 4px 0; border-bottom: 1px solid #eee; }
  .board { display: grid; grid-template-columns: repeat(3, 1fr); gap: 6px; margin: 10px 0; }
  .board button { height: 84px; font-size: 2.4rem; font-weight: 700; background: #eef1f7; color: #222; }
  .board button.win { background: #bfe8c9; }
  .board button:disabled { opacity: 1; }
  .opts { display: grid; gap: 8px; }
  .opts button { text-align: left; background: #eef1f7; color: #222; }
  .opts button.picked { outline: 3px solid #2f6fde; }
  .opts button.right { background: #bfe8c9; }
  .opts button.wrong { background: #f5c6c0; }
  .pads { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; margin: 10px 0; }
  .pads button { height: 120px; opacity: .55; }
  .pads button.lit { opacity: 1; box-shadow: 0 0 24px rgba(0,0,0,.35); }
  #esqCanvas { width: 100%; max-width: 360px; aspect-ratio: 3 / 4; display: block; margin: 8px auto;
               background: #1e2533; border-radius: 12px; touch-action: none; }
</style>
</head>
<body>
<main>
  <h1>Juegos en familia</h1>

  <section id="join" class="card hidden">
    <p>¿Cómo te llamas?</p>
    <div class="row">
      <input id="name" maxlength="16" autocomplete="off" placeholder="Tu nombre">
      <button id="joinBtn" style="flex:0">Entrar</button>
    </div>
    <div id="joinMsg" class="msg bad"></div>
  </section>

  <section id="menu" class="card hidden">
    <p>Elige un juego (cambia para todos):</p>
    <div id="menuList" class="menu-list"></div>
    <h2 style="margin-top:16px">Récords</h2>
    <div id="records" class="muted"></div>
  </section>

  <!-- Apodos -->
  <section id="g-familia" class="card hidden">
    <h2>Apodos</h2>
    <div class="muted" id="famInfo"></div>
    <div class="big" id="famNick"></div>
    <div id="famAsk">
      <p class="muted">Escribe su nombre completo. El primero que acierte gana un punto.</p>
      <form id="famForm" class="row">
        <input id="famInput" autocomplete="off" placeholder="Nombre completo">
        <button style="flex:0">Enviar</button>
      </form>
    </div>
    <div id="famReveal" class="big" style="font-size:1.2rem"></div>
    <div id="famMsg" class="msg"></div>
  </section>

  <!-- Reflejos -->
  <section id="g-reflejos" class="card hidden">
    <h2>Reflejos</h2>
    <p class="muted">Toca en cuanto se ponga verde. Si tocas antes, quedas fuera de la ronda.</p>
    <button id="refTap" class="idle">Esperando…</button>
    <div id="refMsg" class="msg"></div>
    <button id="refStart" style="width:100%;margin-top:8px">Nueva ronda</button>
  </section>

  <!-- Morse -->
  <section id="g-morse" class="card hidden">
    <h2>Morse</h2>
    <div class="muted" id="morInfo"></div>
    <p class="muted">Mira el LED de la placa o esta luz: ¿qué letra es? Punto = destello corto, raya = destello largo.</p>
    <div id="morseLight"></div>
    <div class="big" id="morHint" style="font-family:monospace;letter-spacing:6px"></div>
    <form id="morForm" class="row">
      <input id="morInput" maxlength="1" autocomplete="off" placeholder="Letra">
      <button style="flex:0">Enviar</button>
    </form>
    <div id="morMsg" class="msg"></div>
    <div class="row" style="margin-top:8px">
      <button class="alt" id="morSound">Sonido: no</button>
      <button class="alt" id="morHintBtn">Ver puntos y rayas</button>
      <button class="alt" id="morTableBtn">Chuleta</button>
    </div>
    <div id="morTable" class="morse-table hidden" style="margin-top:10px"></div>
  </section>

  <!-- Adivina el número -->
  <section id="g-numero" class="card hidden">
    <h2>Adivina el número</h2>
    <p class="muted">Estoy pensando un número del 1 al 100. Todos ven las pistas.</p>
    <div class="big" id="numRange"></div>
    <form id="numForm" class="row">
      <input id="numInput" type="number" min="1" max="100" inputmode="numeric" placeholder="Tu número">
      <button style="flex:0">Probar</button>
    </form>
    <div id="numMsg" class="msg"></div>
    <ul id="numLog" class="log"></ul>
  </section>

  <!-- Tres en raya -->
  <section id="g-tres" class="card hidden">
    <h2>Tres en raya</h2>
    <div class="grid2" id="tresSeats"></div>
    <div class="board" id="tresBoard"></div>
    <div id="tresStatus" class="msg"></div>
    <div class="row">
      <button id="tresNew" class="hidden">Nueva partida</button>
      <button id="tresLeave" class="alt hidden">Levantarme</button>
    </div>
  </section>

  <!-- Preguntas -->
  <section id="g-trivia" class="card hidden">
    <h2>Preguntas</h2>
    <div class="muted" id="trivInfo"></div>
    <p id="trivQ" style="font-size:1.2rem;font-weight:600"></p>
    <div class="opts" id="trivOpts"></div>
    <div id="trivMsg" class="msg"></div>
  </section>

  <!-- Melodía -->
  <section id="g-melodia" class="card hidden">
    <h2>Adivina la melodía</h2>
    <div class="muted" id="melInfo"></div>
    <button id="melPlay" style="width:100%;margin:10px 0">▶ Escuchar</button>
    <div class="opts" id="melOpts"></div>
    <div id="melMsg" class="msg"></div>
  </section>

  <!-- Simón -->
  <section id="g-simon" class="card hidden">
    <h2>Simón</h2>
    <p class="muted">Repite la secuencia de colores. Cada ronda se alarga. Cada uno juega en su móvil.</p>
    <div class="pads" id="simPads"></div>
    <div class="row"><div class="big" id="simLevel" style="font-size:1.3rem">Nivel 0</div>
      <button id="simStart">Empezar</button></div>
    <div id="simMsg" class="msg"></div>
    <div class="muted" id="simRecord"></div>
  </section>

  <!-- Esquivar -->
  <section id="g-esquivar" class="card hidden">
    <h2>Esquivar</h2>
    <p class="muted">Mueve el cuadrado con el dedo (o las flechas) y esquiva lo que cae. Cada uno juega en su móvil.</p>
    <canvas id="esqCanvas" width="300" height="400"></canvas>
    <div class="row"><div class="big" id="esqScore" style="font-size:1.3rem">0 puntos</div>
      <button id="esqStart">Empezar</button></div>
    <div id="esqMsg" class="msg"></div>
    <div class="muted" id="esqRecord"></div>
  </section>

  <section id="scores" class="card hidden">
    <table>
      <thead><tr><th>Jugador</th><th id="colGame">Este juego</th><th>Total</th></tr></thead>
      <tbody id="scoreBody"></tbody>
    </table>
    <div class="row" style="margin-top:12px">
      <button class="alt" data-mode="menu">Menú</button>
      <button class="alt" id="resetBtn">Puntos a cero</button>
    </div>
  </section>
</main>
<script>
const GAMES = [
  { id: 'familia',  title: 'Apodos',           desc: 'Nombre completo del familiar' },
  { id: 'reflejos', title: 'Reflejos',         desc: 'El más rápido gana' },
  { id: 'morse',    title: 'Morse',            desc: 'Adivina la letra del LED' },
  { id: 'numero',   title: 'Adivina el número', desc: 'Del 1 al 100' },
  { id: 'tres',     title: 'Tres en raya',     desc: 'Dos juegan, todos miran' },
  { id: 'trivia',   title: 'Preguntas',        desc: 'Cultura general' },
  { id: 'melodia',  title: 'Adivina la melodía', desc: 'Escucha y elige' },
  { id: 'simon',    title: 'Simón',            desc: 'Memoria, en tu móvil', solo: true },
  { id: 'esquivar', title: 'Esquivar',         desc: 'Arcade, en tu móvil', solo: true },
];
const $ = id => document.getElementById(id);
const el = (tag, text, cls) => { const e = document.createElement(tag); if (text != null) e.textContent = text; if (cls) e.className = cls; return e; };
let myId = localStorage.getItem('pid');
if (!myId) { myId = Math.random().toString(36).slice(2, 12); localStorage.setItem('pid', myId); }
let st = null, autoJoined = false;
const lastRound = {};
function newRound(id, round) { if (lastRound[id] === round) return false; lastRound[id] = round; return true; }

function post(path, data) {
  const body = new URLSearchParams(Object.assign({ id: myId }, data || {}));
  return fetch(path, { method: 'POST', body }).then(r => r.json()).catch(() => ({ ok: false, msg: 'Sin conexión' }));
}
function show(id, on) { $(id).classList.toggle('hidden', !on); }
function msg(id, text, ok) { const e = $(id); e.textContent = text || ''; e.className = 'msg ' + (ok ? 'ok' : 'bad'); }

// ---------- Sonido ----------
let actx = null;
function audio() {
  if (!actx) actx = new (window.AudioContext || window.webkitAudioContext)();
  if (actx.state === 'suspended') actx.resume();
  return actx;
}
function tone(freq, start, dur, type, vol) {
  const a = audio(), o = a.createOscillator(), g = a.createGain();
  vol = vol || 0.2;
  o.type = type || 'triangle';
  o.frequency.value = freq;
  g.gain.setValueAtTime(0, start);
  g.gain.linearRampToValueAtTime(vol, start + 0.01);
  g.gain.setValueAtTime(vol, start + Math.max(0.02, dur - 0.04));
  g.gain.linearRampToValueAtTime(0, start + dur);
  o.connect(g).connect(a.destination);
  o.start(start);
  o.stop(start + dur + 0.02);
}
function noteFreq(n) {
  const m = /^([A-G])(#?)(\d)$/.exec(n);
  if (!m) return 0;
  const semis = { C: 0, D: 2, E: 4, F: 5, G: 7, A: 9, B: 11 }[m[1]] + (m[2] ? 1 : 0);
  return 440 * Math.pow(2, ((+m[3] + 1) * 12 + semis - 69) / 12);
}
function playMelody(notes, bpm) {
  const a = audio(), beat = 60 / bpm;
  let t = a.currentTime + 0.1;
  notes.trim().split(/\s+/).forEach(tok => {
    const [n, d] = tok.split(':');
    const dur = parseFloat(d) * beat, f = noteFreq(n);
    if (f) tone(f, t, dur * 0.9);
    t += dur;
  });
}

// ---------- Entrar y menú ----------
function join() {
  const name = $('name').value.trim();
  if (!name) return;
  localStorage.setItem('pname', name);
  post('/api/join', { name }).then(r => { if (!r.ok) msg('joinMsg', r.msg); poll(); });
}
$('joinBtn').onclick = join;
$('name').onkeydown = e => { if (e.key === 'Enter') join(); };
GAMES.forEach(g => {
  const b = el('button', g.title);
  b.appendChild(el('small', g.desc));
  b.dataset.mode = g.id;
  $('menuList').appendChild(b);
});
document.querySelectorAll('[data-mode]').forEach(b => b.onclick = () => post('/api/mode', { m: b.dataset.mode }).then(poll));
$('resetBtn').onclick = () => { if (confirm('¿Poner todos los puntos a cero?')) post('/api/reset'); };

function renderCommon(s) {
  const gi = GAMES.findIndex(g => g.id === s.mode);
  const pointsGame = gi >= 0 && !GAMES[gi].solo;
  show('colGame', pointsGame);
  const rows = s.players.map(p => ({ name: p.name, me: p.me, game: gi >= 0 ? p.pts[gi] : 0, total: p.pts.reduce((a, b) => a + b, 0) }))
    .sort((a, b) => (pointsGame ? b.game - a.game : 0) || b.total - a.total);
  const body = $('scoreBody');
  body.textContent = '';
  rows.forEach(p => {
    const tr = el('tr', null, p.me ? 'me' : '');
    tr.appendChild(el('td', p.name));
    if (pointsGame) tr.appendChild(el('td', p.game));
    tr.appendChild(el('td', p.total));
    body.appendChild(tr);
  });
  const r = s.records, rec = $('records');
  rec.textContent = '';
  const line = (label, v, unit, who) => rec.appendChild(el('div', label + ': ' + (v ? v + unit + ' (' + who + ')' : 'todavía nadie')));
  line('Reflejos más rápido', r.reflejos.value, ' ms', r.reflejos.name);
  line('Simón', r.simon.value, r.simon.value === 1 ? ' nivel' : ' niveles', r.simon.name);
  line('Esquivar', r.esquivar.value, ' puntos', r.esquivar.name);
}

// ---------- Apodos ----------
$('famForm').onsubmit = e => {
  e.preventDefault();
  const text = $('famInput').value;
  if (!text.trim()) return;
  post('/api/familia/answer', { text }).then(r => { msg('famMsg', r.msg, r.ok); if (r.ok) $('famInput').value = ''; });
};
function renderFamilia(g) {
  if (newRound('familia', g.round)) { msg('famMsg', ''); $('famInput').value = ''; }
  $('famNick').textContent = g.nickname || '';
  $('famInfo').textContent = 'Ronda ' + g.round + (g.phase === 'ask' ? ' · quedan ' + g.left + ' s' : '');
  show('famAsk', g.phase === 'ask');
  show('famReveal', g.phase === 'reveal');
  if (g.phase === 'reveal') $('famReveal').textContent = (g.winner ? '¡Ganó ' + g.winner + '! ' : 'Nadie acertó. ') + 'Era: ' + g.answer;
}

// ---------- Reflejos ----------
let refPhase = '', refGoSeen = 0, refG = null;
$('refTap').onclick = () => {
  const g = refG;
  if (!g || g.tapped || g.early) return;
  if (refPhase === 'wait') {
    post('/api/reflejos/tap', { round: g.round, ms: 0 }).then(r => msg('refMsg', r.msg, false));
  } else if (refPhase === 'go') {
    const ms = Math.round(performance.now() - refGoSeen);
    post('/api/reflejos/tap', { round: g.round, ms }).then(r => { if (r.msg) msg('refMsg', 'Tu tiempo: ' + r.msg, true); });
  }
};
$('refStart').onclick = () => post('/api/reflejos/start').then(poll);
function renderReflejos(g) {
  refG = g;
  if (newRound('reflejos', g.round)) msg('refMsg', '');
  if (g.phase === 'go' && refPhase !== 'go') refGoSeen = performance.now();
  refPhase = g.phase;
  const tap = $('refTap');
  tap.className = g.phase === 'go' ? 'go' : g.phase === 'wait' ? '' : 'idle';
  tap.textContent = g.phase === 'go' ? '¡YA!' : g.phase === 'wait' ? 'Espera…' : 'Esperando ronda';
  if (g.phase === 'result')
    msg('refMsg', g.winner ? '¡Ganó ' + g.winner + ' con ' + g.winnerMs + ' ms!' + (g.newRecord ? ' ¡Nuevo récord!' : '') : 'Nadie tocó a tiempo', !!g.winner);
  show('refStart', g.phase === 'idle' || g.phase === 'result');
}

// ---------- Morse ----------
const MORSE = ['.-','-...','-.-.','-..','.','..-.','--.','....','..','.---','-.-','.-..','--','-.','---','.--.','--.-','.-.','...','-','..-','...-','.--','-..-','-.--','--..'];
const pretty = c => c.replace(/\./g, '·').replace(/-/g, '—');
MORSE.forEach((c, i) => $('morTable').appendChild(el('div', String.fromCharCode(65 + i) + ' ' + pretty(c))));
let morG = null, morT0 = 0, morLastCyc = -1, morRaf = 0, morSound = false, morShowHint = false;
const morUnits = c => [...c].reduce((n, s) => n + (s === '-' ? 3 : 1) + 1, 0) + 6;
function morOn(c, u) {
  let pos = 0;
  for (const s of c) { const len = s === '-' ? 3 : 1; if (u < pos + len) return true; pos += len + 1; if (u < pos) return false; }
  return false;
}
function morFrame() {
  const g = morG;
  if (!g || !st || st.mode !== 'morse' || g.phase !== 'ask') { $('morseLight').classList.remove('on'); morRaf = 0; return; }
  const elapsed = performance.now() - morT0, units = morUnits(g.code);
  const cyc = Math.floor(elapsed / (units * g.unit));
  $('morseLight').classList.toggle('on', morOn(g.code, Math.floor(elapsed / g.unit) % units));
  if (morSound && cyc !== morLastCyc) {
    morLastCyc = cyc;
    const a = audio();
    let t = a.currentTime;
    for (const s of g.code) { const len = s === '-' ? 3 : 1; tone(700, t, len * g.unit / 1000, 'sine', 0.15); t += (len + 1) * g.unit / 1000; }
  }
  morRaf = requestAnimationFrame(morFrame);
}
$('morSound').onclick = () => { morSound = !morSound; if (morSound) audio(); morLastCyc = -1; $('morSound').textContent = 'Sonido: ' + (morSound ? 'sí' : 'no'); };
$('morHintBtn').onclick = () => { morShowHint = true; if (morG) renderMorse(morG); };
$('morTableBtn').onclick = () => $('morTable').classList.toggle('hidden');
$('morForm').onsubmit = e => {
  e.preventDefault();
  const text = $('morInput').value;
  if (!text.trim()) return;
  post('/api/morse/answer', { text }).then(r => { msg('morMsg', r.msg, r.ok); $('morInput').value = ''; });
};
function renderMorse(g) {
  morG = g;
  if (newRound('morse', g.round)) { msg('morMsg', ''); morShowHint = false; morT0 = performance.now(); morLastCyc = -1; }
  $('morInfo').textContent = 'Ronda ' + g.round + (g.phase === 'ask' ? ' · quedan ' + g.left + ' s' : '');
  show('morForm', g.phase === 'ask');
  if (g.phase === 'reveal') $('morHint').textContent = (g.winner ? g.winner + ' acertó: ' : 'Era: ') + g.answer + '  ' + pretty(g.code);
  else $('morHint').textContent = morShowHint ? pretty(g.code) : '';
  if (g.phase === 'ask' && !morRaf) morRaf = requestAnimationFrame(morFrame);
}

// ---------- Adivina el número ----------
$('numForm').onsubmit = e => {
  e.preventDefault();
  const v = $('numInput').value;
  if (!v) return;
  post('/api/numero/guess', { v }).then(r => { msg('numMsg', r.msg ? v + ': ' + r.msg : '', r.ok); $('numInput').value = ''; });
};
function renderNumero(g) {
  if (newRound('numero', g.round)) msg('numMsg', '');
  show('numForm', g.phase === 'ask');
  $('numRange').textContent = g.phase === 'reveal' ? '¡' + g.winner + ' lo adivinó! Era ' + g.answer
    : (g.lo === g.hi ? 'Es el ' + g.lo + '…' : 'Entre ' + g.lo + ' y ' + g.hi);
  const ul = $('numLog');
  ul.textContent = '';
  g.log.forEach(x => ul.appendChild(el('li', x.name + ' dijo ' + x.v + ' → ' + (x.cmp > 0 ? 'es mayor' : x.cmp < 0 ? 'es menor' : '¡acertó!'))));
}

// ---------- Tres en raya ----------
for (let i = 0; i < 9; i++) {
  const b = el('button', '');
  b.onclick = () => post('/api/tres/move', { cell: i }).then(r => { if (!r.ok) msg('tresStatus', r.msg); poll(); });
  $('tresBoard').appendChild(b);
}
$('tresNew').onclick = () => post('/api/tres/new').then(poll);
$('tresLeave').onclick = () => post('/api/tres/leave').then(poll);
function renderTres(g) {
  const seats = $('tresSeats');
  seats.textContent = '';
  ['X', 'O'].forEach((m, s) => {
    if (g.seats[s]) seats.appendChild(el('div', m + ': ' + g.seats[s], 'big'));
    else {
      const b = el('button', 'Jugar con ' + m);
      b.disabled = g.mySeat >= 0;
      b.onclick = () => post('/api/tres/sit', { seat: s }).then(poll);
      seats.appendChild(b);
    }
  });
  [...$('tresBoard').children].forEach((b, i) => {
    b.textContent = g.board[i] === ' ' ? '' : g.board[i];
    b.classList.toggle('win', g.line.includes(i));
    b.disabled = !(g.status === 0 && g.mySeat === g.turn && g.board[i] === ' ' && g.seats[0] && g.seats[1]);
  });
  let text, ok = true;
  if (!g.seats[0] || !g.seats[1]) text = 'Faltan jugadores. Elige X u O.';
  else if (g.status === 1) text = '¡Ganó ' + g.seats[g.winSeat] + '!';
  else if (g.status === 2) text = 'Empate';
  else text = (g.mySeat === g.turn ? 'Te toca' : 'Turno de ' + g.seats[g.turn]) + ' (' + (g.turn ? 'O' : 'X') + ')';
  msg('tresStatus', text, ok);
  show('tresNew', g.status !== 0 && g.mySeat >= 0);
  show('tresLeave', g.mySeat >= 0);
}

// ---------- Preguntas ----------
function optionButtons(container, opts, onPick) {
  if (container.children.length !== 4) {
    container.textContent = '';
    for (let i = 0; i < 4; i++) { const b = el('button', ''); b.onclick = () => onPick(i); container.appendChild(b); }
  }
  [...container.children].forEach((b, i) => { b.textContent = opts[i]; b.className = ''; });
  return [...container.children];
}
function renderTrivia(g) {
  if (newRound('trivia', g.round)) msg('trivMsg', '');
  $('trivInfo').textContent = 'Ronda ' + g.round + ' · contestaron ' + g.answered + ' de ' + g.total + (g.phase === 'ask' ? ' · quedan ' + g.left + ' s' : '');
  $('trivQ').textContent = g.question || '';
  const btns = optionButtons($('trivOpts'), g.opts || [], i => post('/api/trivia/answer', { opt: i }).then(r => { msg('trivMsg', r.msg, r.ok); poll(); }));
  btns.forEach((b, i) => {
    b.disabled = g.phase !== 'ask' || g.mine >= 0;
    if (i === g.mine) b.classList.add('picked');
    if (g.phase === 'reveal' && i === g.correct) b.classList.add('right');
    if (g.phase === 'reveal' && i === g.mine && i !== g.correct) b.classList.add('wrong');
  });
  if (g.phase === 'reveal') msg('trivMsg', g.winner ? 'Acertaron: ' + g.winner : 'Nadie acertó', !!g.winner);
}

// ---------- Melodía ----------
let melG = null;
$('melPlay').onclick = () => { if (melG && melG.notes) playMelody(melG.notes, melG.bpm); };
function renderMelodia(g) {
  melG = g;
  if (newRound('melodia', g.round)) msg('melMsg', '');
  $('melInfo').textContent = 'Ronda ' + g.round + (g.phase === 'ask' ? ' · quedan ' + g.left + ' s' : '');
  const btns = optionButtons($('melOpts'), g.opts || [], i => post('/api/melodia/answer', { opt: i }).then(r => { msg('melMsg', r.msg, r.ok); poll(); }));
  btns.forEach((b, i) => {
    b.disabled = g.phase !== 'ask' || g.out;
    if (g.phase === 'reveal' && i === g.correct) b.classList.add('right');
  });
  if (g.phase === 'reveal') msg('melMsg', g.winner ? '¡Ganó ' + g.winner + '!' : 'Nadie acertó', !!g.winner);
  else if (g.out) msg('melMsg', 'Fallaste: espera a la siguiente canción');
}

// ---------- Simón (en cada móvil) ----------
const SIM_COLORS = ['#27ae60', '#c0392b', '#f1c40f', '#2f6fde'];
const SIM_FREQ = [329.63, 261.63, 220.0, 164.81];
const sim = { seq: [], pos: 0, busy: true, playing: false };
SIM_COLORS.forEach((c, i) => {
  const b = el('button', '');
  b.style.background = c;
  b.onclick = () => simPress(i);
  $('simPads').appendChild(b);
});
function simFlash(i, ms) {
  const b = $('simPads').children[i];
  b.classList.add('lit');
  tone(SIM_FREQ[i], audio().currentTime, ms / 1000);
  setTimeout(() => b.classList.remove('lit'), ms);
}
function simShow() {
  sim.busy = true;
  const step = Math.max(250, 600 - sim.seq.length * 20);
  sim.seq.forEach((c, k) => setTimeout(() => simFlash(c, step * 0.7), 500 + k * step));
  setTimeout(() => { sim.busy = false; }, 500 + sim.seq.length * step);
}
function simNext() {
  sim.seq.push(Math.floor(Math.random() * 4));
  sim.pos = 0;
  $('simLevel').textContent = 'Nivel ' + sim.seq.length;
  simShow();
}
function simPress(i) {
  if (!sim.playing || sim.busy) return;
  simFlash(i, 200);
  if (i !== sim.seq[sim.pos]) {
    sim.playing = false;
    tone(110, audio().currentTime + 0.2, 0.6, 'sawtooth', 0.15);
    const score = sim.seq.length - 1, lv = score === 1 ? ' nivel' : ' niveles';
    msg('simMsg', 'Fallaste. Llegaste a ' + score + lv + '.');
    if (score > 0) post('/api/record', { game: 'simon', score }).then(r => { if (r.ok) msg('simMsg', 'Llegaste a ' + score + lv + '. ' + r.msg, true); });
    $('simStart').disabled = false;
    return;
  }
  if (++sim.pos === sim.seq.length) { sim.busy = true; setTimeout(simNext, 700); }
}
$('simStart').onclick = () => {
  audio();
  sim.seq = [];
  sim.playing = true;
  msg('simMsg', '');
  $('simStart').disabled = true;
  simNext();
};
function renderSimon(g, s) {
  const r = s.records.simon;
  $('simRecord').textContent = 'Récord: ' + (r.value ? r.value + (r.value === 1 ? ' nivel (' : ' niveles (') + r.name + ')' : 'todavía nadie');
}

// ---------- Esquivar (en cada móvil) ----------
const esq = { running: false };
const canvas = $('esqCanvas'), ctx = canvas.getContext('2d'), W = 300, H = 400;
function esqPointer(e) {
  const r = canvas.getBoundingClientRect();
  esq.target = (e.clientX - r.left) * (W / r.width);
}
canvas.addEventListener('pointerdown', e => { esqPointer(e); canvas.setPointerCapture(e.pointerId); });
canvas.addEventListener('pointermove', e => { if (e.buttons || e.pointerType === 'touch') esqPointer(e); });
document.addEventListener('keydown', e => {
  if (!esq.running) return;
  if (e.key === 'ArrowLeft') { esq.dir = -1; esq.target = null; e.preventDefault(); }
  if (e.key === 'ArrowRight') { esq.dir = 1; esq.target = null; e.preventDefault(); }
});
document.addEventListener('keyup', e => { if (e.key === 'ArrowLeft' || e.key === 'ArrowRight') esq.dir = 0; });
function esqDraw() {
  ctx.fillStyle = '#1e2533';
  ctx.fillRect(0, 0, W, H);
  ctx.fillStyle = '#e74c3c';
  esq.obs.forEach(o => ctx.fillRect(o.x, o.y, o.w, o.h));
  ctx.fillStyle = '#2ecc71';
  ctx.fillRect(esq.x, H - 34, 30, 18);
}
function esqLoop(ts) {
  if (!esq.running) return;
  const dt = esq.last ? Math.min(3, (ts - esq.last) / 16.67) : 1;
  esq.last = ts;
  esq.t += dt;
  const speed = 2.5 + esq.t / 500;
  if (esq.target != null) {
    const want = esq.target - 15, d = want - esq.x;
    esq.x += Math.sign(d) * Math.min(Math.abs(d), 8 * dt);
  } else esq.x += esq.dir * 6 * dt;
  esq.x = Math.max(0, Math.min(W - 30, esq.x));
  esq.spawn -= dt;
  if (esq.spawn <= 0) {
    const w = 20 + Math.random() * 60;
    esq.obs.push({ x: Math.random() * (W - w), y: -20, w, h: 14 });
    esq.spawn = Math.max(14, 45 - esq.t / 80);
  }
  esq.obs.forEach(o => { o.y += speed * dt; });
  esq.obs = esq.obs.filter(o => o.y < H);
  const px = esq.x, py = H - 34;
  const hit = esq.obs.some(o => o.x < px + 30 && o.x + o.w > px && o.y < py + 18 && o.y + o.h > py);
  const score = Math.floor(esq.t / 6);
  $('esqScore').textContent = score + ' puntos';
  esqDraw();
  if (hit) {
    esq.running = false;
    $('esqStart').disabled = false;
    msg('esqMsg', '¡Choque! ' + score + ' puntos.');
    if (score > 0) post('/api/record', { game: 'esquivar', score }).then(r => { if (r.ok) msg('esqMsg', score + ' puntos. ' + r.msg, true); });
    return;
  }
  requestAnimationFrame(esqLoop);
}
$('esqStart').onclick = () => {
  Object.assign(esq, { running: true, x: W / 2 - 15, target: null, dir: 0, obs: [], t: 0, spawn: 30, last: 0 });
  msg('esqMsg', '');
  $('esqStart').disabled = true;
  requestAnimationFrame(esqLoop);
};
function renderEsquivar(g, s) {
  const r = s.records.esquivar;
  $('esqRecord').textContent = 'Récord: ' + (r.value ? r.value + ' puntos (' + r.name + ')' : 'todavía nadie');
}
esq.obs = []; esq.x = W / 2 - 15; esqDraw();

// ---------- Bucle principal ----------
const RENDER = { familia: renderFamilia, reflejos: renderReflejos, morse: renderMorse, numero: renderNumero,
  tres: renderTres, trivia: renderTrivia, melodia: renderMelodia, simon: renderSimon, esquivar: renderEsquivar };

function render(s) {
  st = s;
  if (!s.joined && !autoJoined) {
    autoJoined = true;
    const saved = localStorage.getItem('pname');
    if (saved && !$('name').value) { $('name').value = saved; join(); }
  }
  show('join', !s.joined);
  show('menu', s.joined && s.mode === 'menu');
  GAMES.forEach(g => show('g-' + g.id, s.joined && s.mode === g.id));
  show('scores', s.joined);
  if (s.mode !== 'esquivar' && esq.running) { esq.running = false; $('esqStart').disabled = false; }
  if (s.mode !== 'simon') { sim.playing = false; $('simStart').disabled = false; }
  renderCommon(s);
  if (s.joined && RENDER[s.mode]) RENDER[s.mode](s.game, s);
}

let timer = null;
function poll() {
  clearTimeout(timer);
  fetch('/api/state?id=' + encodeURIComponent(myId)).then(r => r.json()).then(render).catch(() => {}).finally(() => {
    const fast = st && st.mode === 'reflejos' && (refPhase === 'wait' || refPhase === 'go');
    clearTimeout(timer);
    timer = setTimeout(poll, fast ? 150 : 500);
  });
}
poll();
</script>
</body>
</html>
)HTML";
