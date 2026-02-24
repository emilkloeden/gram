CC = gcc
CFLAGS = -Wall -Wextra -pedantic -std=c99 -Isrc
LDFLAGS =

SRC = src/gram.c src/terminal.c src/syntax.c src/filetype.c src/row.c src/editor.c src/io.c src/find.c src/buffer.c src/screen.c src/input.c

.PHONY: all clean test test-cov

all: gram

gram: $(SRC)
	$(CC) $(SRC) -o gram $(CFLAGS) $(LDFLAGS)

test: test_gram
	./test_gram

test-cov: CFLAGS += -fprofile-arcs -ftest-coverage
test-cov: LDFLAGS += -fprofile-arcs -ftest-coverage
test-cov: gram test_gram
	./test_gram
	gcov -o . src/gram.c src/terminal.c src/syntax.c src/filetype.c src/row.c src/editor.c src/io.c src/find.c src/buffer.c src/screen.c src/input.c test_gram.c
	@echo "Coverage reports generated"

test_gram: test_gram.c
	$(CC) test_gram.c -o test_gram $(CFLAGS) -lcheck -lm -lrt -pthread

clean:
	rm -f gram test_gram *.o *.gc* *.gcda *.gcno
