// Turns the simulator's screenshots into the wiki's pictures.
//
//   cd sim && make && mkdir shots && ./sim wikishots shots && ./sim popshots shots
//   node ../docs/wiki/make-pictures.js shots ../docs/wiki/img
//
// Each .ppm (the whole 368x448 screen) becomes a .png named without its number. Needs nothing but Node.
const fs = require('fs'), path = require('path'), zlib = require('zlib');

// binary PPM as the simulator writes it: "P6\n<w> <h>\n255\n", then RGB bytes
function readPpm(file) {
  const b = fs.readFileSync(file);
  const m = b.toString('latin1', 0, 32).match(/^P6\s+(\d+)\s+(\d+)\s+255\s/);
  if (!m) throw new Error('not a binary PPM: ' + file);
  const w = +m[1], h = +m[2], rgb = b.subarray(m[0].length);
  if (rgb.length !== w * h * 3) throw new Error('wrong size: ' + file);
  return { w, h, rgb };
}

function chunk(type, data) {
  const body = Buffer.concat([Buffer.from(type), data]), out = Buffer.alloc(body.length + 8);
  out.writeUInt32BE(data.length, 0);
  body.copy(out, 4);
  out.writeUInt32BE(zlib.crc32(body), body.length + 4);
  return out;
}

// the box [left, top, right, bottom) of an image, as an RGB PNG
function png(im, [left, top, right, bottom]) {
  const w = right - left, h = bottom - top, stride = w * 3 + 1;
  const raw = Buffer.alloc(stride * h);
  for (let y = 0; y < h; y++) {
    // every row but the first is stored as its difference from the row above (PNG filter 2): the screens pack well so
    raw[y * stride] = y ? 2 : 0;
    for (let x = 0; x < w * 3; x++) {
      const at = ((top + y) * im.w + left) * 3 + x;
      raw[y * stride + 1 + x] = im.rgb[at] - (y ? im.rgb[at - im.w * 3] : 0);
    }
  }
  const head = Buffer.alloc(13);
  head.writeUInt32BE(w, 0);
  head.writeUInt32BE(h, 4);
  head.set([8, 2, 0, 0, 0], 8);   // 8 bits a channel, RGB
  return Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]),
    chunk('IHDR', head), chunk('IDAT', zlib.deflateSync(raw, { level: 9 })), chunk('IEND', Buffer.alloc(0))]);
}

const [src, out] = process.argv.slice(2);
if (!src || !out) { console.log('usage: node make-pictures.js <screenshot dir> <picture dir>'); process.exit(1); }
fs.mkdirSync(out, { recursive: true });
let n = 0;
for (const f of fs.readdirSync(src).filter(f => f.endsWith('.ppm')).sort()) {
  const name = f.slice(0, -4).replace(/^\d+_/, ''), im = readPpm(path.join(src, f));
  fs.writeFileSync(path.join(out, name + '.png'), png(im, [0, 0, im.w, im.h]));
  // the dot-matrix LCD on its own (with its frame), for the pages that only need that
  // (POP has the whole screen and a taller LCD, so its pictures are cut taller)
  fs.writeFileSync(path.join(out, name + '-lcd.png'), png(im, name.startsWith('pop_') ? [16, 52, 352, 412] : [16, 104, 352, 344]));
  n++;
}
console.log(n, 'pictures in', out);
