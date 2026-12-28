// Prüft die Webseite des Geräts als Demo in Chromium: Handy und Desktop, hell und dunkel, beide Sprachen, keine JavaScript-Fehler.
//   python3 tools/build_pages.py && node tests/test_demo.js
const { chromium } = require('playwright');
const path = require('path');
const url = 'file://' + path.resolve(__dirname, '../build/demo/index.html');
const shot = name => path.resolve(__dirname, `../build/demo-${name}.png`);
let failed = 0;
const check = (ok, what) => { if (!ok) { failed++; console.log('FEHLER ' + what); } };

async function run(browser, name, width, height, lang, scheme) {
  const at = `${name}/${lang}/${scheme}: `;
  const page = await browser.newPage({ viewport: { width, height }, colorScheme: scheme });
  page.setDefaultTimeout(8000);
  page.on('pageerror', e => check(false, at + e.message));
  page.on('console', m => check(m.type() !== 'error', at + m.text()));
  // Ortssuche: feste Antwort, damit der Test ohne Internet läuft
  await page.route('https://geocoding-api.open-meteo.com/**', r => r.fulfill({ headers: { 'Access-Control-Allow-Origin': '*' }, json: { results: [
    { name: 'Sydney', admin1: 'Neusüdwales', country: 'Australien', latitude: -33.86785, longitude: 151.20732, elevation: 58, timezone: 'Australia/Sydney' }] } }));
  await page.goto(url + '?lang=' + lang);
  const $ = s => page.locator(s);
  const clock = () => $('#d_clock').textContent();
  const image = () => page.evaluate(() => document.getElementById('lcd').toDataURL());
  const config = () => page.evaluate(() => fetch('/api/config').then(r => r.json()));
  const sats = () => page.evaluate(() => fetch('/api/sats').then(r => r.json()));
  const wait = ms => page.waitForTimeout(ms);
  await page.waitForFunction(() => document.querySelectorAll('.sat').length === 6 && document.getElementById('d_clock').textContent);
  check((await clock()).includes('06:36'), at + 'Startzeit ' + await clock());
  check((await config()).lang === lang, at + 'Sprache des Displays');
  await page.waitForFunction(() => !/Suche Überflug|Searching/.test(document.getElementById('sats').innerText));
  await page.screenshot({ path: shot(`${name}-${lang}-${scheme}`), fullPage: true });

  // Aussehen: nichts zu breit, Tippflächen groß genug, alles übersetzt
  check(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth), at + 'Seite zu breit');
  const small = await page.evaluate(() => [...document.querySelectorAll('main button,main select,main input[type=text],main input[type=password],.seg label,.chk')]
    .filter(e => e.offsetParent && !e.matches('.bk-line') && e.getBoundingClientRect().height < 43.5).map(e => e.id || e.textContent.trim()));   // .bk-line: nur Text, gedrückt wird am Board
  check(!small.length, at + 'Tippflächen unter 44 px: ' + small);
  if (lang === 'en') {
    const rest = await page.evaluate(() => [...document.querySelectorAll('[data-i]')].filter(e => EN[e.dataset.i] === undefined).map(e => e.dataset.i));
    check(!rest.length, at + 'nicht übersetzt: ' + rest);
    const german = await page.evaluate(() => (document.querySelector('main').innerText.match(/[äöüß]\w*/g) || []));
    check(!german.length, at + 'deutsche Reste: ' + german);
  }

  // Gepacktes Live-Bild des Geräts ergibt dasselbe Bild
  const same = await page.evaluate(async () => {
    const b = new Uint8Array(await (await fetch('/api/frame')).arrayBuffer());
    let n = 0; for (let i = 0; i < b.length; i += 3) n += b[i];
    unpack(b);
    const c = document.getElementById('lcd').getContext('2d').getImageData(200, 12, 40, 12).data;
    return n === 320 * 170 && c.some(v => v > 200);
  });
  check(same, at + 'Live-Bild');

  // Tasten
  const radar = await image();
  await $('.bk-key').click();
  await wait(200);
  check(await image() !== radar, at + 'KEY wechselt die Ansicht nicht');
  const seen = new Set([radar, await image()]);
  for (const v of ['karte', 'liste']) {
    await $('.bk-key').click();
    await wait(500);
    seen.add(await image());
    await $('.pcb').screenshot({ path: shot(`${name}-${lang}-${scheme}-${v}`) });
  }
  check(seen.size === 4, at + 'nur ' + seen.size + ' Ansichten');
  await $('.bk-boot').click();
  await wait(300);
  check((await sats()).cur === 1, at + 'BOOT wechselt den Satelliten nicht');
  await $('.bk-key').click({ delay: 900 });
  await wait(500);
  check((await sats()).auto === 1 && await $('#auto').isChecked(), at + 'KEY lang: Auto-Modus');
  await $('.bk-boot').click({ delay: 900 });
  await wait(200);
  await $('.pcb').screenshot({ path: shot(`${name}-${lang}-${scheme}-info`) });
  await $('.bk-boot').click();

  // Zeit
  for (const id of ['#d_next', '#d_vis']) {
    const before = await clock();
    await $(id).click();
    await wait(120);
    check(await clock() !== before && !(await $('#d_msg').textContent()), at + id + ' springt nicht');
  }

  // Einstellungen wirken und werden bestätigt
  await $('#minel').evaluate(e => { e.value = 40; e.dispatchEvent(new Event('input')); e.dispatchEvent(new Event('change')); });
  for (const k of ['only', 'red', 'flip']) await $('#' + k).click();
  await $('label[for=m1]').click();
  await $('label[for=t1]').click();
  await wait(200);
  let c = await config();
  check(c.minel === 40 && c.only && c.red && c.flip && c.miles && c.theme === 1, at + 'Einstellungen ' + JSON.stringify(c));
  await $('#red').click();
  await $('.pcb').screenshot({ path: shot(`${name}-${lang}-${scheme}-hell`) });

  // Standort: Suche, Koordinaten mit Komma, Unsinn
  await $('#geo').fill('Sydney');
  await $('#f_geo button').click();
  await $('#geoList li').first().click();
  await wait(200);
  c = await config();
  check(c.place === 'Sydney' && c.lat < -33 && c.zone === 'Australia/Sydney' && c.tz.startsWith('AEST-10AEDT'), at + 'Ortssuche ' + JSON.stringify(c));
  await $('#lat').fill('48,14');
  await $('#lon').fill('11.58');
  await $('#f_loc button').click();
  await wait(200);
  check(Math.abs((await config()).lat - 48.14) < 1e-6, at + 'Komma in Koordinaten');
  await $('#lat').fill('95');
  await $('#f_loc button').click();
  check(await $('#msg.err').count() === 1 && Math.abs((await config()).lat - 48.14) < 1e-6, at + 'falsche Breite');
  await $('#zone').selectOption('Asia/Tokyo');
  await wait(200);
  check((await config()).tz === 'JST-9', at + 'Zeitzone');

  // Satelliten: hinzufügen, doppelt, auswählen, entfernen mit Rückfrage
  await $('#satid').fill('100271');
  await $('#f_sat button').click();
  await page.waitForFunction(() => document.querySelectorAll('.sat').length === 7);
  await $('#satid').fill('25544');
  await $('#f_sat button').click();
  await page.waitForSelector('#msg.err');
  await $('.sat .pick').nth(2).click();
  await page.waitForFunction(() => document.querySelectorAll('.sat')[2].classList.contains('cur'));
  await $('.sat .del').nth(6).click();
  await $('dialog button:not(.sec)').click();
  await page.waitForFunction(() => document.querySelectorAll('.sat').length === 6);

  // WLAN: Suche, Passwort, löschen
  await $('#scanBtn').click();
  await $('#scanList li.tap').nth(1).click();
  await $('#npw').fill('kurz');
  await $('#f_net button[type=submit]').click();
  await page.waitForSelector('#msg.err');
  await $('#npw').fill('lang genug 123');
  await $('#f_net button[type=submit]').click();
  await page.waitForFunction(() => document.querySelectorAll('#nets li').length === 2);
  check(!(await page.content()).includes('lang genug 123') && await $('#npw').inputValue() === '', at + 'Passwort bleibt stehen');
  await $('#nets li button').nth(1).click();
  await $('dialog button:not(.sec)').click();
  await page.waitForFunction(() => document.querySelectorAll('#nets li').length === 1);

  // Zurücksetzen
  await $('#rstSet').click();
  await $('dialog button:not(.sec)').click();
  await wait(300);
  c = await config();
  check(c.minel === 10 && c.place === 'Berlin' && c.lang === lang, at + 'Zurücksetzen');
  check(await $('#logList li').count() >= 2, at + 'Protokoll');

  // Abschnitte und Menü
  await $('#s_wifi').click();
  check(!(await $('#ssid').isVisible()), at + 'Zuklappen');
  if (name === 'handy') { await $('#menuBtn').click(); await wait(350); }
  await $('#nav a[href="#s_wifi"]').click();
  await wait(300);
  check(await $('#ssid').isVisible(), at + 'Menü öffnet den Abschnitt');
  await page.close();
}

(async () => {
  const browser = await chromium.launch();
  await Promise.all([['handy', 360, 740, 'de', 'light'], ['handy', 360, 740, 'en', 'dark'], ['desktop', 1280, 850, 'de', 'dark'], ['desktop', 1280, 850, 'en', 'light']]
    .map(a => run(browser, ...a).catch(e => check(false, a.join('/') + ': ' + e.message.split('\n').slice(0, 4).join(' ')))));
  await browser.close();
  console.log(failed ? 'FEHLGESCHLAGEN' : 'Webseite und Demo in Ordnung');
  process.exit(failed ? 1 : 0);
})();
