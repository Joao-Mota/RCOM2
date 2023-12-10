CC = gcc
CFLAGS = -Wall

BIN = bin/

.PHONY: downloader
downloader: $/download.c
	$(CC) $(CFLAGS) -o download $^

.PHONY: clean
clean:
	rm -rf download
