# Makefile for zlib
# Copyright (C) 1995-2002 Jean-loup Gailly.
# For conditions of distribution and use, see copyright notice in zlib.h 

# To compile and test, type:
#   ./configure; make test
# The call of configure is optional if you don't have special requirements
# If you wish to build zlib as a shared library, use: ./configure -s

# To install /usr/local/lib/libz.* and /usr/local/include/zlib.h, type:
#    make install
# To install in $HOME instead of /usr/local, use:
#    make install prefix=$HOME

%.o: %.S
	$(CC) $(CFLAGS) $< -c -o $@

#TYPE=palmos-coff
TYPE=palmos

#ARMTYPE=elf
ARMTYPE=palmos

#USE_DLL=-D USE_DLL_ON_SIMULATOR
USE_DLL=


CC=m68k-$(TYPE)-gcc
#For PalmOS - Leave MAX_WBITS=15 for inflate, but lower for deflate in call
CFLAGS= -O3 $(USE_DLL) -DPALMOS -Wall -DNEWGCC -DASMV -I/usr/local/palmdev/sdk/Incs -I/usr/local/palmdev/sdk/Incs/Core -I/usr/local/palmdev/sdk/Incs/Core/System -I/usr/local/palmdev/sdk/Incs/Core/UI -I/usr/local/palmdev/sdk/Incs/Core/Hardware -I/usr/local/palmdev/sdk/Incs/Core/System/Unix -L/usr/lib
#CFLAGS=-O -DMAX_WBITS=14 -DMAX_MEM_LEVEL=7
#CFLAGS= $(CFLAGS) -g -DDEBUG
#CFLAGS=-O3 -Wall -Wwrite-strings -Wpointer-arith -Wconversion \
#           -Wstrict-prototypes -Wmissing-prototypes

LDFLAGS=-L. -lz
LDSHARED=$(CC)
CPP=$(CC) -E

VER=1.1.4
LIBS=libz.a
SHAREDLIB=libz.so

AR=m68k-$(TYPE)-ar rcs
RANLIB=m68k-$(TYPE)-ranlib
TAR=tar
SHELL=/bin/sh

# ARMlet/Simulator DLL stuff

MAKEHEXARRAY = ./MakeHexArray.pl
ARMCC = arm-$(ARMTYPE)-gcc
ARMAS = arm-$(ARMTYPE)-as
ARMLD = arm-$(ARMTYPE)-ld
ARMOBJCOPY = arm-$(ARMTYPE)-objcopy
ARMINCDIRS = -I/usr/local/arm-$(ARMTYPE)-include
ARMLIBDIRS = -L/usr/local/lib/gcc-lib/arm-elf/3.2 -L/usr/local/arm-$(ARMTYPE)-lib
ARMLIBS = -lc
ARMZLIBFLAGS = -DMY_ZCALLOC -DNO_MEMCPY -DMAXSEG_64K -DARMLET
ARMCFLAGS = -O1 \
	-Wall -Wmissing-prototypes -Wmissing-declarations \
	-nostartfiles \
	-fno-builtin -fPIC -ffixed-r9 \
	-mpic-register=r10 -msingle-pic-base $(ARMINCDIRS) \
	-nostdlib -nostdinc \
	$(ARMZLIBFLAGS)
ARMLDFLAGS = --section-start .text=0 -Map zlib.map --script armletldscript \
	$(ARMLIBDIRS) $(ARMLIBS)
ARMOBJS = zlib_armlet.arm.o deflate.arm.o zutil.arm.o adler32.arm.o \
	inflate.arm.o infblock.arm.o inftrees.arm.o infcodes.arm.o \
	infutil.arm.o inffast.arm.o

WINCC = i686-pc-cygwin-gcc
WINCFLAGS = -DWINDLL $(ARMZLIBFLAGS) -nostdlib -shared
WINOBJS = zlib_armlet.i686.o deflate.i686.o zutil.i686.o adler32.i686.o \
	inflate.i686.o infblock.i686.o inftrees.i686.o infcodes.i686.o \
	infutil.i686.o inffast.i686.o

# End ARMlet stuff

prefix = /usr/local/
exec_prefix = ${prefix}
libdir = ${exec_prefix}/lib
includedir = ${prefix}/include

OBJS = deflate.o zutil.o uncompr.o compress.o \
	inflate.o infblock.o inftrees.o infcodes.o infutil.o inffast.o

OBJA = adler32.o crc32.o lmatch.o
# to use the asm code: make OBJA=match.o

TEST_OBJS = example.o minigzip.o

DISTFILES = README FAQ INDEX ChangeLog configure Make*[a-z0-9] *.[ch] *.mms \
  algorithm.txt zlib.3 zlib.html \
  msdos/Make*[a-z0-9] msdos/zlib.def msdos/zlib.rc \
  nt/Make*[a-z0-9] nt/zlib.dnt amiga/Make*.??? os2/M*.os2 os2/zlib.def \
  contrib/RE*.contrib contrib/*.txt contrib/asm386/*.asm contrib/asm386/*.c \
  contrib/asm386/*.bat contrib/asm386/zlibvc.d?? contrib/asm[56]86/*.?86 \
  contrib/asm[56]86/*.S contrib/iostream/*.cpp \
  contrib/iostream/*.h  contrib/iostream2/*.h contrib/iostream2/*.cpp \
  contrib/untgz/Makefile contrib/untgz/*.c contrib/untgz/*.w32 \
  contrib/minizip/[CM]*[pe] contrib/minizip/*.[ch] contrib/minizip/*.[td]?? \
  contrib/delphi*/*.???

all: SysZLib.prc zlib_armlet.dll

test: all
	@LD_LIBRARY_PATH=.:$(LD_LIBRARY_PATH) ; export LD_LIBRARY_PATH; \
	echo hello world | ./minigzip | ./minigzip -d || \
	  echo '		*** minigzip test FAILED ***' ; \
	if ./example; then \
	  echo '		*** zlib test OK ***'; \
	else \
	  echo '		*** zlib test FAILED ***'; \
	fi

#PalmOS System Shared Library

match.o: match.S
	$(CPP) match.S > _match.s
	$(CC) -c _match.s
	mv _match.o match.o
	rm -f _match.s

zlib.got: zlib.arm.o
	$(ARMOBJCOPY) -j .got -O binary $< $@

zlib_armlet_got.h: zlib.got
	$(MAKEHEXARRAY) $< zlib_armlet_got > $@

SysZLib.c: SysZLib.h zlib_armlet_got.h

libz.a: $(OBJS) $(OBJA)
	$(AR) $@ $(OBJS) $(OBJA)
	-@ ($(RANLIB) $@ || true) >/dev/null 2>&1

libr0000.bin: SysZLib0.o SysZLib.o libz.a
	m68k-$(TYPE)-gcc -nostartfiles -T text_64k -o SysZLib $^
	m68k-$(TYPE)-obj-res SysZLib
	rm -f {code,pref,data}0000.SysZLib.grc
	mv code0001.SysZLib.grc libr0000.bin

tver0001.bin:
	awk 'BEGIN{printf "1.1.4-1\0";}' >tver0001.bin

SysZLib.prc: libr0000.bin tver0001.bin ARMC03E8.bin
	build-prc -L SysZLib.prc "ZLib" ZLib libr0000.bin tver0001.bin ARMC03E8.bin

# ARMlet/Simulator DLL stuff

zlib.arm.o: $(ARMOBJS)
	$(ARMLD) -e zlib_armlet_dispatch $(ARMLDFLAGS) $(ARMOBJS) -o zlib.arm.o

ARMC03E8.bin: zlib.arm.o
	$(ARMOBJCOPY) -j .text -O binary $< $@

zlib_armlet.dll: $(WINOBJS)
	$(WINCC) -e _DllMain -shared -nostdlib -o $@ $(WINOBJS)

%.i686.o: %.c
	$(WINCC) $(WINCFLAGS) -c $< -o $@

%.arm.o: %.c
	$(ARMCC) $(ARMCFLAGS) -c $< -o $@

# End ARMlet/Simulator DLL stuff

$(SHAREDLIB).$(VER): $(OBJS)
	$(LDSHARED) -o $@ $(OBJS)
	rm -f $(SHAREDLIB) $(SHAREDLIB).1
	ln -s $@ $(SHAREDLIB)
	ln -s $@ $(SHAREDLIB).1

example: example.o $(LIBS)
	$(CC) $(CFLAGS) -o $@ example.o $(LDFLAGS)

minigzip: minigzip.o $(LIBS)
	$(CC) $(CFLAGS) -o $@ minigzip.o $(LDFLAGS)

install: $(LIBS)
	-@if [ ! -d $(includedir)  ]; then mkdir $(includedir); fi
	-@if [ ! -d $(libdir) ]; then mkdir $(libdir); fi
	cp zlib.h zconf.h $(includedir)
	chmod 644 $(includedir)/zlib.h $(includedir)/zconf.h
	cp $(LIBS) $(libdir)
	cd $(libdir); chmod 755 $(LIBS)
	-@(cd $(libdir); $(RANLIB) libz.a || true) >/dev/null 2>&1
	cd $(libdir); if test -f $(SHAREDLIB).$(VER); then \
	  rm -f $(SHAREDLIB) $(SHAREDLIB).1; \
	  ln -s $(SHAREDLIB).$(VER) $(SHAREDLIB); \
	  ln -s $(SHAREDLIB).$(VER) $(SHAREDLIB).1; \
	  (ldconfig || true)  >/dev/null 2>&1; \
	fi
# The ranlib in install is needed on NeXTSTEP which checks file times
# ldconfig is for Linux

uninstall:
	cd $(includedir); \
	v=$(VER); \
	if test -f zlib.h; then \
	  v=`sed -n '/VERSION "/s/.*"\(.*\)".*/\1/p' < zlib.h`; \
          rm -f zlib.h zconf.h; \
	fi; \
	cd $(libdir); rm -f libz.a; \
	if test -f $(SHAREDLIB).$$v; then \
	  rm -f $(SHAREDLIB).$$v $(SHAREDLIB) $(SHAREDLIB).1; \
	fi

clean:
	rm -f *.o *~ example minigzip libz.a libz.so* foo.gz so_locations \
	  _match.s maketree *.grc SysZLib SysZLib.prc libr0000.bin \
	  tver0001.bin *.got *.map *.bin *.dll zlib_armlet_got.h

distclean:	clean

zip:
	mv Makefile Makefile~; cp -p Makefile.in Makefile
	rm -f test.c ztest*.c contrib/minizip/test.zip
	v=`sed -n -e 's/\.//g' -e '/VERSION "/s/.*"\(.*\)".*/\1/p' < zlib.h`;\
	zip -ul9 zlib$$v $(DISTFILES)
	mv Makefile~ Makefile

dist:
	mv Makefile Makefile~; cp -p Makefile.in Makefile
	rm -f test.c ztest*.c contrib/minizip/test.zip
	d=zlib-`sed -n '/VERSION "/s/.*"\(.*\)".*/\1/p' < zlib.h`;\
	rm -f $$d.tar.gz; \
	if test ! -d ../$$d; then rm -f ../$$d; ln -s `pwd` ../$$d; fi; \
	files=""; \
	for f in $(DISTFILES); do files="$$files $$d/$$f"; done; \
	cd ..; \
	GZIP=-9 $(TAR) chofz $$d/$$d.tar.gz $$files; \
	if test ! -d $$d; then rm -f $$d; fi
	mv Makefile~ Makefile

tags:	
	etags *.[ch]

depend:
	makedepend -- $(CFLAGS) -- *.[ch]

# DO NOT DELETE THIS LINE -- make depend depends on it.
