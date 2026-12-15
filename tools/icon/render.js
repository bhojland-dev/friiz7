// Renders icon.html to Resources/Icon/friiz7-icon.png (1024x1024). Run: node tools/icon/render.js
const path = require('path');
const { chromium } = require('playwright');
(async () => {
  const browser = await chromium.launch();
  const page = await browser.newPage({ viewport: { width: 1024, height: 1024 } });
  await page.goto('file://' + path.join(__dirname, 'icon.html'));
  await page.evaluate(() => document.fonts.ready);
  await page.waitForTimeout(200);
  const el = await page.$('#icon');
  await el.screenshot({ path: path.resolve(__dirname, '..', '..', 'Resources', 'Icon', 'friiz7-icon.png'), omitBackground: true });
  await browser.close();
  console.log('Wrote Resources/Icon/friiz7-icon.png');
})();
