# ONE SENTENCE: shot plan

40.000 s, 2400 frames at 60 fps, 150 BPM. One beat is 24 frames, one bar is 96. Every number below is a frame from `timeline.json`, which both the picture and the score read.

**Spine.** One rectangle of clay orange, one sentence, one wrong character. The world starts black and broken, turns cream the instant the bug is struck out, turns green when the tests pass, and ends as one flat page a person can approve.

**World.** The city is the source of a small real project in `shop/`, laid out to scale. Every street is a line of code, every tower is a word, every floor is wallpapered with the file it came from, and the roof carries the word itself. Seen from straight above, the city is simply the file. The film uses that fact twice: to find the bug (1032) and to come home (1632).

**The bug is real.** `shop/src/checkout/total.js` loops with `i <= items.length`. With it, 7 of the 41 tests in `shop/` fail. Fixing it leaves exactly one failure, "prints a receipt", because `receipt.js` has the same slip. Fixing that turns all 41 green. The film's "one fails, a breath, a correction" is what really happens when you run it.

| Section | Frames | What we see | What ends it |
|---|---|---|---|
| 1 BREAK | 0-287 | A clay monolith on black. It blinks once (12-18), and a giant "TypeError" lands on beat 1 (24) and knocks it out of the frame. The full error (48), ten lines (72-90), then logs slam in as floor (96), ceiling (120), left wall (144), right wall (168) and close on the cursor until the frame is red (252). | Hard cut to black and true digital silence (264) |
| 2 ONE SENTENCE | 288-479 | Empty prompt. Every keystroke lights a little more of a huge **ONE SENTENCE.** set under it. A pause. The enter key fills the frame (432), goes down (456). The blow knocks the type out of line and leaves the cursor crushed flat, shaking (466). | The cursor punches through the prompt (480), which turns out to be the ceiling over the city |
| 3 DIVE | 480-767 | One unbroken move: a spinning fall, pull-out at street level (576), through three folders on the beat, each breaking its own way: `shop/` shatters (600), `src/` is thrown open like doors (648), `checkout/` blows back at the lens (696). Then straight up a tower (720) into the skyline. | The camera stops on the cursor against the sky |
| 4 SPLIT | 768-1055 | A cut on every beat, on the half beat in the last bar. One cursor becomes two (768), two become four (780), each dives into its own street. The search from above (792). The pack passes the lens (816). Three labelled panels: Search, Read, Read (840). **EVERY FILE.** as a city block (864, two beats). A dead end shuts (924). Five panels (936), and four of them slam down on "no match" (960-978) while one stays open on total.js. Trails turn inward (984), the pack head-on (1008) and from behind (1020), everything converging. | All trails arrive at one word |
| 5 FOUND | 1056-1247 | Everything stops. The guilty line stands over the city like a sign on a hill. The camera creeps from the whole line to `<=`. Lights out (1152): only the red "=" and **ONE CHARACTER.** The cursor stays off stage, steps back in (1218), then coils (1228). | The strike |
| 6 FIX | 1248-1631 | Contact (1248): the world flips to cream, the cursor is flat against a buckling "=", and the frame holds for four frames. It gives (1252): pieces past the lens, the cursor up and over the camera. A clean `i < items` rings on its own until the beat. Then the band lands (1296) and the city rebuilds, plot by plot, to the horizon, with the cursor riding the front. Two imports close overhead like drawbridges: `total.js  i < items` (1344) and, unnoticed, `receipt.js  i <= items` (1368). `npm test` (1392): pass, pass, **fail** (1440): "Same bug in receipt.js". Two beats of breath with the band stopped, the correction (1488), then green on each beat, each half beat, each quarter, with the cursor running ahead of it, until the whole city is green (1608). | The cursor flies into the lens and fills it with clay |
| 7 SURFACE | 1632-1919 | The clay is the cursor on one rooftop. A pull-back of more than 200 times: a word, a line, the file (1716). The file becomes a diff (1728, 1752), the diff a pull request (1776), its checks pass (1788). The terminal says it in one line (1800): "Two loops ran one item too far. Fixed both." The same pull request in a desktop app, on a phone and in a browser (1848-1896), where the diff never moves by a pixel. | A cut from the browser's Merge button to the words |
| 8 YOUR CALL | 1920-2111 | Quiet. **MERGING IS UP TO YOU.** A pointer drifts in and stops beside "YOU." Then the enter key's twin (1968): the same lens and tilt with the colours reversed, and it says "merge". The pointer hovers, hesitates, clicks (2016). | The camera falls into the black of the key |
| 9 TITLE | 2112-2399 | The cursor draws a line, the line opens (2136) into "Claude Code", then "Say it." (2208) "Ship it." (2232). "Unofficial concept trailer" stays on the card. Everything leaves but the cursor (2328). One last blink. | Black on the last note (2376) |

**Rules kept throughout**

- Clay belongs to the cursor and its trail. Nothing else in the film uses it.
- Red appears only for failure and the removed line. Green appears only for passing tests.
- No crossfades. Every transition is a hard cut, a match cut, or the camera going through something.
- Easing is exponential, whip or spring. Freezes have motion blur switched off on purpose (1248-1251).
