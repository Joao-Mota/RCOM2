CC = gcc
CFLAGS = -Wall

BIN = bin/

.PHONY: download
downloader: $/download.c
	$(CC) $(CFLAGS) -o download $^

.PHONY: clean
clean:
	rm -rf download
