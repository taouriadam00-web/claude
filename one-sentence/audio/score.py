#!/usr/bin/env python3
"""ONE SENTENCE: original score and sound effects, synthesised from nothing but maths.
Every cue is read from timeline.json, the same file the picture uses. 150 BPM, D minor -> D major."""
import json, os, sys
import numpy as np
from scipy.signal import butter, sosfilt, fftconvolve, resample_poly, stft, istft
from scipy.ndimage import maximum_filter1d, minimum_filter1d, uniform_filter1d
from scipy.io import wavfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
T = json.load(open(f'{ROOT}/timeline.json')); C, L = T['cues'], T['lists']
SR = 48000; SPF = SR // T['fps']; N = T['frames'] * SPF; PAD = SR * 4
R = np.random.default_rng(2024)
B = {k: np.zeros((2, N + PAD), np.float32) for k in ('drums', 'bass', 'music', 'fx', 'send', 'dry')}
A4 = 440.
def hz(n):  # 'D3', 'F#4', 'Bb2' -> Hz
    k = {'C': -9, 'D': -7, 'E': -5, 'F': -4, 'G': -2, 'A': 0, 'B': 2}[n[0]]; i = 1
    while n[i] in '#b': k += 1 if n[i] == '#' else -1; i += 1
    return A4 * 2 ** ((k + 12 * (int(n[i:]) - 4)) / 12)
def tt(sec): return np.arange(int(sec * SR)) / SR
def env(n, a=.002, d=.3, curve=5.):  # attack then exponential fall, always ends at zero
    t = np.arange(n) / SR; e = np.minimum(t / max(a, 1e-5), 1) * np.exp(-np.maximum(t - a, 0) * curve / d); k = min(n, int(.004 * SR)); e[-k:] *= np.linspace(1, 0, k); return e
def swell(n, a, r): t = np.arange(n) / SR; T_ = n / SR; return np.clip(t / a, 0, 1) ** 1.5 * np.clip((T_ - t) / r, 0, 1) ** 1.2
def filt(x, kind, f, o=2): return sosfilt(butter(o, f, kind, fs=SR, output='sos'), x)
def noise(n): return R.standard_normal(n)
def add(bus, frame, x, g=1., pan=0., send=0., offs=0.):
    x = np.asarray(x); x = np.stack([x, x]) if x.ndim == 1 else x
    s = int(round(frame * SPF + offs * SR)); a = max(0, -s); s = max(s, 0); n = min(x.shape[1] - a, N + PAD - s)
    if n <= 0: return
    p = (pan + 1) * np.pi / 4; y = x[:, a:a + n] * np.array([[np.cos(p)], [np.sin(p)]]) * 1.414 * g
    B[bus][:, s:s + n] += y
    if send: B['send'][:, s:s + n] += y * send
def saw(f, n, ph=0.):  # band-limited (polyBLEP), f may be an array
    f = np.broadcast_to(np.asarray(f, float), (n,)); dt = f / SR; p = (ph + np.cumsum(dt)) % 1; y = 2 * p - 1
    a = p < dt; t = p[a] / dt[a]; y[a] -= t + t - t * t - 1; b = p > 1 - dt; t = (p[b] - 1) / dt[b]; y[b] -= t * t + t + t + 1; return y
def sine(f, n, ph=0.): return np.sin(2 * np.pi * (ph + np.cumsum(np.broadcast_to(np.asarray(f, float), (n,))) / SR))
def tvlp(x, fc, slope=2.5, res=0., hp=None):  # time-varying low-pass by STFT masking
    n = len(x); f, tm, Z = stft(x, SR, nperseg=2048, noverlap=1536); c = np.interp(tm * SR, np.linspace(0, n, len(fc)), fc)
    r = f[:, None] / c[None]; m = 1 / np.sqrt(1 + r ** (2 * slope)) + res * np.exp(-((r - 1) / .12) ** 2)
    if hp is not None: h = np.interp(tm * SR, np.linspace(0, n, len(hp)), hp); m *= 1 / np.sqrt(1 + (h[None] / np.maximum(f[:, None], 1)) ** 6)
    return istft(Z * m, SR, nperseg=2048, noverlap=1536)[1][:n]
def stereo(fn, n=2): a = [fn() for _ in range(2)]; return np.stack(a)

# ---------------------------------------------------------------- instruments
def kick(v=1., tail=.32, top=170, bot=46):
    t = tt(tail + .1); f = bot + (top - bot) * np.exp(-t / .028); x = np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-t / (tail / 3.2)); c = filt(noise(len(t)), 'highpass', 2500) * np.exp(-t / .004) * .5; return np.tanh((x * 1.9 + c) * 1.3) * v * env(len(t), .0005, 9)
def boom(v=1., dur=2.2, top=95, bot=29):  # the big one: pitch-dropping sub, body, and a crushed room
    t = tt(dur); f = bot + (top - bot) * np.exp(-t / .09); x = np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-t / (dur * .26)); b = filt(noise(len(t)), 'lowpass', 420, 2) * np.exp(-t / .11) * 1.5; c = filt(noise(len(t)), 'bandpass', [900, 6000]) * np.exp(-t / .035) * .8; k = np.tanh((x * 1.6 + b + c) * 1.2); k[-2000:] *= np.linspace(1, 0, 2000); return k * v
def taiko(f0=70, v=1., dur=.55):
    t = tt(dur); x = sum(a * np.sin(2 * np.pi * np.cumsum(f0 * r * (1 + .55 * np.exp(-t / .016))) / SR) * np.exp(-t / d) for r, a, d in ((1, 1, .16), (1.59, .45, .08), (2.14, .3, .05), (2.65, .18, .04))); s = filt(noise(len(t)), 'bandpass', [250, 2600]) * np.exp(-t / .022) * .7; return np.tanh((x + s) * 1.5) * v * env(len(t), .0008, 9)
def snare(v=1.):
    t = tt(.42); b = np.sin(2 * np.pi * np.cumsum(178 + 90 * np.exp(-t / .012)) / SR) * np.exp(-t / .055); n = filt(noise(len(t)), 'bandpass', [1300, 9500]) * (np.exp(-t / .07) + .25 * np.exp(-t / .16)); return np.tanh((b * .9 + n * .75) * 1.5) * v * env(len(t), .0006, 9)
def hat(v=1., d=.03): t = tt(d * 5); return filt(noise(len(t)), 'highpass', 7800, 4) * np.exp(-t / d) * v
def metal(v=1., dur=1.4, base=310, bright=1.):  # struck steel: inharmonic partials
    t = tt(dur); rs = (1, 1.483, 2.093, 2.767, 3.51, 4.43, 5.68, 7.07); x = sum(np.sin(2 * np.pi * base * r * t + R.random() * 6) * np.exp(-t * (2.2 + r * 1.4) / dur) * bright ** i / (1 + .35 * i) for i, r in enumerate(rs)); return np.tanh(x * .6) * env(len(t), .0006, 9) * v
def smash(v=1., dur=.8, n=70, lo=500, hi=7000):  # plates breaking: a cloud of tiny noise grains
    m = int(dur * SR); x = np.zeros((2, m + 4000))
    for _ in range(n):
        s = int(m * R.random() ** 2.6 * .85); d = int(SR * (.004 + .03 * R.random())); f = lo * (hi / lo) ** R.random(); g = filt(noise(d), 'bandpass', [f * .8, min(f * 1.4, 20000)]) * np.exp(-np.arange(d) / (d * .25)); p = R.random(); a = (1 - s / m) ** 1.6; x[0, s:s + d] += g * a * p; x[1, s:s + d] += g * a * (1 - p)
    return np.tanh(x * 1.6) * v
def braam(notes, dur=1.7, v=1., bright=2600, bend=0.):
    n = int(dur * SR); t = np.arange(n) / SR
    def one():
        x = 0
        for nn in notes:
            f0 = hz(nn)
            for d in (-.09, -.03, .04, .10): x = x + saw(f0 * 2 ** ((d + bend * np.exp(-t / .12)) / 12), n, R.random())
        x = np.tanh(x / len(notes) * .75); fc = 160 + bright * np.exp(-t / (dur * .28)) * np.clip(t / .035, 0, 1); return tvlp(x, fc[::256], 2.2, .5)
    e = np.clip(t / .012, 0, 1) * np.exp(-t / (dur * .5)) * np.clip((dur - t) / .15, 0, 1); return stereo(one) * e * v
def pad(notes, dur, v=1., a=.5, r=.6, fc=(900, 1800, 1100), det=.07):
    n = int(dur * SR)
    def one():
        x = 0
        for nn in notes:
            for _ in range(3): x = x + saw(hz(nn) * 2 ** (R.uniform(-det, det) / 12) * (1 + .0015 * sine(R.uniform(.3, .9), n, R.random())), n, R.random())
        return tvlp(x / len(notes) / 2.2, np.array(fc, float), 1.6)
    return stereo(one) * swell(n, a, r) * v
def choir(notes, dur, v=1., a=.12, r=.5):  # "ah": saws through three vocal formants
    n = int(dur * SR)
    def one():
        x = 0
        for nn in notes:
            for _ in range(4): x = x + saw(hz(nn) * 2 ** (R.uniform(-.12, .12) / 12) * (1 + .004 * sine(R.uniform(4.6, 5.8), n, R.random())), n, R.random())
        x = x / len(notes) / 2; return sum(g * filt(x, 'bandpass', [f * .86, f * 1.16]) for f, g in ((730, 1.), (1090, .7), (2440, .32), (3300, .15))) * 1.8 + .25 * filt(x, 'lowpass', 500)
    return stereo(one) * swell(n, a, r) * v
def stab(notes, v=1., d=.16, fc=5200):
    n = int(d * 3.2 * SR); t = np.arange(n) / SR; x = stereo(lambda: tvlp(sum(saw(hz(q) * 2 ** (R.uniform(-.06, .06) / 12), n, R.random()) for q in notes for _ in range(2)) / len(notes), (200 + fc * np.exp(-t / (d * .55)))[::256], 2)); return x * env(n, .002, d * 3) * v
def bell(f, v=1., d=1.1, ratio=3.01, idx=2.2):
    t = tt(d); e = env(len(t), .001, d); return (np.sin(2 * np.pi * f * t + idx * np.exp(-t / .09) * np.sin(2 * np.pi * f * ratio * t)) + .35 * np.sin(2 * np.pi * f * 2 * t) * np.exp(-t / .12)) * e * v
def felt(f, v=1., d=2.2):  # soft piano: few partials, a wooden thump
    t = tt(d); x = sum(a * np.sin(2 * np.pi * f * k * (1 + .0004 * k * k) * t) * np.exp(-t * (1.6 + 1.1 * k) / d * 1.6) for k, a in ((1, 1), (2, .42), (3, .16), (4, .07), (5, .03))); th = filt(noise(len(t)), 'lowpass', 500) * np.exp(-t / .012) * .35; return (x + th) * env(len(t), .004, 90) * v
def key(v=1., f=1.):  # one mechanical keystroke: down-click, body, spring
    t = tt(.09); a = filt(noise(len(t)), 'bandpass', [2100 * f, 6800 * f]) * np.exp(-t / .0035); b = np.sin(2 * np.pi * 240 * f * t) * np.exp(-t / .012) * .8; u = np.roll(filt(noise(len(t)), 'bandpass', [3000 * f, 9000]) * np.exp(-t / .003), int(.034 * SR)) * .35; return (a + b + u) * v
def whoosh(dur=.6, v=1., lo=200, hi=5200, peak=.6, sweep=1):
    n = int(dur * SR); u = np.linspace(0, 1, n); k = np.where(u < peak, (u / peak) ** 2.2, np.maximum(0, 1 - (u - peak) / (1 - peak)) ** 1.6); fc = lo * (hi / lo) ** k; pn = np.linspace(-.8, .8, n) * sweep; x = tvlp(noise(n), fc[::256], 2, .7, hp=fc[::256] * .35) * k; return np.stack([x * np.sqrt((1 - pn) / 2), x * np.sqrt((1 + pn) / 2)]) * 1.4 * v
def riser(dur, v=1., f0=110, f1=880, lo=300, hi=9000, curve=2.2):
    n = int(dur * SR); u = np.linspace(0, 1, n); k = u ** curve; nz = tvlp(noise(n), (lo * (hi / lo) ** k)[::256], 2, .6, hp=(80 + 1200 * k)[::256]); f = f0 * (f1 / f0) ** k
    def one(): return tvlp(saw(f * 1.004 ** R.uniform(-2, 2), n) + saw(f * 1.5 * 1.003 ** R.uniform(-2, 2), n) * .5, (400 + 6000 * k)[::256], 2) * .35 + nz * .6
    return stereo(one) * k * v
def reverse(x): return x[..., ::-1]
def alarm(f, dur=.3, v=1.): n = int(dur * SR); t = np.arange(n) / SR; x = np.sign(np.sin(2 * np.pi * f * t)) * .5 + saw(f * 1.006, n) * .5; return filt(x, 'bandpass', [f * .9, min(f * 5, 9000)]) * np.clip(t / .004, 0, 1) * np.clip((dur - t) / .02, 0, 1) * v
def bar_bass(f0, notes, v=1., step=6, d=.105, fc=1400):  # driving sixteenths
    for i, nn in enumerate(notes):
        if nn is None: continue
        n = int(d * SR); t = np.arange(n) / SR; f = hz(nn); x = saw(f, n) + .7 * saw(f * 1.007, n, .3) + 1.1 * sine(f / 2, n); x = tvlp(np.pad(x, (0, 2048)), (180 + fc * np.exp(-np.linspace(0, d + .04, 40) / .035) * (1.15 if i % 4 == 0 else .8)), 2, .5)[:n]; add('bass', f0 + i * step, np.tanh(x * 1.1) * env(n, .003, 3) * v * (1. if i % 4 == 0 else .78))
def spic(frame, nn, v=1., pan=0.):  # short bowed strings
    n = int(.13 * SR); t = np.arange(n) / SR; x = sum(saw(hz(nn) * 2 ** (R.uniform(-.1, .1) / 12), n, R.random()) for _ in range(5)) / 3 + noise(n) * .12 * np.exp(-t / .01); x = filt(filt(x, 'highpass', 180), 'lowpass', 4200) * np.clip(t / .006, 0, 1) * np.exp(-t / .055); add('music', frame, x * v, 1, pan, .35)

# ================================================================ 1. BREAK
heart = kick(.8, .5, 70, 38)
add('dry', 0, boom(.85, 2.0, 80, 31), 1, 0, .5); add('fx', 0, metal(.12, 2.4, 146.8, .8), 1, 0, .8)
add('dry', C['blink_on'], key(.35, .8), 1, -.4, .3); add('dry', C['blink_on'], heart, .5, 0, .2)
drone = pad(['D1', 'D2', 'Ab2'], (C['cut_black'] - C['err_slam']) / 60, 1., .3, .02, (200, 500, 1500, 5000), .1); add('music', C['err_slam'], drone * np.linspace(.25, 1, drone.shape[1]) ** 1.5, .6, 0, .1)
SL = C['err_slam']; add('fx', SL, braam(['D2', 'Eb2', 'D3'], 1.1, 1.1, 5200), 1, 0, .4); add('drums', SL, boom(1.15, 1.2, 120, 30), 1, 0, .4); add('fx', SL, smash(.7, .5, 60, 200, 5000), 1, 0, .3); add('fx', SL, alarm(622, .30, .34), 1, .2, .5); add('fx', SL + 1, whoosh(.18, .5, 600, 7000, .3), 1)
add('fx', C['err_first'], alarm(466, .22, .30), 1, -.2, .5); add('drums', C['err_first'], boom(.8, .8), 1, 0, .3); add('fx', C['err_first'], key(1.2, .8), 1, -.4, .3)
for i, f in enumerate(L['ten']): add('fx', f, key(.75, .7 + .08 * i), 1, -.5 + i * .12, .2); add('fx', f, alarm(311 * 2 ** (i / 12), .05, .22 + .02 * i), 1, .5 - i * .12, .3); add('drums', f, taiko(95 + 6 * i, .35 + .04 * i, .2), 1, 0, .1)
for i, f in enumerate((C['err_floor'], C['err_ceiling'], C['err_left'], C['err_right'], C['err_close'], C['err_close'] + 24)):
    add('drums', f, boom(1., 1.1, 110, 33), 1, 0, .35); add('fx', f, metal(.5, 1.1, 190 + 22 * i, 1.05), 1, (-1) ** i * .4, .5); add('fx', f, braam(['D2', 'A2', 'Eb3'][: 2 + (i > 1)], .9, .38 + .07 * i, 2600 + 900 * i), 1, 0, .3); add('fx', f, smash(.35, .4, 40), 1, 0, .2)
for f in range(96, 252, 12):  # two-tone alarms, layering and tightening
    k = (f - 96) / 156; add('fx', f, alarm(622 if f // 12 % 2 else 466, .17, .10 + .20 * k), 1, .6 * (-1) ** (f // 12), .4)
    if f >= 168: add('fx', f + 6, alarm(932 if f // 12 % 2 else 698, .09, .05 + .20 * k), 1, -.6 * (-1) ** (f // 12), .4)
for f in np.arange(96, 252, 6): k = (f - 96) / 156; add('drums', f, taiko(62 if f % 24 else 52, .25 + .4 * k, .25), 1, .2 * (-1) ** (f // 6), .1); add('drums', f, hat(.06 + .16 * k, .012), 1, .4)
add('fx', 156, riser((C['cut_black'] - 156) / 60, 1.0, 73, 1200, 200, 12000, 2.0), .8); add('fx', C['red_full'], alarm(880, .2, .5) + alarm(932, .2, .5), 1, 0, 0); add('drums', C['red_full'], boom(1., .3), .9)
CUT = C['cut_black']  # everything above is gated to true silence here, tails included

# ================================================================ 2. ONE SENTENCE
room = filt(noise(int((C['launch'] - C['prompt']) / 60 * SR)), 'lowpass', 160) * .05; S2 = {}
add('dry', C['prompt'], room * swell(len(room), .5, .05), 1); add('dry', C['prompt'], key(.18, .7), 1, -.6, .4)
for i, f in enumerate(L['typing']):
    c = T['sentence'][i]; v = .42 + .16 * R.random(); add('dry', f, key(v * (1.25 if c == ' ' else 1.35 if c == '.' else 1), (.72 if c == ' ' else .92 + .25 * R.random())), 1, -.65 + 1.3 * i / 45, .22)
for i, f in enumerate((288, 336, 384, 408)): add('dry', f, heart, .30 + .06 * i, 0, .15)
und = pad(['D2', 'A2', 'D3'], 2.6, .22, 1.6, .5, (300, 500, 900)); add('music', C['prompt'] + 24, und, 1, 0, .5)
add('drums', C['card'], boom(.8, 1.3, 120, 34), 1, 0, .3); add('fx', C['card'], braam(['D1', 'D2', 'A2'], .55, .55, 2200, .4), 1, 0, .35); add('fx', C['card'], metal(.22, 1.0, 130, .9), 1, 0, .4)  # the words land
add('fx', C['key_cut'], whoosh(.36, .35, 120, 2200, .8), 1, 0, .3); add('fx', C['key_cut'], braam(['D1', 'D2'], .5, .35, 700), 1, 0, .4); add('fx', C['key_hit'] - 26, riser(26 / 60, .35, 90, 260, 200, 4000), 1)
hit = np.concatenate([key(2.2, .42), np.zeros(9000)]); add('dry', C['key_hit'], hit, 1, 0, .8); add('dry', C['key_hit'], kick(1.1, .42, 210, 40), 1, 0, .35); add('fx', C['key_hit'], metal(.38, .9, 120, .7), 1, 0, .7); add('drums', C['key_hit'], boom(.8, .9, 120, 36), 1, 0, .5)
suck = reverse(np.concatenate([boom(.9, .42, 140, 60), ])); add('fx', C['launch'] - len(suck) / SPF, suck, .55); add('fx', C['coil'], whoosh(.26, .8, 300, 9000, .97), 1, 0, 0)

# ================================================================ drum grids for the two drops
def groove(a, b, v=1., dens=0, fill=True):
    for f in range(a, b, 24):
        k = (f - a) // 24 % 4
        if k in (0, 2): add('drums', f, kick(1. * v), 1, 0, .06)
        else: add('drums', f, snare(.80 * v), 1, .03, .22); add('drums', f, taiko(82, .55 * v), 1, -.2, .2)
        if k == 2: add('drums', f - 6, kick(.55 * v, .2), 1)
        if k == 3: add('drums', f + 12, kick(.7 * v, .22), 1)
        for j in range(4): add('drums', f + j * 6, hat((.22 if j % 2 == 0 else .13) * v, .014 + .03 * (j == 2)), 1, .3 * (-1) ** j, .05)
        if dens:
            for j in range(0, 24, 6 if dens < 2 else 3): add('drums', f + j, taiko([64, 90, 74, 110, 64, 98, 80, 120][(f // 24 * 3 + j // 3) % 8], (.34 if j % 12 == 0 else .20) * v, .22), 1, .5 * (-1) ** (j // 3), .12)
def ostinato(a, notes, v): [spic(a + i * 6, n, v * (1.2 if i % 4 == 0 else .8), -.35 + .1 * (i % 8)) for i, n in enumerate(notes) if n]

# ================================================================ 3. DIVE
add('drums', C['launch'], boom(1.25, 2.6, 130, 27), 1, 0, .5); add('fx', C['launch'], smash(.95, 1.1, 130), 1, 0, .4); add('fx', C['launch'], braam(['D1', 'D2', 'A2', 'D3'], 2.4, 1.25, 3800, .6), 1, 0, .35); add('fx', C['launch'], metal(.5, 2.2, 98, .95), 1, 0, .6)
groove(480, 768, 1., 1); add('fx', 492, whoosh(1.35, .9, 160, 5200, .92), 1, 0, .1)
Dm = ['D2', 'D2', 'D2', 'F2', 'D2', 'D2', 'C2', 'D2', 'D2', 'D2', 'A2', 'D2', 'G2', 'F2', 'E2', 'C2']; Bb = [n and {'D2': 'Bb1', 'F2': 'D2', 'C2': 'Bb1', 'A2': 'F2', 'G2': 'D2', 'E2': 'C2'}[n] for n in Dm]; Cm = [{'D2': 'C2', 'F2': 'E2', 'C2': 'C2', 'A2': 'G2', 'G2': 'E2', 'E2': 'D2'}[n] for n in Dm]; Am = [{'D2': 'A1', 'F2': 'C#2', 'C2': 'A1', 'A2': 'E2', 'G2': 'E2', 'E2': 'C#2'}[n] for n in Dm]; Gm = [{'D2': 'G1', 'F2': 'Bb1', 'C2': 'G1', 'A2': 'D2', 'G2': 'D2', 'E2': 'A1'}[n] for n in Dm]
for f, b in ((480, Dm), (576, Dm), (672, Bb), (768, Gm), (864, Bb), (960, Am)): bar_bass(f, b, .62)
up = {480: ['D4', 'A4', 'F4', 'A4'], 576: ['D4', 'A4', 'E4', 'A4'], 672: ['D4', 'Bb4', 'F4', 'Bb4'], 768: ['G4', 'D5', 'Bb4', 'D5'], 864: ['F4', 'D5', 'Bb4', 'D5'], 960: ['E4', 'C#5', 'A4', 'E5']}
for f, p in up.items(): ostinato(f, p * 4, .26 if f < 768 else .34)
add('fx', C['pullout'], boom(1., 1.4, 120, 30), .9, 0, .4); add('fx', C['pullout'], braam(['D1', 'D2', 'F2', 'C3'], 1.6, .85, 3200, .4), 1, 0, .3)
for i, f in enumerate(L['gates']): add('fx', f - 22, whoosh(.44, .55, 200, 6000, .86, (-1) ** i), 1); add('fx', f, smash(1.15, .9, 120, 300, 6000), 1, 0, .35); add('drums', f, boom(.95, .9, 150, 40), 1, 0, .3); add('fx', f, metal(.35, .8, 150 + 30 * i), 1, 0, .4)
add('fx', 672, braam(['Bb1', 'D3', 'F3'], 1.5, .7, 3000, .3), 1, 0, .3); add('fx', C['climb'] - 4, riser(52 / 60, .75, 146, 1174, 400, 11000, 1.6), 1); hornD = [(480, ['D3', 'A3'], 1.5), (576, ['F3', 'A3'], .8), (624, ['E3', 'A3'], .8), (672, ['F3', 'Bb3'], .8), (720, ['G3', 'D4'], .8)]
for f, n, d in hornD: add('music', f, choir(n, d, .55, .05, .2), 1, 0, .4)

# ================================================================ 4. SPLIT
groove(768, 960, .95, 2); groove(984, 1032, .95, 2)
for i, f in enumerate((768, C['split_four'])):  # one becomes two, two become four
    for j, nn in enumerate((['D5', 'G5'], ['Bb5', 'D6', 'G6'])[i]): add('fx', f, bell(hz(nn), .40, .6), 1, -.6 + .6 * j, .4)
    add('fx', f, key(1.2, .8 + .2 * i), 1, 0, .3); add('drums', f, taiko(76 + 20 * i, .8, .3), 1, 0, .2)
add('fx', C['split_four'] + 2, whoosh(.2, .5, 500, 8000, .6), 1)
for i, f in enumerate(L['cuts']):  # a stab on every cut, climbing
    if i == 8: continue
    ch = [['G3', 'Bb3', 'D4'], ['G3', 'Bb3', 'D4'], ['Bb3', 'D4', 'G4'], ['Bb3', 'D4', 'G4'], ['F3', 'Bb3', 'D4', 'F4'], ['F3', 'Bb3', 'D4', 'F4'], ['Bb3', 'D4', 'F4', 'Bb4'], ['Bb3', 'D4', 'F4', 'Bb4'], [], ['A3', 'C#4', 'E4', 'A4'], ['C#4', 'E4', 'A4', 'C#5'], ['C#4', 'E4', 'G4', 'C#5'], ['E4', 'A4', 'C#5', 'E5']][i]; add('music', f, stab(ch, .85), 1, .1 * (-1) ** i, .35); add('fx', f, whoosh(.22, .32, 600, 8000, .25, (-1) ** i), 1); add('drums', f, taiko(58, .7), 1, 0, .2)
add('drums', C['every_file'], boom(1.1, 1.3, 130, 33), 1, 0, .4); add('fx', C['every_file'], braam(['Bb1', 'F2', 'D3'], 1.0, .8, 4000, .3), 1, 0, .3)
add('drums', C['dead_end'] + 12, boom(1.1, .8, 90, 36), 1, 0, .6); add('fx', C['dead_end'] + 12, metal(.7, .9, 88, .8), 1, 0, .7); add('fx', C['dead_end'] + 15, kick(.6, .1, 300, 90), 1, 0, .3)
for i, f in enumerate(L['shutters']): add('drums', f, boom(1.15 - .08 * i, .5, 105 - 8 * i, 38), 1, 0, .4); add('fx', f, metal(.62, .5, 88 + 14 * i, .85), 1, (-.8, .8, 0, -.4)[i], .5); add('fx', f, smash(.45, .22, 40, 200, 3500), 1, (-.8, .8, 0, -.4)[i], .2); add('drums', f, taiko(64 - 4 * i, .8), 1, 0, .2)  # four dead ends
add('fx', 984, riser((1055 - 984) / 60, 1.05, 110, 1760, 300, 13000, 1.9), .9); add('music', 960 + 24, choir(['A3', 'C#4', 'E4', 'G4'], 1.2, .6, .7, .02), 1, 0, .3)
for f in np.arange(1032, 1055, 3): add('drums', f, snare(.25 + .6 * (f - 1032) / 23), 1, 0, .1)
STOP = T['sections']['found']  # second gate

# ================================================================ 5. FOUND
add('dry', STOP, kick(.5, .5, 60, 36), 1, 0, .9); n = int(3.2 * SR); thin = (sine(hz('D6') * (1 + .002 * sine(5.2, n)), n) + .6 * sine(hz('A6') * (1 + .002 * sine(4.7, n)), n) + .35 * sine(hz('Eb6'), n) * np.linspace(0, 1, n) ** 2) * swell(n, 1.0, .02) * .040; add('dry', STOP, np.stack([thin, np.roll(thin, 311)]), 1, 0, .8)
add('dry', STOP, filt(noise(n), 'lowpass', 120) * .06 * swell(n, .4, .02), 1)
for i, f in enumerate(range(STOP + 24, C['strike'] - 8, 48)):  # heartbeat, two strokes
    add('dry', f, heart, .42 + .07 * i, 0, .2); add('dry', f + 9, heart, .28 + .05 * i, 0, .15)
add('dry', C['lights_out'], kick(1., .5, 120, 34), .95, 0, .9); add('dry', C['lights_out'], metal(.22, 2.2, 73.4, .7), 1, 0, 1.); add('dry', C['lights_out'], key(.9, .4), 1, 0, .8)
low = pad(['D1', 'A1', 'Eb2'], (C['strike'] - C['lights_out']) / 60, .55, 1.2, .015, (120, 260, 900), .05); add('dry', C['lights_out'], low, 1, 0, .2)
w = reverse(metal(.8, .34, 220, 1.)); add('dry', C['strike'] - len(w) / SPF, w, .5); add('dry', C['strike_coil'], whoosh(.33, .7, 200, 9000, .97), 1, 0, 0)

# ================================================================ 6. FIX
S = C['strike']
add('fx', S, metal(.95, 1.6, 420, 1.15), 1, -.1, .7); sl = tt(.35); add('fx', S, filt(noise(len(sl)), 'highpass', 3000) * np.exp(-sl / .06), .9, .2, .5); add('drums', S, boom(1.3, 2.6, 160, 26), 1, 0, .5); BR = C['strike_break']; add('fx', BR, smash(1.25, 1.0, 130, 500, 9000), 1, 0, .4); add('fx', BR, metal(.6, .9, 700, 1.2), 1, .2, .5); add('drums', BR, snare(1.0), 1, 0, .4); add('fx', BR, whoosh(.24, .8, 400, 9000, .55, -1), 1)  # contact, a held breath, and it gives
add('fx', BR, braam(['D1', 'D2', 'A2', 'D3', 'F3'], 1.1, 1.5, 5600, .5), 1, 0, .4); add('drums', BR + 6, boom(1.1, 2.0, 70, 24), 1, 0, .3); H = C['shock']; add('fx', H - 34, riser(34 / 60, .7, 146, 880, 400, 11000, 2.4), 1)  # the repaired line rings, then the beat lands
add('drums', H, boom(1.45, 2.8, 150, 25), 1, 0, .45); add('fx', H, smash(1.1, 1.1, 130, 300, 8000), 1, 0, .4); add('fx', H, whoosh(1.3, 1.1, 120, 7000, .30), 1, 0, .3); add('fx', H, braam(['D1', 'D2', 'A2', 'D3', 'F3', 'A3'], 2.2, 1.6, 6000, .5), 1, 0, .4)
groove(1296, 1440, 1.12, 2); bar_bass(1296, Dm[8:], .76); bar_bass(1344, Bb, .72)
ostinato(1296, (['D5', 'A4', 'F5', 'A4'] * 2), .40); ostinato(1344, ['D5', 'Bb4', 'F5', 'Bb4'] * 2 + ['E5', 'C5', 'G5', 'C5'] * 2, .36)
for f, nn, d in ((C['strike_break'], ['D3', 'A3', 'D4', 'F4'], .72), (1296, ['D3', 'A3', 'D4', 'F4', 'A4'], .8), (1344, ['Bb2', 'F3', 'D4', 'F4'], .8), (1392, ['C3', 'G3', 'E4', 'G4'], .8)): add('music', f, choir(nn, d, 1.0, .04, .15), 1, 0, .45)
for i, f in enumerate(L['slams']): add('drums', f, boom(1.1 if i % 2 == 0 else .8, 1.0, 140, 34), 1, 0, .4); add('fx', f, smash(.6, .5, 60, 200, 3000), 1, 0, .3); add('fx', f, metal(.4, .7, 170 + 25 * i, .9), 1, .3 * (-1) ** i, .4); add('fx', f - 12, whoosh(.2, .3, 200, 4000, .95, (-1) ** i), 1); add('fx', f, braam([['Bb1', 'Bb2'], ['Bb1', 'F2'], ['D2', 'D3'], ['F2', 'F3']][i], .8, .7, 3000), 1, 0, .2)
for i in range(10): add('dry', C['npm_test'] + i * 1.6, key(.5, .9 + .03 * i), 1, -.6 + .05 * i, .15)
tick = ['A5', 'D6']
for i, f in enumerate(L['first_tests']): add('dry', f, bell(hz(tick[i]), .55, 1.0), 1, (-.4, .4)[i], .5); add('dry', f, key(.9, 1.1), 1, 0, .2); add('drums', f, taiko(90, .5), 1)
FAIL = C['fail']  # third gate: the band stops dead
add('dry', FAIL, braam(['Eb2', 'D2', 'A2', 'Bb3'], .9, .95, 1700, -1.), 1, 0, .5); add('dry', FAIL, alarm(233, .32, .5), 1, 0, .4); add('dry', FAIL, boom(.9, .8, 90, 38), 1, 0, .4)
add('dry', FAIL + 24, heart, .5, 0, .2); add('dry', C['correct'] - 24, whoosh(.40, .9, 200, 9000, .96), 1); add('dry', C['correct'] - 9, whoosh(.16, .6, 900, 9000, .9), 1)
K = C['correct']; add('fx', K, metal(.8, 1.2, 520, 1.1), 1, 0, .6); add('drums', K, boom(1.3, 1.8, 150, 28), 1, 0, .4); add('fx', K, smash(.6, .5, 60, 1200, 9000), 1, 0, .3)
add('fx', C['shock'] - 24, whoosh(.40, .9, 160, 9000, .96), 1); add('fx', C['npm_test'] - 16, whoosh(.27, .8, 200, 6000, .95), 1)  # through the gap, through the sign
add('music', C['daylight'], choir(['G3', 'B3', 'D4', 'A4'], 1.0, 1.0, .01, .5), 1, 0, .5); add('drums', C['daylight'], boom(.7, 1.1, 130, 36), 1, 0, .3); add('fx', C['daylight'], metal(.25, 1.6, 784, .9), 1, 0, .7)  # the sky turns
sweep = L['sweep']; mel = ['D5', 'G5', 'B5', 'D6', 'E6', 'A6', 'C#6', 'E6', 'A6', 'C#7', 'D7']  # the tests write the melody
harm = {0: ['G2', 'D3', 'B3', 'D4'], 2: ['A2', 'E3', 'C#4', 'E4'], 6: ['A2', 'E3', 'G4', 'C#5'], 10: ['D3', 'A3', 'F#4', 'A4', 'D5']}
for i, f in enumerate(sweep):
    add('fx', f, bell(hz(mel[i]), .62, 1.3), 1, .5 * (-1) ** i, .55); add('fx', f, bell(hz(mel[i]) / 2, .35, .9), 1, 0, .4); add('drums', f, kick(1.05), 1, 0, .08); add('drums', f, taiko(70 + 5 * i, .8), 1, .2 * (-1) ** i, .2)
    nx = sweep[i + 1] if i + 1 < len(sweep) else f + 30; pool = [hz(n) * o for n in harm[max(k for k in harm if k <= i)][1:] for o in (4, 8)]
    for _ in range(10 + 4 * i): add('fx', f + R.random() ** 1.5 * min(nx - f, 24), bell(R.choice(pool), .05 + .05 * R.random(), .18, 2.0, 1.), 1, R.uniform(-.9, .9), .4)
for f in range(K, C['all_green'], 24): add('drums', f + 12, snare(.7), 1, 0, .2); [add('drums', f + j, hat(.2, .015), 1, .3) for j in range(0, 24, 3)]; [add('drums', f + j, taiko(60 + (j * 7) % 50, .3, .2), 1, .5 * (-1) ** j, .1) for j in range(0, 24, 3)]
for f, nn, d in ((K, harm[0], .85), (1536, harm[2], .82), (1584, harm[6], .42)): add('music', f, choir(nn, d, 1.15, .03, .06), 1, 0, .45); add('music', f, pad(nn, d, .8, .02, .06, (3500, 5500)), 1, 0, .3)
bar_bass(K, ['G1', 'G1', 'G2', 'G1', 'D2', 'G1', 'B1', 'D2'], .72); bar_bass(1536, ['A1', 'A1', 'A2', 'A1', 'E2', 'A1', 'C#2', 'E2', 'A1', 'A2', 'A1', 'A2'], .74)
add('fx', 1536, riser((C['all_green'] - 1536) / 60, .7, 220, 1760, 500, 12000, 1.8), 1)
G = C['all_green']; add('drums', G, boom(1.4, 3.0, 140, 26), 1, 0, .5); add('music', G, choir(['D3', 'A3', 'D4', 'F#4', 'A4', 'D5'], 2.6, 1.5, .02, 1.4), 1, 0, .6); add('music', G, braam(['D2', 'A2', 'D3', 'F#3'], 2.6, 1.0, 5200), 1, 0, .4); add('fx', G, metal(.35, 2.4, 587, .9), 1, 0, .8)

# ================================================================ 7. SURFACE
P = C['pullback']; add('fx', P, whoosh(1.4, .95, 150, 5500, .30), 1, 0, .3); add('drums', P, boom(1., 1.6, 110, 30), 1, 0, .3)
def warm(f, notes, d, v=.8): add('music', f, pad(notes, d, v, .05, .35, (2600, 2000, 1500)), 1, 0, .5)
warm(P + 24, ['D3', 'A3', 'F#4', 'A4'], 1.35, .7); warm(1728, ['B2', 'F#3', 'D4', 'A4'], .9); warm(1776, ['G2', 'D3', 'B3', 'A4'], .9); warm(1824, ['D3', 'A3', 'E4', 'F#4'], .9); warm(1872, ['A2', 'E3', 'C#4', 'B4'], .85)
for f, nn in ((1656, 'D2'), (1680, 'D2'), (1704, 'F#2'), (1728, 'B1'), (1752, 'B1'), (1776, 'G1'), (1800, 'G1'), (1824, 'D2'), (1848, 'D2'), (1872, 'A1'), (1896, 'A1')): bar_bass(f, [nn, None, nn, None], .5, fc=700); add('drums', f, kick(.72, .26), 1); add('drums', f + 12, hat(.16, .03), 1, .25, .1)
for f in range(1728, 1920, 48): add('drums', f + 24, snare(.38), 1, 0, .3)
arp = ['D5', 'A5', 'F#5', 'A5', 'E5', 'A5', 'F#5', 'D6']
for i, f in enumerate(range(1656, 1916, 12)): add('music', f, felt(hz(arp[i % 8]), .20, .7), 1, .5 * (-1) ** i, .5)
for k, nn in (('diff_minus', 'F#5'), ('diff_plus', 'A5'), ('terminal', 'B5'), ('fixed_both', 'A5'), ('checks', 'D6'), ('pr', 'F#5'), ('desktop', 'A5'), ('phone', 'B5'), ('web', 'E6')): add('fx', C[k], bell(hz(nn), .42, .9), 1, 0, .5); add('fx', C[k], key(1.1, .7), 1, 0, .25); add('drums', C[k], taiko(88, .55, .35), 1, 0, .2); add('fx', C[k] - 5, whoosh(.16, .22, 500, 7000, .7), 1)
add('fx', C['diff_minus'], stab(['B2', 'F#3'], .5, .1, 1800), 1, 0, .2)

# ================================================================ 8. YOUR CALL
q = 1920; add('music', q, pad(['G2', 'D3', 'B3', 'F#4'], 1.75, .42, .25, .5, (900, 1200, 800)), 1, 0, .7); add('drums', q, kick(.5, .3), .8, 0, .2)
for f, nn, v in ((q, 'B4', .34), (q + 24, 'F#5', .24), (q + 48, 'D5', .22), (q + 72, 'A4', .16)): add('music', f, felt(hz(nn), v), 1, .2, .6)
add('fx', C['merge_cut'], whoosh(.36, .20, 120, 1800, .8), 1, 0, .3); add('dry', C['merge_cut'], kick(.4, .4, 80, 38), 1, 0, .4)
K2 = C['click']; add('dry', K2, np.concatenate([key(1.1, .5), np.zeros(9000)]), 1, 0, .6); add('dry', K2 - 2, key(.40, 1.25), 1, .15, .15); add('dry', K2, kick(.75, .6, 95, 41), 1, 0, .5); add('dry', K2, felt(hz('D3'), .55, 3.), 1, 0, .6)
for i, nn in enumerate(('A3', 'E4', 'F#4', 'A4', 'D5')): add('dry', K2 + i * .9, felt(hz(nn), .30, 3.), 1, -.4 + .2 * i, .7)
add('dry', K2 + 4, bell(hz('D6'), .12, 1.4), 1, .3, .9); add('music', K2, pad(['D2', 'A2', 'D3', 'F#3', 'A3'], 1.9, .40, .10, .8, (1500, 1100, 700)), 1, 0, .6); add('fx', C['swallow'], whoosh(.40, .55, 100, 2600, .92), 1, 0, .2)

# ================================================================ 9. TITLE
Z = C['line']; add('drums', Z, kick(.8, .5, 90, 38), .9, 0, .4); add('fx', Z, whoosh(.45, .45, 400, 7000, .5, 1), 1, 0, .3); n = int(.4 * SR); add('fx', Z, sine(293.66 * 2 ** (np.linspace(0, 1, n) ** 2), n) * swell(n, .3, .06) * .16, 1, 0, .6)
O = C['open']; add('drums', O, boom(1., 2.2, 90, 30), .9, 0, .5); add('music', O, choir(['D3', 'A3', 'D4', 'F#4', 'A4'], 3.6, .85, .08, 1.4), 1, 0, .7); add('music', O, pad(['D2', 'A2', 'D3', 'F#3', 'A3', 'E4'], 3.6, 1.0, .06, 1.3, (3200, 2200, 1400, 700)), 1, 0, .6); add('music', O, felt(hz('D4'), .5, 3.), 1, 0, .6); add('music', O + 24, felt(hz('A4'), .4, 3.), 1, .1, .6)
for f, nn in ((C['say'], ('A4', 'F#5')), (C['ship'], ('D5', 'A5'))): [add('music', f, felt(hz(x), .46, 2.6), 1, -.2 + .4 * i, .6) for i, x in enumerate(nn)]; add('drums', f, kick(.7, .4, 90, 40), .8, 0, .3); add('dry', f, key(.5, .8), 1, 0, .3)
add('music', C['ship'], pad(['G2', 'D3', 'B3', 'F#4'], 1.5, .55, .10, .5, (1600, 1100, 600)), 1, 0, .6)
add('dry', C['alone'], heart, .35, 0, .3); add('dry', C['blink2_on'], key(.32, .8), 1, .3, .4); add('dry', C['blink2_on'], heart, .4, 0, .2)
E = C['black']; add('dry', E, felt(hz('D3'), .85, 1.2), 1, 0, .35); add('dry', E, felt(hz('D2'), .7, 1.2), 1, 0, .3); add('dry', E, kick(.9, .5, 80, 36.7), 1, 0, .3); add('dry', E, felt(hz('F#4'), .30, 1.), 1, -.2, .35); add('dry', E, felt(hz('A4'), .26, 1.), 1, .2, .35)

# ================================================================ mix
def ir(sec, dark, seed):  # synthetic hall: decaying noise whose highs die first
    r = np.random.default_rng(seed); n = int(sec * SR); t = np.arange(n) / SR; out = []
    for _ in range(2):
        x = r.standard_normal(n); y = sum(filt(x, k, f) * np.exp(-t * 6.9 / d) for k, f, d in (('lowpass', 400, sec), ('bandpass', [400, 2500], sec * .8), ('highpass', 2500, sec * dark))); y[:int(.012 * SR)] = 0; out.append(y)
    out = np.array(out); return out / np.sqrt((out ** 2).sum(1, keepdims=True))
send = filt(B['send'], 'highpass', 140); wet = np.stack([fftconvolve(send[c], ir(2.6, .42, 5)[c])[:N + PAD] for c in range(2)]) * .42
def gate(x, frame, hold):  # hard stop: used for the three dead silences
    a = int(frame * SPF); b = min(a + int(hold * SPF), x.shape[1]); k = int(.003 * SR); x[:, a - k:a] *= np.linspace(1, 0, k); x[:, a:b] = 0
def cutwet(x, frame, floor=0.):  # reverb is allowed to exist after the cut only for new sounds
    return x
# reverb is rendered in segments so that no tail crosses a silence
segs = [0, CUT, STOP, FAIL, N // SPF + 60]; wet = np.zeros_like(send); I = ir(2.6, .42, 5)
for a, b in zip(segs, segs[1:]):
    x = send[:, a * SPF:b * SPF]; y = np.stack([fftconvolve(x[c], I[c]) for c in range(2)])[:, :(b - a) * SPF]; k = int(.004 * SR); y[:, -k:] *= np.linspace(1, 0, k); wet[:, a * SPF:a * SPF + y.shape[1]] += y * .42
def hold(name, frame, until):  # non-dry buses are muted between a stop and the next entry
    a, b = int(frame * SPF), int(until * SPF); k = int(.003 * SR); B[name][:, a - k:a] *= np.linspace(1, 0, k); B[name][:, a:b] = 0
for name in ('drums', 'bass', 'music', 'fx'): hold(name, CUT, C['prompt']); hold(name, STOP, C['strike']); hold(name, FAIL, C['correct'])
B['dry'][:, CUT * SPF:C['prompt'] * SPF] = 0; wet[:, CUT * SPF:C['prompt'] * SPF] = 0

pump = np.ones(N + PAD)  # sidechain: bass and music duck under the drums
d = np.abs(B['drums']).max(0); e = uniform_filter1d(maximum_filter1d(np.minimum(d, 1.2), int(.012 * SR)), int(.03 * SR)); pump -= .55 * np.clip(e, 0, 1)
mix = B['drums'] * .80 + B['bass'] * .50 * pump + B['music'] * .62 * (.35 + .65 * pump) + B['fx'] * .62 + B['dry'] * .85 + wet * (.4 + .6 * pump)
mix = filt(mix, 'highpass', 24); mid = mix.mean(0); side = (mix[0] - mix[1]) / 2; side = filt(side, 'highpass', 110); mix = np.stack([mid + side, mid - side])[:, :N]  # mono below 110 Hz
# glue: gentle bus compression, then a true-peak limiter
def follow(x, a, r): return uniform_filter1d(maximum_filter1d(np.abs(x).max(0), int(a * SR)), int(r * SR))
mix = mix.astype(np.float64); lv = np.sqrt(np.maximum(uniform_filter1d((mix ** 2).mean(0), int(.05 * SR)), 0)) + 1e-6; thr = .16; g = np.minimum(1, (lv / thr) ** (-1 / 3)); g = uniform_filter1d(g, int(.08 * SR)); mix *= g
# the ride: section levels in dB, drawn by hand against the picture
ride = [(0, -5), (23, -6), (24, -3.5), (47, -6), (48, -6), (71, -7.5), (95, -5.5), (96, -5), (190, -2.5), (263, 1), (264, 0), (288, -1), (430, -1), (456, 0), (479, -2), (480, -.9), (560, -1.2), (576, 1), (640, 0), (767, -1.0), (768, -4.0), (863, -3.2), (864, -2.0), (959, -1.6), (960, -.6), (983, -.8), (984, -2.0), (1008, -.8), (1055, .8), (1056, -5.5), (1151, -6), (1152, -2), (1200, -4), (1247, -2), (1248, 3.4), (1290, 1.6), (1296, 3.2), (1330, 1.6), (1440, 1.0), (1441, -1), (1487, -2), (1488, 2.0), (1607, 1.6), (1608, 3.2), (1640, 1.5), (1728, -2.0), (1900, -2.6), (1920, -4), (2012, -4), (2013, -8.0), (2100, -6), (2112, -3), (2136, -1), (2300, -2.5), (2370, -5), (2376, -4.5), (2400, -5)]
mix *= 10 ** (np.interp(np.arange(N) / SPF, [a for a, _ in ride], [b for _, b in ride]) / 20)
mix[:, CUT * SPF:C['prompt'] * SPF] = 0  # dead silence means zeros
fade = np.ones(N); k = int(.10 * SR); fade[-k:] = np.cos(np.linspace(0, np.pi / 2, k)) ** 2; mix *= fade

CEIL = -3.0  # sample ceiling; AAC adds up to about 1.5 dB of overshoot on the drops, and the film has to stay under -1 dBTP after encoding
def limit(x, ceil):
    o = np.abs(resample_poly(x, 4, 1, axis=1)).max(0); pk = o[:x.shape[1] * 4].reshape(-1, 4).max(1); need = np.minimum(1, ceil / np.maximum(pk, 1e-9)); w = int(.004 * SR); g = uniform_filter1d(minimum_filter1d(need, 2 * w + 1), w); r = uniform_filter1d(minimum_filter1d(need, int(.12 * SR)), int(.05 * SR)); return x * np.minimum(g, np.minimum(1, r + .35))  # fast look-ahead stage plus a slower one that stops pumping
import pyloudnorm
meter = pyloudnorm.Meter(SR); target = -14.0; out = mix; gain = 10 ** ((target - meter.integrated_loudness(mix.T)) / 20)
for _ in range(6):
    out = limit(np.tanh(mix * gain * .9) / .9 if gain > 3 else mix * gain, 10 ** (CEIL / 20)); l = meter.integrated_loudness(out.T); gain *= 10 ** ((target - l) / 20)
    if abs(l - target) < .1: break
dst = sys.argv[1] if len(sys.argv) > 1 else f'{ROOT}/build/score.wav'
dith = (np.random.default_rng(1).random(out.shape) - .5) / 2 ** 23; wavfile.write(dst, SR, (np.clip(out + dith, -1, 1) * (2 ** 31 - 1)).astype(np.int32).T)
print(f'gain {20*np.log10(gain):.1f} dB;', end=' '); print(f'{dst}: {out.shape[1] / SR:.3f}s  {l:.2f} LUFS  peak {20 * np.log10(np.abs(out).max()):.2f} dBFS')
