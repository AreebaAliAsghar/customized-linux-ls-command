# Makefile for ls-v1.3.0 (Feature-4: Horizontal Column Display)
CC = gcc
CFLAGS = -Wall -Wextra -g

SRC = src/ls-v1.3.0.c
OBJ_DIR = obj
BIN_DIR = bin
TARGET = $(BIN_DIR)/ls
OBJ = $(OBJ_DIR)/ls-v1.3.0.o

all: $(TARGET)

$(TARGET): $(OBJ)
	@mkdir -p $(BIN_DIR)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJ)

$(OBJ_DIR)/%.o: src/%.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR)

.PHONY: all run clean

