#!/usr/bin/env python3
"""sync_check.py FILM.mp4 : do the hits land on their frames, in picture and in sound? Measured from the encoded film, not from the source.
Picture: the frame within +-3 of the cue where the amount of change jumps the most (change = difference from the frame before). That is the cut, the pop or the start of the blow.
Impacts marked * are arrivals: something accelerates into the beat and stops on it, so the jump comes a little before it. Listed, not counted.
Sound: onsets by spectral flux (8 ms window, 1 ms steps) within +-3 frames of the cue; of those at least 60% as strong as the strongest, the nearest."""
import subprocess, sys, json, os, numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); T = json.load(open(f'{ROOT}/timeline.json')); C, L = T['cues'], T['lists']; src = sys.argv[1]
c = lambda *k: [(x, C[x], 0) for x in k]; i = lambda *k: [(x + '*', C[x], 1) for x in k]; l = lambda n, k, s=0, z=0: [(n + ('*' if z else ''), f, z) for f in L[k][s:]]
hits = c('blink_off', 'blink_on', 'err_slam', 'err_first', 'err_ten', 'err_floor') + i('err_ceiling', 'err_left', 'err_right') + c('cut_black', 'key_cut') + i('key_hit', 'launch', 'click') + l('gate', 'gates', 0, 1) + [('split*', C['launch'] + 288, 1)] + [(f'cut', x, 0) for x in L['cuts'][1:] if x not in L['shutters']] + c('lights_out', 'strike', 'strike_break') + c('shock', 'split_four', 'merge_cut', 'card', 'daylight', 'fixed_both') + l('shutter', 'shutters', 0, 1) + l('slam', 'slams', 0, 1) + c('npm_test') + l('test', 'first_tests') + c('fail', 'correct') + l('sweep', 'sweep', 1) + i('pullback') + c('diff_minus', 'diff_plus', 'pr', 'checks', 'terminal', 'desktop', 'phone', 'web', 'open', 'say', 'ship', 'alone', 'blink2_off', 'blink2_on', 'black')
W, H = 320, 180; v = np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-i', src, '-vf', f'scale={W}:{H}:flags=area', '-pix_fmt', 'gray', '-f', 'rawvideo', '-'], capture_output=True).stdout, np.uint8).reshape(-1, H, W).astype(np.int16)
d = np.abs(np.diff(v, axis=0, prepend=v[:1])).mean((1, 2)); a = np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-i', src, '-ac', '1', '-ar', '48000', '-f', 'f32le', '-'], capture_output=True).stdout, np.float32); a = np.pad(a, 4000)
def onset(f):
    s = int((f - 3) * 800) + 4000; w = np.hanning(384); M = np.log(np.abs(np.fft.rfft(np.stack([a[s + k * 48 - 192:s + k * 48 + 192] * w for k in range(-8, 101)]), axis=1)) + .02); x = np.maximum(0, M[4:] - M[:-4]).sum(1); top = x.max(); pk = [k for k in range(1, len(x) - 1) if x[k] >= .6 * top and x[k] >= x[k - 1] and x[k] >= x[k + 1]] or [int(x.argmax())]; o = [(k - 8 + 2) * 48 / 800 - 3 for k in pk]; return min(o, key=abs), top
bp = bs = 0; print(f'frames decoded {len(v)}\n{"hit":<13}{"frame":>6}{"beat":>8}{"picture":>9}{"sound":>8}')
for k, f, z in sorted(hits, key=lambda q: q[1]):
    p = max(range(max(1, f - 3), min(len(v), f + 4)), key=lambda q: d[q] - d[q - 1]) - f; s, m = onset(f); bp += not z and abs(p) > 1; q = m < 25; bs += not q and abs(s) > 1; print(f'{k:<13}{f:>6}{f / 24:>8.2f}{p:>+9d}' + ('   quiet' if q else f'{s:>+8.2f}'))
print('* an arrival: something accelerates into the beat and stops on it, so the change in the picture comes just before. Listed, not counted.')
print(f'cuts and pops more than 1 frame out, picture: {bp}\nall hits more than 1 frame out, sound: {bs}')
