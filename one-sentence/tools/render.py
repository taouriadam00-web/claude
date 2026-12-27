#!/usr/bin/env python3
"""Parallel, resumable renderer.  render.py --height 1080 --out one-sentence.mp4 [--spp 0] [--jobs 4] [--crf 16] [--from A --to B]
Frames go straight from the renderer into lossless chunks under build/chunks_<key>/; finished chunks are never rendered twice."""
import argparse, concurrent.futures as cf, hashlib, json, os, shutil, subprocess, sys, time
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); T = json.load(open(f'{ROOT}/timeline.json'))
ap = argparse.ArgumentParser(); [ap.add_argument('--' + k, type=t, default=d) for k, t, d in (('height', int, 1080), ('spp', int, 0), ('jobs', int, os.cpu_count()), ('crf', float, 16), ('out', str, 'build/out.mp4'), ('chunk', int, 30), ('from', int, 0), ('to', int, T['frames']), ('audio', str, 'build/score.wav'), ('preset', str, 'slow'))]
a = vars(ap.parse_args()); H = a['height']; W = (H * 16 // 9 + 1) // 2 * 2
key = hashlib.sha1(open(f'{ROOT}/build/film', 'rb').read() + open(f'{ROOT}/build/assets.bin', 'rb').read()).hexdigest()[:10]; D = f'{ROOT}/build/chunks_{H}_{a["spp"]}_{key}'; os.makedirs(D, exist_ok=True); t0 = time.time()
CS = ['-color_primaries', 'bt709', '-color_trc', 'bt709', '-colorspace', 'bt709', '-color_range', 'tv']
FILM = f'{D}/film'  # a private copy of the renderer, so that recompiling mid-render cannot mix two versions
if not os.path.exists(FILM): shutil.copy2(f'{ROOT}/build/film', FILM)
def one(c):
    f0, f1 = c; dst = f'{D}/{f0:05d}.mkv'
    if os.path.exists(dst): return
    r = subprocess.Popen([FILM, '--from', str(f0), '--to', str(f1), '--height', str(H), '--spp', str(a['spp'])], cwd=ROOT, stdout=subprocess.PIPE)
    e = subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', f'{W}x{H}', '-r', '60', '-i', '-', '-vf', 'scale=out_color_matrix=bt709:out_range=tv:flags=accurate_rnd+full_chroma_int,format=yuv420p', *CS, '-c:v', 'libx264', '-qp', '0', '-preset', 'ultrafast', '-threads', '1', '-f', 'matroska', dst + '.tmp'], stdin=r.stdout)
    if r.wait() or e.returncode: sys.exit(f'chunk {f0} failed')
    os.rename(dst + '.tmp', dst); print(f'\r{len([x for x in os.listdir(D) if x.endswith(".mkv")])} chunks, {time.time() - t0:.0f}s', end='', flush=True)
ch = [(f, min(f + a['chunk'], a['to'])) for f in range(a['from'], a['to'], a['chunk'])]
with cf.ThreadPoolExecutor(a['jobs']) as ex: list(ex.map(one, ch))
open(f'{D}/list.txt', 'w').write(''.join(f"file '{f0:05d}.mkv'\n" for f0, _ in ch)); n = a['to'] - a['from']; out = a['out'] if os.path.isabs(a['out']) else f'{ROOT}/{a["out"]}'
au = ['-ss', str(a['from'] / 60), '-i', a['audio'] if os.path.isabs(a['audio']) else f'{ROOT}/{a["audio"]}'] if a['audio'] != 'none' else []
subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'concat', '-r', '60', '-i', f'{D}/list.txt', *au, '-map', '0:v', *(['-map', '1:a', '-c:a', 'aac', '-b:a', '320k', '-ar', '48000', '-ac', '2'] if au else []), '-c:v', 'libx264', '-preset', a['preset'], '-crf', str(a['crf']), '-pix_fmt', 'yuv420p', '-profile:v', 'high', '-r', '60', '-g', '60', '-bf', '2', *CS, '-frames:v', str(n), '-t', f'{n / 60:.6f}', '-movflags', '+faststart', out], check=True)
print(f'\n{out}: {os.path.getsize(out) / 1e6:.1f} MB in {time.time() - t0:.0f}s')
