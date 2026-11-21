CC := gcc

SRC := src/main.c
OBJS := out/main.c.o

run: jcron
	./jcron

jcron: $(OBJS)
	$(CC) $(OBJS) -o $@

out: 
	mkdir -p out

out/%.c.o: src/%.c | out
	$(CC) -c $< -o $@
	
