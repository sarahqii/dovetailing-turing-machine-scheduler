CC = gcc
CFLAGS = -Wall -Wextra -std=gnu11 -g
LDFLAGS =

SRCS = $(wildcard src/*.c)
HEADERS = $(wildcard src/*.h)
OBJS = $(SRCS:.c=.o)
TARGET = tmsim

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# Rebuild every object file when any header changes.
src/%.o: src/%.c $(HEADERS)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean