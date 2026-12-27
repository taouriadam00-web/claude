# QA report

## Verdict

- **Technical checks: all pass** on the finished file.
- **Critic gate: not passed.** The last completed score is **8.18** of 10. The bar was 8.5 with nothing below 7.5.
- **The delivered cut has no critic score.** It was changed after round 3 to answer that round's notes. Round 4 was started on it and stopped before it finished, at the owner's request, to release the film.

## Technical checks

Measured on `one-sentence.mp4` with `python3 tools/qa.py one-sentence.mp4`.

| Check | Wanted | Measured | |
|---|---|---|---|
| Frames | 2400 | 2400 | pass |
| Frame rate | 60 fps | 60 fps | pass |
| Duration | 40.000 s | 40.000 s of picture, container 00:00:40.00 | pass |
| Picture | H.264, yuv420p, 1920x1080 | H.264, yuv420p, 1920x1080 | pass |
| Sound | AAC, 48 kHz, stereo | aac (LC) , 48000 Hz, stereo | pass |
| Sound length | 40.000 s | 40.000 s decoded | pass |
| Integrated loudness | about -14 LUFS | -14.1 LUFS | pass |
| True peak, after AAC | below -1 dBTP | -2.6 dBTP | pass |
| Loudness range |  | 7.8 LU | pass |
| File size | under 95 MB | 71.3 MB | pass |
| Same frame rendered twice, in a different order | identical | 15 of 15 identical | pass |
| Hits within one frame of the grid (75 measured) | all | 0 cuts late or early in picture, 0 hits in sound | pass |
| The shop's tests, pass/fail: as shipped, first file fixed, both fixed | 34/7, 40/1, 41/0 | 34/7, 40/1, 41/0 | pass |

17 of the 75 hits are "arrivals": something accelerates into the beat and stops on it, so the biggest change in the picture can fall just before or after. 7 of them measure 2 or 3 frames off in the picture (split at 768, shutter at 960, shutter at 966, slam at 1344, slam at 1368, pullback at 1632, click at 2016). `tools/sync_check.py` lists arrivals but does not count them as errors. In sound, every hit is on the beat.

## Critic scores

Each round used a new reviewer who had not seen the film or the reasoning behind it. They worked from frame strips, contact sheets, stills and sound measurements. Full notes are in [`reviews/`](reviews).

| | Round 1, animatic | Round 2, animatic | Round 3, first 1080p film |
|---|---|---|---|
| First 3 seconds | 6.5 | 8.0 | 8.4 |
| Story clarity with no sound | 7.0 | 7.4 | 8.2 |
| Product clarity | 8.0 | 7.6 | 7.6 |
| Composition | 7.5 | 7.5 | 8.2 |
| Motion quality | 7.5 | 7.5 | 8.0 |
| Transitions | 8.3 | 8.0 | 8.5 |
| Music sync | 7.7 | 8.2 | 9.0 |
| Originality | 8.0 | 8.0 | 8.0 |
| Emotional peak | 6.5 | 7.6 | 7.7 |
| Ending | 7.5 | 7.3 | 8.2 |
| **Average** | **7.45** | **7.7** | **8.18** |

## What changed after round 3 (not scored)

| Round 3 said | What was done |
|---|---|
| The same pull request card four times (29.6-32.0 s) | Four different objects: a full-frame terminal, a desktop monitor, a phone, the web page with its Merge button |
| The second fix is hidden (24.8-25.2 s) | "Same bug in receipt.js" becomes "Fixed too", large and uncovered, and the cursor lands on that tower |
| The first look at the city does not read (8.2-9.6 s) | The camera now holds the skyline to the horizon before the plunge |
| The caption competes with the typed text | The request is typed alone, then ONE SENTENCE. lands on the beat |
| A flat green sweep | A tick on every passing tower wide enough to carry one |

## What could not be verified

- **Nobody has listened to it.** The sound was checked by loudness, peak, spectrum and timing measurements only.
- **Nobody has watched it play.** Every review worked from still frames, so the feel of the motion is inferred.
- Playback was not tested on phones, browsers or players. The file is standard H.264 and AAC.
- The app screens are simplified drawings, not copies of the real interfaces.

## Known weak spots

- Product clarity (7.6) and emotional peak (7.7) were the lowest scores in round 3. Both were reworked, but not scored again.
- Parts of the dive (9-12 s) are dark and fast, so the code on the walls is texture more than text.
