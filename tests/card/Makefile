CC := gcc
CFLAGS := -I. -I../../include -include sprite.h \
          -g -O3 -std=gnu23 -Wall -Werror -DPOOLS_TEST_ENV=yes

SRC            := card_test.c          \
                  stubs.c              \
                  ../../source/card.c  \
                  ../../source/pool.c  \
                  ../../source/bitset.c
OUT            := build/card_test

$(OUT): $(SRC) | build
	$(CC) $(CFLAGS) -o $@ $^

build:
	mkdir -p build

clean:
	rm -f $(OUT)
