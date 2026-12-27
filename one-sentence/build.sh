#!/bin/sh
# Builds the whole film from source: ./build.sh [height]   (default 1080; ./build.sh 480 makes a quick low-resolution cut in build/)
# Safe to stop and run again: finished chunks are kept in build/ and are not rendered twice.
set -e
cd "$(dirname "$0")"; H="${1:-1080}"; mkdir -p build/bin; export PATH="$PWD/build/bin:$PATH"
command -v g++ >/dev/null || { echo "needs g++ 11 or newer"; exit 1; }
[ -x build/venv/bin/python3 ] || python3 -m venv build/venv
PY="$PWD/build/venv/bin/python3"
"$PY" -m pip install -q --disable-pip-version-check -r requirements.txt
if ! command -v ffmpeg >/dev/null; then "$PY" -m pip install -q --disable-pip-version-check imageio-ffmpeg; ln -sf "$("$PY" -c 'import imageio_ffmpeg as i; print(i.get_ffmpeg_exe())')" build/bin/ffmpeg; fi
echo "1/4 baking type, code walls, city plan and timeline"; "$PY" tools/bake.py
echo "2/4 compiling the renderer";                          sh tools/cc.sh
echo "3/4 synthesising the score";                          "$PY" audio/score.py
echo "4/4 rendering";
if [ "$H" = 1080 ]; then "$PY" tools/render.py --height 1080 --crf 16 --out one-sentence.mp4; "$PY" tools/deliver.py one-sentence.mp4
else "$PY" tools/render.py --height "$H" --spp 6 --crf 20 --out "build/animatic_$H.mp4"; fi
