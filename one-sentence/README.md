# ONE SENTENCE

A 40-second concept trailer for Claude Code. Every picture is drawn by code and every sound is synthesised by code. **Unofficial**: not made, reviewed or endorsed by Anthropic.

![Poster](poster.png)

| File | What it is |
|---|---|
| [`one-sentence.mp4`](one-sentence.mp4) | the film, 1920x1080, 60 fps, 2400 frames, H.264 + AAC |
| [`one-sentence-480p.mp4`](one-sentence-480p.mp4) | a small preview |
| [`contact-sheet.jpg`](contact-sheet.jpg) | the film at a glance, one frame every two thirds of a second |
| [`nine-sections.jpg`](nine-sections.jpg) | one frame from each of the nine sections |
| [`qa_report.md`](qa_report.md) | technical checks and the critics' real scores |
| [`SHOTPLAN.md`](SHOTPLAN.md) | what happens when, and why |

## Build it

```bash
./build.sh
```

You need `g++` 11 or newer, Python 3.10 or newer and about 6 GB of free disk. Everything else is installed into `build/venv`, including an ffmpeg if there is none. You can stop it at any time and run it again: finished chunks are not rendered twice. `./build.sh 480` makes a quick low-resolution cut in `build/` instead.

## How it works

| Part | File |
|---|---|
| Timing, shared by picture and sound | `timeline.json` |
| Fonts, code walls, city plan, sprites | `tools/bake.py` |
| Renderer: visibility buffer, distance-field type, shadows, sub-frame motion blur | `src/raster.hpp` |
| The city, the cursor and its trail | `src/world.hpp` |
| Sections 1-3, 4, 5-6, 7-9 | `src/s_open.hpp`, `s_split.hpp`, `s_fix.hpp`, `s_close.hpp` |
| The score and every sound effect | `audio/score.py` |
| Parallel, resumable rendering | `tools/render.py` |
| Checks on the finished file | `tools/qa.py`, `tools/sync_check.py` |

Every frame is a pure function of its number. There is no state carried from one frame to the next, and all randomness is a hash of fixed seeds.

**The city is real code.** `shop/` is a small working shop. Each line of its source is a street, each word is a tower, and the word is written on the roof. Seen from straight above, the city is the file, which is how the film gets home.

**The bug is real too.** `shop/` is kept broken on purpose. In `checkout/total.js` a loop runs one item too far, and checkout crashes with the error you see in the first seconds. Fix that character and one test still fails, because `checkout/receipt.js` has the same mistake. That is the red test in the film. Fix both and all 41 pass:

```bash
cd shop && node --test
```

## Credits

Type: [JetBrains Mono](https://github.com/JetBrains/JetBrainsMono) and [Archivo](https://github.com/Omnibus-Type/Archivo), both under the SIL Open Font License (texts in `fonts/`). Claude Code is a product of Anthropic; its name appears here as plain text only.
