CC=gcc
CFLAGS=-std=c99 -Wall -Wextra -pedantic
TARGET=library
OBJS=main.o

all: $(TARGET)

$(TARGET): $(OBJS)
        $(CC) $(CFLAGS) $(OBJS) -o $(TARGET)

main.o: main.c library.h
        $(CC) $(CFLAGS) -c main.c

clean:
        rm -f $(TARGET) $(OBJS)

.PHONY: all clean
