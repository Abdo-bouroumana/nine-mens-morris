CC     = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror=implicit-function-declaration -g -O2

SRC = src/main.c src/game.c src/ai.c src/ui_console.c

morris.exe: $(SRC) $(wildcard src/*.h)
	$(CC) $(CFLAGS) $(SRC) -o $@

# Build and run the tests: mingw32-make test
test: test_game.exe test_ai.exe
	./test_game.exe
	./test_ai.exe

test_game.exe: tests/test_game.c tests/check.h src/game.c src/game.h
	$(CC) $(CFLAGS) tests/test_game.c src/game.c -o $@

test_ai.exe: tests/test_ai.c tests/check.h src/ai.c src/ai.h src/game.c src/game.h
	$(CC) $(CFLAGS) tests/test_ai.c src/ai.c src/game.c -o $@

.PHONY: test

# SDL2. Its SDL2.dll must be next to the .exe files.
SDL       = C:/SDL/x86_64-w64-mingw32
SDL_FLAGS = -I$(SDL)/include/SDL2 -L$(SDL)/lib -lmingw32 -lSDL2main -lSDL2

# The game in a window: mingw32-make sdl
SDL_SRC = src/main.c src/game.c src/ai.c src/ui_sdl.c src/pictures.c

sdl: morris_sdl.exe
	./morris_sdl.exe

morris_sdl.exe: $(SDL_SRC) $(wildcard src/*.h)
	$(CC) $(CFLAGS) $(SDL_SRC) $(SDL_FLAGS) -mwindows -o $@

# A zip that people can download and play: mingw32-make release
release: NineMensMorris.exe
	powershell -NoProfile -ExecutionPolicy Bypass -File release.ps1

icon.o: game.rc game.ico
	windres --preprocessor="gcc -E -xc -DRC_INVOKED" game.rc -o icon.o

NineMensMorris.exe: $(SDL_SRC) $(wildcard src/*.h) icon.o
	$(CC) $(CFLAGS) $(SDL_SRC) icon.o $(SDL_FLAGS) -mwindows -s -o $@

# The first window, to check that SDL works: mingw32-make window
window: sdl_window.exe
	./sdl_window.exe

sdl_window.exe: tests/sdl_window.c
	$(CC) $(CFLAGS) tests/sdl_window.c $(SDL_FLAGS) -o $@

.PHONY: sdl release window
