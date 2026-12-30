// Offline acceptance checks. Use an existing Chromium binary via CHROME_BIN.
const assert = require('node:assert/strict');
const { resolve } = require('node:path');
const { pathToFileURL } = require('node:url');
const { chromium } = require('playwright-core');
const { source } = require('axe-core');

const url = pathToFileURL(resolve(__dirname, '../../index.html')).href;
const failures = [];
async function open(browser, mobile) {
  const context = await browser.newContext({
    viewport: mobile ? { width: 390, height: 844 } : { width: 1440, height: 900 },
    offline: true,
    hasTouch: mobile,
    isMobile: mobile,
    deviceScaleFactor: mobile ? 2 : 1,
    reducedMotion: 'reduce',
    locale: 'en-US',
  });
  const page = await context.newPage();
  page.setDefaultTimeout(5000);
  page.on('pageerror', (e) => failures.push(e.message));
  page.on('request', (r) => {
    if (/^https?:/i.test(r.url())) failures.push(r.url());
  });
  page.on('console', (m) => {
    if (m.type() === 'error') failures.push(m.text());
  });
  await page.goto(url);
  await page.waitForSelector('.loaded');
  await page.evaluate(() => document.fonts.ready);
  return page;
}

async function audit(page) {
  await page.addScriptTag({ content: source });
  const issues = await page.evaluate(async () => {
    const result = await axe.run({ runOnly: ['wcag2a', 'wcag2aa', 'wcag21a', 'wcag21aa'] });
    return result.violations.map((v) => [v.id, v.nodes.map((n) => n.target.join(' '))]);
  });
  failures.push(...issues);
}

async function checkDesktop(browser) {
  const page = await open(browser, false);
  const text = (sel) => page.textContent(sel);
  await audit(page);
  assert.equal(await text('#area'), '44,875');
  assert.equal(await text('#volume'), '6,144 m³');
  assert.equal(await text('.downhill strong'), '4 mm');
  assert.equal(await text('.uphill strong'), '72 mm');
  const point = await page.locator('.point').last().boundingBox();
  await page.mouse.click(point.x + point.width / 2, point.y + point.height / 2);
  assert.match(await text('#reading'), /72 mm\s+No road\s+15 mm/);
  await page.click('#switch');
  assert.equal(await text('#area'), '33,175');
  assert.equal(await text('#scenario'), 'Road absent');
  assert.equal(await text('.uphill strong'), '15 mm');
  assert.equal(await text('#clock'), '15:00');
  assert.match(await text('#reading'), /72 mm/);
  await page.keyboard.press('Escape');
  assert.equal(await page.isVisible('#reading'), false);
  await page.focus('canvas');
  await page.keyboard.press('Enter');
  assert.equal(await page.isVisible('#reading'), true);
  await page.keyboard.press('ArrowRight');
  await page.keyboard.press('Escape');
  await page.focus('input');
  await page.keyboard.press('Home');
  assert.equal(await text('#clock'), '00:00');
  assert.equal(await text('#volume'), '0 m³');
  assert.equal(await text('#area'), '0');
  await page.keyboard.press('ArrowRight');
  assert.equal(await text('#clock'), '00:30');
  await page.click('#play');
  await page.waitForFunction(() => document.querySelector('time').textContent === '01:00');
  await page.click('#switch');
  assert.equal(await text('#play span'), 'Pause');
  assert.equal(await text('#scenario'), 'Raised road');
  await page.click('#about');
  assert.equal(await page.isVisible('dialog'), true);
  const time = await text('#clock');
  await page.keyboard.press('Escape');
  assert.equal(await text('#play span'), 'Play');
  assert.equal(await text('#clock'), time);
  await page.click('#switch');
  assert.equal(await text('#clock'), time);
  await page.click('#switch');
  const rail = await page.locator('.rail').boundingBox();
  await page.mouse.click(rail.x + (rail.width * 2) / 3, rail.y);
  assert.equal(await text('#clock'), '10:00');
  assert.equal(await text('#area'), '19,625');
  await page.click('#switch');
  assert.equal(await text('#area'), '12,025');
  await page.click('#switch');
  if (await page.isVisible('#expand')) {
    await page.click('#expand');
    await page.waitForFunction(() => !!document.fullscreenElement);
    await page.click('#expand');
    await page.waitForFunction(() => !document.fullscreenElement);
  }
  await page.focus('input');
  await page.keyboard.press('End');
  await page.evaluate(() => {
    window.visited = [];
    new MutationObserver(() => visited.push(document.querySelector('#clock').textContent)).observe(
      document.querySelector('#clock'),
      { childList: true },
    );
    return true;
  });
  await page.click('#play');
  await page.waitForFunction(
    () => document.querySelector('time').textContent === '15:00' && window.visited.length > 1,
    null,
    { timeout: 30000 },
  );
  const observed = await page.evaluate(() => window.visited);
  assert.equal(observed.length, 31);
  assert.equal(observed[0], '00:00');
  assert.equal(await text('#play span'), 'Replay');
  console.log('Desktop controls, inspector, timeline and full replay passed');
}

async function checkPhone(browser) {
  const page = await open(browser, true);
  await audit(page);
  await page.tap('#switch');
  assert.equal(await page.textContent('#area'), '33,175');
  await page.tap('#play');
  await page.tap('#play');
  assert.equal(await page.textContent('#play span'), 'Play');
  await page.tap('#about');
  await page.tap('#close');
  for (const [width, height] of [
    [320, 568],
    [375, 667],
    [390, 844],
    [600, 800],
    [768, 1024],
    [900, 930],
    [950, 720],
    [1280, 720],
  ]) {
    await page.setViewportSize({ width, height });
    await page.waitForTimeout(80);
    const result = await page.evaluate(() => ({
      overflow: document.documentElement.scrollWidth - innerWidth,
      right: document.querySelector('.uphill').getBoundingClientRect().right,
      left: document.querySelector('.downhill').getBoundingClientRect().left,
    }));
    assert.equal(result.overflow, 0, 'Overflow at ' + width);
    assert.ok(result.right <= width && result.left >= 0);
  }
  console.log('Touch controls and eight viewport sizes passed');
}

(async () => {
  const browser = await chromium.launch({
    executablePath: process.env.CHROME_BIN || '/opt/google/chrome/chrome',
  });
  try {
    await Promise.all([checkPhone(browser), checkDesktop(browser)]);
    assert.deepEqual(failures, []);
    console.log('No external requests, page errors or automated accessibility violations');
  } finally {
    await browser.close();
  }
})().catch((e) => {
  console.error(e);
  process.exitCode = 1;
});
