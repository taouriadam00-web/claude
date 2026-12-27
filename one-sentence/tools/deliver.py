#!/usr/bin/env python3
"""deliver.py FILM.mp4 : the 480p preview, the poster frame and the contact sheet, all cut from the finished film."""
import json, os, subprocess, sys
from PIL import Image, ImageDraw, ImageFont
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); src = os.path.abspath(sys.argv[1]); POSTER = 1240; N = 60; COLS = 6; W = 480; H = 270; G = 8
ff = lambda *a: subprocess.run(['ffmpeg', '-v', 'error', '-y', *a], check=True, capture_output=True)
ff('-i', src, '-vf', 'scale=854:480:flags=lanczos', '-c:v', 'libx264', '-preset', 'slow', '-crf', '21', '-pix_fmt', 'yuv420p', '-c:a', 'aac', '-b:a', '192k', '-movflags', '+faststart', f'{ROOT}/one-sentence-480p.mp4')
frame = lambda f, o: ff('-ss', f'{(f + .25) / 60:.5f}', '-i', src, '-frames:v', '1', '-update', '1', o)
frame(POSTER, f'{ROOT}/poster.png')
raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', src, '-vf', f"select='not(mod(n-20,40))',scale={W}:{H}:flags=lanczos", '-fps_mode', 'passthrough', '-pix_fmt', 'rgb24', '-f', 'rawvideo', '-'], check=True, capture_output=True).stdout
im = Image.new('RGB', (COLS * (W + G) + G, N // COLS * (H + G + 26) + G), (17, 16, 14)); d = ImageDraw.Draw(im); fn = ImageFont.truetype(next(f'{r}/{f}' for r, _, fs in os.walk(f'{ROOT}/fonts') for f in fs if 'Mono' in f and f.endswith('.ttf')), 15)
for i in range(N):
    x, y = G + i % COLS * (W + G), G + i // COLS * (H + G + 26); im.paste(Image.frombytes('RGB', (W, H), raw[i * W * H * 3:(i + 1) * W * H * 3]), (x, y)); f = 20 + 40 * i; d.text((x, y + H + 5), f'{f / 60:05.2f} s   frame {f}', (243, 238, 227), fn)
im.save(f'{ROOT}/contact-sheet.jpg', quality=90)
# one frame for each of the nine sections
S9 = [170, 446, 505, 975, 1100, 1249, 1862, 2024, 2300]; os.makedirs(f'{ROOT}/build', exist_ok=True); sh = Image.new('RGB', (3 * 968 + 8, 3 * 548 + 8), (17, 16, 14))
for i, f in enumerate(S9): frame(f, f'{ROOT}/build/s9.png'); sh.paste(Image.open(f'{ROOT}/build/s9.png').resize((960, 540), Image.LANCZOS), (8 + i % 3 * 968, 8 + i // 3 * 548))
sh.save(f'{ROOT}/nine-sections.jpg', quality=90); print('one-sentence-480p.mp4, poster.png, contact-sheet.jpg, nine-sections.jpg')
