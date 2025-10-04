# Simple Makefile for ls-v1.0.0

CC = gcc
CFLAGS = -Wall -Wextra -std=c11
SRC = src/ls-v1.0.0.c
OUT = bin/ls

$(OUT): $(SRC)
	@mkdir -p bin
	$(CC) $(CFLAGS) $(SRC) -o $(OUT)

.PHONY: clean
clean:
	rm -f $(OUT)

