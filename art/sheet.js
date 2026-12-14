// Contact sheet of every sprite, as one web page: node art/sheet.js [out.html]
// Reads the sprites the game is built from (src/game/sprites_data.cpp), so it shows what is really in the game.
const fs = require('fs'), path = require('path');
const src = fs.readFileSync(path.join(__dirname, '../src/game/sprites_data.cpp'), 'utf8').replace(/\r/g, '');
const out = process.argv[2] || path.join(__dirname, 'sprite-sheet.html');
const tiles = [...src.matchAll(/static const uint8_t px_(\w+)\[\] = \{\n([\s\S]*?)\n\};/g)].map(([, name, body]) => {
  const rows = body.split('\n').map(l => l.split('//')[1].trim());
  const w = rows[0].length, h = rows.length;
  const dots = rows.flatMap((r, y) => [...r].map((c, x) =>
    `<rect x="${x}" y="${y}" width=".9" height=".9" class="${'XEM'.includes(c) ? 'x' : c === 'G' ? 'g' : 'o'}"/>`)).join('');
  return `<figure><svg viewBox="0 0 ${w} ${h}" width="${w * 6}" height="${h * 6}">${dots}</svg><figcaption>${name}</figcaption></figure>`;
});
if (!tiles.length) throw new Error('no sprites found');
fs.writeFileSync(out, `<!DOCTYPE html><meta charset="utf-8"><title>Lil Fella sprites</title>
<style>body{background:#c9ccc1;font:12px monospace;display:flex;flex-wrap:wrap;gap:16px;align-items:flex-end}
figure{margin:0;max-width:100%;overflow-x:auto}.x{fill:#22251f}.g{fill:#70746a}.o{fill:#b6baac}</style>
${tiles.join('\n')}
`);
console.log(tiles.length + ' sprites -> ' + out);
