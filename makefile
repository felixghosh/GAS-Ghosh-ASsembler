FLAGS = -Wall -Wextra -pedantic $(DEBUG_FLAGS) $(OPTIMIZATION_FLAGS)
DEBUG_FLAGS = -g -DGCL_DEBUG -fanalyzer -Wshadow -Wconversion -Wdouble-promotion -Wundef -fsanitize=address,undefined
OPTIMIZATION_FLAGS = 
GAS_OBJECTS = obj/gas.o
CC = gcc-14
LIBS = -lgcl
INCLUDES = -I include

debug: $(GAS_OBJECTS) $(LIBS)
	$(CC) $(FLAGS) $(INCLUDES) $(GAS_OBJECTS) $(LIBS) -o gas

release: DEBUG_FLAGS = 
release: OPTIMIZATION_FLAGS = -O3
release: $(GAS_OBJECTS) $(LIBS) 
	$(CC) $(FLAGS) $(INCLUDES) $(GAS_OBJECTS) $(LIBS) -o gas

test: debug
	./gas test/test0.gas

valgrind: debug
	valgrind ./gas test/test0.gas

clear:
	rm a.out $(GAS_OBJECTS)

clean: clear main

obj/gas.o: src/gas.c include/gas.h
	$(CC) -c $(FLAGS) $(INCLUDES) src/gas.c -o obj/gas.o
