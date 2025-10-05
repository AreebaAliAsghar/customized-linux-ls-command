CC = gcc
CFLAGS = -Wall -Wextra 
SRC = src/ls-v1.1.0.c
OUT = bin/ls

$(OUT): $(SRC)
	@mkdir -p bin
	$(CC) $(CFLAGS) $(SRC) -o $(OUT)

.PHONY: clean
clean:
	rm -f $(OUT)

