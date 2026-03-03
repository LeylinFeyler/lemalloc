CFLAGS= -Wall -Wextra -Werror -Wpedantic -std=c11 -ggdb

CC = gcc

heap: main.c
	$(CC) $(CFLAGS) -o heap main.c 