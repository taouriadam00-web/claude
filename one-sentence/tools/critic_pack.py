#!/usr/bin/env python3
"""critic_pack.py FILM.mp4 OUTDIR : everything a reviewer who cannot play video needs: contact sheets, consecutive-frame strips, large stills, sound."""
import subprocess, sys, os, concurrent.futures as cf
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); src, D = map(os.path.abspath, sys.argv[1:3]); os.makedirs(D, exist_ok=True); py = sys.executable
strip = lambda out, rng, cols, w: [py, f'{ROOT}/tools/strip.py', src, f'{D}/{out}.png', *map(str, rng), '--cols', str(cols), '--w', str(w)]
jobs = [strip('0_first_three_seconds', ['0:12:6', '12:30', '32:60:4', '60:180:8'], 6, 420)] + [strip(f'1_sheet_{i + 1}_f{a}-{a + 479}', [f'{a}:{a + 480}:12'], 8, 310) for i, a in enumerate(range(0, 2400, 480))]
tr = {'a_red_to_silence_to_prompt': ['248:255', '262:266', '286:290'], 'b_enter_key': ['429:436', '453:461', '464:468'], 'c_launch_through_prompt': ['474:498'], 'd_pullout_and_first_folder': ['568:584:2', '596:606'], 'e_rooftops_second_folder': ['612:650:3', '646:651'], 'f_climb_to_split': ['714:770:4', '766:790:2'],
      'g_split_cuts': ['790:794', '814:818', '838:842', '862:868', '910:914', '934:938', '958:970:2'], 'h_converge_to_found': ['1004:1036:2', '1036:1056:2', '1054:1058', '1060:1156:12'], 'i_lights_out_and_strike': ['1150:1154', '1216:1246:4', '1246:1264', '1264:1272:2'], 'j_shockwave': ['1270:1290:2', '1290:1322:4'],
      'k_drawbridges_to_tests': ['1322:1394:4', '1391:1395'], 'l_fail_and_correct': ['1438:1446', '1476:1500:2'], 'm_green_sweep': ['1508:1514', '1518:1608:6', '1606:1612'], 'n_into_lens_and_pull_back': ['1618:1646:2', '1650:1716:6'], 'o_file_diff_pr': ['1712:1740:2', '1750:1758:2', '1774:1784:2', '1786:1792:2'],
      'p_surfaces': ['1798:1806:2', '1846:1852', '1870:1876', '1894:1900', '1918:1922'], 'q_merge_click': ['1960:2010:6', '2012:2030:2'], 'r_black_to_title': ['2088:2120:2', '2120:2168:4'], 's_ending': ['2204:2240:6', '2324:2332:2', '2336:2356:4', '2372:2380:2']}
jobs += [strip('2_transition_' + k, v, 6, 400) for k, v in tr.items()]
stills = [6, 40, 168, 420, 456, 536, 600, 660, 756, 826, 900, 926, 948, 1028, 1048, 1068, 1200, 1248, 1254, 1284, 1352, 1460, 1572, 1610, 1646, 1766, 1812, 1884, 1980, 2180]
jobs += [strip(f'3_stills_{i // 6 + 1}', stills[i:i + 6], 2, 960) for i in range(0, len(stills), 6)]
with cf.ThreadPoolExecutor(4) as ex: rs = list(ex.map(lambda j: subprocess.run(j, capture_output=True, text=True), jobs))
for r in rs:
    if r.returncode: print(r.stderr[-400:]); sys.exit(1)
wav = f'{D}/a.wav'; subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', src, '-ar', '48000', '-c:a', 'pcm_s16le', wav], check=True); subprocess.run([py, f'{ROOT}/tools/audio_look.py', wav, f'{D}/4_sound.png'], check=True)
lo = subprocess.run(['ffmpeg', '-hide_banner', '-nostats', '-i', src, '-af', 'ebur128=peak=true', '-f', 'null', '-'], capture_output=True, text=True).stderr.split('Summary:')[-1]; sy = subprocess.run([py, f'{ROOT}/tools/sync_check.py', src], capture_output=True, text=True); open(f'{D}/4_sound_measurements.txt', 'w').write('LOUDNESS' + lo + '\nHITS: distance in frames from the beat grid (0 = exact)\n' + sy.stdout + sy.stderr); os.remove(wav)
print(D, len(os.listdir(D)), 'files')
