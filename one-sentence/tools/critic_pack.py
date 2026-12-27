#!/usr/bin/env python3
"""critic_pack.py FILM.mp4 OUTDIR : everything a reviewer who cannot play video needs: contact sheets, consecutive-frame strips, large stills, sound."""
import subprocess, sys, os, concurrent.futures as cf
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); src, D = map(os.path.abspath, sys.argv[1:3]); os.makedirs(D, exist_ok=True); py = sys.executable
strip = lambda out, rng, cols, w: [py, f'{ROOT}/tools/strip.py', src, f'{D}/{out}.png', *map(str, rng), '--cols', str(cols), '--w', str(w)]
jobs = [strip('0_first_three_seconds', ['0:12:6', '12:30', '32:60:4', '60:180:8'], 6, 420)] + [strip(f'1_sheet_{i + 1}_f{a}-{a + 479}', [f'{a}:{a + 480}:12'], 8, 310) for i, a in enumerate(range(0, 2400, 480))]
tr = {'a': ['248:255', '262:266', '286:290'], 'b': ['396:416:2', '429:436', '453:461', '464:468'], 'c': ['474:498'], 'd': ['498:570:4', '570:584:2', '596:606'], 'e': ['612:650:3', '646:656'], 'f': ['690:704:2', '714:770:4'],
      'g': ['766:796:2'], 'h': ['814:818', '838:842', '862:868', '910:914', '918:928:2', '934:938', '956:982:2'], 'i': ['1004:1036:2', '1036:1056:2', '1054:1058', '1060:1156:12'], 'j': ['1150:1154', '1216:1246:4', '1246:1264', '1264:1282:6'], 'k': ['1282:1300', '1300:1332:3', '1318:1322'],
      'l': ['1332:1380:4', '1380:1396'], 'm': ['1438:1446', '1476:1500:2', '1500:1536:4'], 'n': ['1534:1540', '1542:1608:6', '1606:1612'], 'o': ['1618:1646:2', '1650:1716:6'], 'p': ['1712:1740:2', '1750:1758:2', '1774:1782:2', '1786:1792:2', '1798:1804:2', '1822:1830:2'],
      'q': ['1846:1858', '1870:1882', '1894:1906', '1918:1922'], 'r': ['1928:1968:6', '1966:1970', '1974:2012:6', '2012:2032:2'], 's': ['2080:2120:2', '2120:2168:4'], 't': ['2204:2240:6', '2324:2332:2', '2336:2356:4', '2372:2380:2']}
jobs += [strip(f'2_strip_{k}_{int(v[0].split(":")[0]) / 60:04.1f}s', v, 6, 400) for k, v in tr.items()]
stills = [6, 40, 60, 168, 420, 456, 505, 600, 650, 700, 773, 788, 826, 850, 900, 926, 975, 1028, 1048, 1068, 1200, 1248, 1254, 1270, 1310, 1376, 1460, 1512, 1560, 1614, 1646, 1766, 1836, 1862, 1886, 1912, 1945, 1995, 2040, 2180]
jobs += [strip(f'3_stills_{i // 6 + 1}', stills[i:i + 6], 2, 960) for i in range(0, len(stills), 6)]
with cf.ThreadPoolExecutor(4) as ex: rs = list(ex.map(lambda j: subprocess.run(j, capture_output=True, text=True), jobs))
for r in rs:
    if r.returncode: print(r.stderr[-400:]); sys.exit(1)
wav = f'{D}/a.wav'; subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', src, '-ar', '48000', '-c:a', 'pcm_s16le', wav], check=True); subprocess.run([py, f'{ROOT}/tools/audio_look.py', wav, f'{D}/4_sound.png'], check=True)
lo = subprocess.run(['ffmpeg', '-hide_banner', '-nostats', '-i', src, '-af', 'ebur128=peak=true', '-f', 'null', '-'], capture_output=True, text=True).stderr.split('Summary:')[-1]; sy = subprocess.run([py, f'{ROOT}/tools/sync_check.py', src], capture_output=True, text=True); open(f'{D}/4_sound_measurements.txt', 'w').write('LOUDNESS' + lo + '\nHITS: distance in frames from the beat grid (0 = exact)\n' + sy.stdout + sy.stderr); os.remove(wav)
print(D, len(os.listdir(D)), 'files')
