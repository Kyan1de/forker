CC = gcc
CFLAGS = -Wall -Wextra

BINARY = forker

debug: CFLAGS += -ggdb
debug: main.c
	$(CC) $(CFLAGS) main.c -o $(BINARY)

release: CFLAGS += -O3
release: main.c
	$(CC) $(CFLAGS) main.c -o $(BINARY)

.PHONY: clean
clean:
	rm $(BINARY)
