// Prüft die gebaute Demo in Chromium: Handy und Desktop, beide Sprachen, Knöpfe, keine JavaScript-Fehler.
//   python3 tools/build_demo.py && node tests/test_demo.js
const { chromium } = require('playwright');
const path = require('path');
const url = 'file://' + path.resolve(__dirname, '../build/demo/index.html');
let failed = 0;
const check = (ok, what) => { if (!ok) { failed++; console.log('FEHLER ' + what); } };

(async () => {
  const browser = await chromium.launch();
  await Promise.all([['handy', 360, 740], ['desktop', 1200, 850]].flatMap(([name, width, height]) => ['de', 'en'].map(async lang => {
    const page = await browser.newPage({ viewport: { width, height } });
    const at = `${name}/${lang}: `;
    page.on('pageerror', e => check(false, at + e.message));
    page.on('console', m => check(m.type() !== 'error', at + m.text()));
    await page.goto(url + '?lang=' + lang);
    const clock = () => page.textContent('#clock');
    const image = () => page.evaluate(() => document.getElementById('lcd').toDataURL());
    await page.waitForFunction(() => document.getElementById('clock').textContent);
    await page.waitForTimeout(300);
    check((await clock()).includes('2026') && (await clock()).includes('06:36'), at + 'Startzeit ' + await clock());
    check(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth), at + 'Seite zu breit');
    const small = await page.evaluate(() => [...document.querySelectorAll('button,select,input')].filter(e => e.offsetHeight < 44).map(e => e.id));
    check(!small.length, at + 'Tippflächen unter 44 px: ' + small);
    const radar = await image();
    await page.screenshot({ path: path.resolve(__dirname, `../build/demo-${name}-${lang}.png`), fullPage: true });
    await page.click('#key');
    await page.waitForTimeout(200);
    check(await image() !== radar, at + 'KEY wechselt die Ansicht nicht');
    for (const [id, times] of [['next', 3], ['nextVisible', 3]]) for (let i = 0; i < times; i++) {
      const before = await clock();
      await page.click('#' + id);
      await page.waitForTimeout(100);
      check(await clock() !== before && !(await page.textContent('#msg')), at + id + ' springt nicht');
    }
    // BOOT: nächster Satellit; KEY lang: Auto-Modus; Filter
    await page.click('#boot');
    check(await page.inputValue('#sat') === '1', at + 'BOOT wechselt den Satelliten nicht');
    await page.click('#key', { delay: 900 });
    check(await page.inputValue('#sat') === '-1', at + 'KEY lang schaltet den Auto-Modus nicht ein');
    const auto = await clock();
    await page.click('#next');
    await page.waitForTimeout(100);
    check(await clock() !== auto, at + 'Sprung im Auto-Modus');
    await page.waitForTimeout(300);
    await page.screenshot({ path: path.resolve(__dirname, `../build/demo-${name}-${lang}-auto.png`) });
    await page.click('#only');
    check(await page.getAttribute('#only', 'aria-pressed') === 'true', at + 'Filter');
    await page.selectOption('#sat', '2');   // Hubble steigt über Berlin nie auf
    await page.click('#next');
    check(await page.textContent('#msg') !== '', at + 'Hinweis bei Hubble fehlt');
    await page.click('#only');
    await page.selectOption('#sat', '0');
    await page.selectOption('#city', { label: 'Sydney' });
    check(await page.inputValue('#lat') === '-33.87', at + 'Koordinaten der Stadt');
    await page.fill('#lat', '-90');
    await page.dispatchEvent('#lat', 'change');
    await page.click('#next');
    check(await page.textContent('#msg') !== '', at + 'Hinweis ohne Überflug fehlt');
    await page.fill('#lat', '123');
    await page.dispatchEvent('#lat', 'change');
    check(/90/.test(await page.textContent('#msg')), at + 'falsche Breite angenommen');
    await page.close();
  })));
  await browser.close();
  console.log(failed ? 'FEHLGESCHLAGEN' : 'Demo in Ordnung');
  process.exit(failed ? 1 : 0);
})();
