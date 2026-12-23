all: obj/ build/ obj/gl.c.o obj/main.c.o build/wellwall 
OSMODE := l

obj/: 
ifeq (${OSMODE}, l)
	mkdir -p obj
else
	mkdir obj
endif

build/: 
ifeq (${OSMODE}, l)
	mkdir -p build
else
	mkdir build
endif

obj/gl.c.o: glad/src/gl.c 
ifeq (${OSMODE}, l)
	${CC} glad/src/gl.c -c -o obj/gl.c.o -Iglad/include
else
	${CC} glad/src/gl.c -c -o obj/gl.c.o -Iglad/include
endif


obj/main.c.o: src//main.c src/main.frag src/main.vert src/well.frag src/well.vert 
ifeq (${OSMODE}, l)
	${CC} src//main.c -c -o obj/main.c.o -Iglad/include -O3 -g
else
	${CC} src//main.c -c -o obj/main.c.o -Iglad/include -O3 -g
endif


build/wellwall: obj/gl.c.o obj/main.c.o src/main.frag src/main.vert src/well.frag src/well.vert 
ifeq (${OSMODE}, l)
	${CXX} obj/gl.c.o obj/main.c.o -o build/wellwall -lSDL3
else
	${CXX} obj/gl.c.o obj/main.c.o -o build/wellwall -lSDL3
endif


clean:
	rm -r obj
	rm -r build
.PHONY: clean


gencommands:
	mkdir emmgtemp
ifeq (${OSMODE}, l)
	clang glad/src/gl.c  -Iglad/include -MJ emmgtemp/0.json -fsyntax-only
else
	clang glad/src/gl.c  -Iglad/include -MJ emmgtemp/0.json -fsyntax-only
endif
ifeq (${OSMODE}, l)
	clang src//main.c  -Iglad/include -O3 -g -MJ emmgtemp/1.json -fsyntax-only
else
	clang src//main.c  -Iglad/include -O3 -g -MJ emmgtemp/1.json -fsyntax-only
endif
# not cross platform here sad i think
	echo [ > emmgtemp/[
	echo ] > emmgtemp/]
	cat emmgtemp/[ emmgtemp/*.json emmgtemp/] > compile_commands.json
	rm -r emmgtemp
