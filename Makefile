CC = cc

CFLAGS = -Wall -Wextra -Wpedantic -std=c11

SRCS = src/main.c \
       src/cpu.c \
       src/memory.c \
       src/process.c \
       src/scheduler.c \
       src/fs.c

OBJS = $(patsubst src/%.c,build/%.o,$(SRCS))

TARGET = build/ebkernel

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET)

build/%.o: src/%.c
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf build

run: all
	@$(TARGET)

fmt:
	clang-format -i --style="{BasedOnStyle: llvm, IndentWidth: 4}" src/*.c src/*.h

.PHONY: all clean fmt
