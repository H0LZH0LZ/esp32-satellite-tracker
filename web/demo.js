/* Demo: ersetzt das Gerät. Beantwortet die Anfragen der Seite (statt sat_tracker/web.cpp) mit dem Firmware-Code
   als WebAssembly und zeichnet das Display flüssig statt als Live-Bild. */
{
  const real = window.fetch.bind(window), started = Date.now();
  let ex = null, now = 0, speed = 1, last = 0, cfg = {}, scanAt = 0, nets = ['FRITZ!Box Demo'], appass = 0, host = 'satellite-tracker';
  const log = [], found = [['FRITZ!Box Demo', -52, 0], ['Werkstatt', -64, 0], ['Balkon', -71, 0], ['Gast', -83, 1]];

  // Ortszeit minus UTC in Sekunden; je Viertelstunde nur einmal bestimmt, weil Intl langsam ist
  const cache = new Map();
  function utcOffset(t) {
    const q = Math.floor(t / 900), k = cfg.zone + '/' + q;
    if (!cache.has(k)) {
      if (cache.size > 2000) cache.clear();
      const p = Object.fromEntries(new Intl.DateTimeFormat('en-US', { timeZone: cfg.zone || undefined, hourCycle: 'h23', year: 'numeric', month: 'numeric',
        day: 'numeric', hour: 'numeric', minute: 'numeric', second: 'numeric' }).formatToParts(new Date(q * 900000)).map(x => [x.type, +x.value]));
      cache.set(k, Date.UTC(p.year, p.month - 1, p.day, p.hour, p.minute, p.second) / 1000 - q * 900);
    }
    return cache.get(k);
  }
  const text = p => { const u = new Uint8Array(ex.memory.buffer); return new TextDecoder().decode(u.slice(p, u.indexOf(0, p))); };
  function put(i, s) {
    const b = new TextEncoder().encode(String(s ?? '')).slice(0, 255), u = new Uint8Array(ex.memory.buffer), p = ex.input(i);
    u.set(b, p); u[p + b.length] = 0;
  }
  const say = (de, en) => log.push([Math.floor(now), cfg.lang === 'en' ? en : de]);
  function config() { cfg = JSON.parse(text(ex.config())); return cfg; }

  function answer(path, d) {
    if (path === '/api/config') {
      const bad = [];
      for (const [k, v] of d) { put(0, k); put(1, v); if (!ex.set()) bad.push(k); }
      return bad.length ? { ...config(), bad: bad.join() } : config();
    }
    if (path === '/api/sats') {
      if (!d.has('cmd')) return JSON.parse(text(ex.sats(now)));
      put(0, d.get('cmd')); put(1, d.get('id')); put(2, d.get('on'));
      const r = text(ex.command());
      if (r === 'ok' && d.get('cmd') === 'add') say('In der Demo werden keine Bahndaten geladen', 'The demo does not load orbit data');
      return { r };
    }
    if (path === '/api/frame') { const n = ex.packSize(); return new Uint8Array(ex.memory.buffer, ex.pack(), n).slice(); }
    if (path === '/api/key') { ex.key(['boot', 'bootlong', 'key', 'keylong', 'red'].indexOf(d.get('k'))); config(); return { r: 'ok' }; }
    if (path.startsWith('/api/log')) { const s = +path.split('=')[1]; return { seq: log.length, l: log.slice(s) }; }
    if (path === '/api/reset') { ex.reset(d.get('what') === 'sats' ? 1 : 0); config(); return { r: 'ok' }; }
    if (path === '/api/time') return { r: 'ok' };
    if (path === '/api/status') {
      const on = nets.length > 0;
      return { demo: 1, base: host, host: host + '-1', boards: [], online: +on, ssid: nets[0] || '', ip: on ? '192.168.178.42' : '', rssi: on ? -52 : 0, ap: +!on, appass, fps: 25, heap: 142,
        up: Math.round((Date.now() - started) / 1000) + 5400, v: 'Demo', time: Math.floor(now), nets };
    }
    if (path === '/api/scan') { scanAt = Date.now(); return { running: 1 }; }
    if (path === '/api/scan?poll') return Date.now() - scanAt < 1500 ? { running: 1 } : { running: 0, networks: found.map(f => ({ ssid: f[0], rssi: f[1], open: f[2] })) };
    if (path === '/api/wifi') { const s = d.get('ssid'); if (!nets.includes(s)) { if (nets.length >= 8) return { r: 'full' }; nets.push(s); } return { r: 'ok' }; }
    if (path === '/api/wifi/delete') { nets = nets.filter(n => n !== d.get('ssid')); return { r: 'ok' }; }
    if (path === '/api/host') { if (!/^[a-z0-9]([a-z0-9-]{0,30}[a-z0-9])?$/i.test(d.get('name'))) { return { r: 'badname' }; } host = d.get('name').toLowerCase(); return { r: 'ok' }; }
    if (path === '/api/appass') { appass = d.get('pw') ? 1 : 0; return { r: 'ok' }; }
    return null;
  }

  const loaded = new Promise(f => addEventListener('DOMContentLoaded', f));
  const ready = WebAssembly.instantiate(Uint8Array.from(atob(window.SAT_WASM), c => c.charCodeAt(0)), { env: { utcOffset } }).then(r => loaded.then(() => r)).then(r => {
    ex = r.instance.exports;
    ex._initialize();
    ex.begin();
    now = ex.start();
    put(0, 'lang'); put(1, document.documentElement.lang); ex.set();   // das simulierte Gerät spricht die Sprache der Seite
    config();
    log.push([-1, 'Satelliten-Tracker Demo'], [Math.floor(now), 'Bahndaten / orbit data: CelesTrak, 23.–25.12.2026']);
  });
  window.fetch = (url, opt) => !String(url).startsWith('/api/') ? real(url, opt) : ready.then(() => {
    const a = answer(url, (opt && opt.body) || new URLSearchParams()), bin = a instanceof Uint8Array;
    return new Response(bin ? a : JSON.stringify(a), { status: a ? 200 : 404, headers: { 'Content-Type': bin ? 'application/octet-stream' : 'application/json' } });
  });

  // Steuerung der Demo-Zeit
  const $ = id => document.getElementById(id), speeds = document.querySelectorAll('#d_speed input');
  speeds.forEach(r => r.addEventListener('change', () => { speed = +r.value; }));
  function jump(visible) {                // zehn Sekunden davor; steht die Uhr schon dort, zum übernächsten
    const t = ex.nextStart(now + 11, visible ? 1 : 0);
    if (t) now = t - 10;
    $('d_msg').textContent = t ? '' : cfg.lang === 'en' ? 'No matching pass here in the next few days.' : 'In den nächsten Tagen gibt es hier keinen passenden Überflug.';
  }
  $('d_next').addEventListener('click', () => ready.then(() => jump(false)));
  $('d_vis').addEventListener('click', () => ready.then(() => jump(true)));
  ready.then(() => {
    const ctx = $('lcd').getContext('2d');
    requestAnimationFrame(function draw(ms) {
      now += Math.min(0.25, last ? (ms - last) / 1000 : 0) * speed;
      last = ms;
      if (now > ex.start() + 14 * 86400) now = ex.start();   // danach taugen die Bahndaten nichts mehr
      for (let i = 0; i < 6; i++) ex.work(now, 200);
      const p = ex.frame(ms);
      ctx.putImageData(new ImageData(new Uint8ClampedArray(ex.memory.buffer, p, 320 * 170 * 4), 320, 170), 0, 0);
      const c = new Date(now * 1000).toLocaleString(cfg.lang === 'en' ? 'en-GB' : 'de-DE', { timeZone: cfg.zone || undefined, weekday: 'short', day: 'numeric',
        month: 'short', year: 'numeric', hour: '2-digit', minute: '2-digit', second: '2-digit' });
      if ($('d_clock').textContent !== c) $('d_clock').textContent = c;
      requestAnimationFrame(draw);
    });
  }).catch(e => { $('d_msg').textContent = 'WebAssembly: ' + e.message; });
}
