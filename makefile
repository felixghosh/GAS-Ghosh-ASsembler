FLAGS = -Wall -Wextra -pedantic $(DEBUG_FLAGS) $(OPTIMIZATION_FLAGS)
DEBUG_FLAGS = -g -DGCL_DEBUG -fanalyzer -Wshadow -Wconversion -Wdouble-promotion -Wundef -fsanitize=address,undefined
OPTIMIZATION_FLAGS = 
GAS_OBJECTS = obj/gas.o
CC = gcc
LIBS = -lgcl
INCLUDES = -I include

gas_debug: $(GAS_OBJECTS) $(LIBS)
	$(CC) $(FLAGS) $(INCLUDES) $(GAS_OBJECTS) $(LIBS) -o gas

gas_no_debug: DEBUG_FLAGS = 
gas_no_debug: OPTIMIZATION_FLAGS = -O3
gas_no_debug: $(GAS_OBJECTS) $(LIBS) 
	$(CC) $(FLAGS) $(INCLUDES) $(GAS_OBJECTS) $(LIBS) -o gas

test: gas_debug
	./gas test/test.gas

valgrind: gas_debug
	valgrind ./gas test/test.gas

clear:
	rm a.out $(OBJECTS)

clean: clear main

obj/gas.o: src/gas.c include/gas.h
	$(CC) -c $(FLAGS) $(INCLUDES) src/gas.c -o obj/gas.o
