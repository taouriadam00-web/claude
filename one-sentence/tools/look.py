#!/usr/bin/env python3
"""look.py OUT.png f1 f2 f3 ... [--h 540] [--spp 0] [--cols 3]   (a:b:s ranges allowed) -> labelled contact sheet"""
import subprocess, sys, os, concurrent.futures as cf, io
from PIL import Image, ImageDraw, ImageFont
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
a = sys.argv[1:]; opt = {'--h': 540, '--spp': 0, '--cols': 3, '--w': 0}
out = a.pop(0); fr = []; i = 0
while i < len(a):
    if a[i] in opt: opt[a[i]] = int(a[i + 1]); i += 2; continue
    if ':' in a[i]: p = list(map(int, a[i].split(':'))); fr += range(*p)
    else: fr.append(int(a[i]))
    i += 1
H = opt['--h']; W = (H * 16 // 9 + 1) // 2 * 2
def one(f):
    r = subprocess.run([f'{ROOT}/build/film', '--from', str(f), '--to', str(f + 1), '--height', str(H), '--spp', str(opt['--spp'])], cwd=ROOT, capture_output=True)
    if len(r.stdout) != W * H * 3: print('frame', f, 'failed', r.returncode, r.stderr[-200:]); return Image.new('RGB', (W, H), 'magenta')
    return Image.frombytes('RGB', (W, H), r.stdout)
with cf.ThreadPoolExecutor(4) as ex: ims = list(ex.map(one, fr))
if len(ims) == 1: ims[0].save(out); sys.exit()
c = opt['--cols']; tw = opt['--w'] or W; th = tw * H // W; rows = (len(ims) + c - 1) // c; S = Image.new('RGB', (c * (tw + 6), rows * (th + 6)), '#555'); d = ImageDraw.Draw(S); ft = ImageFont.truetype(f'{ROOT}/build/mono800.ttf', max(12, th // 18))
for k, im in enumerate(ims):
    x, y = k % c * (tw + 6), k // c * (th + 6); S.paste(im.resize((tw, th), Image.LANCZOS) if tw != W else im, (x, y)); d.rectangle([x, y, x + th // 7, y + th // 13], fill='#000'); d.text((x + 4, y + 1), str(fr[k]), font=ft, fill='#fff')
S.save(out)
