FLAGS = -Wall -Wextra -pedantic $(DEBUG_FLAGS) $(OPTIMIZATION_FLAGS)
DEBUG_FLAGS = -g -DGCL_DEBUG -fanalyzer -Wshadow -Wconversion -Wdouble-promotion -Wundef -fsanitize=address,undefined
OPTIMIZATION_FLAGS = 
GAS_OBJECTS = obj/gas.o obj/encode.o obj/operand_parse.o
CC = gcc-14
LIBS = -lgcl
INCLUDES = -I include

debug: $(GAS_OBJECTS) $(LIBS)
	$(CC) $(FLAGS) $(INCLUDES) $(GAS_OBJECTS) $(LIBS) -o gas

release: DEBUG_FLAGS = 
release: OPTIMIZATION_FLAGS = -O3
release: $(GAS_OBJECTS) $(LIBS) 
	$(CC) $(FLAGS) $(INCLUDES) $(GAS_OBJECTS) $(LIBS) -o gas
	sudo cp gas /usr/bin/gas

test: debug compile_test
	./test/test_gas

compile_test:
	$(CC) $(FLAGS) $(INCLUDES) $(LIBS) test/test_gas.c -o test/test_gas

test_legacy: debug
	./gas test/test0.gas -v 2

valgrind: release
	valgrind ./gas test/test0.gas

clear:
	rm gas $(GAS_OBJECTS)

clean: clear release

obj/gas.o: src/gas.c include/gas.h
	$(CC) -c $(FLAGS) $(INCLUDES) src/gas.c -o obj/gas.o

obj/encode.o: src/encode.c include/encode.h
	$(CC) -c $(FLAGS) $(INCLUDES) src/encode.c -o obj/encode.o

obj/operand_parse.o: src/operand_parse.c include/operand_parse.h
	$(CC) -c $(FLAGS) $(INCLUDES) src/operand_parse.c -o obj/operand_parse.o
