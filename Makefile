CC     = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror=implicit-function-declaration -g -O2

SRC = src/main.c src/game.c src/ui_console.c

morris.exe: $(SRC) $(wildcard src/*.h)
	$(CC) $(CFLAGS) $(SRC) -o $@

# Build and run the rule tests: mingw32-make test
test: test_game.exe
	./test_game.exe

test_game.exe: tests/test_game.c tests/check.h src/game.c src/game.h
	$(CC) $(CFLAGS) tests/test_game.c src/game.c -o $@

.PHONY: test
