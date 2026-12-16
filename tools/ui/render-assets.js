// Renders the Friiz7 panel (panel.html) to Resources/UI/panel.jpg at 2x and writes
// Source/PanelGeometry.h with where every control is. Run: node tools/ui/render-assets.js
const path = require('path');
const fs = require('fs');
const { chromium } = require('playwright');

(async () => {
  const root = path.resolve(__dirname, '..', '..');
  const browser = await chromium.launch();
  const page = await browser.newPage({ viewport: { width: 1520, height: 536 }, deviceScaleFactor: 2 });
  await page.goto('file://' + path.join(__dirname, 'panel.html'));
  await page.waitForFunction(() => document.body.dataset.ready === '1');
  await page.evaluate(() => document.fonts.ready);
  await page.waitForTimeout(300);

  const geo = await page.evaluate(() => {
    const panel = document.querySelector('#panel > div').getBoundingClientRect();
    const rect = (el) => {
      const r = el.getBoundingClientRect();
      return [r.left - panel.left, r.top - panel.top, r.width, r.height].map((v) => Math.round(v * 10) / 10);
    };
    const out = { size: [panel.width, panel.height], items: {} };
    document.querySelectorAll('[data-g]').forEach((el) => { out.items[el.dataset.g] = rect(el); });
    out.whites = [...document.querySelectorAll('.wk')].map(rect);
    out.blacks = [...document.querySelectorAll('.bk')].map(rect);
    return out;
  });

  fs.mkdirSync(path.join(root, 'Resources', 'UI'), { recursive: true });
  const el = await page.$('#panel > div');
  await el.screenshot({ path: path.join(root, 'Resources', 'UI', 'panel.jpg'), type: 'jpeg', quality: 92 });

  // The cartridge (transparent PNG at 2x); the plugin draws its label text.
  const cart = await browser.newPage({ viewport: { width: 140, height: 170 }, deviceScaleFactor: 2 });
  await cart.goto('file://' + path.join(__dirname, 'cartridge.html'));
  await cart.waitForFunction(() => document.body.dataset.ready === '1');
  const cartGeo = await cart.evaluate(() => {
    const c = document.getElementById('cart').getBoundingClientRect();
    const l = document.querySelector('[data-g=label]').getBoundingClientRect();
    return { size: [c.width, c.height], label: [l.left - c.left, l.top - c.top, l.width, l.height] };
  });
  await (await cart.$('#cart')).screenshot({ path: path.join(root, 'Resources', 'UI', 'cartridge.png'), omitBackground: true });
  await browser.close();

  const r = (a) => `{ ${a.map((v) => v.toFixed(1) + 'f').join(', ')} }`;
  const it = geo.items;
  const list = (prefix, n, base = 0) =>
    Array.from({ length: n }, (_, i) => '        ' + r(it[prefix + (i + base)])).join(',\n');
  const h = `// Made by tools/ui/render-assets.js from tools/ui/panel.html. Do not edit by hand.
// Rectangles are { x, y, width, height } in panel pixels (the image is 2x this size).
#pragma once
#include <array>

namespace friiz::geometry
{
    using R = std::array<float, 4>;
    constexpr float width = ${geo.size[0].toFixed(1)}f, height = ${geo.size[1].toFixed(1)}f;
    constexpr R volumeSlot = ${r(it['slider-0'])};
    constexpr R dataSlot = ${r(it['slider-1'])};
    constexpr R noButton = ${r(it['no'])};
    constexpr R yesButton = ${r(it['yes'])};
    // STORE, MEM PROTECT INT, MEM PROTECT CART, OPERATOR SELECT, EDIT/COMPARE, MEMORY INT, MEMORY CART, FUNCTION
    constexpr std::array<R, 8> modeButtons { {
${list('mode-', 8)}
    } };
    constexpr std::array<R, 32> voiceButtons { {
${list('btn-', 32, 1)}
    } };
    constexpr R cartridgeSlot = ${r(it['cart'])};
    // The cartridge image (cartridge.png, 2x) and its label inside it.
    constexpr float cartridgeWidth = ${cartGeo.size[0].toFixed(1)}f, cartridgeHeight = ${cartGeo.size[1].toFixed(1)}f;
    constexpr R cartridgeLabel = ${r(cartGeo.label)};
    constexpr R led = ${r(it['led'])};
    constexpr R lcd = ${r(it['lcd'])};
    constexpr R pitchWheel = ${r(it['wheel-0'])};
    constexpr R modWheel = ${r(it['wheel-1'])};
    constexpr R keys = ${r(it['keys'])};
    constexpr std::array<R, ${geo.whites.length}> whiteKeys { {
${geo.whites.map((a) => '        ' + r(a)).join(',\n')}
    } };
    constexpr std::array<R, ${geo.blacks.length}> blackKeys { {
${geo.blacks.map((a) => '        ' + r(a)).join(',\n')}
    } };
}
`;
  fs.writeFileSync(path.join(root, 'Source', 'PanelGeometry.h'), h);
  console.log('Wrote Resources/UI/panel.jpg and Source/PanelGeometry.h');
})();
