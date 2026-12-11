# Lil Fella sprite source. Transcribed from the graph-paper drawings (one character = one LCD dot).
#   X = black dot   E = eye (black; hidden/changed when blinking)   M = mouth (black; animates when eating)
#   G = mid-grey dot (rubber, goo: anything that should read lighter than the outline)
#   - = blank, but it covers what is behind it (only in the scenery they walk through when they are out exploring)
#   . = empty
# Run:  python3 sprites.py            -> contact sheet PNG (for checking against the photos)
#       python3 sprites.py --cpp DIR  -> DIR/sprites_data.cpp + DIR/sprites.h
import sys

S = {}

def spr(name, txt, src=''):
    rows = [r.strip() for r in txt.strip('\n').split('\n')]
    w = max(len(r) for r in rows)
    rows = [r.ljust(w, '.') for r in rows]
    S[name] = (rows, src)

# ---------------------------------------------------------------------------------------------
# THE DROPPER: where a Lil Blob comes from. Push the rubber bulb and a drop squeezes out, falls and
# splats into the first Lil Blob.
# ---------------------------------------------------------------------------------------------
spr('DROPPER', '''
...XXX...
..XGGGX..
..XGGGX..
..XGGGX..
..XGGGX..
.XXXXXXX.
...X.X...
...X.X...
...X.X...
...X.X...
...XGX...
...XGX...
...XGX...
....X....
''', 'eyedropper (option A): grey rubber bulb, thin glass, blob goo at the bottom')
spr('DROPPER_SQ', '''
.........
.........
.........
.XXXXXXX.
.XGGGGGX.
.XXXXXXX.
...X.X...
...X.X...
...X.X...
...X.X...
...X.X...
...X.X...
...XGX...
....X....
''', 'the eyedropper squeezed: bulb flattened, the goo pushed down to the tip')
spr('BLOBDROP', '''
.G.
GGG
GGG
.G.
''', 'the drop of blob goo on its way down')
spr('DROPLONG', '''
.G.
.G.
GGG
GGG
.G.
''', 'the drop stretched as it falls fast')
spr('SKYCLOUD', '''
..XX....
.X..XX..
X.....X.
.XXXXXXX
''', 'a little cloud rushing past while the drop falls from the sky')
# The landing, frame by frame: the goo splats flat, pulls itself back together, springs up too far, squishes
# down, and wobbles until it settles as the Lil Blob (BABY_IDLE). All sit on the floor.
spr('GOO_SPLAT', '''
...G......G......G...
.GGGGGGGGGGGGGGGGGGG.
GGGGGGGGGGGGGGGGGGGGG
''', 'landing 1: splat! the goo spreads out flat, spattering')
spr('GOO_POOL', '''
....GGGGGGG....
..GGGGEGEGGGG..
GGGGGGGGGGGGGGG
''', 'landing 2: a puddle with eyes, gathering itself')
spr('GOO_MOUND', '''
...GGGGG...
.GGGGGGGGG.
GGGGEGEGGGG
GGGGGGGGGGG
''', 'landing 3: the goo heaps up')
spr('BLOB_RISE', '''
..X...X..
.X.XXX.X.
.X.....X.
X.......X
X..E.E..X
X.......X
X.......X
.X.....X.
.XGGGGGX.
..XXXXX..
''', 'landing 4: it springs up too tall (goo still settling at the bottom)')
spr('BLOB_SQUASH', '''
.....X...X.....
...XX.XXX.XX...
.XX.........XX.
X....E...E....X
.XXXXXXXXXXXXX.
''', 'landing 5: squished flat on the way back down')
spr('BLOB_TALLISH', '''
...X...X...
..X.XXX.X..
.X.......X.
X...E.E...X
X.........X
X.........X
.X.......X.
..XXXXXXX..
''', 'landing 6: a smaller bounce up')
spr('BLOB_WIDE', '''
....X...X....
..XX.XXX.XX..
.X.........X.
X....E.E....X
X...........X
.XXXXXXXXXXX.
''', 'landing 7: a last wobble, a little wide')

# ---------------------------------------------------------------------------------------------
# BABY (right-hand page of the sideways photo, the little "nam?" set)
# ---------------------------------------------------------------------------------------------
spr('BABY_IDLE', '''
...X...X...
..X.XXX.X..
.X.......X.
X...E.E..XX
X.........X
.X.......X.
..XXXXXXX..
''', 'sideways photo, right page, middle-left')
spr('BABY_HOP', '''
..X...X..
.X.XXX.X.
X.......X
X..E.E..X
X.......X
.XXXXXXX.
''', '"nam?" (legs removed)')
spr('BABY_BLINK', '''
...X...X...
..X.XXX.X..
.X.......X.
.X..X.X..X.
.X.......X.
.X.......X.
..XXXXXXX..
''', 'middle-right (eyes closed)')
spr('BABY_SLEEP1', '''
...X...X...
..X.XXX.X..
.X.......X.
X........XX
X..XX.XX.XX
.X.......X.
..XXXXXXX..
''', 'top-right + Z')
spr('BABY_SLEEP2', '''
...X...X...
..X.XXX.X..
.X.......X.
X........XX
X..XX.XX.XX
.X......XXX
..XXXXXXX..
''', 'bottom-left + Z')
spr('S0C_IDLE', '''
...X...X...
..X.XXX.X..
..X.....X..
.X..E.E..X.
X.........X
X....X....X
.XX.....XX.
..X.....X..
..X..M..X..
...XX.XX...
''', '"full cheeks" drawing, now the Cheeks child look')

# Lil Blunkus (teen) blobs (2026-11-03)
spr('TN_BEAN', '''
...XXXXXX....
..X......X...
.X........X..
.X..E...E..X.
.X..E...E..X.
..X.........X
..X...M.....X
.X...M.M....X
X..........X.
X.........X..
.XXXXXXXXX...
''', 'new: Bean: leaning bean')
spr('TN_BUN', '''
.......X.......
......X.X......
....XX.X.XX....
..XX.......XX..
.X...........X.
X...E.....E...X
X...E.....E...X
X......M......X
X.....M.M.....X
.X...........X.
..XXXXXXXXXXX..
''', 'new: Bun: steamed bun, pinched top')
spr('TN_CURL', '''
....XXX.........
...X...X........
....XX.X........
...XXXXXX.......
.XX......XX.....
X..........X....
X..E....E..X.XX.
X..E....E..XX..X
X..........X.X.X
X...M..M...X..X.
X....MM....X....
.X........X.....
..XXXXXXXX......
''', 'new: Curly: round blob, curly tail and a silly curl on top')
spr('TN_BEAN_EAT', '''
...XXXXXX....
..X......X...
.X........X..
.X..E...E..X.
.X..E...E..X.
..X.........X
..X...M.....X
.X...M.M....X
X....MMM...X.
X.........X..
.XXXXXXXXX...
''', 'eating: mouth open')
spr('TN_BUN_EAT', '''
.......X.......
......X.X......
....XX.X.XX....
..XX.......XX..
.X...........X.
X...E.....E...X
X...E.....E...X
X......M......X
X.....M.M.....X
.X....MMM....X.
..XXXXXXXXXXX..
''', 'eating: mouth open')
spr('TN_CURL_EAT', '''
....XXX.........
...X...X........
....XX.X........
...XXXXXX.......
.XX......XX.....
X..........X....
X..E....E..X.XX.
X..E....E..XX..X
X..........X.X.X
X...M..M...X..X.
X...MMMM...X....
.X...MM...X.....
..XXXXXXXX......
''', 'eating: mouth open')

# ---------------------------------------------------------------------------------------------
# STAGE 0  (portrait page, box [0])
# ---------------------------------------------------------------------------------------------
spr('S0_IDLE', '''
.....XXXXX.....
...XX.....XX...
..X.........X..
.X...........X.
.X...E...E...X.
X....E...E....X
X.............X
X.............X
.X...........X.
..X.........X..
...XX.....XX...
.....XXXXX.....
''', 'Blobbert (Lil Blub): big and round, just eyes (no ears, mouth, tail or legs)')
spr('S0_SLEEP', '''
.....XXXXX.....
...XX.....XX...
..X.........X..
.X...........X.
.X...........X.
X...XX...XX...X
X.............X
X.............X
.X...........X.
..X.........X..
...XX.....XX...
.....XXXXX.....
''', 'Blobbert asleep: eyes shut (Z drawn separately)')

# ---------------------------------------------------------------------------------------------
# STAGE 1  (portrait page box [1]  +  the revised one with the "remove" notes)
# ---------------------------------------------------------------------------------------------

# ---------------------------------------------------------------------------------------------
# STAGE 2  ("stage 2" on the sideways photo, and its bigger redraw on the 4th photo)
# ---------------------------------------------------------------------------------------------

# ---------------------------------------------------------------------------------------------
# ADULTS (final evolution choice)
# ---------------------------------------------------------------------------------------------

# ---------------------------------------------------------------------------------------------
# NEW ART in the same style (2026-11-03): one more child, teen and adult, so every evolution is a choice
# ---------------------------------------------------------------------------------------------
spr('S0B_IDLE', '''
...X.....X...
..X.X...X.X..
.X...XXX...X.
.X.........X.
X..E.....E..X
X...........X
X.XX..M..XX.X
X....M.M....X
.X.........X.
..XXXXXXXXX..
''', 'Mochi (Lil Blub): round with cheek lines; 13 wide, between Cheeks and Blobbert')
spr('S1C_IDLE', '''
.....X.....X....
....X.X...X.X...
...X...XXX...X..
...X.........X..
..X..E.....E..X.
.X.............X
.X......M......X
.XX....M.M....XX
..XX.........XX.
...XG.X...X.GX..
...XG..XXX..GX..
...XGGX...XGGX..
.X.XGGG...GGGX..
..XXGGGGGGGGGX..
...XGGX...XGGX..
...XXXX...XXXX..
''', 'Dapper: round with big cheeks, in a tuxedo (grey jacket, white shirt front, bow tie, dark trousers); drawn facing right, his tail out behind on the left (an adult look)')
spr('S1C_MONO', '''
.....X.....X....
....X.X...X.X...
...X...XXX...X..
...X.........X..
..X..E.....EX.X.
.X.........XX..X
.X......M...G..X
.XX....M.M..G.XX
..XX........GXX.
...XG.X...X.GX..
...XG..XXX..GX..
...XGGX...XGGX..
.X.XGGG...GGGX..
..XXGGGGGGGGGX..
...XGGX...XGGX..
...XXXX...XXXX..
''', 'Dapper with his monocle in (now and then, on the home screen): a lens over his front eye, its chain down to his lapel')
spr('AD_LOAF', '''
...X.......X........
..X.X.....X.X.......
.X...XXXXX...X......
.X...........X......
X..E.......E..X.....
X......M......X.....
X.....M.M.....XXXXXX
.X................XX
X..................X
X..................X
.XXXXXXXXXXXXXXXXXX.
''', 'new: "Loaf" adult, a chonky loaf with a curled tail')

# Blob adults (2026-11-03): rounder, less fella-like finals
spr('AD_PUDDLE', '''
.....XXXXXXXX.......
...XX........XX.....
..X............X....
.X....E.....E...X...
.X....E.....E....X..
X........M.......XX.
X..................X
.X..XXX.......XX..X.
..XX...XXXXXXX..XX..
''', 'new: Puddle: melted flat')
spr('AD_JELLY', '''
.....XXXX.....
...XX....XX...
..X........X..
.X.XX.......X.
.X.X........X.
X.....E...E..X
X.....E...E..X
X............X
X.......M....X
X......M.M...X
X............X
X............X
.X.X.X..X.X.X.
X.X.X.XX.X.X.X
''', 'new: Jelly: wobbly gumdrop with a shine')
spr('TN_SPROUT', '''
..XXX.....XXX..
.X...X...X...X.
..XX..X.X..XX..
....XX.X.XX....
.......X.......
....XXXXXXX....
..XX.......XX..
.X...........X.
X...E.....E...X
X...E.....E...X
X......M......X
X.....M.M.....X
.X...........X.
..X.........X..
...XXXXXXXXX...
''', 'new: Sprout: a leaf grew on top')
spr('AD_DANGO', '''
X....XXX....X
.X.XX...XX.X.
XXX.X...X.XXX
..X.X...X.X..
XXX...X...XXX
...XX...XX...
..X..XXX..X..
.X.........X.
X...........X
X..EE...EE..X
X...........X
.X.........X.
..XXXXXXXXX..
''', 'SpikyBoi: a spiky cactus (static: no face) growing out of his pot; the pot has his eyes (and is his mouth)')
spr('AD_PUFF', '''
.....XX.....XX.....
...XX..X...X..XX...
..X.....XXX.....X..
.X...............X.
X....E.......E....X
X....E.......E....X
X.................X
X........M........X
X.......M.M.......X
X.................X
.X...............X.
..XXXXXXXXXXXXXXX..
....X.X.....X.X....
''', 'new: Puff: cloud blob on tiny nubs')

spr('TN_SLOSH', '''
....XXXXXXX....
..XX.......XX..
.X...........X.
X...E.....E...X
X......M......X
X...G.......G.X
X.............X
XGGGGG.GGGGG.GX
XGG.GGGGGGGGGGX
.XGGGGGGG.GGGX.
..XXGGGGGGGXX..
....XXXXXXX....
''', 'new: Slosh: half-full liquid blob (Lil Blunkus, from Blobbert or Cheeks). No wave marks on the liquid: its top is where the grey stops')
spr('TN_WOBBLES', '''
...XXXXXXX...
..X.......X..
.X.........X.
..X..E.E..X..
.X.........X.
..X...M...X..
.X.........X.
..X.......X..
.X.........X.
..XXXXXXXXX..
''', 'new: Wobbles: wobbly-sided jelly (Lil Blunkus, from Mochi)')
spr('TN_MALLOW', '''
..XXXXXXXX..
.XGGGGGGGGX.
XGGGGGGGGGGX
X..........X
X.E......E.X
X.E......E.X
X..........X
X....M.....X
X..........X
.XXXXXXXXXX.
''', 'new: Mallow: toasted marshmallow (Lil Blunkus, from Mochi)')
spr('TN_TOASTY', '''
..XXXXXXXX..
.XGGGGGGGGX.
X..........X
.XX......XX.
..X.E..E.X..
..X..MM..X..
..X......X..
..X......X..
..XXXXXXXX..
''', 'new: Toasty: a slice of toast (Lil Blunkus, from Mochi)')
spr('AD_MARSHY', '''
..XXXXXXXXXXXXX..
.XGGG..GGGGG..GX.
XGG....GGGGGG...X
.XXXXXXXXXXXXXXX.
...X.........X...
...X..E...E..X...
...X....M....X...
...X.........X...
..XXXXXXXXXXXXX..
..X.X..X.X..X.X..
''', 'new: Marshy: a mossy mushroom')
spr('AD_BOOP', '''
.....XXX.....
....XGGGX....
....XGGGX....
.....XXX.....
.....X.X.....
.....X.X.....
..XXXX.XXXX..
.X.........X.
X..E.....E..X
X...........X
X.....M.....X
X...........X
.X.........X.
..XXXXXXXXX..
''', 'new: Boop: a blob with a tall button-stalk')
spr('AD_FUBZ', '''
....X.......X....
...X.X.....X.X...
...X..XXXXX..X...
..X...........X..
..X...E...E...X..
.X......X......X.
X...............X
X.XX.........XX.X
.X..XX.....XX..X.
.X......M......X.
..X...........X..
...XXXXXXXXXXX...
.....X.....X.....
''', 'new: Fubz: Cheeks all grown up')
spr('AD_NIMBUS', '''
.....XXXX........
...XXGGGGXXXX....
..XGGGGGGGGGGXX..
.XGGGGGGGGGGGGGX.
XGGG.E.GGG.E.GGGX
XGGGGGGGMGGGGGGGX
.XGGGGGGGGGGGGGX.
..XXGGGGGGGGGXX..
....XXXXXXXXX....
..G....G....G....
......G....G.....
..G....G....G....
''', 'new: Nimbus: a rain cloud')
spr('AD_BALLBOI', '''
......XXXXX......
....XX.....XX....
..XXG........XX..
.XXG..........XX.
.X.G...........X.
XX.............XX
X....XX...XX....X
X...X..XXX..X...X
X...X.......X...X
XX..X.E...E.X..XX
.X..X...M...X..X.
.XX..X.....X..XX.
..XX..XXXXX..XX..
....XX.....XX....
......XXXXX......
''', 'new: Ballboi: a hamster in a ball')

# open-mouth eating frames for the newer looks: the same sprite with the mouth dropped one dot lower
def eat_from(base):
    rows, _ = S[base]
    out = [list(r) for r in rows]
    for y, r in enumerate(rows[:-1]):
        for x, ch in enumerate(r):
            if ch == 'M' and rows[y + 1][x] == '.':
                out[y + 1][x] = 'M'
    spr(base + '_EAT', '\n'.join(''.join(r) for r in out), 'eating: mouth open')
for _n in ('TN_SLOSH', 'TN_WOBBLES', 'TN_MALLOW', 'TN_TOASTY', 'AD_MARSHY', 'AD_BOOP', 'AD_FUBZ', 'AD_NIMBUS', 'AD_BALLBOI'):
    if _n == 'AD_FUBZ':   # dropping his mouth a dot left a stray dot under it: his open mouth goes wide instead
        spr('AD_FUBZ_EAT', S['AD_FUBZ'][0][:9] and '\n'.join(S['AD_FUBZ'][0][:9] + ['.X.....MMM.....X.'] + S['AD_FUBZ'][0][10:]), 'eating: mouth open (wide)')
    else:
        eat_from(_n)

# ---------------------------------------------------------------------------------------------
# BIG BLORBUS: the last stage (a full TRAIN bar). Drawn in bigsprites.py.
# ---------------------------------------------------------------------------------------------
import bigsprites as _bs
def _dots(rows): return '\n'.join(r.replace(' ', '.') for r in rows)
spr('BB_BLOBBERT', _dots(_bs.big_blobbert()), 'Big Blobbert: just eyes. Squishes against the screen sides')
spr('BB_BALLBOI', _dots(_bs.ballboi_whole()), 'Big Ballboi: a bigger hamster in a bigger ball')
spr('BB_BALL_SHELL', _dots(_bs.ballboi_parts()[0]), 'Big Ballboi: just the ball')
spr('BB_BALL_HAM', _dots(_bs.ballboi_parts()[1]), 'Big Ballboi: just the hamster, who slides around inside')
spr('BB_ALIEN', _dots(_bs.alien_cat()), 'Alien cat in a tuxedo')

# ---------------------------------------------------------------------------------------------
# GAME-ONLY minis: Lil Blob and the Lil Blubs drawn smaller for Guess and Dodge, so the young fit between
# falling things more easily. Bigger looks play at full size (and have a harder time).
# ---------------------------------------------------------------------------------------------
spr('MINI_BLOB', '''
.X...X.
X.XXX.X
X.E.E.X
X.....X
.XXXXX.
''', 'game-only: small Lil Blob')
spr('MINI_ROUND', '''
..XXX..
.X...X.
X.E.E.X
X.....X
.X...X.
..XXX..
''', 'game-only: small Blobbert')
spr('MINI_MOCHI', '''
.X...X.
X.XXX.X
X.E.E.X
X..M..X
.XXXXX.
''', 'game-only: small Mochi')
spr('MINI_CHEEKS', '''
.X...X.
X.XXX.X
X.E.E.X
XX.M.XX
.X...X.
..XXX..
''', 'game-only: small Cheeks')
spr('MINI_PUFF', '''
...XX...XX...
..X..XXX..X..
.X.........X.
X..E.....E..X
X..E.....E..X
X...........X
X.....M.....X
X....M.M....X
.X.........X.
..XXXXXXXXX..
..X.X...X.X..
''', 'game-only: Puff for JUMP (the full 19-dot cloud is too wide to clear things with one jump)')
spr('MINI_ALIEN', '''
.G.....G.
..X...X..
.XXXXXXX.
X.E...E.X
X.E...E.X
.X..M..X.
..XXXXX..
.XXXGXXX.
.XXX.XXX.
XXX...XXX
''', 'game-only: the Alien Cat for JUMP, in his jet boots (his tall picture shrunk to the game size was a smear)')
spr('MINI_LOAF', '''
.X.....X.....
X.X...X.X....
X..XXX..X....
X.E...E.X....
X...M...X....
X..M.M..XXXXX
.X.........XX
X...........X
.XXXXXXXXXXX.
''', 'game-only: Loaf for JUMP (20 dots is too wide to clear things with one jump)')
spr('MINI_PUDDLE', '''
...XXXXXX....
.XX......XX..
X..E...E...X.
X..E...E....X
X.....M.....X
.X..XX...XX.X
..XX..XXX..X.
''', 'game-only: Puddle for JUMP (20 dots is too wide to clear things with one jump)')
# dodge: more things to fall
spr('PEBBLE', '''
XX
XX
''', 'dodge: a small pebble')
spr('BOOK', '''
XXXXX
X...X
XXXXX
''', 'dodge: a wide book')

# dodge game: things that fall from the ceiling, and her lives
spr('DROP', '''
.X.
XXX
XXX
.X.
''')
spr('SOCK', '''
XX.
XX.
XXX
.XX
''')

# ---------------------------------------------------------------------------------------------
# EATING: mouth wide open (nose, the two cheek dots, and the jaw dropped under them). Chewing frames use the
# normal drawing with the eyes closed, so nothing flickers.
# ---------------------------------------------------------------------------------------------
spr('S1C_EAT', '''
.....X.....X....
....X.X...X.X...
...X...XXX...X..
...X.........X..
..X..E.....E..X.
.X.............X
.X......M......X
.XX....M.M....XX
..XX...MMM...XX.
...XG.X...X.GX..
...XG..XXX..GX..
...XGGX...XGGX..
.X.XGGG...GGGX..
..XXGGGGGGGGGX..
...XGGX...XGGX..
...XXXX...XXXX..
''', 'Dapper eating: mouth open')
spr('AD_LOAF_EAT', '''
...X.......X........
..X.X.....X.X.......
.X...XXXXX...X......
.X...........X......
X..E.......E..X.....
X......M......X.....
X.....M.M.....XXXXXX
.X.....M..........XX
X..................X
X..................X
.XXXXXXXXXXXXXXXXXX.
''', 'eating: mouth open (a little diamond: a filled bar under the nose read as a toothbrush moustache once stretched)')
# Loaf's rare idle (all his hearts full): he turns into a big round loaf of bread for a few seconds. 21 wide, so the
# face sits dead centre.
spr('BREAD', '''
....X...........X....
...X.X.XXXXXXX.X.X...
..X...X.......X...X..
..X.....G..G..G...X..
.X.....G..G..G.....X.
.X....G..G..G......X.
X...................X
X...................X
X...................X
X....E.........E....X
X.........M.........X
.X.......M.M.......X.
..XXXXXXXXXXXXXXXXX..
''', 'Loaf as bread: a round loaf with three slashes in its top, his ears still on')
spr('AD_PUDDLE_EAT', '''
.....XXXXXXXX.......
...XX........XX.....
..X............X....
.X....E.....E...X...
.X....E.....E....X..
X.......M.M......XX.
X.......MMM........X
.X..XXX.......XX..X.
..XX...XXXXXXX..XX..
''', 'eating: mouth open')
spr('AD_JELLY_EAT', '''
.....XXXX.....
...XX....XX...
..X........X..
.X.XX.......X.
.X.X........X.
X.....E...E..X
X.....E...E..X
X............X
X.......M....X
X......M.M...X
X......MMM...X
X............X
.X.X.X..X.X.X.
X.X.X.XX.X.X.X
''', 'eating: mouth open')
spr('TN_SPROUT_EAT', '''
..XXX.....XXX..
.X...X...X...X.
..XX..X.X..XX..
....XX.X.XX....
.......X.......
....XXXXXXX....
..XX.......XX..
.X...........X.
X...E.....E...X
X...E.....E...X
X......M......X
X.....M.M.....X
.X....MMM....X.
..X.........X..
...XXXXXXXXX...
''', 'eating: mouth open')
spr('AD_DANGO_EAT', '''
X....XXX....X
.X.XX...XX.X.
XXX.X...X.XXX
..X.X...X.X..
XXX...X...XXX
...XX...XX...
..X..XXX..X..
.X.........X.
X...E...E...X
X..E.E.E.E..X
X...........X
.X.........X.
..XXXXXXXXX..
''', 'eating: happy eyes (the pot is his mouth)')
spr('AD_PUFF_EAT', '''
.....XX.....XX.....
...XX..X...X..XX...
..X.....XXX.....X..
.X...............X.
X....E.......E....X
X....E.......E....X
X.................X
X........M........X
X.......M.M.......X
X.......MMM.......X
.X...............X.
..XXXXXXXXXXXXXXX..
....X.X.....X.X....
''', 'eating: mouth open')

# ---------------------------------------------------------------------------------------------
# ITEMS (bubble and "tetris" poo are straight from the drawing)
# ---------------------------------------------------------------------------------------------
spr('BUBBLE', '''
.X.
X.X
.X.
''', 'a bubble they blow (the currency): tap it to pop it')
spr('POO', '''
.X.
XXX
''')
spr('STINK1', '''
X..
.X.
X..
''')
spr('STINK2', '''
.X.
X..
.X.
''')
spr('ZZ', '''
XXXX
..X.
.X..
XXXX
''', 'the Z from the sleeping drawings')
spr('ZBIG', '''
XXXXX
...X.
..X..
.X...
XXXXX
''')
spr('ZSMALL', '''
XXX
.X.
XXX
''')
spr('MEAL', '''
.XXXX...X
X....X.XX
X.X...X.X
X....X.XX
.XXXX...X
''')
spr('MEAL2', '''
.XXXX....
X....X...
X.X...X..
X....X...
.XXXX....
''')
spr('MEAL3', '''
.XX......
X..X.....
X.X......
X..X.....
.XX......
''')
spr('SNACK', '''
.XXX.
X.X.X
XX.XX
X.X.X
.XXX.
''')
spr('SNACK2', '''
.XXX.
X.X..
XX...
X.X..
.XXX.
''')
spr('SNACK3', '''
.X...
X....
X....
X....
.X...
''')
spr('HEART', '''
.XX.XX.
XXXXXXX
XXXXXXX
.XXXXX.
..XXX..
...X...
''')
spr('HEART_E', '''
.XX.XX.
X..X..X
X.....X
.X...X.
..X.X..
...X...
''')
spr('SKULL', '''
.XXXXX.
XXXXXXX
X..X..X
XXXXXXX
.XX.XX.
.X.X.X.
''')
# YEET: the sling and what's out there past the edge of the screen
spr('Y_SLING', '''
X...X
X...X
.X.X.
..X..
..X..
..X..
..X..
.XXX.
''', 'YEET: the slingshot (the band is drawn between the prongs)')
spr('Y_TRAMP', '''
XXXXXXX
.X...X.
X.....X
''', 'YEET: a trampoline (big bounce up)')
spr('Y_ROCK', '''
..XXX.
.X...X
X..X.X
XXXXXX
''', 'YEET: a rock (knocks you back)')
spr('Y_BIRD1', '''
X...X
.X.X.
..X..
''', 'YEET: a bird, wings up')
spr('Y_BIRD2', '''
.....
.XXX.
X.X.X
''', 'YEET: a bird, wings down')
spr('Y_CLOUD', '''
..XX....
.X..XX..
X.....X.
.XXXXXXX
''', 'YEET: a cloud (soft: slows you, or bounces you gently off the top)')
spr('Y_MUD', '''
.GGGGGG.
GGGGGGGG
''', 'YEET: mud (stops a roll dead)')
spr('Y_SPRING', '''
.XXX.
XX.XX
..X..
.X.X.
..X..
.XXX.
''', 'YEET: a spring mushroom (boing: up and on)')
spr('Y_BUMPER', '''
.XXX.
X.G.X
XGGGX
X.G.X
.XXX.
''', 'YEET: a bumper (pinball: bounces you off it, harder)')
spr('Y_POST', '''
X
X
X
''', 'YEET: a distance marker')
# Cheeks in YEET (his game size is MINI_CHEEKS, 7x6): cramming his cheeks in the sling, blown up into two balloons in
# the air, and letting it all out when he's down (PFFT)
spr('Y_CHEEKS_STUFF', '''
..X...X..
.X.XXX.X.
.X.....X.
X.EE.EE.X
X.......X
XG..M..GX
.X.....X.
..XXXXX..
''', 'YEET: Cheeks cramming his cheeks in the sling (eyes squeezed to lines)')
spr('Y_CHEEKS_BALLOON', '''
...X.....X...
..X.XXXXX.X..
.XX.......XX.
X....E.E....X
XG.........GX
X.....M.....X
.X.........X.
..XXXXXXXXX..
''', 'YEET: Cheeks with his cheeks blown up like balloons')
spr('Y_CHEEKS_BLOW', '''
.X...X.
X.XXX.X
X.G.G.X
X..X..X
.XX.XX.
..XXX..
''', 'YEET: Cheeks letting the air out (PFFT): eyes shut, mouth an o')
# What made them sick (shown beside the head, blinking; a number beside it when they've got more than one)
spr('SICK_BUG', '''
X.X.X.X
.XXXXX.
XX.X.XX
.XXXXX.
X.X.X.X
''', 'sick: the starter bug (a germ)')
spr('SICK_HUNGER', '''
..X.X..
...X...
..X.X..
XXXXXXX
.X...X.
..XXX..
''', 'sick: from going hungry (an empty bowl, crossed out)')
spr('SICK_LIGHT', '''
X.....X
..XXX..
.X...X.
.X...X.
..X.X..
..XXX..
''', 'sick: a night with the light on (a lit bulb)')
spr('SYRINGE', '''
....X.......
.XXXXXXXXXX.
XX........XX
.XXXXXXXXXX.
....X.......
''')
spr('KNIFE', '''
XXXXXXXXXXXXXXXXXXX
X----------XGGGGGGX
.X---------XXXXXXXX
..XXXXXXXXXX.......
''', "Toasty's medicine: a bread knife (point left, edge down) that slices the sickness off him")
spr('FLOWER', '''
.X.X.
X.X.X
.X.X.
..X..
..X..
''', 'a found treasure: a flower')
spr('STONE', '''
.XX.
X.XX
.XX.
''', 'a found treasure: a nice pebble')
spr('BERRY', '''
...X.
..X..
.XXX.
XX.XX
.XXX.
''', 'a found treasure: a berry')
spr('GEM', '''
.XXX.
X.X.X
.X.X.
..X..
''', 'a found treasure: a gem (rare)')
spr('SHELL', '''
..X..
.XXX.
X.X.X
XX.XX
.XXX.
''', 'a found treasure: a shell')
spr('GIFT', '''
.XX.XX.
..XXX..
XXXXXXX
X--G--X
X--G--X
X--G--X
XXXXXXX
''', 'a gift, still wrapped: it waits on the floor until it is tapped')
spr('GIFT_LID', '''
.XX.XX.
..XXX..
XXXXXXX
''', 'the gift opening: its lid and bow, popping off')
spr('GIFT_OPEN', '''
X-----X
X--G--X
X--G--X
XXXXXXX
''', 'the gift opening: the box with its lid off (the treasure rises out from behind it)')
spr('ANGRY', '''
X.X
.X.
X.X
''')
spr('SPARK', '''
.X.
XXX
.X.
''')
spr('TRAIL', '''
.G.
GGG
''', 'out exploring: the goo trail they leave along the way')
spr('ARROW_R', '''
X..
XX.
XXX
XX.
X..
''')
spr('BALL', '''
.XX.
XXXX
XXXX
.XX.
''')

# ---------------------------------------------------------------------------------------------
# OUT EXPLORING: the three places a fella walks through (a neighbourhood, a forest, a city).
# Each place is two strips that loop sideways while they walk to the right: the near one (black, all 28 rows of
# the LCD, the ground included) and behind it a far one (drawn grey and moved slower, so it reads as far away).
# A strip is put together from the small pieces below (houses, trees, shops...), each standing on a row of it.
#   - = a blank dot that still covers what is behind it (a wall, a tree top: the far strip doesn't show through)
# Only the finished strips (and the things that drive past) are sprites; the pieces stay here.
# ---------------------------------------------------------------------------------------------
PIECES = {}
WIDE = set()   # the strips: far too wide for a tile of the contact sheet (they go underneath it, full width)

def piece(name, txt):
    rows = [r.strip() for r in txt.strip('\n').split('\n')]
    w = max(len(r) for r in rows)
    PIECES[name] = [r.ljust(w, '.') for r in rows]

def lcg(seed):   # a tiny fixed random generator: a strip comes out the same on every run, on every Python
    s = [seed]
    def r(n):
        s[0] = (s[0] * 1103515245 + 12345) & 0x7fffffff
        return (s[0] >> 16) % n
    return r

def strip(name, w, h, items, src):
    """items, back to front:  ('row', y, pattern)        a line right across, the pattern repeated
                              ('hill', x0, x1, top, y)   a grey hill from x0 to x1, top rows high, its foot on row y
                              (x, piece, y)              a piece with its bottom row on row y (it wraps round the end)"""
    g = [['.'] * w for _ in range(h)]
    def put(x, y, ch):
        if 0 <= y < h: g[y][x % w] = ch
    for it in items:
        if it[0] == 'row':
            _, y, pat = it
            assert w % len(pat) == 0, (name, pat)
            for x in range(w):
                if pat[x % len(pat)] != '.': put(x, y, pat[x % len(pat)])
        elif it[0] == 'hill':
            _, x0, x1, top, y = it
            for x in range(x0, x1 + 1):
                t = (x - x0) / float(x1 - x0)
                for k in range(y - int(round(top * 4 * t * (1 - t))), y + 1): put(x, k, 'G')
        else:
            x, pn, y = it
            rows = PIECES[pn]
            y0 = y - len(rows) + 1
            for r, row in enumerate(rows):
                for c, ch in enumerate(row):
                    if ch != '.': put(x + c, y0 + r, ch)
    S[name] = ([''.join(r) for r in g], src)
    WIDE.add(name)

# ---- the neighbourhood ----
piece('HOUSE_A', '''
.......X....XX.
......X-X...XX.
.....X---X..XX.
....X-----X.XX.
...X-------XXX.
..X----X----X..
.X-----------X.
XXXXXXXXXXXXXXX
.X-----------X.
.X-XXXX--XXX-X.
.X-X--X--X-X-X.
.X-XXXX--X-X-X.
.X-------X-X-X.
''')
piece('HOUSE_B', '''
...XXXXXXXXXXXXXXXXXX...
..X------------------X..
.X--------------------X.
XXXXXXXXXXXXXXXXXXXXXXXX
.X--------------------X.
.X-XXXX--XXX-XXXXXXXX-X.
.X-X--X--X-X-X------X-X.
.X-XXXX--X-X-XGGGGGGX-X.
.X-------X-X-X------X-X.
.X-------X-X-XGGGGGGX-X.
''')
piece('HOUSE_C', '''
.....X.....
....X-X....
...X---X...
..X-----X..
.X-------X.
XXXXXXXXXXX
.X-------X.
.X-XX-XX-X.
.X-XX-XX-X.
.X-------X.
.X-------X.
.X--XXX--X.
.X--X-X--X.
.X--X-X--X.
.X--X-X--X.
''')
piece('HOUSE_D', '''
....XX.............
....XX.............
..XXXXXXXXXXXXXXX..
.X---------------X.
XXXXXXXXXXXXXXXXXXX
.X---------------X.
.X-XXX-XXX--XXXX-X.
.X-X-X-X-X--X--X-X.
.X-X-X-XXX--XXXX-X.
.X-X-X-----------X.
''')
piece('TREE_A', '''
...XXX...
.XX---XX.
X-------X
X--X----X
X-----X-X
X-X-----X
.X-----X.
..XX-XX..
...X-X...
...X-X...
...X-X...
...X-X...
''')
piece('TREE_B', '''
..XXX..
.X---X.
X-----X
X--X--X
X-----X
X-X---X
X-----X
X---X-X
X-----X
.X---X.
..X-X..
..X-X..
..X-X..
..X-X..
''')
piece('BUSH', '''
..XX.XX.
.X--X--X
X------X
''')
piece('HEDGE', '''
.XXXXXXXXXX.
X--X-----X-X
X-----X----X
X----------X
''')
piece('FENCE', '''
.X...X...X...X..
XXXXXXXXXXXXXXXX
.X...X...X...X..
.X...X...X...X..
''')
piece('MAILBOX', '''
XXX.
X-XX
XXX.
.X..
.X..
.X..
''')
piece('LAMP', '''
.XXX.
X---X
X---X
.XXX.
..X..
..X..
..X..
..X..
..X..
..X..
..X..
..X..
''')
piece('CAR', '''
....XXXXXX.....
...X--X---X....
.XXX--X---XXXX.
X-------------X
X--XX-----XX--X
XXX--XXXXX--XXX
...XX.....XX...
''')
# far off: little houses and trees on the hills
piece('F_HOUSE', '''
..G..
.GGG.
GGGGG
G-GGG
GGGGG
''')
piece('F_HOUSE2', '''
.GGGGG.
GGGGGGG
GG-G-GG
GGGGGGG
''')
piece('F_TREE', '''
.G.
GGG
GGG
.G.
.G.
''')
piece('F_STEEPLE', '''
.G....
.G....
GGG...
GGG...
GGGGGG
G-GGGG
GGGGGG
''')

# ---- the forest ----
piece('PINE_L', '''
......X......
.....X-X.....
....X---X....
...X-----X...
..X-------X..
...XX---XX...
...X-----X...
..X-------X..
.X---------X.
..XX-----XX..
..X-------X..
.X---------X.
X-----------X
.XXXX---XXXX.
.....X-X.....
.....X-X.....
.....X-X.....
''')
piece('PINE_S', '''
....X....
...X-X...
..X---X..
.X-----X.
..XX-XX..
..X---X..
.X-----X.
X-------X
.XXX-XXX.
....X....
....X....
''')
piece('OAK', '''
.....XXX..XXX....
...XX---XX---XX..
..X------------X.
.X---X----------X
X--------X-----X.
X--X-----------X.
.X-------X---X--X
.X--------------X
..XX--X------XXX.
....XXXX--XXX....
.......X--X......
.......X--X......
.......X--XX.....
.......X--X......
.......X--X......
......X----X.....
''')
piece('TALL_TREE', '''
....XXXXX....
..XX-----XX..
.X---------X.
X---X-------X
X---------X-X
X--X--------X
.X------X--X.
..XX-----XX..
....XX-XX....
.....X-X.....
.....X-X.....
.....X-X.X...
.....X-XX....
.....X-X.....
.....X-X.....
.....X-X.....
...X.X-X.....
....XX-X.....
.....X-X.....
.....X-X.....
.....X-X.....
.....X-X.....
.....X-X.....
....X---X....
''')
piece('BUSH_F', '''
...XX.XXX..
.XX--X---X.
X---------X
X---------X
''')
piece('FERN', '''
X..X..X
.X.X.X.
..XXX..
...X...
''')
piece('MUSHROOM', '''
.XXX.
X-X-X
XXXXX
.X-X.
''')
piece('SHROOM_S', '''
.X.
XXX
.X.
''')
piece('FLOWER', '''
.X.X.
X.X.X
.X.X.
..X..
..X..
''')
piece('STUMP', '''
.XXXXX.
X-XXX-X
X-----X
X-----X
''')
piece('LOG', '''
.XXXXXXXXXXX.
X-X---------X
X-X---------X
.XXXXXXXXXXX.
''')
piece('ROCK', '''
..XXX..
.X---X.
X-----X
''')
piece('GRASS', '''
X.X.X
.XXX.
''')
piece('GRASS_S', '''
X.X
.X.
''')
# far off: the trees of the deep forest
piece('FP_L', '''
...G...
...G...
..GGG..
..GGG..
.GGGGG.
.GGGGG.
GGGGGGG
GGGGGGG
...G...
...G...
''')
piece('FP_M', '''
..G..
..G..
.GGG.
.GGG.
GGGGG
GGGGG
..G..
..G..
''')
piece('FP_S', '''
..G..
.GGG.
.GGG.
GGGGG
..G..
''')

# ---- the city ----
piece('SHOP_DELI', '''
XXXXXXXXXXXXXXXXXXX
X-----------------X
X-XX--XXX-X---XXX-X
X-X-X-X---X----X--X
X-X-X-XX--X----X--X
X-X-X-X---X----X--X
X-XX--XXX-XXX-XXX-X
X-----------------X
XXXXXXXXXXXXXXXXXXX
XGXGXGXGXGXGXGXGXGX
X-X-X-X-X-X-X-X-X-X
X-XXXXXXXX--XXXX--X
X-X------X--X--X--X
X-X------X--X--X--X
X-XXXXXXXX--X--X--X
''')
piece('SHOP_GOO', '''
XXXXXXXXXXXXXXX
X-------------X
X--XX--X---X--X
X-X---X-X-X-X-X
X-X-X-X-X-X-X-X
X-X-X-X-X-X-X-X
X--XX--X---X--X
X-------------X
XXXXXXXXXXXXXXX
X-XXXXXX-XXXX-X
X-X----X-X--X-X
X-X----X-X--X-X
X-XXXXXX-X--X-X
''')
piece('SHOP_SOAP', '''
XXXXXXXXXXXXXXXXXXX
X-----------------X
X--XX--X---X--XX--X
X-X---X-X-X-X-X-X-X
X--X--X-X-XXX-XX--X
X---X-X-X-X-X-X---X
X-XX---X--X-X-X---X
X-----------------X
XXXXXXXXXXXXXXXXXXX
X-----------------X
X--XX---XX---XXX--X
X-X--X-X--X--X-X--X
X-X--X-X--X--X-X--X
X--XX---XX---X-X--X
''')
piece('SHOP_SNAX', '''
XXXXXXXXXXXXXXXXXXX
X-----------------X
X--XX-XX---X--X-X-X
X-X---X-X-X-X-X-X-X
X--X--X-X-XXX--X--X
X---X-X-X-X-X-X-X-X
X-XX--X-X-X-X-X-X-X
X-----------------X
XGGXXGGXXGGXXGGXXGX
X-----------------X
X-XXXXXXXXXX-XXXX-X
X-X--------X-X--X-X
X-X--------X-X--X-X
''')
piece('BROWNSTONE', '''
XXXXXXXXXXXXX
X-X-X-X-X-X-X
XXXXXXXXXXXXX
X-----------X
X-XXX---XXX-X
X-X-X---X-X-X
X-XXX---XXX-X
XGGGGGGGGGGGX
X-----G-----X
X-XXX-G-XXX-X
X-X-X-G-X-X-X
X-XXX-G-XXX-X
XGGGGGGGGGGGX
X-----G-----X
X-----------X
X-XXX---XXX-X
X-X-X---X-X-X
X-X-X---XXX-X
X-X-X-------X
XXXXXXX-----X
''')
piece('TOWER', '''
X---------X
X-G-G-G-G-X
X---------X
X-G-G-G-G-X
X---------X
X-G-G-G-G-X
X---------X
X-G-G-G-G-X
X---------X
X-G-G-G-G-X
X---------X
X-G-G-G-G-X
X---------X
X-G-G-G-G-X
X---------X
X-G-G-G-G-X
X---------X
X-G-G-G-G-X
X---------X
XXXXXXXXXXX
X---------X
X-XXX-XXX-X
X-X-X-X-X-X
X-X-X-X-X-X
''')
piece('TOWER_B', '''
......X......
......X......
....XXXXX....
....X---X....
..XXXXXXXXX..
..X-------X..
..X-G-G-G-X..
XXXXXXXXXXXXX
X-----------X
X-G-G-G-G-G-X
X-----------X
X-G-G-G-G-G-X
X-----------X
X-G-G-G-G-G-X
X-----------X
X-G-G-G-G-G-X
X-----------X
XXXXXXXXXXXXX
X-----------X
X-XXXX-XXXX-X
X-X--X-X--X-X
X-X--X-X--X-X
''')
piece('APT', '''
XXXXXXXXXXXXXXXXX
X---------------X
X-XXX--XXX--XXX-X
X-XXX--X-X--XXX-X
X---------------X
X-XXX--XXX--XXX-X
X-X-X--XXX--XXX-X
X---------------X
X-XXX--XXX--XXX-X
X-XXX--XXX--X-X-X
X---------------X
XXXXXXXXXXXXXXXXX
X---------------X
X-XXX--XXXXX----X
X-X-X--X---X----X
X-XXX--X---X----X
X------X---X----X
''')
piece('WATERTOWER', '''
...X...
..X-X..
.XXXXX.
.X---X.
.X---X.
.XXXXX.
.X...X.
.X...X.
''')
piece('STREET_TREE', '''
..XXX..
.X---X.
X--X--X
X-----X
.X-X-X.
..XXX..
...X...
...X...
...X...
''')
piece('BENCH', '''
XXXXXXXXX
X.......X
XXXXXXXXX
.X.....X.
''')
piece('SUBWAY', '''
.XX........
X--X.......
X--X.......
.XX........
.X..XXXXXXX
.X..X.X.X.X
.X..X.X.X.X
.XXXXXXXXXX
''')
piece('TLIGHT', '''
XXX
X-X
XXX
X-X
XXX
X-X
XXX
.X.
.X.
.X.
.X.
''')
piece('BIKE', '''
...XX....XX.
....X----X..
....XXXXXX..
.XX-X--X-XX.
X--XX-X-X--X
X--X-X--X--X
.XX------XX.
''')
# far off: the skyline
piece('FC_SPIRE', '''
....G....
....G....
....G....
...GGG...
...GGG...
..GGGGG..
..GG-GG..
..GGGGG..
.GGGGGGG.
.G-GGG-G.
.GGGGGGG.
.GGG-GGG.
.GGGGGGG.
GGGGGGGGG
GG-GGG-GG
GGGGGGGGG
GGGG-GGGG
GGGGGGGGG
GG-GGGGGG
GGGGGG-GG
GGGGGGGGG
''')
piece('FC_SLAB', '''
GGGGGGG
GG-GGGG
GGGGG-G
GGGGGGG
G-GGGGG
GGGG-GG
GGGGGGG
GG-GGGG
GGGGG-G
GGGGGGG
GGG-GGG
GGGGGGG
GGGGGGG
''')
piece('FC_STEP', '''
...GGG...
...GGG...
.GGGGGGG.
.GG-GGGG.
GGGGGGGGG
GGGGGG-GG
GG-GGGGGG
GGGGGGGGG
GGGG-GGGG
GGGGGGG-G
G-GGGGGGG
GGGGG-GGG
GGGGGGGGG
GG-GGGGGG
GGGGGG-GG
GGGGGGGGG
''')
piece('FC_WT', '''
..G.....
.GGG....
.GGG....
.GGG....
.G.G....
GGGGGGGG
GG-GGGGG
GGGGG-GG
GGGGGGGG
GGG-GGGG
GGGGGGGG
''')
piece('FC_ANT', '''
..G..
..G..
..G..
.GGG.
.GGG.
GGGGG
GG-GG
GGGGG
GGGGG
G-GGG
GGGGG
GGG-G
GGGGG
GGGGG
GG-GG
GGGGG
GGGGG
GGGGG
''')
piece('FC_LOW', '''
GGGGGGGGGGG
GG-GGGG-GGG
GGGGGGGGGGG
GGGG-GGGGGG
GGGGGGGG-GG
GGGGGGGGGGG
GGGGGGGGGGG
''')
piece('FC_SLANT', '''
G......
GG.....
GGG....
GGGG...
GGGGG..
GGGGGG.
GGGGGGG
GG-GGGG
GGGGGGG
GGGG-GG
GGGGGGG
G-GGGGG
GGGGGGG
GGGG-GG
GGGGGGG
''')

# ---- the strips ----
NEAR_W, FAR_W, STRIP_H = 240, 120, 28
STREET = 21   # the neighbourhood and the city: things across the street stand on this row, over the far kerb

strip('EX_HOOD_FAR', FAR_W, 12, [
    (10, 'F_TREE', 7), (15, 'F_HOUSE', 6), (22, 'F_TREE', 5), (30, 'F_HOUSE2', 6), (40, 'F_TREE', 8),
    (57, 'F_TREE', 4), (62, 'F_STEEPLE', 4), (71, 'F_HOUSE', 4), (78, 'F_TREE', 4), (83, 'F_TREE', 5), (88, 'F_HOUSE2', 7),
    (104, 'F_TREE', 9), (109, 'F_HOUSE', 8), (116, 'F_TREE', 9),
    ('hill', 0, 54, 5, 11), ('hill', 44, 104, 8, 11), ('hill', 96, 131, 4, 11),
], 'exploring, the neighbourhood: far off (a little town on the hills)')
strip('EX_HOOD', NEAR_W, STRIP_H, [
    ('row', 22, 'X'), ('row', 25, 'GGGG....'), ('row', 27, 'X'),
    (3, 'HOUSE_A', STREET), (20, 'TREE_A', STREET), (32, 'CAR', 24), (50, 'MAILBOX', STREET),
    (57, 'HOUSE_B', STREET), (84, 'TREE_B', STREET), (93, 'HEDGE', STREET), (107, 'LAMP', STREET),
    (115, 'HOUSE_C', STREET), (128, 'BUSH', STREET), (138, 'TREE_A', STREET),
    (169, 'TREE_B', STREET), (149, 'FENCE', STREET), (165, 'FENCE', STREET),
    (184, 'HOUSE_D', STREET), (205, 'MAILBOX', STREET), (211, 'CAR', 24),
    (227, 'HOUSE_C', STREET), (238, 'LAMP', STREET),
], 'exploring, the neighbourhood: houses, trees and parked cars across the street')

_r = lcg(11)
_far = []
_x = 0
while _x < FAR_W - 3:   # the back row: the tall ones
    _far.append((_x, ('FP_L', 'FP_M', 'FP_L', 'FP_L')[_r(4)], 11 - _r(3)))
    _x += 6 + _r(4)
_x = 3
while _x < FAR_W - 3:   # the front row
    _far.append((_x, ('FP_M', 'FP_S', 'FP_S', 'FP_M')[_r(4)], 13))
    _x += 5 + _r(5)
_far.append(('row', 13, 'G'))
strip('EX_WOODS_FAR', FAR_W, 14, _far, 'exploring, the forest: far off (the deep forest)')
WOODS_EDGE = STREET   # the forest stands back from the path, on the same line as the neighbourhood's houses (row 22: its edge)
strip('EX_WOODS', NEAR_W, STRIP_H, [
    ('row', 22, 'XXXXXXX.XXXXXXXXXX.XXXXX'), ('row', 25, 'G.......G...........G...'), ('row', 27, 'XXXXXXX.XXXXXXXXXX.XXXXX'),
    (4, 'PINE_L', WOODS_EDGE), (20, 'FERN', WOODS_EDGE), (28, 'MUSHROOM', WOODS_EDGE), (36, 'OAK', WOODS_EDGE), (55, 'FLOWER', WOODS_EDGE), (61, 'ROCK', WOODS_EDGE),
    (70, 'PINE_S', WOODS_EDGE), (78, 'PINE_L', WOODS_EDGE), (93, 'BUSH_F', WOODS_EDGE), (106, 'GRASS', WOODS_EDGE), (112, 'STUMP', WOODS_EDGE),
    (123, 'TALL_TREE', WOODS_EDGE), (139, 'FERN', WOODS_EDGE), (147, 'FLOWER', WOODS_EDGE), (153, 'SHROOM_S', WOODS_EDGE), (158, 'PINE_S', WOODS_EDGE), (169, 'LOG', WOODS_EDGE),
    (185, 'OAK', WOODS_EDGE), (203, 'MUSHROOM', WOODS_EDGE), (209, 'GRASS_S', WOODS_EDGE), (213, 'PINE_L', WOODS_EDGE), (227, 'BUSH_F', WOODS_EDGE), (238, 'GRASS_S', WOODS_EDGE),
], 'exploring, the forest: trees, bushes, mushrooms and flowers along the path')

strip('EX_CITY_FAR', FAR_W, 22, [
    (0, 'FC_SLAB', 21), (8, 'FC_SPIRE', 21), (18, 'FC_LOW', 21), (30, 'FC_STEP', 21), (40, 'FC_WT', 21), (49, 'FC_ANT', 21),
    (55, 'FC_SLANT', 21), (63, 'FC_LOW', 21), (75, 'FC_SLAB', 21), (83, 'FC_STEP', 21), (93, 'FC_WT', 21), (102, 'FC_SPIRE', 21),
    (112, 'FC_SLANT', 21),
], 'exploring, the city: far off (the skyline)')
strip('EX_CITY', NEAR_W, STRIP_H, [
    ('row', 22, 'X'), ('row', 24, 'G'), ('row', 27, 'X'),
    (0, 'SHOP_DELI', STREET), (19, 'BROWNSTONE', STREET), (32, 'TOWER', STREET), (43, 'SHOP_GOO', STREET), (47, 'WATERTOWER', STREET - 13),
    (58, 'TLIGHT', STREET), (62, 'BIKE', 23), (77, 'STREET_TREE', STREET), (85, 'BENCH', STREET),
    (95, 'APT', STREET), (112, 'SHOP_SOAP', STREET), (131, 'BROWNSTONE', STREET), (144, 'TOWER_B', STREET), (157, 'SHOP_SNAX', STREET),
    (177, 'BIKE', 23), (189, 'SUBWAY', STREET),
    (199, 'APT', STREET), (216, 'TOWER', STREET), (227, 'BROWNSTONE', STREET),
], 'exploring, the city: shops, walk-ups and towers across the street')

# what drives (or rides) past: they face right
spr('EX_CAR', '''
....XXXXXX.....
...X--X---X....
.XXX--X---XXXX.
X-------------X
X--XX-----XX--X
XXX--XXXXX--XXX
...XX.....XX...
''', 'exploring, the neighbourhood: a car going by')
spr('EX_VAN', '''
.XXXXXXXXXXX.....
X-----------X....
X-----------XXXX.
X-----------X--X.
X-----------X---X
X-----------XXXXX
X--XX--------XX-X
XXX--XXXXXXXX--XX
...XX........XX..
''', 'exploring, the neighbourhood: a van going by')
spr('EX_RIDER', '''
..XXXXX.....
.X-----X....
.X--X-XX....
.X-----X-XX.
..XXXXX--X..
....XXXXXX..
.XX-X--X-XX.
X--XX-X-X--X
X--X-X--X--X
.XX------XX.
''', 'exploring, the city: a blob riding by on a bike')
spr('EX_RIDER2', '''
..XXXX......
.XXXXXXX....
.X----X.....
.X--X-X.....
.X----X-XX..
..XXXX--X...
....XXXXXX..
.XX-X--X-XX.
X--XX-X-X--X
X--X-X--X--X
.XX------XX.
''', 'exploring, the city: another, in a cap')

# ---------------------------------------------------------------------------------------------
# ICONS (16x16 logical px, LCD "segment" style: faint when off, black when on)
# ---------------------------------------------------------------------------------------------
spr('IC_FEED', '''
................
.....XXXXX....X.
...XX.....X..XX.
..X..X.....XX.X.
..X.........X.X.
...XX.....XX.XX.
.....XXXXX....X.
................
XXXXXXXXXXXXXXXX
X..............X
.X............X.
..X..........X..
...XXXXXXXXXX...
................
................
................
''')
spr('IC_LIGHT', '''
......XXXX......
....XX....XX....
...X........X...
..X..........X..
..X...X..X...X..
..X....XX....X..
...X...XX...X...
....X..XX..X....
.....X.XX.X.....
.....XXXXXX.....
.....X....X.....
.....XXXXXX.....
.....X....X.....
......XXXX......
................
................
''')
spr('IC_PLAY', '''
......XXXX......
....XX.X..XX....
...X..X..X..X...
..X..X..X..X.X..
..X.X..X..X..X..
.X.X..X..X..X.X.
.XX..X..X..X..X.
.X..X..X..X..XX.
.X.X..X..X..X.X.
..X..X..X..X.X..
..X.X..X..X..X..
...X..X..X..X...
....XX..X.XX....
......XXXX.X....
............X...
.............XX.
''')
spr('IC_MEDS', '''
................
.....XXXXXX.....
.....X....X.....
.....X....X.....
.....X....X.....
.XXXXX....XXXXX.
.X............X.
.X............X.
.X............X.
.X............X.
.XXXXX....XXXXX.
.....X....X.....
.....X....X.....
.....X....X.....
.....XXXXXX.....
................
''')
spr('IC_LITTER', '''
...XXX..........
..X...X...XXX...
.X.....X.X...X..
.X..X..X.X...X..
.X.....X..XXX...
..X...X.........
...XXX......XX..
...........X..X.
............XX..
.XXXXXXXXXXXXXX.
X..............X
X..X.....X.....X
X..............X
.XXXXXXXXXXXXXX.
................
................
''')
spr('IC_METER', '''
................
..XXXX....XXXX..
.X....X..X....X.
X......XX......X
X..............X
X..............X
XXXXXXXXXXXXXXXX
.XXXXXXXXXXXXXX.
..XXXXXXXXXXXX..
...XXXXXXXXXX...
....XXXXXXXX....
.....XXXXXX.....
......XXXX......
.......XX.......
................
................
''', 'METER: a half-filled heart (the HUNGRY, HAPPY and TRUST pages are rows of hearts)')
spr('IC_LOCK', '''
................
................
.....XXXXXX.....
....XX....XX....
....X......X....
....X......X....
..XXXXXXXXXXXX..
..X..........X..
..X....XX....X..
..X....XX....X..
..X.....X....X..
..X..........X..
..XXXXXXXXXXXX..
................
................
................
''', 'LOCK, locked: a closed padlock (they stay as they are and can\'t die)')
spr('IC_UNLOCK', '''
................
.........XXXXXX.
........XX....XX
........X......X
........X......X
........X.......
..XXXXXXXXXXXX..
..X..........X..
..X....XX....X..
..X....XX....X..
..X.....X....X..
..X..........X..
..XXXXXXXXXXXX..
................
................
................
''', 'LOCK, unlocked: an open padlock')
spr('IC_CALL', '''
................
.....XXXX.....X.
...XX....XX...X.
..X........X..X.
.X..X....X..X.X.
.X..........X.X.
.X...X..X...X...
..X...XX...X..X.
...XXXXXXXX.....
................
................
................
................
................
................
................
''', 'attention: a round blob (no ears) and a !')
spr('HEART_B', '''
.XX.XX.
XXX.XXX
XX.XXXX
.XX.XX.
..X.X..
...X...
''', 'a broken heart: woken up in the night (the WAKE UP? question, and it floats up off them)')


def render_sheet(path):
    from PIL import Image, ImageDraw
    cell = 6
    pad = 10
    cols = 6
    ink = {'X': (34, 37, 31), 'E': (34, 37, 31), 'M': (34, 37, 31), 'G': (112, 116, 106)}
    def draw(d, ox, oy, name, rows):
        d.text((ox, oy - 8), name, fill=(60, 60, 60))
        for y, r in enumerate(rows):
            for x, ch in enumerate(r):
                d.rectangle([ox + x * cell, oy + 4 + y * cell, ox + x * cell + cell - 2, oy + 4 + y * cell + cell - 2], fill=ink.get(ch, (182, 186, 172)))
    tiles = [(n, S[n][0]) for n in S if n not in WIDE]
    wide = [(n, S[n][0]) for n in S if n in WIDE]   # the exploring strips: one to a row, underneath
    colw = max(len(r[0]) for _, r in tiles) * cell + pad * 2
    rowh = max(len(r) for _, r in tiles) * cell + pad * 2 + 12
    nrows = (len(tiles) + cols - 1) // cols
    width = max([cols * colw] + [len(r[0]) * cell + pad * 2 for _, r in wide])
    im = Image.new('RGB', (width, nrows * rowh + sum(len(r) * cell + pad * 2 + 12 for _, r in wide)), (201, 204, 193))
    d = ImageDraw.Draw(im)
    for i, (n, rows) in enumerate(tiles):
        draw(d, (i % cols) * colw + pad, (i // cols) * rowh + pad, n, rows)
    oy = nrows * rowh + pad
    for n, rows in wide:
        draw(d, pad, oy, n, rows)
        oy += len(rows) * cell + pad * 2 + 12
    im.save(path)


def emit_cpp(outdir):
    names = list(S.keys())
    h = ['// Generated by art/sprites.py from the graph-paper drawings. Do not edit by hand.',
         '#pragma once', '#include <stdint.h>', '', 'namespace lf {', '',
         '// One sprite: w x h dots, 1 byte per dot: 0 empty, 1 black, 2 eye, 3 mouth, 4 mid grey,',
         '// 5 blank but covering what is behind it (the scenery they walk through when they are out exploring).',
         'struct Sprite { uint8_t w, h; const uint8_t* px; };', '',
         'enum SpriteId : uint8_t {']
    for n in names: h.append('  SPR_%s,' % n)
    h += ['  SPR_COUNT', '};', '', 'extern const Sprite SPRITES[SPR_COUNT];', '', '}  // namespace lf', '']
    c = ['// Generated by art/sprites.py from the graph-paper drawings. Do not edit by hand.',
         '#include "sprites.h"', '', 'namespace lf {', '']
    m = {'.': 0, 'X': 1, 'E': 2, 'M': 3, 'G': 4, '-': 5}
    for n in names:
        rows, src = S[n]
        if src: c.append('// %s' % src)
        c.append('static const uint8_t px_%s[] = {' % n)
        for r in rows:
            c.append('  ' + ','.join(str(m[ch]) for ch in r) + ',  // ' + r)
        c.append('};')
    c.append('')
    c.append('const Sprite SPRITES[SPR_COUNT] = {')
    for n in names:
        rows, _ = S[n]
        c.append('  {%d, %d, px_%s},' % (len(rows[0]), len(rows), n))
    c += ['};', '', '}  // namespace lf', '']
    open(outdir + '/sprites.h', 'w').write('\n'.join(h))
    open(outdir + '/sprites_data.cpp', 'w').write('\n'.join(c))


if __name__ == '__main__':
    if len(sys.argv) > 2 and sys.argv[1] == '--cpp':
        emit_cpp(sys.argv[2])
    else:
        render_sheet(sys.argv[1] if len(sys.argv) > 1 else 'sheet.png')
