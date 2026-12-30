CC ?= gcc
CFLAGS = -O2 -std=c17 -Wall -Wextra -Werror -ffp-contract=off

all: bench_dehyphen

bench_dehyphen: src/dehyphen_ao90_tu.c src/bench_dehyphen.c
	$(CC) $(CFLAGS) -c src/dehyphen_ao90_tu.c -o tu.o
	$(CC) $(CFLAGS) src/bench_dehyphen.c tu.o -lm -o bench_dehyphen

test: bench_dehyphen
	python3 verify_dehyphen_z3.py
	./bench_dehyphen

clean:
	rm -f tu.o bench_dehyphen
