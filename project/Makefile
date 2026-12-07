# Makefile: ECE 361, Fall 2026, Project 23: Grain dryer
#
#   make            builds dryer
#   make test       builds and runs every unit test and scenario test, with
#                   AddressSanitizer and UndefinedBehaviorSanitizer, and ends
#                   with one line: how many tests passed and failed
#   make memcheck   builds dryer_san, the sanitizer build of dryer
#   make clean      removes everything the build produced

CC     = gcc
CFLAGS = -std=c11 -Wall -Wextra -g
SAN    = -fsanitize=address,undefined
# round() in sensor.c needs the math library
LDLIBS = -lm

# every module except main.c (the tests link these with their own main)
MODS = sensor.c fsm.c store.c aux.c report.c panel.c scenario.c bitfields.c \
       clock.c iom361_r4.c
SRCS = main.c $(MODS)
OBJS = $(SRCS:.c=.o)
HDRS = $(wildcard *.h)

# build rule
dryer: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDLIBS)

# sanitizer builds: compiled straight from source, so they never mix with
# the normal .o files
dryer_san: $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(SAN) -o $@ $(SRCS) $(LDLIBS)

tests/test_units: tests/test_units.c $(MODS) $(HDRS)
	$(CC) $(CFLAGS) $(SAN) -I. -o $@ tests/test_units.c $(MODS) $(LDLIBS)

test: dryer_san tests/test_units
	sh tests/run_tests.sh

memcheck: dryer_san

# dependencies: each .o on its .c and every header it includes, directly
# or through another header (store.h includes sensor.h and fsm.h)
# (make's built-in rule compiles X.c into X.o with $(CC) $(CFLAGS))
main.o:      main.c iom361_r4.h sensor.h fsm.h store.h aux.h report.h \
             scenario.h bitfields.h clock.h
sensor.o:    sensor.c sensor.h iom361_r4.h
fsm.o:       fsm.c fsm.h
store.o:     store.c store.h sensor.h fsm.h
aux.o:       aux.c aux.h fsm.h
report.o:    report.c report.h store.h sensor.h fsm.h
panel.o:     panel.c panel.h iom361_r4.h
scenario.o:  scenario.c scenario.h
bitfields.o: bitfields.c bitfields.h
clock.o:     clock.c clock.h
iom361_r4.o: iom361_r4.c iom361_r4.h

clean:
	rm -f dryer dryer_san tests/test_units $(OBJS)

.PHONY: test memcheck clean
