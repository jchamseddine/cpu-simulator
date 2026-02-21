all: test_program

test_program: hashmap.o memory.o parser.o test.o cpu.o
	gcc -o test_program hashmap.o memory.o parser.o test.o cpu.o -Wall -g

hashmap.o: hashmap.c bib.h
	gcc -c hashmap.c -Wall -g

memory.o: memory.c bib.h memory.h
	gcc -c memory.c -Wall -g

parser.o: parser.c bib.h memory.h parser.h
	gcc -c parser.c -Wall -g

cpu.o: cpu.c bib.h memory.h parser.h cpu.h
	gcc -c cpu.c -Wall -g

test.o: test.c bib.h memory.h parser.h cpu.h
	gcc -c test.c -Wall -g

clean:
	rm -f *.o programe test_program
