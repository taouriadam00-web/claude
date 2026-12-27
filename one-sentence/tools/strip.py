#!/usr/bin/env python3
"""strip.py IN.mp4 OUT.png a:b:s [more ranges or frames] [--cols 8] [--w 400] : labelled strip cut from an encoded video"""
import subprocess, sys, os, json
from PIL import Image, ImageDraw, ImageFont
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); a = sys.argv[1:]; o = {'--cols': 8, '--w': 400}; src, out = a[:2]; a = a[2:]; fr = []; i = 0
while i < len(a):
    if a[i] in o: o[a[i]] = int(a[i + 1]); i += 2; continue
    fr += list(range(*map(int, a[i].split(':')))) if ':' in a[i] else [int(a[i])]; i += 1
fr = sorted(set(fr)); w = o['--w']; h = w * 9 // 16 // 2 * 2; c = o['--cols']; runs = []
for f in fr:
    if runs and f - runs[-1][-1] < 40: runs[-1].append(f)
    else: runs.append([f])
ims = {}
for r in runs:
    a0 = r[0]; sel = '+'.join(f'eq(n\\,{f - a0})' for f in r); p = subprocess.run(['ffmpeg', '-v', 'error', '-ss', f'{(a0 - .25) / 60 if a0 else 0:.5f}', '-i', src, '-vf', f"select='{sel}',scale={w}:{h}:flags=area", '-vsync', '0', '-frames:v', str(len(r)), '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-'], capture_output=True)
    for k, f in enumerate(r): b = p.stdout[k * w * h * 3:(k + 1) * w * h * 3]; ims[f] = Image.frombytes('RGB', (w, h), b) if len(b) == w * h * 3 else Image.new('RGB', (w, h), 'magenta')
S = Image.new('RGB', (c * (w + 4), (len(fr) + c - 1) // c * (h + 4)), '#666'); d = ImageDraw.Draw(S); ft = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf', max(11, h // 15))
for k, f in enumerate(fr): x, y = k % c * (w + 4), k // c * (h + 4); S.paste(ims[f], (x, y)); d.rectangle([x, y, x + h // 5, y + h // 12], fill='#000'); d.text((x + 2, y), str(f), font=ft, fill='#fff')
S.save(out)
