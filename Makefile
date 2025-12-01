CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -D_POSIX_C_SOURCE=200809L -g
LDFLAGS = -pthread

# Standardized filenames
SRCS = main.c parser.c executor.c builtins.c utils.c
OBJS = $(SRCS:.c=.o)
TARGET = mysh

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)
