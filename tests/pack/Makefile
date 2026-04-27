
CC := gcc
CFLAGS := -I../../include -I. \
          -DPACK_HOST_TEST \
          -g -O3 -std=gnu23 -Wall -Werror
SRC            := pack_test.c         \
                  ../../source/pack.c \
                  ../../source/bitset.c
OUT            := build/pack_test

$(OUT): $(SRC) | build
	$(CC) $(CFLAGS) -o $@ $^

build:
	mkdir -p build

clean:
	rm -f $(OUT)
