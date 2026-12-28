# Nine Men's Morris

The medieval board game, written in C. Play with a friend on the same computer,
or against the computer at three levels: Easy, Medium and Hard.

| In a window (SDL2) | In the console |
|---|---|
| ![The first page of the window version: a morris board and a candle on a tavern table](docs/window.jpg) | ![The first page of the console version, in ASCII art](docs/console.png) |

## Play

You need Windows with MinGW (`gcc` and `mingw32-make`).

**Console version**

```powershell
mingw32-make
.\morris.exe
```

**Window version:** put the SDL2 development files for MinGW in `C:\SDL`, then:

```powershell
Copy-Item C:\SDL\x86_64-w64-mingw32\bin\SDL2.dll .
mingw32-make sdl
```

The rules are in the game, on the menu. To run the tests: `mingw32-make test`.

## How it is made

- `src/game.c` holds the rules. It never prints or draws anything.
- `src/ai.c` is the computer player: minimax with alpha-beta, looking 1, 3 or 5 moves ahead.
- `src/ui_console.c` and `src/ui_sdl.c` are two interfaces for the same game.
- `art` is the 3D scene the pictures were calculated from.

This started as a first-year engineering project and was rewritten in 2026.
It uses [stb_image](https://github.com/nothings/stb) to open the pictures and the
Almendra font for the lettering.
