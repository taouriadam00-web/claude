#!/usr/bin/env python3
"""audio_look.py IN.wav OUT.png : waveform, spectrogram and per-beat loudness against the timeline"""
import sys, json, os, numpy as np
from scipy.io import wavfile
from scipy.signal import stft
from PIL import Image, ImageDraw, ImageFont
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); T = json.load(open(f'{ROOT}/timeline.json'))
sr, x = wavfile.read(sys.argv[1]); x = x / 2 ** 31 if x.dtype == np.int32 else x / 32768; m = x.mean(1); W = 2400
im = Image.new('RGB', (W, 1080), '#111'); d = ImageDraw.Draw(im); ft = ImageFont.truetype(f'{ROOT}/build/mono500.ttf', 16); spf = sr // 60
for f in range(2400): s = x[f * spf:(f + 1) * spf]; a, b = s.min(), s.max(); d.line([f, 130 - b * 120, f, 130 - a * 120], fill='#F3EEE3')
f, t, Z = stft(m, sr, nperseg=4096, noverlap=4096 - 800); S = 20 * np.log10(np.abs(Z) + 1e-7); fy = np.geomspace(25, 18000, 520); I = np.array([S[np.searchsorted(f, q)] for q in fy])[::-1]; I = np.clip((I + 95) / 75, 0, 1); I = np.array(Image.fromarray((I * 255).astype(np.uint8)).resize((W, 520))); im.paste(Image.merge('RGB', [Image.fromarray(I), Image.fromarray((I * .75).astype(np.uint8)), Image.fromarray((I * .55).astype(np.uint8))]), (0, 270))
for q in (50, 100, 200, 500, 1000, 2000, 5000, 10000): y = 270 + 520 * (1 - np.log(q / 25) / np.log(18000 / 25)); d.text((2, y - 8), str(q), font=ft, fill='#5FD38D')
rms = [20 * np.log10(np.sqrt((x[i * spf * 24:(i + 1) * spf * 24] ** 2).mean()) + 1e-6) for i in range(100)]
for i, r in enumerate(rms): h = max(0, r + 60) * 4; d.rectangle([i * 24 + 1, 1070 - h, i * 24 + 22, 1070], fill='#D97757'); d.text((i * 24 + 1, 1070 - h - 16), f'{-r:.0f}', font=ImageFont.truetype(f'{ROOT}/build/mono500.ttf', 12), fill='#fff')
for k, v in T['sections'].items(): d.line([v, 0, v, 1080], fill='#FF3B30'); d.text((v + 4, 250), k, font=ft, fill='#FF3B30')
im.save(sys.argv[2])
