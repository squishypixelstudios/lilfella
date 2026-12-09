# Slosh's scenes as the game draws them, in one page: art/slosh-preview.html.
#   python slosh-preview.py <path to the simulator>
# Every frame on the page comes out of the simulator (./sim sloshframes <scene> ...), so it is what the device shows:
# nothing here is drawn a second time by hand. Each card is a few home frames, the scene, and home again after, so the
# hand-over at both ends can be watched. Needs nothing but Python.
import base64, json, os, re, subprocess, sys, zlib

SCENES = [
    # title, sloshframes arguments, note
    ('At home, one meal in him', ['home', '12', '1', '14'], 'He rolls over and back; the lump rides his liquid.'),
    ('At home, three meals in him', ['home', '12', '3', '14'], 'As much as he holds.'),
    ('A meal, from the left', ['meal', '4', '0'], 'Nothing in him yet. He rolls to the food; three gulps make a lump.'),
    ('A meal, from the right', ['meal', '21', '1'], 'One meal in him already. The food lands on the side he has more room on.'),
    ('A snack, his third helping', ['snack', '9', '2'], 'The lump reaches its biggest.'),
    ('A meal that comes mid-roll', ['meal', 'roll', '1'], 'It carries on from how far over he was and where his liquid was.'),
    ('The box: one poop', ['box', '6', '2', '1'], 'The lump draws in, darkens where it floats, and sinks through him and out.'),
    ('The box: three poops', ['box', '6', '3', '3'], 'A full lump gives a piece to each.'),
    ('The box: nothing eaten', ['box', '20', '0', '1'], 'A lump gathers out of his liquid first. He starts where the box turns up, and ends beside it.'),
    ('A protest on the floor', ['floor', '8', '3'], 'His lump shrinks away as he strains.'),
    ('A pet, mid-roll', ['pet', 'roll', '1'], 'He rights himself where he is; the liquid settles as at home.'),
    ('No!', ['no', 'roll', '2'], 'His liquid goes from side to side.'),
    ('A gift', ['gift', '12', '1'], 'His way of hopping: his liquid thrown to one side. He never leaves the floor.'),
    ('Medicine, from the far right', ['meds', '22', '1'], 'He slides over as the needle comes, then takes it there.'),
    ('The lock', ['lock', '20', '3'], 'Over him where he sits.'),
    ('YEET, three meals in him', ['yeet', '12', '3'], 'The lump goes with the liquid.'),
    ('Level up', ['levelup', '3', '2'], 'He slides to the middle over the first two beats.'),
]

def frames(sim, args):
    out = subprocess.run([sim, 'sloshframes'] + args, stdout=subprocess.PIPE, check=True).stdout.decode('ascii')
    fr, cur = [], None
    for line in out.split('\n'):
        line = line.rstrip('\r')
        m = re.match(r'@ \w+ \d+ t=[\d.]+ x=[\d.-]+ screen=(\d+)', line)
        if m:
            cur = [int(m.group(1)), []]
            fr.append(cur)
        elif cur is not None and line != '':
            cur[1].append(line.ljust(40)[:40])
    return fr

def pack(fr):
    rows = max(len(f[1]) for f in fr)
    raw = bytearray()
    for _, rs in fr:
        rs = rs + [' ' * 40] * (rows - len(rs))
        for r in rs:
            raw += bytes(' .o#'.index(c) for c in r)
    # which frames are the scene (not home before or after it): runs of [first, count]
    scene, i = [], 0
    while i < len(fr):
        if fr[i][0] != 3:
            j = i
            while j < len(fr) and fr[j][0] != 3:
                j += 1
            scene.append([i, j - i])
            i = j
        else:
            i += 1
    return {'rows': rows, 'n': len(fr), 'scene': scene, 'z': base64.b64encode(zlib.compress(bytes(raw), 9)).decode('ascii')}

PAGE = r'''<!doctype html>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Lil Fella: Slosh preview</title>
<style>
:root { --bg: #e9ebe2; --card: #f5f6ef; --fg: #232a22; --muted: #5d675c; --line: #cfd4c6; --accent: #3c6b4a; --chip: #dde3d2; }
@media (prefers-color-scheme: dark) { :root { --bg: #161a16; --card: #1f251f; --fg: #e3e8dc; --muted: #9aa597; --line: #313a30; --accent: #8fc79c; --chip: #2a332a; color-scheme: dark; } }
* { box-sizing: border-box; }
body { background: var(--bg); color: var(--fg); font: 15px/1.5 system-ui, sans-serif; margin: 0; padding: 28px 16px 56px; }
.wrap { max-width: 1100px; margin: 0 auto; }
h1 { font-size: clamp(26px, 5vw, 38px); line-height: 1.1; margin: 0 0 6px; letter-spacing: -0.02em; }
.lede { color: var(--muted); max-width: 70ch; margin: 0 0 18px; }
.bar { display: flex; flex-wrap: wrap; gap: 10px 18px; align-items: center; padding: 12px 14px; background: var(--card); border: 1px solid var(--line); border-radius: 12px; margin-bottom: 20px; }
.bar label { font: 500 12px/1 ui-monospace, monospace; text-transform: uppercase; letter-spacing: .06em; color: var(--muted); display: flex; gap: 8px; align-items: center; }
.seg { display: inline-flex; border: 1px solid var(--line); border-radius: 8px; overflow: hidden; }
.seg button { font: inherit; font-size: 13px; padding: 6px 12px; background: transparent; color: var(--fg); border: 0; cursor: pointer; }
.seg button[aria-pressed="true"] { background: var(--accent); color: var(--bg); }
.grid { display: grid; grid-template-columns: repeat(auto-fill, minmax(300px, 1fr)); gap: 16px; }
.card { background: var(--card); border: 1px solid var(--line); border-radius: 14px; padding: 12px 12px 14px; display: flex; flex-direction: column; gap: 8px; min-width: 0; }
.card h2 { font-size: 17px; margin: 0; }
canvas { width: 100%; height: auto; image-rendering: pixelated; border-radius: 8px; border: 1px solid var(--line); display: block; cursor: pointer; }
.track { height: 6px; border-radius: 3px; background: var(--chip); position: relative; overflow: hidden; }
.track i { position: absolute; top: 0; bottom: 0; background: var(--accent); opacity: .45; }
.track b { position: absolute; top: 0; bottom: 0; width: 2px; background: var(--fg); }
.note { margin: 0; color: var(--muted); font-size: 13.5px; }
.key { color: var(--muted); font-size: 13px; margin-top: 18px; }
</style>
<div class="wrap">
  <h1>Slosh preview</h1>
  <p class="lede">Slosh's scenes, frame for frame as the game draws them (they come out of the simulator: <code>art/slosh-preview.py</code>). No wave marks on his liquid. What he eats is a grey lump floating in it, which stays in him at home and turns into the poop at the box. Each card plays a little of the home screen, the scene, and home again, so you can watch the hand-over at both ends: he should never jump. Click a screen to replay it.</p>
  <div class="bar">
    <label>Speed <span class="seg" id="spd"><button data-v="0.25" aria-pressed="false">&frac14;&times;</button><button data-v="0.5" aria-pressed="false">&frac12;&times;</button><button data-v="1" aria-pressed="true">1&times;</button></span></label>
    <label>Palette <span class="seg" id="pal"><button data-v="lcd" aria-pressed="true">LCD</button><button data-v="night" aria-pressed="false">Night</button></span></label>
  </div>
  <div class="grid" id="grid"></div>
  <p class="key">Under each screen: the bar is the whole clip, the darker stretch is the scene itself (the rest is the home screen), the mark is where it is now.</p>
</div>
<script>
const SCENES = __SCENES__;
const W = 40, SC = 8;
const PALS = { lcd: ['#c6c9be', '#b4b8ac', '#70746a', '#1e211c'], night: ['#000000', '#1e201d', '#686c64', '#d6dacd'] };
let pal = 'lcd', speed = 1;
async function unpack(z) {
  const bin = Uint8Array.from(atob(z), c => c.charCodeAt(0));
  return new Uint8Array(await new Response(new Blob([bin]).stream().pipeThrough(new DecompressionStream('deflate'))).arrayBuffer());
}
const cards = [];
(async () => {
  const grid = document.getElementById('grid');
  if (!('DecompressionStream' in window)) { grid.textContent = 'This browser is too old to unpack the frames: any current Chrome, Edge, Firefox or Safari will do.'; return; }
  for (const s of SCENES) {
    const el = document.createElement('section'); el.className = 'card';
    el.innerHTML = '<h2></h2><canvas width="' + W * SC + '" height="' + s.rows * SC + '"></canvas><div class="track"></div><p class="note"></p>';
    el.querySelector('h2').textContent = s.title; el.querySelector('.note').textContent = s.note;
    const tr = el.querySelector('.track');
    for (const [a, n] of s.scene) { const i = document.createElement('i'); i.style.left = a / s.n * 100 + '%'; i.style.width = n / s.n * 100 + '%'; tr.appendChild(i); }
    const mark = document.createElement('b'); tr.appendChild(mark);
    const cv = el.querySelector('canvas'); cv.setAttribute('aria-label', s.title);
    const c = { s, cv, mark, d: await unpack(s.z), t0: performance.now() };
    cv.addEventListener('click', () => { c.t0 = performance.now(); });
    grid.appendChild(el); cards.push(c);
  }
  requestAnimationFrame(loop);
})();
function loop(now) {
  for (const c of cards) {
    const s = c.s, T = s.n / 30 + 1.0, t = ((now - c.t0) / 1000 * speed) % T, f = Math.min(s.n - 1, Math.floor(t * 30));
    const g = c.cv.getContext('2d'), P = PALS[pal], o = f * W * s.rows;
    g.fillStyle = P[0]; g.fillRect(0, 0, c.cv.width, c.cv.height);
    for (let y = 0; y < s.rows; y++) for (let x = 0; x < W; x++) {
      const v = c.d[o + y * W + x];
      g.fillStyle = P[v === 0 ? 1 : v === 2 ? 2 : 3];
      if (v === 0) { g.globalAlpha = 0.45; g.fillRect(x * SC + 2, y * SC + 2, SC - 4, SC - 4); g.globalAlpha = 1; }
      else g.fillRect(x * SC + 1, y * SC + 1, SC - 2, SC - 2);
    }
    c.mark.style.left = f / s.n * 100 + '%';
  }
  requestAnimationFrame(loop);
}
function seg(id, fn) { const el = document.getElementById(id); el.addEventListener('click', e => { const b = e.target.closest('button'); if (!b) return; el.querySelectorAll('button').forEach(x => x.setAttribute('aria-pressed', x === b)); fn(b.dataset.v); }); }
seg('spd', v => { speed = parseFloat(v); });
seg('pal', v => { pal = v; });
</script>
'''

def main():
    if len(sys.argv) < 2:
        print('usage: python slosh-preview.py <path to the simulator>')
        return 1
    scenes = []
    for title, args, note in SCENES:
        fr = frames(sys.argv[1], args)
        if not fr:
            print('no frames for', args)
            return 1
        s = pack(fr)
        s['title'] = title
        s['note'] = note
        scenes.append(s)
        print('%-32s %4d frames, %2d rows, %5d bytes' % (title, s['n'], s['rows'], len(s['z'])))
    here = os.path.dirname(os.path.abspath(__file__))
    html = PAGE.replace('__SCENES__', json.dumps(scenes))
    with open(os.path.join(here, 'slosh-preview.html'), 'w', encoding='utf-8', newline='\n') as f:
        f.write(html)
    print('slosh-preview.html: %d bytes' % len(html))
    return 0

if __name__ == '__main__':
    sys.exit(main())
