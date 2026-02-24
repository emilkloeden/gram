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

test_gram: test_gram.c src/buffer.o src/row.o src/syntax.o src/filetype.o
	$(CC) test_gram.c src/buffer.o src/row.o src/syntax.o src/filetype.o -o test_gram $(CFLAGS) -lcheck -lm -lrt -pthread

src/buffer.o: src/buffer.c
	$(CC) -c src/buffer.c -o src/buffer.o $(CFLAGS)

src/row.o: src/row.c
	$(CC) -c src/row.c -o src/row.o $(CFLAGS)

src/syntax.o: src/syntax.c
	$(CC) -c src/syntax.c -o src/syntax.o $(CFLAGS)

src/filetype.o: src/filetype.c
	$(CC) -c src/filetype.c -o src/filetype.o $(CFLAGS)

test-cov: CFLAGS_COV = -Wall -Wextra -pedantic -std=c99 -Isrc -fprofile-arcs -ftest-coverage
test-cov: clean
	$(CC) $(SRC) -o gram $(CFLAGS_COV) $(LDFLAGS)
	$(CC) -c src/buffer.c -o src/buffer.o $(CFLAGS_COV)
	$(CC) -c src/row.c -o src/row.o $(CFLAGS_COV)
	$(CC) -c src/syntax.c -o src/syntax.o $(CFLAGS_COV)
	$(CC) -c src/filetype.c -o src/filetype.o $(CFLAGS_COV)
	$(CC) test_gram.c src/buffer.o src/row.o src/syntax.o src/filetype.o -o test_gram $(CFLAGS_COV) -lcheck -lm -lrt -pthread
	./test_gram
	gcov -o src src/buffer.c src/row.c src/syntax.c src/filetype.c
	@echo "Coverage report generated: src/*.c.gcov"

clean:
	rm -f gram test_gram src/*.o *.gc* *.gcda *.gcno
