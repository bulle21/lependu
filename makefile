# Makefile for Snake Game
CC = gcc
#CFLAGS = -Wall -Wextra -std=c99
CFLAGS = -Wall
LDFLAGS = -lncurses
TARGET = lependu
SRC = lependu.c
OBJ = $(SRC:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $@ $(LDFLAGS)

%.o: %.c pendu.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ)

mrproper: clean
	rm -f $(TARGET) score.hi

re: mrproper all

.PHONY: all clean mrproper

