FLAGS = -g -Wall -Wextra -pedantic
GAS_OBJECTS = obj/gas.o
CC = gcc
LIBS = -lgcl
INCLUDES = -I include

gas: $(GAS_OBJECTS)
	$(CC) $(FLAGS) $(INCLUDES) $(GAS_OBJECTS) $(LIBS)

clear:
	rm a.out $(OBJECTS)

clean: clear main

obj/gas.o: src/gas.c include/gas.h
	$(CC) -c $(FLAGS) $(INCLUDES) src/gas.c -o obj/gas.o
