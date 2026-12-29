CC = gcc

CFLAGS = -std=c23 -Wall -Wextra -Werror -Wpedantic -g

CPPFLAGS = -Iinclude

SRC = $(wildcard src/*.c src/algorithms/*.c)

HEADERS = $(wildcard include/*.h)

TARGET = build/scheduler

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(SRC) $(HEADERS)
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SRC) -o $(TARGET)

run: all
	./$(TARGET)

clean:
	rm -f $(TARGET)
