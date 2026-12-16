CC = gcc
CFLAGS = -Wall -Wextra -std=gnu11 -g
LDFLAGS =

SRCS = $(wildcard src/*.c)
OBJS = $(SRCS:.c=.o)
TARGET = tmsim

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# Rebuild every object file when the shared header changes.
src/%.o: src/%.c src/machine.h
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
