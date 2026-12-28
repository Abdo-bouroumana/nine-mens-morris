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
