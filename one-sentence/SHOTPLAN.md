# ONE SENTENCE: shot plan

40.000 s, 2400 frames at 60 fps, 150 BPM. One beat is 24 frames, one bar is 96. Every number below is a frame from `timeline.json`, which both the picture and the score read.

**Spine.** One rectangle of clay orange, one sentence, one wrong character. The world starts black and broken, turns cream the instant the bug is struck out, turns green when the tests pass, and ends as one flat page a person can approve.

**World.** The city is the source of a small real project in `shop/`, laid out to scale. Every street is a line of code, every tower is a word, every floor is wallpapered with the file it came from, and the roof carries the word itself. Seen from straight above, the city is simply the file. The film uses that fact twice: to find the bug (1032) and to come home (1632).

**The bug is real.** `shop/src/checkout/total.js` loops with `i <= items.length`. With it, 7 of the 41 tests in `shop/` fail. Fixing it leaves exactly one failure, "prints a receipt", because `receipt.js` has the same slip. Fixing that turns all 41 green. The film's "one fails, a breath, a correction" is what really happens when you run it.

| Section | Frames | What we see | What ends it |
|---|---|---|---|
| 1 BREAK | 0-287 | A clay monolith on black. It blinks out and comes back small. One error (48), ten (72-90), then logs slam in as floor (96), ceiling (120), left wall (144), right wall (168) and close on the cursor until the frame is red (252). | Hard cut to black and true digital silence (264) |
| 2 ONE SENTENCE | 288-479 | Empty prompt. Every keystroke lights a little more of a huge **ONE SENTENCE.** set under it. A pause. The enter key fills the frame (432), goes down (456). The cursor coils (466). | The cursor punches through the prompt (480), which turns out to be the ceiling over the city |
| 3 DIVE | 480-767 | One unbroken move: a spinning fall, pull-out at street level (576), through three folders on the beat, `shop/` (600), `src/` (648), `checkout/` (696), over the rooftops between the first two, then straight up a red tower (720) into the skyline. | The camera stops on the cursor against the sky |
| 4 SPLIT | 768-1055 | Twelve shots, one per beat: 1-2-4-8-16 cursors; the search spreading through the plan of the city; the pack passing the lens; reading a wall line by line; **EVERY FILE.** as a city block (864, two beats); three then five agents in split screen, each labelled with what it is doing; a dead end that shuts on the beat (960); trails turning inward; the pack head-on; everything converging on one line. | All trails arrive at one word |
| 5 FOUND | 1056-1247 | Everything stops. The guilty line stands over the city like a sign on a hill. The camera creeps from the whole line to `<=`. Lights out (1152): only the red "=" and **ONE CHARACTER.** The cursor hesitates, then coils (1228). | The strike |
| 6 FIX | 1248-1631 | The cursor cuts the "=" out of a cream frame (1248), ten frames of freeze, then the shockwave (1258). Seen from above it is a disc of repaired city racing outwards. Broken imports close overhead like drawbridges on the half beats (1344-1380). `npm test` (1392): pass, pass, **fail** (1440), two beats of breath with the band stopped, the correction (1488), then green on each beat, each half beat, each quarter, until the whole city is green (1608). | The cursor flies into the lens and fills it with clay |
| 7 SURFACE | 1632-1919 | The clay is the cursor on one rooftop. A pull-back of more than 200 times: a word, a line, the file (1716). The file becomes a diff (1728, 1752), the diff a pull request (1776), its checks pass (1800), and the same pull request sits in a terminal, a desktop app, a phone and a browser (1824-1896). The diff never moves by a pixel; only the world round it is cut. | The browser's Merge button becomes the next frame |
| 8 YOUR CALL | 1920-2111 | Quiet. "Merging is up to you." A hand-driven pointer drifts in, overshoots, hovers, hesitates, clicks (2016). | The button's black swallows the frame |
| 9 TITLE | 2112-2399 | The cursor draws a line, the line opens (2136) into "Claude Code", then "Say it." (2208) "Ship it." (2232). "Unofficial concept trailer" stays on the card. Everything leaves but the cursor (2328). One last blink. | Black on the last note (2376) |

**Rules kept throughout**

- Clay belongs to the cursor and its trail. Nothing else in the film uses it.
- Red appears only for failure and the removed line. Green appears only for passing tests.
- No crossfades. Every transition is a hard cut, a match cut, or the camera going through something.
- Easing is exponential, whip or spring. Freezes have motion blur switched off on purpose (1248-1257).
