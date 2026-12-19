// Generado por tools/make_header.py - NO editar a mano
const char PAGINA_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="es"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#0A1F7A">
<title>Smarthings · Marcador de Pádel</title>
<link rel="icon" href="img/favicon.png">
<style>:root{--navy:#0A1F7A;--blue:#0070E0;--cyan:#0588D0;--ink:#0B1020;--mut:#667085;--bg:#F4F7FC;--card:#fff;--ln:#E3E8F2;--A:#0096FF;--B:#16A34A;--red:#D92D20;--amb:#F5B301;--sh:0 6px 20px rgba(10,31,122,.08);--bd:linear-gradient(135deg,#0A1F7A,#0070E0)}
@media(prefers-color-scheme:dark){:root{--ink:#EEF2FF;--mut:#98A2B8;--bg:#0A1022;--card:#121B36;--ln:#1F2B50;--sh:none}.logo-b{display:none!important}.logo-w{display:block!important}}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0;height:100%}
body{font-family:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;background:var(--bg);color:var(--ink);-webkit-user-select:none;user-select:none;overscroll-behavior:none}
.hidden{display:none!important}.mut{color:var(--mut)}.logo-w{display:none}
h1,h3{margin:0}h3{font-size:16px;margin-bottom:8px}
.screen{min-height:100%;display:flex;flex-direction:column}
.center{align-items:center;justify-content:center;text-align:center;padding:28px 24px;gap:10px}
.center .big{width:210px;height:auto;margin-bottom:6px}.center h1{font-size:26px}
.sub{color:var(--mut);max-width:320px;line-height:1.45;margin:0 0 14px}
.status{min-height:22px;margin:4px 0;font-size:14px;color:var(--mut)}.status.err{color:var(--red)}
.adv{margin-top:18px;width:100%;max-width:340px;text-align:left}.adv summary{color:var(--blue);font-weight:600;cursor:pointer}
.adv label,.card input{display:block;margin-top:10px;font-size:13px;color:var(--mut)}
input[type=text]{width:100%;padding:13px;border-radius:12px;border:1px solid var(--ln);background:var(--card);color:var(--ink);font-size:16px;margin-top:6px;-webkit-user-select:text;user-select:text}
.adv small{display:block;margin-top:8px;color:var(--mut)}
/* botones */
.btn{border:0;border-radius:14px;min-height:52px;padding:12px 18px;font-size:16px;font-weight:700;color:var(--ink);background:var(--card);border:1px solid var(--ln);transition:transform .08s}
.btn:active{transform:scale(.97)}.btn:disabled{opacity:.4}
.btn.primary{background:var(--bd);color:#fff;border:0;box-shadow:var(--sh)}.btn.lg{min-height:58px;font-size:17px;width:100%;max-width:340px}
.btn.danger{background:var(--red);color:#fff;border:0}.btn.block{width:100%}.btn.ghost{background:var(--card)}
.link{background:none;border:0;color:inherit;text-decoration:underline;font-weight:700;font-size:inherit}
.stack{display:flex;flex-direction:column;gap:8px}
/* barra */
.appbar{background:var(--bd);color:#fff;padding:calc(env(safe-area-inset-top) + 10px) 16px 12px;display:flex;align-items:center;gap:12px}
.appbar img{height:46px;width:auto}.ttl h1{font-size:17px;letter-spacing:.2px}
.pill{display:inline-flex;align-items:center;gap:6px;font-size:12px;opacity:.95;margin-top:3px}.pill i{width:8px;height:8px;border-radius:50%;background:#4ADE80}.pill.off i{background:#FF6B6B}
.gbar{height:4px;background:linear-gradient(90deg,#0A1F7A,#0588D0,#0A1F7A)}
.banner{background:#FFF4D6;color:#7A4B00;padding:9px 14px;font-size:13px;font-weight:600;text-align:center}
.banner.warn{background:#FDE8E7;color:#9B1C12}
#scr-main{padding-bottom:calc(68px + env(safe-area-inset-bottom))}
main{padding:14px;max-width:560px;width:100%;margin:0 auto}
/* marcador */
.board{background:linear-gradient(160deg,#0A1F7A,#0B2C9A);border-radius:22px;padding:12px;box-shadow:var(--sh);color:#fff;position:relative}
.board.dim{opacity:.55}
.tbadge{position:absolute;top:-11px;right:16px;background:var(--cyan);color:#fff;font-size:11px;font-weight:800;letter-spacing:1.4px;padding:4px 10px;border-radius:20px}.tbadge:empty{display:none}
.brow{display:grid;grid-template-columns:1fr 54px 54px 92px;gap:8px;align-items:center;padding:10px 8px;border-radius:14px;border-left:6px solid var(--c)}
.brow+.brow{margin-top:8px}.brow.a{--c:var(--A);background:rgba(0,150,255,.14)}.brow.b{--c:var(--B);background:rgba(22,163,74,.16)}
.team{font-weight:700;display:flex;align-items:center;gap:7px;font-size:15px}
.srv{width:10px;height:10px;border-radius:50%;background:var(--amb);visibility:hidden;flex:none;box-shadow:0 0 8px var(--amb)}
.cell{text-align:center}.cell small{display:block;font-size:9px;letter-spacing:1.2px;opacity:.65}.cell b{font-size:28px;font-variant-numeric:tabular-nums}
.cell.pts{background:rgba(255,255,255,.12);border-radius:12px;padding:6px 0}.cell.pts b{font-size:40px}
.phase{text-align:center;color:var(--mut);margin:12px 0;font-size:14px;min-height:20px}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-bottom:12px}
.act{border:0;border-radius:18px;min-height:84px;font-size:19px;font-weight:800;color:#fff;box-shadow:var(--sh);display:flex;flex-direction:column;align-items:center;justify-content:center;gap:2px}
.act small{font-size:11px;font-weight:600;opacity:.85}.act:active{transform:scale(.97)}.act:disabled{opacity:.4}
.act.A{background:var(--A)}.act.B{background:var(--B)}.act.nav{background:var(--bd)}
.act.oA{background:var(--card);color:var(--A);border:2px solid var(--A);box-shadow:none;min-height:64px}.act.oB{background:var(--card);color:var(--B);border:2px solid var(--B);box-shadow:none;min-height:64px}
.act.neu{background:var(--card);color:var(--ink);border:1px solid var(--ln);box-shadow:none;min-height:60px;font-size:16px}.act.full{grid-column:1/-1}
.win{text-align:center;font-size:22px;font-weight:800;color:#fff;padding:16px;border-radius:18px;background:var(--c);margin-bottom:10px}
.card{background:var(--card);border:1px solid var(--ln);border-radius:18px;padding:14px;margin-bottom:12px;box-shadow:var(--sh)}
.lockc{display:flex;align-items:center;justify-content:space-between;gap:12px}.lockc small{display:block;color:var(--mut);margin-top:2px}
.sw{position:relative;width:54px;height:30px;flex:none}.sw input{opacity:0;position:absolute;inset:0;width:100%;height:100%;margin:0;z-index:2}
.sw i{position:absolute;inset:0;background:#B8C1D6;border-radius:30px;transition:.2s}.sw i::after{content:"";position:absolute;left:3px;top:3px;width:24px;height:24px;border-radius:50%;background:#fff;transition:.2s}
.sw input:checked+i{background:var(--red)}.sw input:checked+i::after{left:27px}
/* partidos */
.kpis{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin-bottom:12px}
.kpis div{background:var(--card);border:1px solid var(--ln);border-radius:14px;padding:10px 6px;text-align:center;box-shadow:var(--sh)}
.kpis b{display:block;font-size:22px;color:var(--blue)}.kpis small{color:var(--mut);font-size:11px}
.chips{display:flex;gap:8px;margin-bottom:12px}.chips button{border:1px solid var(--ln);background:var(--card);color:var(--mut);border-radius:20px;padding:8px 16px;font-weight:600}.chips .on{background:var(--blue);color:#fff;border-color:var(--blue)}
.rec{display:flex;justify-content:space-between;align-items:center;gap:8px}.rec.tap{cursor:pointer}.rec h4{margin:0 0 4px;font-size:16px}.rec p{margin:0;color:var(--mut);font-size:13px}
.res{font-size:28px;font-weight:800;color:var(--blue);white-space:nowrap}.res small{display:block;font-size:11px;color:var(--mut);font-weight:600;text-align:right}
.chip{display:inline-block;font-size:11px;font-weight:700;padding:3px 9px;border-radius:20px;margin:7px 5px 0 0;background:var(--bg);color:var(--mut)}
.chip.ok{background:#DCFCE7;color:#166534}.chip.cur{background:#FEF3C7;color:#92400E}.chip.rs{background:#E5E7EB;color:#374151}
.empty{text-align:center;color:var(--mut);padding:30px 10px}.empty img{width:130px;margin-bottom:6px}
/* detalle */
#sheet{position:fixed;inset:0;background:var(--bg);overflow:auto;transform:translateY(100%);transition:transform .25s;z-index:30}#sheet.open{transform:none}
.sh{position:sticky;top:0;z-index:2;background:var(--bd);color:#fff;padding:calc(env(safe-area-inset-top) + 10px) 12px 10px;display:flex;align-items:center;justify-content:space-between;gap:8px}
.back{background:rgba(255,255,255,.18);color:#fff;border:0;border-radius:10px;padding:9px 12px;font-size:15px;font-weight:600}
.shb{padding:14px;max-width:560px;margin:0 auto;padding-bottom:50px}
table{width:100%;border-collapse:collapse;text-align:center}th{font-size:11px;color:var(--mut);font-weight:600;padding:4px}td{padding:8px 4px;font-size:18px;font-weight:700;border-top:1px solid var(--ln);font-variant-numeric:tabular-nums}td:first-child{text-align:left;font-size:13px;color:var(--mut)}
.w{color:var(--blue)}
.kpi6{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin-bottom:12px}.kpi6 div{background:var(--card);border:1px solid var(--ln);border-radius:12px;padding:10px;text-align:center}.kpi6 b{display:block;font-size:20px;color:var(--blue)}.kpi6 small{color:var(--mut);font-size:11px}
.ev{display:grid;grid-template-columns:62px 1fr;gap:8px;padding:10px 0;border-top:1px solid var(--ln);font-size:14px}.ev:first-child{border-top:0}
.ev time{color:var(--mut);font-variant-numeric:tabular-nums}.ev small{display:block;color:var(--mut);margin-top:2px}.ev.m{font-weight:700}.ev.u{color:var(--red)}
.tA{color:var(--A);font-weight:700}.tB{color:var(--B);font-weight:700}
/* tabbar */
.tabbar{position:fixed;left:0;right:0;bottom:0;display:flex;background:var(--card);border-top:1px solid var(--ln);padding-bottom:env(safe-area-inset-bottom);z-index:10}
.tabbar button{flex:1;background:none;border:0;padding:8px 0 6px;color:var(--mut);display:flex;flex-direction:column;align-items:center;gap:2px;font-size:11px;font-weight:600}
.tabbar svg{width:24px;height:24px;fill:none;stroke:currentColor;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round}.tabbar .on{color:var(--blue)}
.about{text-align:center;padding:16px}.about img{width:120px}
/* dialogo y toast */
#dlg{position:fixed;inset:0;background:rgba(5,10,30,.6);display:none;align-items:center;justify-content:center;padding:22px;z-index:50}#dlg.on{display:flex}
#dlg .box{background:var(--card);border-radius:20px;padding:20px;max-width:340px;width:100%}#dlg p{margin:0 0 16px;line-height:1.45}
.row2{display:grid;grid-template-columns:1fr 1fr;gap:8px}.row2 .btn{min-height:48px}
#toast{position:fixed;left:50%;bottom:90px;transform:translateX(-50%);background:#111;color:#fff;padding:10px 16px;border-radius:20px;font-size:14px;opacity:0;transition:.2s;z-index:60;pointer-events:none}#toast.on{opacity:.95}

.clist{width:100%;max-width:340px;text-align:left}.clist .card{margin-bottom:10px}
</style>
</head><body>

<!-- ============ CONEXIÓN ============ -->
<section id="scr-connect" class="screen center">
  <img class="logo-b big" src="img/logo-black.png" alt="Smarthings Technology">
  <img class="logo-w big" src="img/logo-white.png" alt="Smarthings Technology">
  <h1>Marcador de Pádel</h1>
  <p class="sub">Elige tu contador o escanea con la cámara el código QR de la caja.</p>
  <div id="clist" class="clist"></div>
  <details class="adv"><summary>Agregar contador con código</summary>
    <label>Código del contador<input id="ctok" type="text" autocomplete="off" autocapitalize="off" spellcheck="false" placeholder="16 caracteres"></label>
    <label>Nombre (opcional)<input id="cnom" type="text" autocomplete="off" placeholder="Cancha 1"></label>
    <button id="btnAdd" class="btn primary block" style="margin-top:12px">Agregar</button>
  </details>
  <p id="cstatus" class="status"></p>
</section>

<!-- ============ APP ============ -->
<section id="scr-main" class="screen hidden">
  <header class="appbar">
    <img src="img/logo-white.png" alt="Smarthings">
    <div class="ttl"><h1>Marcador de Pádel</h1><span id="pill" class="pill off"><i></i><b>Conectando</b></span></div>
  </header>
  <div class="gbar"></div>
  <div id="banner" class="banner hidden">🔒 Modo solo app · sensores y control RF bloqueados</div>
  <div id="lost" class="banner warn hidden">Sin conexión con el contador · revisa que esté encendido y con WiFi</div>

  <main>
    <!-- Marcador -->
    <div id="tab-score" class="tab">
      <div class="board" id="board">
        <div id="tbadge" class="tbadge"></div>
        <div class="brow a"><div class="team"><i class="srv" id="da"></i><span>Equipo A</span></div>
          <div class="cell"><small>Sets</small><b id="sa">0</b></div><div class="cell"><small>Games</small><b id="ga">0</b></div><div class="cell pts"><b id="pa">–</b></div></div>
        <div class="brow b"><div class="team"><i class="srv" id="db"></i><span>Equipo B</span></div>
          <div class="cell"><small>Sets</small><b id="sb">0</b></div><div class="cell"><small>Games</small><b id="gb">0</b></div><div class="cell pts"><b id="pb">–</b></div></div>
      </div>
      <div id="phase" class="phase"></div>
      <div id="ctl"></div>
      <div class="card lockc">
        <div><b>Solo app</b><small id="lkm">Sensores y control RF activos</small></div>
        <label class="sw"><input type="checkbox" id="lk"><i></i></label>
      </div>
    </div>

    <!-- Partidos -->
    <div id="tab-matches" class="tab hidden">
      <div class="kpis" id="mstats"></div>
      <div class="chips" id="mfilter"><button class="on" data-f="all">Todos</button><button data-f="fin">Finalizados</button></div>
      <div id="lst"></div>
    </div>

    <!-- Ajustes -->
    <div id="tab-settings" class="tab hidden">
      <div class="card"><h3 id="cname">Contador</h3>
        <p class="mut" id="setinfo"></p>
        <div class="stack"><button id="btnSync" class="btn ghost block">Sincronizar hora del contador</button>
        <button id="btnDisc" class="btn ghost block">Cambiar de contador</button>
        <button id="btnDel" class="btn ghost block">Eliminar este contador</button>
        <a id="lnkWifi" class="btn ghost block hidden" href="/wifi" style="text-align:center;text-decoration:none">Configurar WiFi del contador</a></div></div>
      <div class="about"><img class="logo-b" src="img/logo-black.png" alt=""><img class="logo-w" src="img/logo-white.png" alt="">
        <p>Smarthings Technology<br><span class="mut">App v1.0 · Marcador de Pádel</span></p></div>
    </div>
  </main>

  <nav class="tabbar">
    <button data-t="score" class="on"><svg viewBox="0 0 24 24"><path d="M3 5h18v14H3zM12 5v14M7 10h2M15 10h2"/></svg><span>Marcador</span></button>
    <button data-t="matches"><svg viewBox="0 0 24 24"><path d="M6 3h12v18H6zM9 8h6M9 12h6M9 16h4"/></svg><span>Partidos</span></button>
    <button data-t="settings"><svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="3"/><path d="M12 2v3M12 19v3M2 12h3M19 12h3M5 5l2 2M17 17l2 2M19 5l-2 2M7 17l-2 2"/></svg><span>Ajustes</span></button>
  </nav>
</section>

<div id="sheet"><div class="sh"><button id="shBack" class="back">‹ Volver</button><b id="shT"></b><button id="shShare" class="back">Compartir</button></div><div id="shB" class="shb"></div></div>
<div id="dlg"><div class="box"><p id="dmsg"></p><div class="row2"><button class="btn ghost" id="dno">Cancelar</button><button class="btn danger" id="dyes">Confirmar</button></div></div></div>
<div id="toast"></div>
<script>'use strict';
const $ = s => document.querySelector(s), $$ = s => [...document.querySelectorAll(s)];
const LOCAL = location.hostname === '192.168.4.1';   // página servida por la propia ESP32 (modo local)
const CFG = window.CFG || {};
const store = {
  get: (k, d) => { try { const v = localStorage.getItem(k); return v === null ? d : v } catch (e) { return d } },
  set: (k, v) => { try { localStorage.setItem(k, v) } catch (e) {} }
};
const ORI = { RF_433MHZ: 'Control RF', INFRARROJO: 'Sensor', PULSADOR: 'Botón', AUTO: 'Automático', APP: 'App', SISTEMA: 'Sistema' };
const MOD = { PUNTO_DE_ORO: 'Punto de oro', VENTAJA: 'Ventaja', STAR_POINT: 'Star Point', STAR_POINT_CORTO: 'Star Point corto' };
const PT = ['0', '15', '30', '40'];
let S = null, ctlKey = '', okfn = null, ids = [], sums = {}, filtro = 'all', openData = null;
let cli = null, T = '', online = false, cur = -1, waiters = {}, poller = null, fails = 0, busy = false;
const esc = s => String(s).replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
const counters = () => { try { return JSON.parse(store.get('cont', '[]')) } catch (e) { return [] } };

/* ---------- transporte ---------- */
async function api(p, o = {}) {
  const c = new AbortController(), t = setTimeout(() => c.abort(), 2500);
  try { const r = await fetch(p, { ...o, signal: c.signal, cache: 'no-store' }); if (!r.ok) throw new Error(r.status); return r }
  finally { clearTimeout(t) }
}
const J = async (p, o) => (await api(p, o)).json();
const epochLocal = () => { const d = new Date(); return Math.floor(d.getTime() / 1000 - d.getTimezoneOffset() * 60) };
function syncHora() {
  if (LOCAL) return api('/api/hora?t=' + epochLocal(), { method: 'POST' });
  if (cli && cli.connected) cli.publish(T + '/cmd', 'hora:' + epochLocal());
  return Promise.resolve();
}
function wait(k, ms) {
  return new Promise((res, rej) => { waiters[k] = v => { delete waiters[k]; res(v) }; setTimeout(() => { if (waiters[k]) { delete waiters[k]; rej(new Error('timeout')) } }, ms) });
}
function onMsg(k, p) {
  if (k === 'online') { online = p === '1'; if (online) syncHora(); setPill(online); if (S) render() }
  else if (k === 'estado') { try { S = JSON.parse(p); render() } catch (e) {} }
  else if (k === 'hist') { const w = waiters.hist; if (w) try { w(JSON.parse(p)) } catch (e) {} }
  else if (k === 'match') { try { const r = JSON.parse(p), w = waiters['m' + r.partido_id]; if (w) w(r) } catch (e) {} }
}
function startCloud(tok) {
  T = 'padel/' + tok; online = false; S = null; ctlKey = '';
  if (cli) cli.end(true);
  cli = mqtt.connect(`wss://${CFG.HOST}:${CFG.PORT || 8084}/mqtt`, { username: CFG.USER, password: CFG.PASS, clientId: 'app-' + Math.random().toString(16).slice(2, 10), reconnectPeriod: 2000, connectTimeout: 8000 });
  cli.on('connect', () => cli.subscribe([T + '/estado', T + '/online', T + '/hist', T + '/match']));
  cli.on('close', () => { online = false; setPill(false, 'Sin internet') });
  cli.on('message', (t, m) => onMsg(t.slice(T.length + 1), m.toString()));
  setPill(false, 'Conectando…');
}
async function pollLocal() {
  if (busy || document.hidden) return; busy = true;
  try { S = await J('/api/estado'); fails = 0; online = true; render() } catch (e) { if (++fails >= 4) { online = false; setPill(false) } }
  busy = false;
}
function startLocal() { online = true; clearInterval(poller); poller = setInterval(pollLocal, 500); pollLocal(); syncHora().catch(() => {}) }

/* ---------- UI utilidades ---------- */
function toast(t) { const e = $('#toast'); e.textContent = t; e.classList.add('on'); setTimeout(() => e.classList.remove('on'), 1900) }
function ask(m, f) { okfn = f; $('#dmsg').textContent = m; $('#dlg').classList.add('on') }
$('#dno').onclick = () => { $('#dlg').classList.remove('on'); okfn = null };
$('#dyes').onclick = () => { $('#dlg').classList.remove('on'); const f = okfn; okfn = null; if (f) f() };
function status(m, err) { const e = $('#cstatus'); e.textContent = m; e.className = 'status' + (err ? ' err' : '') }
function setPill(ok, txt) {
  const p = $('#pill'); p.className = 'pill' + (ok ? '' : ' off');
  p.querySelector('b').textContent = ok ? (LOCAL ? 'Conectado al contador' : 'Contador en línea') : (txt || 'Contador desconectado');
  $('#lost').classList.toggle('hidden', ok || txt === 'Conectando…');
}
function tab(n) {
  $$('.tab').forEach(e => e.classList.add('hidden')); $('#tab-' + n).classList.remove('hidden');
  $$('.tabbar button').forEach(b => b.classList.toggle('on', b.dataset.t === n));
  if (n === 'matches') loadList();
}
$$('.tabbar button').forEach(b => b.onclick = () => tab(b.dataset.t));

/* ---------- contadores ---------- */
function drawCounters() {
  $('#clist').innerHTML = counters().map((c, i) => `<div class="card rec tap" data-i="${i}"><div><h4>${esc(c.n)}</h4><p>Toca para conectar</p></div><div class="res">›</div></div>`).join('');
}
$('#clist').onclick = e => { const c = e.target.closest('[data-i]'); if (c) openCounter(+c.dataset.i) };
function addCounter(tok, n) {
  tok = (tok || '').trim().toLowerCase();
  if (!/^[0-9a-f]{16}$/.test(tok)) { toast('Código inválido'); return -1 }
  const l = counters(); if (!l.some(c => c.t === tok)) l.push({ t: tok, n: (n || '').trim() || 'Contador ' + (l.length + 1) });
  store.set('cont', JSON.stringify(l)); drawCounters(); return l.findIndex(c => c.t === tok);
}
$('#btnAdd').onclick = () => { const i = addCounter($('#ctok').value, $('#cnom').value); if (i >= 0) { $('#ctok').value = ''; $('#cnom').value = ''; openCounter(i) } };
function openCounter(i) {
  const c = counters()[i]; if (!c) return; cur = i; store.set('last', c.t);
  $('#scr-connect').classList.add('hidden'); $('#scr-main').classList.remove('hidden');
  $('#cname').textContent = c.n; ids = []; sums = {}; tab('score'); startCloud(c.t);
}
function showCounters() {
  if (cli) { cli.end(true); cli = null } clearInterval(poller); store.set('last', ''); S = null;
  $('#scr-main').classList.add('hidden'); $('#scr-connect').classList.remove('hidden'); drawCounters();
}
$('#btnDisc').onclick = showCounters;
$('#btnDel').onclick = () => ask('¿Eliminar este contador de la app? Podrás volver a agregarlo con su código.', () => { const l = counters(); l.splice(cur, 1); store.set('cont', JSON.stringify(l)); showCounters() });
$('#btnSync').onclick = () => syncHora().then(() => toast('Hora sincronizada')).catch(() => toast('Sin conexión'));

/* ---------- marcador ---------- */
async function cmd(c) {
  if (LOCAL) { try { S = await J('/api/cmd?c=' + c, { method: 'POST' }); render(); if (navigator.vibrate) navigator.vibrate(25) } catch (e) { toast('Sin conexión con el contador') } return }
  if (!cli || !cli.connected) return toast('Sin conexión a internet');
  if (!online) return toast('El contador está desconectado');
  cli.publish(T + '/cmd', c); if (navigator.vibrate) navigator.vibrate(25);
}
$('#lk').onchange = e => {
  const on = e.target.checked; e.target.checked = !on;
  if (on) ask('Se ignorarán los sensores y el control RF. Solo la app podrá controlar el marcador.', () => cmd('lock1')); else cmd('lock0');
};
function act(c, t, cl, sub, dis) { return `<button class="act ${cl}" data-c="${c}" ${dis ? 'disabled' : ''}>${t}${sub ? `<small>${sub}</small>` : ''}</button>` }
$('#ctl').onclick = e => {
  const b = e.target.closest('button[data-c]'); if (!b || b.disabled) return;
  if (b.dataset.c === 'reset') ask('¿Reiniciar el partido? Quedará guardado como REINICIADO.', () => cmd('reset')); else cmd(b.dataset.c);
};
function render() {
  if (!S) return; setPill(online);
  const jug = S.fase === 'juego' || S.fase === 'fin';
  [['a', 0], ['b', 1]].forEach(([k, i]) => {
    $('#s' + k).textContent = S.sets[i]; $('#g' + k).textContent = S.games[i];
    $('#p' + k).textContent = jug ? S.pts[i] : '–';
    $('#d' + k).style.visibility = (S.fase === 'juego' && S.ult === i) ? 'visible' : 'hidden';
  });
  $('#board').classList.toggle('dim', !jug);
  $('#tbadge').textContent = S.tb === 2 ? 'SUPER TIE-BREAK' : S.tb === 1 ? 'TIE-BREAK' : '';
  $('#lk').checked = !!S.lock; $('#banner').classList.toggle('hidden', !S.lock);
  $('#lkm').textContent = S.lock ? 'Sensores y control RF BLOQUEADOS' : 'Sensores y control RF activos';
  const k = [S.fase, S.undo, S.gan].join();
  if (k !== ctlKey) {
    ctlKey = k; let h = '';
    if (S.fase === 'modo') h = '<div class="grid">' + act('modo0', 'Punto de oro', 'nav') + act('modo1', 'Ventaja', 'nav') + act('modo2', 'Star Point', 'nav') + act('modo3', 'Star Point corto', 'nav') + '</div>';
    else if (S.fase === 'set3') h = '<div class="grid">' + act('set3n', 'Tercer set normal', 'nav') + act('set3s', 'Super Tie-Break', 'nav', 'a 10 puntos') + '</div>';
    else if (S.fase === 'juego') h = '<div class="grid">' + act('sumA', '+ Punto A', 'A') + act('sumB', '+ Punto B', 'B') + act('restA', '− Punto A', 'oA') + act('restB', '− Punto B', 'oB') + act('undo', '↶ Deshacer', 'neu', '', !S.undo) + act('reset', 'Reiniciar', 'neu') + '</div>';
    else if (S.fase === 'fin') h = `<div class="win" style="--c:var(--${S.gan === 0 ? 'A' : 'B'})">🏆 Ganador: Equipo ${S.gan === 0 ? 'A' : 'B'}</div><div class="grid">` + act('nuevo', 'Nuevo partido', 'nav full') + act('undo', '↶ Deshacer última jugada', 'neu full', '', !S.undo) + '</div>';
    $('#ctl').innerHTML = h;
  }
  const M = {
    modo: `Elige la modalidad · automático en ${S.resta} s → Ventaja`,
    set3: `1–1 en sets · automático en ${S.resta} s → tercer set normal`,
    intro: 'Iniciando partido…', juego: `Partido #${S.n}${S.sd ? '' : ' · sin microSD'}`, fin: `Partido #${S.n} finalizado`
  };
  $('#phase').textContent = M[S.fase] || '';
  $('#setinfo').textContent = 'Marcador conectado' + (S.lock ? ' · modo solo app activo.' : '.');
}

/* ---------- historial ---------- */
const fd = f => f.split('-').reverse().join('/');
const num = id => String(id).padStart(3, '0');
function dur(r) { const a = new Date(r.fecha + 'T' + r.hora), b = new Date(r.fecha_fin + 'T' + r.hora_fin), m = Math.round((b - a) / 60000); return m >= 0 ? m + ' min' : '' }
function est(e) { return e === 'FINALIZADO' ? ['Finalizado', 'ok'] : e === 'EN_CURSO' ? ['Interrumpido / en curso', 'cur'] : ['Reiniciado', 'rs'] }
$$('#mfilter button').forEach(b => b.onclick = () => { filtro = b.dataset.f; $$('#mfilter button').forEach(x => x.classList.toggle('on', x === b)); drawList() });

async function loadList() {
  $('#lst').innerHTML = '<div class="empty">Cargando partidos…</div>';
  try {
    if (LOCAL) {
      ids = (await J('/api/partidos')).sort((a, b) => b - a).slice(0, 200); sums = {}; drawList();
      for (const id of ids) { try { sums[id] = await J('/api/resumen?id=' + id); drawList() } catch (e) {} }
    } else {
      if (!online) throw new Error('offline');
      const w = wait('hist', 12000); cli.publish(T + '/cmd', 'hist'); const a = await w;
      sums = {}; a.forEach(r => sums[r.partido_id] = r); ids = a.map(r => r.partido_id).sort((x, y) => y - x); drawList();
    }
  } catch (e) { $('#lst').innerHTML = '<div class="empty">No se pudo leer el historial. Verifica que el contador esté en línea.</div>' }
}
async function getMatch(id) {
  if (LOCAL) return J('/api/partido?id=' + id);
  const w = wait('m' + id, 20000); cli.publish(T + '/cmd', 'get:' + id); return w;
}
function drawList() {
  const L = ids.filter(i => sums[i]), fin = L.filter(i => sums[i].estado === 'FINALIZADO');
  const wA = fin.filter(i => sums[i].resultado.sets_A > sums[i].resultado.sets_B).length;
  $('#mstats').innerHTML = `<div><b>${ids.length}</b><small>Partidos</small></div><div><b>${wA}</b><small>Victorias A</small></div><div><b>${fin.length - wA}</b><small>Victorias B</small></div>`;
  if (!ids.length) { $('#lst').innerHTML = '<div class="empty"><img src="img/logo-black.png" class="logo-b"><img src="img/logo-white.png" class="logo-w"><p>Aún no hay partidos registrados.</p></div>'; return }
  $('#lst').innerHTML = L.filter(i => filtro === 'all' || sums[i].estado === 'FINALIZADO').map(i => {
    const r = sums[i], [et, ec] = est(r.estado), d = dur(r);
    return `<div class="card rec tap" data-id="${i}"><div><h4>Partido #${num(i)}</h4><p>${fd(r.fecha)} · ${r.hora.slice(0, 5)}${d ? ' · ' + d : ''}</p><span class="chip ${ec}">${et}</span><span class="chip">${MOD[r.modalidad] || r.modalidad}</span></div><div class="res">${r.resultado.sets_A} – ${r.resultado.sets_B}<small>sets</small></div></div>`;
  }).join('') || '<div class="empty">Sin partidos en este filtro.</div>';
}
$('#lst').onclick = e => { const c = e.target.closest('[data-id]'); if (c) openMatch(+c.dataset.id) };

function setsOf(ev) {
  const out = []; let prev = null, stb = false;
  ev.forEach(e => {
    if (e.tipo === 'SET3_SUPER_TIEBREAK') stb = true;
    if (e.tipo === 'FIN_SET' && prev) {
      let a, b;
      if (prev.tipo === 'FIN_GAME') { a = prev.games_A; b = prev.games_B }
      else if (prev.tipo === 'SUMA_PUNTO' && stb) { a = prev.puntos_A; b = prev.puntos_B }
      else if (prev.tipo === 'SUMA_PUNTO') { a = prev.games_A + (e.equipo === 'A' ? 1 : 0); b = prev.games_B + (e.equipo === 'B' ? 1 : 0) }
      if (a !== undefined) out.push({ a, b, stb });
      stb = false;
    }
    prev = e;
  });
  return out;
}
const pt = (p, tb) => tb ? p : (p >= 4 ? 'Ad' : PT[p]);
async function openMatch(id) {
  $('#shT').textContent = 'Partido #' + num(id); $('#shB').innerHTML = '<div class="empty">Cargando…</div>'; $('#sheet').classList.add('open'); openData = null;
  try {
    const r = await getMatch(id), ev = r.eventos || [], [et, ec] = est(r.estado), ss = setsOf(ev);
    openData = { id, r, ss };
    const c = t => ev.filter(e => e.tipo === t).length, pA = ev.filter(e => e.tipo === 'SUMA_PUNTO' && e.equipo === 'A').length, pB = ev.filter(e => e.tipo === 'SUMA_PUNTO' && e.equipo === 'B').length;
    let h = `<div class="card"><div class="rec"><div><span class="chip ${ec}" style="margin:0 5px 0 0">${et}</span><span class="chip" style="margin-top:0">${MOD[r.modalidad] || r.modalidad}</span><p style="margin-top:10px">${fd(r.fecha)} · ${r.hora} → ${r.hora_fin}${dur(r) ? ' (' + dur(r) + ')' : ''}</p></div><div class="res">${r.resultado.sets_A} – ${r.resultado.sets_B}</div></div></div>`;
    if (ss.length) h += '<div class="card"><table><tr><th></th><th>Equipo A</th><th>Equipo B</th></tr>' + ss.map((s, i) => `<tr><td>Set ${i + 1}${s.stb ? ' (STB)' : ''}</td><td class="${s.a > s.b ? 'w' : ''}">${s.a}</td><td class="${s.b > s.a ? 'w' : ''}">${s.b}</td></tr>`).join('') + '</table></div>';
    h += `<div class="kpi6"><div><b class="tA">${pA}</b><small>Puntos A</small></div><div><b class="tB">${pB}</b><small>Puntos B</small></div><div><b>${c('FIN_GAME')}</b><small>Games</small></div><div><b>${c('RESTA_PUNTO')}</b><small>Correcciones</small></div><div><b>${c('UNDO')}</b><small>Deshacer</small></div><div><b>${ev.length}</b><small>Eventos</small></div></div><div class="card" style="padding:4px 14px"><h3 style="padding-top:10px">Cronología</h3>`;
    let stb = false;
    ev.forEach((e, i) => {
      if (e.tipo === 'SET3_SUPER_TIEBREAK') stb = true;
      const tb = stb || (e.games_A === 6 && e.games_B === 6), nx = ev[i + 1], fin = e.tipo === 'SUMA_PUNTO' && nx && (nx.tipo === 'FIN_GAME' || nx.tipo === 'FIN_SET');
      const sc = ['FIN_SET', 'SET3_NORMAL', 'SET3_SUPER_TIEBREAK'].includes(e.tipo) ? `Sets ${e.sets_A}–${e.sets_B}` : fin ? '¡Game!' : `Sets ${e.sets_A}–${e.sets_B} · Games ${e.games_A}–${e.games_B} · ${pt(e.puntos_A, tb)}–${pt(e.puntos_B, tb)}`;
      const tx = e.descripcion.replace(/equipo ([AB])/, (m, t) => `equipo <span class="t${t}">${t}</span>`), m = (e.tipo === 'FIN_SET' || e.tipo === 'FIN_GAME') ? ' m' : e.tipo === 'UNDO' ? ' u' : '';
      h += `<div class="ev${m}"><time>${e.hora}</time><div>${tx}<small>${ORI[e.origen] || e.origen} · ${sc}</small></div></div>`;
      if (e.tipo === 'FIN_SET') stb = false;
    });
    $('#shB').innerHTML = h + '</div>';
  } catch (e) { $('#shB').innerHTML = '<div class="empty">No se pudo leer el partido.</div>' }
}
$('#shBack').onclick = () => $('#sheet').classList.remove('open');
$('#shShare').onclick = async () => {
  if (!openData) return; const { id, r, ss } = openData;
  const t = `Partido #${num(id)} · ${fd(r.fecha)}\nEquipo A ${r.resultado.sets_A} – ${r.resultado.sets_B} Equipo B\n` + (ss.length ? 'Sets: ' + ss.map(s => s.a + '-' + s.b).join('  ') + '\n' : '') + '— Smarthings Technology';
  try { if (navigator.share) await navigator.share({ text: t }); else { await navigator.clipboard.writeText(t); toast('Resultado copiado') } }
  catch (e) { toast('No se pudo compartir') }
};

/* ---------- arranque ---------- */
$('#lnkWifi').classList.toggle('hidden', !LOCAL);
document.addEventListener('visibilitychange', () => { if (!document.hidden && LOCAL) pollLocal() });
const q = new URLSearchParams(location.search);
if (LOCAL) { $('#scr-connect').classList.add('hidden'); $('#scr-main').classList.remove('hidden'); $('#cname').textContent = 'Contador (modo local)'; $('#btnDisc').classList.add('hidden'); $('#btnDel').classList.add('hidden'); startLocal() }
else if (q.get('c')) { const i = addCounter(q.get('c'), q.get('n')); history.replaceState(null, '', location.pathname); if (i >= 0) openCounter(i); else drawCounters() }
else { drawCounters(); const l = counters(), i = l.findIndex(c => c.t === store.get('last', '')); if (i >= 0) openCounter(i) }
</script>
</body></html>
)rawliteral";
