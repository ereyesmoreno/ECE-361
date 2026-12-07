# Makefile: ECE 361, Fall 2026, Project 23: Grain dryer
#
#   make            builds dryer
#   make memcheck   builds dryer_san with AddressSanitizer and
#                   UndefinedBehaviorSanitizer, for finding memory bugs
#   make clean      removes everything the build produced

CC     = gcc
CFLAGS = -std=c11 -Wall -Wextra -g
# round() in sensor.c needs the math library
LDLIBS = -lm

SRCS = main.c sensor.c fsm.c store.c aux.c report.c panel.c scenario.c bitfields.c iom361_r4.c
OBJS = $(SRCS:.c=.o)

# build rule
dryer: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDLIBS)

# sanitizer build: compiles every .c straight from source, so it never
# mixes with the normal .o files
dryer_san: $(SRCS) *.h
	$(CC) $(CFLAGS) -fsanitize=address,undefined -o $@ $(SRCS) $(LDLIBS)

memcheck: dryer_san

# dependencies: each .o on its .c and every header it includes, directly
# or through another header (store.h includes sensor.h and fsm.h)
# (make's built-in rule compiles X.c into X.o with $(CC) $(CFLAGS))
main.o:      main.c iom361_r4.h sensor.h fsm.h store.h aux.h report.h panel.h scenario.h bitfields.h
sensor.o:    sensor.c sensor.h iom361_r4.h
fsm.o:       fsm.c fsm.h
store.o:     store.c store.h sensor.h fsm.h
aux.o:       aux.c aux.h
report.o:    report.c report.h store.h sensor.h fsm.h
panel.o:     panel.c panel.h iom361_r4.h
scenario.o:  scenario.c scenario.h
bitfields.o: bitfields.c bitfields.h
iom361_r4.o: iom361_r4.c iom361_r4.h

clean:
	rm -f dryer dryer_san $(OBJS)

.PHONY: clean memcheck