CC := gcc
CFLAGS := -std=gnu11 -g -I./deps/inih 

SRC := $(wildcard src/*.c) $(wildcard deps/*/*.c)
OBJS := $(patsubst %.c,out/%.c.o, $(SRC))
LIB_OBJS := $(filter-out out/src/main.c.o, $(OBJS))


run: supavisor
	./supavisor

supavisor: $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) $(DEPS) -o $@

clean:
	rm -rf out/

out: 
	mkdir -p out

out/%.c.o: %.c
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

test_config: tests/test_config.c $(LIB_OBJS)
	$(CC) $(CFLAGS) $(LIB_OBJS) tests/test_config.c -o $@

run_test: test_config
	./test_config

compile_flags.txt: makefile
	printf '%s\n' -xc $(CFLAGS) > $@

.PHONY: clean run run_test
