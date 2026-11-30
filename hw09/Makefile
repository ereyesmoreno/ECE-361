# HW 9 - Makefile
# make           build the tests
# make test      build and run the tests
# make memcheck  rebuild with AddressSanitizer + UBSan and run the tests
# make clean     remove everything built

CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -Wpedantic -g -I.
SANFLAGS = -fsanitize=address,undefined -fno-omit-frame-pointer

SRCS    = ht.c tests/test_ht.c
TEST    = tests/test_ht
SANTEST = tests/test_ht_san

all: $(TEST)

$(TEST): $(SRCS) ht.h
	$(CC) $(CFLAGS) -o $@ $(SRCS)

test: $(TEST)
	./$(TEST)

$(SANTEST): $(SRCS) ht.h
	$(CC) $(CFLAGS) $(SANFLAGS) -o $@ $(SRCS)

memcheck: $(SANTEST)
	./$(SANTEST)

clean:
	rm -f $(TEST) $(SANTEST)
	rm -rf tests/*.dSYM

.PHONY: all test memcheck clean