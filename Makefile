CC = gcc
CFLAGS = -Wall -Wextra -pedantic -std=c99
LDFLAGS =

.PHONY: all clean test test-cov

all: kilo

kilo: kilo.c
	$(CC) kilo.c -o kilo $(CFLAGS) $(LDFLAGS)

test: test_kilo
	./test_kilo

test-cov: CFLAGS += -fprofile-arcs -ftest-coverage
test-cov: LDFLAGS += -fprofile-arcs -ftest-coverage
test-cov: kilo test_kilo
	./test_kilo
	gcov -o . kilo.c test_kilo.c
	@echo "Coverage reports generated: kilo.c.gcov test_kilo.c.gcov"

test_kilo: test_kilo.c
	$(CC) test_kilo.c -o test_kilo $(CFLAGS) -lcheck -lm -lrt -pthread

clean:
	rm -f kilo test_kilo *.o *.gc* *.gcda *.gcno
