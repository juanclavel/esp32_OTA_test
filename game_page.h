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
  .card { background: #fff; border-radius: 14px; padding: 16px; margin-bottom: 14px;
          box-shadow: 0 1px 3px rgba(0,0,0,.08); }
  button { font: inherit; border: 0; border-radius: 10px; padding: 12px 16px; cursor: pointer;
           background: #2f6fde; color: #fff; }
  button.alt { background: #e4e0d6; color: #222; }
  input { font: inherit; width: 100%; padding: 12px; border: 1px solid #ccc; border-radius: 10px; }
  .row { display: flex; gap: 8px; }
  .row > * { flex: 1; }
  .big { font-size: 2.2rem; font-weight: 700; text-align: center; margin: 10px 0; }
  .muted { color: #666; font-size: .9rem; }
  .msg { min-height: 1.4em; margin-top: 8px; font-weight: 600; }
  .ok { color: #1d8a3a; } .bad { color: #c0392b; }
  table { width: 100%; border-collapse: collapse; }
  td, th { padding: 6px 4px; text-align: left; border-bottom: 1px solid #eee; }
  th:not(:first-child), td:not(:first-child) { text-align: right; }
  tr.me td { font-weight: 700; }
  #tap { width: 100%; height: 46vh; border-radius: 16px; font-size: 1.6rem; font-weight: 700;
         background: #c0392b; color: #fff; }
  #tap.go { background: #1d8a3a; }
  #tap.idle { background: #888; }
  .hidden { display: none; }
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
    <div class="row">
      <button data-mode="familia">Apodos</button>
      <button data-mode="reflejos">Reflejos</button>
    </div>
  </section>

  <section id="familia" class="card hidden">
    <div class="muted" id="famInfo"></div>
    <div class="big" id="famNick"></div>
    <div id="famAsk">
      <p class="muted">Escribe su nombre completo. El primero que acierte gana un punto.</p>
      <form id="famForm" class="row">
        <input id="famInput" autocomplete="off" placeholder="Nombre completo">
        <button style="flex:0">Enviar</button>
      </form>
    </div>
    <div id="famReveal" class="hidden"></div>
    <div id="famMsg" class="msg"></div>
  </section>

  <section id="reflejos" class="card hidden">
    <p class="muted">Toca el botón en cuanto se ponga verde. Si tocas antes, quedas fuera de la ronda.</p>
    <button id="tap" class="idle">Esperando…</button>
    <div id="refMsg" class="msg"></div>
    <button id="refStart" class="hidden" style="width:100%;margin-top:8px">Nueva ronda</button>
  </section>

  <section id="scores" class="card hidden">
    <table>
      <thead><tr><th>Jugador</th><th>Apodos</th><th>Reflejos</th><th>Total</th></tr></thead>
      <tbody id="scoreBody"></tbody>
    </table>
    <div class="row" style="margin-top:12px">
      <button class="alt" data-mode="menu">Menú</button>
      <button class="alt" id="resetBtn">Poner puntos a cero</button>
    </div>
  </section>
</main>
<script>
const $ = id => document.getElementById(id);
let myId = localStorage.getItem('pid');
if (!myId) { myId = Math.random().toString(36).slice(2, 12); localStorage.setItem('pid', myId); }
let st = null, autoJoined = false, famRound = -1, refRound = -1, goSeen = 0, refPhase = '';

function post(path, data) {
  const body = new URLSearchParams(Object.assign({ id: myId }, data || {}));
  return fetch(path, { method: 'POST', body }).then(r => r.json()).catch(() => ({ ok: false, msg: 'Sin conexión' }));
}
function show(id, on) { $(id).classList.toggle('hidden', !on); }
function msg(id, text, ok) { const e = $(id); e.textContent = text || ''; e.className = 'msg ' + (ok ? 'ok' : 'bad'); }

function join() {
  const name = $('name').value.trim();
  if (!name) return;
  localStorage.setItem('pname', name);
  post('/api/join', { name }).then(r => { if (!r.ok) msg('joinMsg', r.msg); poll(true); });
}
$('joinBtn').onclick = join;
$('name').onkeydown = e => { if (e.key === 'Enter') join(); };
document.querySelectorAll('[data-mode]').forEach(b => b.onclick = () => post('/api/mode', { m: b.dataset.mode }).then(() => poll(true)));
$('resetBtn').onclick = () => { if (confirm('¿Poner todos los puntos a cero?')) post('/api/reset'); };
$('refStart').onclick = () => post('/api/ref/start').then(() => poll(true));

$('famForm').onsubmit = e => {
  e.preventDefault();
  const text = $('famInput').value;
  if (!text.trim()) return;
  post('/api/answer', { text }).then(r => { msg('famMsg', r.msg, r.ok); if (r.ok) $('famInput').value = ''; });
};

$('tap').onclick = () => {
  if (!st || st.ref.tapped || st.ref.early) return;
  const round = st.ref.round;
  if (refPhase === 'wait') {
    post('/api/tap', { round, ms: 0 }).then(r => msg('refMsg', r.msg, false));
  } else if (refPhase === 'go') {
    const ms = Math.round(performance.now() - goSeen);
    post('/api/tap', { round, ms }).then(r => { if (r.msg) msg('refMsg', 'Tu tiempo: ' + r.msg, true); });
  }
};

function render(s) {
  st = s;
  if (!s.joined && !autoJoined) {
    autoJoined = true;
    const saved = localStorage.getItem('pname');
    if (saved && !$('name').value) { $('name').value = saved; join(); }
  }
  show('join', !s.joined);
  show('menu', s.joined && s.mode === 'menu');
  show('familia', s.joined && s.mode === 'familia');
  show('reflejos', s.joined && s.mode === 'reflejos');
  show('scores', s.joined);

  const rows = s.players.map(p => ({ ...p, total: p.fam + p.ref })).sort((a, b) => b.total - a.total);
  const body = $('scoreBody');
  body.textContent = '';
  rows.forEach(p => {
    const tr = document.createElement('tr');
    if (p.me) tr.className = 'me';
    [p.name, p.fam, p.ref, p.total].forEach(v => { const td = document.createElement('td'); td.textContent = v; tr.appendChild(td); });
    body.appendChild(tr);
  });

  const f = s.fam;
  if (f.round !== famRound) { famRound = f.round; msg('famMsg', ''); $('famInput').value = ''; }
  if (f.count === 0) { $('famNick').textContent = 'Añade familiares en family.h'; }
  else { $('famNick').textContent = f.nickname || ''; }
  $('famInfo').textContent = f.phase === 'ask' ? 'Ronda ' + f.round + ' · quedan ' + f.left + ' s' : 'Ronda ' + f.round;
  show('famAsk', f.phase === 'ask');
  show('famReveal', f.phase === 'reveal');
  if (f.phase === 'reveal') {
    $('famReveal').textContent = (f.winner ? '¡Ganó ' + f.winner + '! ' : 'Nadie acertó. ') + 'Era: ' + f.answer;
  }

  const r = s.ref, tap = $('tap');
  if (r.round !== refRound) { refRound = r.round; msg('refMsg', ''); }
  if (r.phase === 'go' && refPhase !== 'go') goSeen = performance.now();
  refPhase = r.phase;
  tap.className = r.phase === 'go' ? 'go' : r.phase === 'wait' ? '' : 'idle';
  tap.textContent = r.phase === 'go' ? '¡YA!' : r.phase === 'wait' ? 'Espera…' : 'Esperando ronda';
  if (r.phase === 'result') msg('refMsg', r.winner ? '¡Ganó ' + r.winner + ' con ' + r.winnerMs + ' ms!' : 'Nadie tocó a tiempo', !!r.winner);
  show('refStart', r.phase === 'idle' || r.phase === 'result');
}

let timer = null;
function poll(now) {
  clearTimeout(timer);
  fetch('/api/state?id=' + encodeURIComponent(myId)).then(r => r.json()).then(render).catch(() => {}).finally(() => {
    const fast = st && st.mode === 'reflejos' && (refPhase === 'wait' || refPhase === 'go');
    timer = setTimeout(poll, fast ? 150 : 500);
  });
}
poll();
</script>
</body>
</html>
)HTML";
