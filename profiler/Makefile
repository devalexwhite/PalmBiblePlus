## $Id: Makefile,v 1.1 2007/01/21 15:50:48 arpruss Exp $
##

all: palmprof.prc

distr: palmprof.zip

OBJS = palmprof.o resident.o palmprof-sections.o

PNOLETS = timer_pnolet resident_pnolet

ARMCC = arm-palmos-gcc -Wall -DARM $(DEFINES) -DPNOLET -march=armv4t -mtune=xscale -O3 -Wno-multichar \
       -fshort-enums -fno-strict-aliasing -fpack-struct -nostartfiles

palmprof-sections.ld palmprof-sections.s: palmprof.def
	m68k-palmos-multigen palmprof.def

palmprof-sections.o: palmprof-sections.s
	m68k-palmos-gcc palmprof-sections.s -c -o palmprof-sections.o

%.o: %.c
	m68k-palmos-gcc -O2 -Wall -c $*.c

%_pnolet: %_pnolet.c
	$(ARMCC) -o $*_pnolet $*_pnolet.c

resident_pnolet: resident.c
	$(ARMCC) -o resident_pnolet resident.c

palmprof.o: palmprof.c

palmprof: $(OBJS) palmprof-sections.ld
	m68k-palmos-gcc $(OBJS) -o palmprof palmprof-sections.ld

palmprof.prc: palmprof $(PNOLETS) palmprof.def bin.stamp
	build-prc palmprof.def palmprof $(PNOLETS) *.bin

bin.stamp: palmprof.rcp palmprof_Res.h 
	pilrc palmprof.rcp
	touch bin.stamp

palmprof.zip: palmprof.prc readme.txt
	zip -9 palmprof.zip palmprof.prc readme.txt

clean:
	rm bin.stamp *.bin *-sections.{s,ld} palmprof $(PNOLETS) *.o 
