#!/usr/bin/env python3
"""Turns fonts, the shop's source code and timeline.json into build/assets.bin + build/timeline.h."""
import json, os, re, struct, sys, glob, random
import numpy as np
import freetype, uharfbuzz as hb
from PIL import Image, ImageDraw
from scipy.ndimage import distance_transform_edt as edt
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, 'build'); os.makedirs(OUT, exist_ok=True)
chunks = []
def put(name, arr): chunks.append((name, np.ascontiguousarray(arr)))

# ------------------------------------------------------------ timeline.h
T = json.load(open(f'{ROOT}/timeline.json'))
with open(f'{OUT}/timeline.h', 'w') as h:
    h.write('// generated from timeline.json by tools/bake.py\n#pragma once\n#include <vector>\nnamespace T {\n')
    for k in ('fps', 'frames', 'bpm', 'beat', 'bar'): h.write(f'constexpr int {k}={T[k]};\n')
    h.write(f'static const char* sentence={json.dumps(T["sentence"])};\n')
    for k, v in T['sections'].items(): h.write(f'constexpr int S_{k}={v};\n')
    for k, v in T['cues'].items(): h.write(f'constexpr int {k}={v};\n')
    for k, v in T['lists'].items(): h.write(f'static const std::vector<int> L_{k}={{{",".join(map(str, v))}}};\n')
    h.write('}\n')

# ------------------------------------------------------------ fonts
def instance(src, axes, name):
    p = f'{OUT}/{name}.ttf'
    if not os.path.exists(p): instantiateVariableFont(TTFont(f'{ROOT}/fonts/{src}'), axes).save(p)
    return p
F_M5 = instance('JetBrainsMono-VF.ttf', {'wght': 500}, 'mono500')
F_M8 = instance('JetBrainsMono-VF.ttf', {'wght': 800}, 'mono800')
F_D = instance('Archivo-VF.ttf', {'wdth': 62, 'wght': 900}, 'display')
F_T = instance('Archivo-VF.ttf', {'wdth': 88, 'wght': 800}, 'title')
F_U = instance('Archivo-VF.ttf', {'wdth': 100, 'wght': 500}, 'ui')

SPREAD = 0.12  # em; sdf byte = 128 + d/SPREAD*127
CHARS = [chr(c) for c in range(32, 127)] + list('✓✗→⏎─│●·—−➤')
put('charmap', np.array([ord(c) for c in CHARS], np.int32))
GI = {c: i for i, c in enumerate(CHARS)}

def custom(c, w, h, px, ox, base):
    """Marks missing from the fonts, drawn as hard-edged polygons (em units, y up)."""
    P = {'✓': [[(.05, .34), (.17, .46), (.27, .31), (.52, .70), (.64, .60), (.29, .08)]],
         '✗': [[(.06, .16), (.16, .06), (.60, .56), (.50, .66)], [(.50, .06), (.60, .16), (.16, .66), (.06, .56)]],
         '⏎': [[(.46, .70), (.58, .70), (.58, .24), (.26, .24), (.26, .10), (.02, .30), (.26, .50), (.26, .36), (.46, .36)]],
         '●': [[(.3 + .2 * np.cos(a), .36 + .2 * np.sin(a)) for a in np.linspace(0, 2 * np.pi, 40)]],
         '−': [[(.06, .31), (.54, .31), (.54, .42), (.06, .42)]], '·': [[(.23, .29), (.37, .29), (.37, .43), (.23, .43)]],
         '—': [[(0, .31), (.6, .31), (.6, .40), (0, .40)]], '→': [[(.04, .31), (.36, .31), (.36, .16), (.58, .36), (.36, .56), (.36, .41), (.04, .41)]],
         '➤': [[(.02, .80), (.02, .06), (.19, .22), (.30, -.04), (.42, .01), (.31, .27), (.54, .27)]],
         '─': [[(0, .33), (.6, .33), (.6, .39), (0, .39)]], '│': [[(.27, -.3), (.33, -.3), (.33, 1), (.27, 1)]]}[c]
    im = Image.new('L', (w, h)); d = ImageDraw.Draw(im)
    for poly in P: d.polygon([(ox + x * px, base - y * px) for x, y in poly], fill=255)
    return np.array(im)

def sdf(mask, ss, em):
    m = mask > 127
    d = edt(m) - edt(~m)
    h, w = m.shape; d = d[:h // ss * ss, :w // ss * ss]
    d = d.reshape(h // ss, ss, w // ss, ss).mean((1, 3)) / (ss * em)
    return np.clip(128 + d / SPREAD * 127, 0, 255).astype(np.uint8)

def mono_atlas(path, em, name):
    ss = 4; px = em * ss; face = freetype.Face(path); face.set_pixel_sizes(0, px)
    cw, ch = int(round(.6 * em)), int(round(1.25 * em)); W, H = cw * ss, ch * ss; base = int(.93 * px)
    out = np.zeros((len(CHARS), ch, cw), np.uint8)
    for i, c in enumerate(CHARS):
        if face.get_char_index(c) and c not in '→●':
            face.load_char(c, freetype.FT_LOAD_RENDER | freetype.FT_LOAD_NO_HINTING)
            b = face.glyph.bitmap; im = np.zeros((H, W), np.uint8)
            if b.width:
                a = np.array(b.buffer, np.uint8).reshape(b.rows, b.pitch)[:, :b.width]
                y, x = base - face.glyph.bitmap_top, face.glyph.bitmap_left
                y0, x0 = max(y, 0), max(x, 0); y1, x1 = min(y + b.rows, H), min(x + b.width, W)
                im[y0:y1, x0:x1] = a[y0 - y:y1 - y, x0 - x:x1 - x]
        else: im = custom(c, W, H, px, 0, base)
        out[i] = sdf(im, ss, em)
    put(name, out)
    return out
m5 = mono_atlas(F_M5, 64, 'mono5'); mono_atlas(F_M8, 160, 'mono8')

def sans_atlas(path, em, name):
    ss = 4; px = em * ss; face = freetype.Face(path); face.set_pixel_sizes(0, px); pad = int(.13 * em) * ss
    data, meta, off = [], [], 0
    for c in CHARS:
        if face.get_char_index(c) and c not in '→·—−➤':
            face.load_char(c, freetype.FT_LOAD_RENDER | freetype.FT_LOAD_NO_HINTING); g = face.glyph; b = g.bitmap
            adv = g.linearHoriAdvance / 65536 / px
            a = np.array(b.buffer, np.uint8).reshape(b.rows, b.pitch)[:, :b.width] if b.width else np.zeros((ss, ss), np.uint8)
            left, top = g.bitmap_left, g.bitmap_top
        elif c in '✓✗→⏎●·—−➤':
            a = custom(c, int(.7 * px), px, px, 0, int(.8 * px)); left, top, adv = 0, int(.8 * px), .64
        else: a = np.zeros((ss, ss), np.uint8); left = top = 0; adv = .5
        H = (a.shape[0] + 2 * pad + ss - 1) // ss * ss; W = (a.shape[1] + 2 * pad + ss - 1) // ss * ss
        im = np.zeros((H, W), np.uint8); im[pad:pad + a.shape[0], pad:pad + a.shape[1]] = a
        s = sdf(im, ss, em); data.append(s.ravel())
        meta.append([off, s.shape[1], s.shape[0], (left - pad) / px, (top + pad) / px, adv, W / px, H / px]); off += s.size
    put(name + '_sdf', np.concatenate(data)); put(name + '_meta', np.array(meta, np.float64))
    blob = hb.Blob.from_file_path(path); f = hb.Font(hb.Face(blob)); up = f.face.upem
    def length(t):
        buf = hb.Buffer(); buf.add_str(t); buf.guess_segment_properties(); hb.shape(f, buf, {'kern': True, 'liga': False}); return sum(p.x_advance for p in buf.glyph_positions) / up
    n = len(CHARS); K = np.zeros((n, n), np.float32); single = [length(c) for c in CHARS]
    for i in range(95):
        for j in range(95): K[i, j] = length(CHARS[i] + CHARS[j]) - single[i] - single[j]
    put(name + '_kern', K)
sans_atlas(F_D, 200, 'disp'); sans_atlas(F_T, 200, 'title'); sans_atlas(F_U, 96, 'ui')

def outlines(path, name, adv_mono=False):
    """Flattened contours, used for the side walls of extruded letters."""
    face = freetype.Face(path); up = face.units_per_EM; face.set_char_size(up * 64); segs, idx = [], []
    for c in CHARS:
        s0 = len(segs)
        if face.get_char_index(c):
            face.load_char(c, freetype.FT_LOAD_NO_SCALE); o = face.glyph.outline; st = 0
            for e in o.contours:
                pts = o.points[st:e + 1]; tags = [t & 1 for t in o.tags[st:e + 1]]; st = e + 1; n = len(pts)
                if n < 3: continue
                P = []
                for i in range(n):  # insert implied on-curve points (TrueType quadratics)
                    P.append((pts[i], tags[i]))
                    if not tags[i] and not tags[(i + 1) % n]: P.append((((pts[i][0] + pts[(i + 1) % n][0]) / 2, (pts[i][1] + pts[(i + 1) % n][1]) / 2), 1))
                k = next(i for i, p in enumerate(P) if p[1]); P = P[k:] + P[:k] + [P[k]]
                poly = [P[0][0]]; i = 1
                while i < len(P):
                    if P[i][1]: poly.append(P[i][0]); i += 1
                    else:
                        a, q, b = poly[-1], P[i][0], P[i + 1][0]
                        for t in np.linspace(0, 1, 7)[1:]: poly.append(((1 - t) ** 2 * a[0] + 2 * t * (1 - t) * q[0] + t * t * b[0], (1 - t) ** 2 * a[1] + 2 * t * (1 - t) * q[1] + t * t * b[1]))
                        i += 2
                for a, b in zip(poly, poly[1:]):
                    if abs(a[0] - b[0]) + abs(a[1] - b[1]) > 1: segs.append([a[0] / up, a[1] / up, b[0] / up, b[1] / up])
        idx.append([s0, len(segs) - s0])
    put(name + '_segs', np.array(segs, np.float32)); put(name + '_segidx', np.array(idx, np.int32))
outlines(F_D, 'disp'); outlines(F_M8, 'mono8')

# ------------------------------------------------------------ code -> wall textures
files = sorted(glob.glob(f'{ROOT}/shop/src/*/*.js')); names = [os.path.relpath(f, f'{ROOT}/shop/src') for f in files]
text = {n: open(f).read().rstrip('\n').split('\n') for n, f in zip(names, files)}
KW = set('import from export function const let for if return new throw class extends constructor async await try catch else of this static super break'.split())
def lums(line):
    L = [150] * len(line)
    if line.strip().startswith('//'): return [85] * len(line)
    for m in re.finditer(r"'[^']*'|`[^`]*`|[A-Za-z_$][\w$]*|\d[\d.]*|[^\w\s]", line):
        t = m.group(); v = 255 if t in KW else 205 if t[0] in "'`" else 235 if t[0].isdigit() else 195 if t[0].isalpha() or t[0] in '_$' else 135
        for k in range(m.start(), m.end()): L[k] = v
    return L
COLS, ROWS = 64, 128
def cell_cov(gl):  # 4x8 coverage texels per character cell
    s = (m5[gl].astype(np.float32) - 128) / 127 * SPREAD * 64; a = np.clip(s + .5, 0, 1)
    h, w = a.shape; ys = np.linspace(0, h, 9).astype(int); xs = np.linspace(0, w, 5).astype(int)
    return np.array([[a[ys[j]:ys[j + 1], xs[i]:xs[i + 1]].mean() for i in range(4)] for j in range(8)])
COV = np.array([cell_cov(i) for i in range(len(CHARS))])
G, Lm, Tx, Br = [], [], [], []
def wall(lines):
    g = np.zeros((ROWS, COLS), np.uint8); l = np.zeros((ROWS, COLS), np.uint8); breaks = [0]
    for r, ln in enumerate(lines[:ROWS]):
        for c, (ch, lu) in enumerate(zip(ln[:COLS], lums(ln))): g[r, c] = GI.get(ch, 0); l[r, c] = lu
        if not ln.strip() and r + 1 < ROWS and r + 1 - breaks[-1] > 2: breaks.append(r + 1)
    tex = np.zeros((ROWS * 8, COLS * 4), np.uint8)
    for r in range(ROWS):
        for c in range(COLS):
            if g[r, c]: tex[r * 8:r * 8 + 8, c * 4:c * 4 + 4] = np.clip(COV[g[r, c]] * l[r, c], 0, 255)
    G.append(g); Lm.append(l); Tx.append(tex); Br.append((breaks + [ROWS] * 40)[:40])
for i, n in enumerate(names):
    lines, k = [], i
    while len(lines) < ROWS: lines += text[names[k % len(names)]] + ['']; k += 1
    wall(lines)
# last texture: the crash log, exactly as Node prints it (paths shortened to the project root)
ERR = "TypeError: Cannot read properties of undefined (reading 'price')"
log = [ERR, '    at cartTotal (shop/src/checkout/total.js:6:23)', '    at amountDue (shop/src/checkout/total.js:12:17)', '    at checkout (shop/src/checkout/checkout.js:10:15)', '    at async post (shop/src/api/routes.js:21:19)']
lines = []; rnd = random.Random(3)
while len(lines) < ROWS: lines += log if rnd.random() < .7 else [ERR]
wall(lines); names_all = names + ['(crash log)']
put('file_glyph', np.array(G)); put('file_lum', np.array(Lm)); put('file_tex', np.array(Tx)); put('file_breaks', np.array(Br, np.int32))
def strs(L, n=48):
    a = np.zeros((len(L), n), np.uint8)
    for i, s in enumerate(L):
        b = [GI.get(c, 0) for c in s][:n - 1]; a[i, 0] = len(b); a[i, 1:1 + len(b)] = b
    return a
put('file_names', strs(names_all))
print('files', len(names), 'log lines', len(lines))

# ------------------------------------------------------------ the city plan: one storey per word, one street per line
CW, LP, D = 6.0, 20.0, 11.0
rnd = random.Random(11); B, W = [], []
def add(ix, line, col, word, fi, special=0):
    B.append([ix * 360 + col * CW, line * LP, len(word) * CW, D, fi, line, col, special, ix]); W.append(word)
def place(ix, line0, n):
    fi = names.index(n)
    for k, ln in enumerate(text[n]):
        hero = n == 'checkout/total.js' and k == 4 and ix == 0
        for m in re.finditer(r'\S+', ln):
            w, c = m.group(), m.start()
            if c + len(w) > 50: continue
            if hero and w == '<=': add(ix, line0 + k, c, '<', fi, 1); add(ix, line0 + k, c + 1, '=', fi, 2)
            else: add(ix, line0 + k, c, w, fi, 3 if hero else 4 if n == 'checkout/total.js' and ix == 0 else 0)
for ix in range(-4, 5):
    order = [n for n in names if n != 'checkout/total.js']; rnd.shuffle(order); q = order * 3
    if ix == 0:
        place(0, 0, 'checkout/total.js'); ln = len(text['checkout/total.js']) + 3
        while ln < 62: n = q.pop(); place(0, ln, n); ln += len(text[n]) + 3
        ln = -3
        while ln > -60: n = q.pop(); ln -= len(text[n]); place(0, ln, n); ln -= 3
    else:
        ln = -62 + rnd.randrange(6)
        while ln < 62: n = q.pop(); place(ix, ln, n); ln += len(text[n]) + 3
put('b', np.array(B, np.float32)); put('b_word', strs(W, 56)); print('buildings', len(B))

# test names, in run order, straight from the shop's test files
tests = []
for f in sorted(glob.glob(f'{ROOT}/shop/test/*.js')): tests += re.findall(r"^test\('([^']+)'", open(f).read(), re.M)
put('tests', strs(tests)); print('tests', len(tests))

with open(f'{OUT}/assets.bin', 'wb') as f:
    f.write(struct.pack('<I', len(chunks)))
    for n, a in chunks:
        a = a if a.dtype in (np.uint8, np.int32, np.float32) else a.astype(np.float32)
        f.write(struct.pack('<32sII4I', n.encode(), {'uint8': 0, 'int32': 1, 'float32': 2}[a.dtype.name], a.ndim, *(list(a.shape) + [1] * (4 - a.ndim)))); f.write(a.tobytes())
print('assets.bin', os.path.getsize(f'{OUT}/assets.bin') // 1024, 'KB')
