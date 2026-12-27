#!/usr/bin/env python3
"""sync_check.py FILM.mp4 : does every major hit land on its frame, in picture and in sound?
Picture: the frame inside cue +-3 with the largest change from the frame before it. Sound: the steepest rise of a 2 ms energy envelope inside cue +-3 frames."""
import subprocess, sys, json, os, numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); T = json.load(open(f'{ROOT}/timeline.json')); C, L = T['cues'], T['lists']; src = sys.argv[1]
hits = [(k, C[k]) for k in ('blink_off', 'err_first', 'err_ten', 'err_floor', 'err_ceiling', 'err_left', 'err_right', 'cut_black', 'key_cut', 'key_hit', 'launch')] + [('gate', f) for f in L['gates']] + [('cut', f) for f in L['cuts']] + [(k, C[k]) for k in ('lights_out', 'strike', 'shock')] + [('slam', f) for f in L['slams']] + [(k, C[k]) for k in ('npm_test', 'fail', 'correct')] + [('test', f) for f in L['first_tests']] + [('sweep', f) for f in L['sweep'][1:]] + [(k, C[k]) for k in ('pullback', 'diff_minus', 'diff_plus', 'pr', 'checks', 'terminal', 'desktop', 'phone', 'web', 'click', 'open', 'say', 'ship', 'alone', 'blink2_off', 'blink2_on', 'black')]
W, H = 320, 180; v = np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-i', src, '-vf', f'scale={W}:{H}:flags=area', '-pix_fmt', 'gray', '-f', 'rawvideo', '-'], capture_output=True).stdout, np.uint8).reshape(-1, H, W).astype(np.int16)
d = np.abs(np.diff(v, axis=0, prepend=v[:1])).mean((1, 2)); a = np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-i', src, '-ac', '1', '-ar', '48000', '-f', 'f32le', '-'], capture_output=True).stdout, np.float32)
h = 96; e = np.sqrt(np.convolve(a ** 2, np.ones(h) / h, 'same')[::h // 2] + 1e-9); r = np.diff(np.log(e + 1e-3), prepend=0); fps = 48000 / (h // 2) / 60; bad = 0; print(f'frames decoded {len(v)}\n{"hit":<12}{"frame":>6}{"beat":>8}{"picture":>9}{"sound":>8}')
for k, f in hits:
    p = max(range(max(1, f - 3), min(len(v), f + 4)), key=lambda q: d[q]) - f; i0, i1 = int((f - 3) * fps), int((f + 3) * fps); s = (max(0, i0) + int(np.argmax(r[max(0, i0):i1]))) / fps - f
    quiet = r[max(0, i0):i1].max() < .25; bad += (abs(p) > 1) or (abs(s) > 1 and not quiet and k not in ('cut_black',)); print(f'{k:<12}{f:>6}{f / 24:>8.2f}{p:>+9d}{"  quiet" if quiet else f"{s:+8.2f}"}')
print('hits outside one frame:', bad)
