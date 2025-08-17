out: main.o textures.h
	gcc main.o -o out

main.o: main.c
	gcc -c main.c

clean:
	del main.o out.exe
