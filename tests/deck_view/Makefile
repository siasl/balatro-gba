CC := gcc
CFLAGS := -I../card -I../../include -include sprite.h \
          -g -O3 -std=gnu23 -Wall -Werror

SRC := deck_view_test.c       \
       ../../source/deck_view.c
OUT := build/deck_view_test

$(OUT): $(SRC) | build
	$(CC) $(CFLAGS) -o $@ $^

build:
	mkdir -p build

clean:
	rm -f $(OUT)
