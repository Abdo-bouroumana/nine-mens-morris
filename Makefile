CC     = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror=implicit-function-declaration -g

SRC = src/main.c

morris.exe: $(SRC) $(wildcard src/*.h)
	$(CC) $(CFLAGS) $(SRC) -o $@