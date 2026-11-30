SHELL := /bin/bash
CXX := clang
CFLAGS := -m32 -O3
.PHONY: all bin clean test bench-test

# -------------------------------------------------------------------
# Targets
# -------------------------------------------------------------------

all: fcl

fcl: fcl.c
	$(CXX) $(CFLAGS) -o fcl fcl.c
	ls -l fcl

bin: all
	cp -u -p fcl ~/bin/

# -------------------------------------------------------------------
# Scripts
# -------------------------------------------------------------------

clean:
	rm -f fcl test bench

test: fcl test.fth
	./fcl test.fth > test.asm
	fasm test.asm test
	chmod +x test
	./test

bench-test: fcl bench.fth
	./fcl bench.fth > bench.asm
	fasm bench.asm bench
	chmod +x bench
	time ./bench
