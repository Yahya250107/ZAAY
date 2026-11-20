
CC = gcc

CFLAGS = -Wall -Wextra -Wpedantic -std=c11 -Iinc

TARGET = bin/ebkernel

SOURCES = src/main.c \
          src/cpu.c \
          src/kernel.c \
          src/scheduler.c \
          src/user.c

OBJECTS = $(patsubst src/%.c,obj/%.o,$(SOURCES))

HEADERS = $(wildcard inc/*.h) $(wildcard src/*.h)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	@mkdir -p bin
	$(CC) $(OBJECTS) -o $(TARGET)

obj/%.o: src/%.c
	@mkdir -p obj
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)

.PHONY: all clean
