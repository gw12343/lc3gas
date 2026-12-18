CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -g -lm
SRC     := $(wildcard src/*.c)
OBJ     := $(SRC:src/%.c=build/%.o)
TARGET  := build/lc3gas

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -lm -o $@ $(LDFLAGS)

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

build:
	mkdir -p build

-include $(OBJ:.o=.d)

clean:
	rm -rf build