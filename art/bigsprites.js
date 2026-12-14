// Big Blorbus (stage 5) pictures, built from shapes. Each function returns rows: X ink, E eye, M mouth, G grey, . empty.
'use strict';
const grid = (w, h) => Array.from({length: h}, () => Array(w).fill('.'));
const out = g => g.map(r => r.join(''));
// stamps rows at (x, y); a space leaves what is there
function put(g, x, y, rows) {
  rows.forEach((r, j) => [...r].forEach((c, i) => {
    if (c !== ' ' && y + j >= 0 && y + j < g.length && x + i >= 0 && x + i < g[0].length) g[y + j][x + i] = c;
  }));
}
// an ellipse in the box (x0, y0, w, h): its outline, the cells inside with a neighbour outside
function ell(g, x0, y0, w, h) {
  const cx = x0 + w / 2, cy = y0 + h / 2;
  const inside = (x, y) => ((x + .5 - cx) / (w / 2)) ** 2 + ((y + .5 - cy) / (h / 2)) ** 2 <= 1.0;
  for (let y = y0; y < y0 + h; y++)
    for (let x = x0; x < x0 + w; x++)
      if (inside(x, y) && ![[1, 0], [-1, 0], [0, 1], [0, -1]].every(([dx, dy]) => inside(x + dx, y + dy))) g[y][x] = 'X';
}
function bigBlobbert() {
  const g = grid(36, 25);
  ell(g, 0, 0, 36, 25);
  put(g, 11, 10, ['E', 'E', 'E']); put(g, 24, 10, ['E', 'E', 'E']);
  put(g, 8, 6, ['GG', 'G ']);   // the shine: well inside the outline (against it, he looked like a cracked egg)
  return out(g);
}
function alienCat() {
  const W = 17, g = grid(W, 25);
  const sym = (x, y, ch) => { g[y][x] = ch; g[y][W - 1 - x] = ch; };
  // antennae with glowing tips
  for (const y of [1, 2, 3, 4]) sym(6, y, 'X');
  for (const x of [5, 6, 7]) sym(x, 0, 'G');
  // head
  ell(g, 1, 5, 15, 11);
  // pointy cat ears rising from the head's top corners
  for (const [x, y] of [[2, 2], [2, 3], [3, 3], [2, 4], [4, 4], [2, 5], [3, 5], [4, 5], [3, 6]]) sym(x, y, 'X');
  // big slanted alien eyes
  for (const [x, y] of [[4, 8], [5, 8], [3, 9], [4, 9], [5, 9], [6, 9], [3, 10], [4, 10], [5, 10], [6, 10], [4, 11], [5, 11]]) sym(x, y, 'E');
  sym(4, 9, '.');   // a sparkle in each big round eye
  g[13][8] = 'M'; g[14][7] = 'M'; g[14][9] = 'M'; g[13][6] = '.';   // small w mouth
  // tuxedo: black jacket, white shirt in a V, bow tie
  for (let y = 16; y < 23; y++) for (let x = 2; x < 15; x++) g[y][x] = 'X';
  [[6, 10], [6, 10], [6, 10], [7, 9], [7, 9], [8, 8]].forEach(([a, b], i) => { for (let x = a; x <= b; x++) g[16 + i][x] = '.'; });
  for (const x of [6, 7, 9, 10]) g[16][x] = 'X';
  g[16][8] = 'G';
  for (const x of [3, 4, 5, 6, 10, 11, 12, 13]) g[23][x] = 'X';
  for (const x of [2, 3, 4, 5, 6, 10, 11, 12, 13, 14]) g[24][x] = 'X';
  return out(g);
}
// Big Ballboi in two layers so the hamster can slide around inside the ball: the shell (27x27) and the hamster (17x17,
// which sits at HAM_AT in the shell when the ball is still).
const HAM_AT = [5, 6];
function ballboiParts() {
  const sh = grid(27, 27);
  ell(sh, 0, 0, 27, 27); put(sh, 4, 3, ['GGG', 'G  ']);
  const h = grid(17, 17);
  ell(h, 0, 0, 5, 5); ell(h, 12, 0, 5, 5);                   // ears
  h[2][2] = 'G'; h[2][14] = 'G';
  ell(h, 0, 2, 17, 15);                                        // body
  for (const [x, y] of [[5, 7], [5, 8], [11, 7], [11, 8]]) h[y][x] = 'E';
  for (let y = 9; y < 13; y++) for (const x of [2, 3, 4, 12, 13, 14]) h[y][x] = 'G';   // stuffed cheeks
  for (const x of [7, 8, 9]) h[10][x] = 'M';
  h[11][8] = 'M';
  for (const x of [4, 5, 11, 12]) h[16][x] = 'X';              // feet
  return [out(sh), out(h)];
}
function ballboiWhole() {
  const [sh, h] = ballboiParts(), g = sh.map(r => [...r]), [ax, ay] = HAM_AT;
  h.forEach((r, y) => [...r].forEach((c, x) => { if (c !== '.' && c !== ' ') g[ay + y][ax + x] = c; }));
  return out(g);
}
module.exports = {bigBlobbert, alienCat, ballboiParts, ballboiWhole};
