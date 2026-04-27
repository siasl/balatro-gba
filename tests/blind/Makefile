CC := gcc
CFLAGS := -I. -I../../include \
          -DBLIND_HOST_TEST \
          -g -O3 -std=gnu23 -Wall -Werror -Wno-format

SRC := blind_test.c ../../source/blind.c
OUT := build/blind_test

$(OUT): $(SRC) | build
	$(CC) $(CFLAGS) -o $@ $^

build:
	mkdir -p build

clean:
	rm -f $(OUT)
