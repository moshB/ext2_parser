CC = gcc
CFLAGS = -ansi -pedantic-errors -Wall -Wextra -g -lcrypt
NAME = ext2
TARGET = bin/debug/$(NAME).out
SRCS = src/$(NAME).c test/$(NAME)_test.c

OBJS = $(SRCS:.c=.o)
all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $@
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@
clean:
	rm -f $(OBJS)
