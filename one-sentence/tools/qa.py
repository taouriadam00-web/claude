#!/usr/bin/env python3
"""qa.py FILM.mp4 : technical checks on the encoded film, printed as a table. Exit code 1 if any of them fails."""
import concurrent.futures as cf, hashlib, json, os, re, shutil, subprocess, sys, tempfile
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); T = json.load(open(f'{ROOT}/timeline.json')); src = os.path.abspath(sys.argv[1]); rows = []
run = lambda *a, **k: subprocess.run(a, capture_output=True, cwd=ROOT, **k)
def row(name, want, got, ok): rows.append((name, want, got, ok))
info = run('ffmpeg', '-hide_banner', '-i', src).stderr.decode(); vid = re.search(r'Video: (.*)', info)[1]; aud = re.search(r'Audio: (.*)', info)[1]; box = re.search(r'Duration: ([\d:.]+)', info)[1]
def frames(): return [l for l in run('ffmpeg', '-v', 'error', '-i', src, '-map', '0:v', '-f', 'framemd5', '-').stdout.decode().splitlines() if l and l[0] != '#']
def pcm(): return len(run('ffmpeg', '-v', 'error', '-i', src, '-map', '0:a', '-f', 's16le', '-').stdout) / 4
def loud(): return run('ffmpeg', '-hide_banner', '-nostats', '-i', src, '-af', 'ebur128=peak=true', '-f', 'null', '-').stderr.decode().split('Summary:')[-1]
PICK = [40, 168, 456, 612, 780, 900, 1048, 1253, 1300, 1460, 1572, 1700, 1812, 2016, 2146]  # one or more from every section
def shot(f): return hashlib.sha256(run(f'{ROOT}/build/film', '--from', str(f), '--to', str(f + 1), '--height', '540', '--spp', '4').stdout).hexdigest()
def tests():  # the claim in the film: fix one file and one test still fails; fix the second and all pass
    if not shutil.which('node'): return None
    out = []
    with tempfile.TemporaryDirectory() as d:
        shutil.copytree(f'{ROOT}/shop', f'{d}/shop')
        for f in (None, 'total', 'receipt'):
            if f: p = f'{d}/shop/src/checkout/{f}.js'; s = open(p).read(); open(p, 'w').write(s.replace('i <= items.length', 'i < items.length'))
            r = subprocess.run(['node', '--test'], cwd=f'{d}/shop', capture_output=True, text=True).stdout; out.append('/'.join(re.search(rf'(?:#|ℹ) {k} (\d+)', r)[1] for k in ('pass', 'fail')))
    return out
with cf.ThreadPoolExecutor(4) as ex:
    a, b, c, d = ex.submit(frames), ex.submit(pcm), ex.submit(loud), ex.submit(run, sys.executable, 'tools/sync_check.py', src); fr, n, L, sy = a.result(), b.result(), c.result(), d.result().stdout.decode()
    one, two = list(ex.map(shot, PICK)), list(ex.map(shot, PICK[::-1]))[::-1]
g = lambda k: float(re.search(k + r':\s+(-?[\d.]+)', L)[1])
row('Frames', '2400', str(len(fr)), len(fr) == T['frames']); row('Frame rate', '60 fps', re.search(r'([\d.]+) fps', vid)[1] + ' fps', '60 fps' in vid); row('Duration', '40.000 s', f'{len(fr) / 60:.3f} s of picture, container {box}', len(fr) / 60 == 40 and box.startswith('00:00:40.0'))
row('Picture', 'H.264, yuv420p, 1920x1080', ', '.join(x for x in ('H.264' if 'h264' in vid else '?', 'yuv420p' if 'yuv420p' in vid else '?', re.search(r'\d{3,4}x\d{3,4}', vid)[0])), 'h264' in vid and 'yuv420p' in vid and '1920x1080' in vid)
row('Sound', 'AAC, 48 kHz, stereo', aud.split(', fltp')[0].replace('(mp4a / 0x6134706D)', '').strip(), 'aac' in aud and '48000 Hz' in aud and 'stereo' in aud); row('Sound length', '40.000 s', f'{n / 48000:.3f} s decoded', abs(n / 48000 - 40) < .03)
row('Integrated loudness', 'about -14 LUFS', f'{g("I"):.1f} LUFS', abs(g('I') + 14) <= .6); row('True peak, after AAC', 'below -1 dBTP', f'{g("Peak"):.1f} dBTP', g('Peak') < -1); row('Loudness range', '', f'{g("LRA"):.1f} LU', True)
row('File size', 'under 95 MB', f'{os.path.getsize(src) / 1e6:.1f} MB', os.path.getsize(src) < 95e6); row('Same frame rendered twice, in a different order', 'identical', f'{sum(x == y for x, y in zip(one, two))} of {len(PICK)} identical', one == two)
p = int(re.search(r'out, picture: (\d+)', sy)[1]); s = int(re.search(r'out, sound: (\d+)', sy)[1]); k = len(re.findall(r'^\S+\s+\d+\s+[\d.]+\s', sy, re.M)); row(f'Hits within one frame of the grid ({k} measured)', 'all', f'{p} cuts late or early in picture, {s} hits in sound', p == 0 and s == 0)
tt = tests(); row('The shop\'s tests, pass/fail: as shipped, first file fixed, both fixed', '34/7, 40/1, 41/0', ', '.join(tt) if tt else 'node not installed, not run', tt in (None, ['34/7', '40/1', '41/0']))
print('| Check | Wanted | Measured | |\n|---|---|---|---|'); [print(f'| {a} | {b} | {c} | {"pass" if o else "**FAIL**"} |') for a, b, c, o in rows]; print('\n' + sy); sys.exit(not all(r[3] for r in rows))
