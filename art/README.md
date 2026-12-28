# Where the pictures come from

The pictures in `assets` are not photos: they are calculated by `scene.c`, a small
path tracer that follows rays of light from the candle around the table.

    python letters.py
    gcc -O3 -ffast-math -march=native -fopenmp -w scene.c -o scene.exe -lm
    mkdir out
    AT=1 ./scene.exe 0 960 12 out/board.bin 9 6
    python develop.py out/board.bin out/board.png

The numbers after `scene.exe` are: 0, the width, the rays per pixel (more is
cleaner and slower), the file, the glowing plaque (9 for none) and how many
processor threads to use. To render only a part, add left, top, right, bottom.

What is in the scene is chosen with these settings, written before the command:

| Setting | Meaning |
|---|---|
| `AT` | the camera, from 0 (menu) to 1 (over the board) |
| `PAGE` | plaques: 0 menu, 1 modes, 2 levels. 9 names player 2 "Computer" |
| `LIT` | whose name glows: 1 or 2 |
| `STATE` | the pieces: 24 points as X, O or ., then pieces in hand X O, then captured X O |
| `WIN` | the sign: 1, 2, 3 for the computer, 4 for a draw |
| `RULES` | 1 shows the page of rules |

The journey is 34 pictures with `AT` from 1/35 to 34/35.
