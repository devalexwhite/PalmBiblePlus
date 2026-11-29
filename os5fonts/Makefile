all: fonts

EXE = .exe

fonts: ./toprc$(EXE) ./togray$(EXE) generate greek hebrew standard
	./generate

toprc$(EXE): toprc.c ../palmtypes.h
	gcc -I.. -O2 -o toprc$(EXE) toprc.c

togray$(EXE): togray.c ../palmtypes.h
	gcc -I.. -DNO_OTHER_FORMATS -O2 -o togray$(EXE) togray.c

clean:
	rm toprc$(EXE) togray$(EXE) *.prc *.bin
