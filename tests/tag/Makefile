CC := gcc
CFLAGS := -I../../include -I. \
          -DTAG_HOST_TEST \
          -g -O3 -std=gnu23 -Wall -Werror
SRC := tag_test.c ../../source/tag.c
OUT := build/tag_test

$(OUT): $(SRC) | build
	$(CC) $(CFLAGS) -o $@ $^

build:
	mkdir -p build

clean:
	rm -f $(OUT)
