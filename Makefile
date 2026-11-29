# $Id: Makefile,v 1.69 2009/01/12 01:56:56 rramirez Exp $

#### Start of developer configuration section. ####

# SDK5 root directory
SDK5_ROOT = /PalmDev/sdk-5r4

# Sony SDK root directory
SONYSDK_ROOT = /sdk-5/Sony

# Sony, Handera and other support declares
#
# -DSUPPORT_SONY
# -DSUPPORT_DIA_SONY
# -DSUPPORT_DIA
# -DSUPPORT_DIA_HANDERA
#
SUPPORT_SONY = -DSUPPORT_DIA

#Other 68k compile flags (e.g., -palmos5)
PALMOSVER =

# Compile time options
COMPILE_TIME_OPTIONS = -D OPT_FULL

# Set here a list of your prefered Bible+ languages
EXTRAS = es nl

# The list of all languages. Add new ones at the end.
LANGS = big5 de en es fr gb id it ko nl pl pt ru sjis sk sv

# The par program
PAR = par

# The list of sources. Add new filenames at the end.
SRCS = main.c snapshot.c Menu.c frmMain.c resize.c DIA.c frmSearch.c frmAbout.c frmGoto.c frmSearchResult.c frmBookmark.c \
       frmPref.c viewer.c reader.c history.c bookmark.c info.c decode.c rotate.c rotatebitmap.c util.c render.c grayfont.c \
       config.c charmap.c crossref.c database.c recordReader.c colorbox.c frmDeleteVer.c frmSkinChooser.c fastgoto.c \
       frmAddBookmark.c frmVersionInfo.c keyboard.c keyboardform.c prefsdisplay.c prefslayout.c prefsperformance.c \
       prefsinterface.c prefsfonts.c prefsbookmarkscolors.c prefsnavigation.c Hebrew.c unzip.c zfile.c hires.c \
       cpuspeed.c BooleanSearch.c frmExportToMemo.c frmVersionOrder.c hsext.c

#### Start of system configuration section. ####

# For arm-palmos-gcc
ARMPREFIX = arm-palmos-
ARMCCOPTS = -fPIC -ffixed-r9
LIBGCC =
CPP = cpp -E -P -xc
CFLAGS = $(PALMOSVER) $(SUPPORT_SONY) -Inonfree/Handera -Inonfree -I$(SDK5_ROOT) $(COMPILE_TIME_OPTIONS) \
         -I$(SONYSDK_ROOT) -I$(SONYSDK_ROOT)/Libraries -I$(SONYSDK_ROOT)/System \
         -I$(SONYSDK_ROOT)/System/etc -Wall -O2 -o

.SUFFIXES:
.SUFFIXES: .c .o

OBJS = $(patsubst %.c,debug/%.o,$(SRCS))
DEPDIR = .depend
df = $(DEPDIR)/$(*F)

SUBDIRS = $(DEPDIR) build debug tars prc

.PHONY: all some clean actual_clean

some: debug hiresskin en $(EXTRAS)

all:  debug hiresskin cliefonts fixrec0.exe tsktopdr.exe $(LANGS)

actual_clean:
	rm -rf nfnt*.bin *~ fontconv.exe mkcharmap.exe
	rm -rf $(SUBDIRS)
	mkdir $(SUBDIRS)

clean: actual_clean

tarball: all
	cp ../docs.pb/Manual.zip prc
	mkdir -p ./build/cross
	pilrc cross.rcp build/cross
	$(PAR) c -a "resource|backup" prc/crossskin.prc PBLPCrossIcon skin PBLP build/cross/*.bin
	rm -rf ./build/ && \
	rm -rf ./debug/ && \
	rm -rf $(DEPDIR) && \
	rm -rf ./tars/
	mkdir build
	mkdir debug
	mkdir tars
	mkdir $(DEPDIR)
	zip -r tars/PalmBible+_`grep ^VERSION Palmbible.rcp | sed 's/ //g' | sed s/Beta/b/ | sed s/VERSIONID1\"// | sed s/\"//`_src.zip .
	cp *.txt PBLPSnapshot* fixrec0.exe tsktopdr.exe parsetsk.pl readme.tools fontconv.exe nonfree/thinfonts.prc prc
	rm -rf nfnt*.bin *~ fontconv.exe mkcharmap.exe
	cd prc && \
	zip -r ../tars/PalmBible+_`grep ^VERSION ../Palmbible.rcp | sed 's/ //g' | sed s/Beta/b/ | sed s/VERSIONID1\"// | sed s/\"//`_bin.zip . &&\
	zip ../tars/PalmBible+_`grep ^VERSION ../Palmbible.rcp | sed 's/ //g' | sed s/Beta/b/ | sed s/VERSIONID1\"// | sed s/\"//`_min.zip *.txt PBLPSnapshot.PDB cliefonts.zip hiresskin.* crossskin.* PalmBible_en* Manual.zip thinfonts.prc
	rm -rf ./prc/
	mkdir ./prc

cliefonts: nonfree/cilicia.pfn nonfree/sirach.pfn fontconv.exe
	./fontconv nonfree/cilicia.pfn 2 build/ciliciaLRHR.pft
	./fontconv -l build/ciliciaLRHR.pft l build/ciliciaLR.pft
	./fontconv nonfree/cilicia.pfn l build/ciliciaHR.pft
	./fontconv nonfree/sirach.pfn 2 build/sirachLRHR.pft
	./fontconv -l build/sirachLRHR.pft l build/sirachLR.pft
	./fontconv nonfree/sirach.pfn l build/sirachHR.pft
	$(PAR) c build/cilicia.pdb   Cilicia   Font Font build/ciliciaLR.pft build/ciliciaHR.pft
	$(PAR) c build/sirach.pdb    Sirach    Font Font build/sirachLR.pft build/sirachHR.pft
	cp clieread.html build
	cd build && \
	zip ../prc/cliefonts.zip *.pdb clieread.html

armlet: ./debug/armc0001.bin

#
# Rule for building flags.h from flags.in
#
flags.h: flags.in gen_flags_h.pl
	perl gen_flags_h.pl < flags.in > flags.h

charmap.c : mkcharmap.exe
	./mkcharmap.exe > charmap.c

#
# Advanced Auto-Dependencies
# The method was engineered by Tom Tromey tromey _at_ cygnus.com
#
./debug/%.o : %.c
	echo "Compiling $*.c..." && \
	m68k-palmos-gcc -MMD $(CFLAGS) $@ -c $<
	sed -e 's/$*\.o/debug\/$*.o/' < $*.d > $(df).d; \
	sed -e 's/#.*//' -e 's/^[^:]*: *//' -e 's/ *\\$$//' \
	    -e '/^$$/ d' -e 's/$$/ :/' < $*.d >> $(df).d; \
            rm -f $*.d

-include $(SRCS:%.c=$(DEPDIR)/%.d)

#
# Generic rules
#
./%.exe: %.c
	gcc -o $* $*.c -g -static

#
#  Rule for building assembler stub
#
./debug/PalmBible-sections.o : ./debug/PalmBible-sections.s
	@echo "Building Assembler Stub..." && \
	m68k-palmos-gcc $(CFLAGS) ./debug/PalmBible-sections.o -c ./debug/PalmBible-sections.s

#
#  Rule for building linker script
#
./debug/PalmBible-sections.s : PalmBible.def
	@echo "Building Linker Script..." && \
	cd ./debug/ && \
	m68k-palmos-multigen ../PalmBible.def

hiresskin: prc/hiresskin.prc

prc/hiresskin.prc: nfnt0000.bin nfnt0001.bin
	@echo "Warning: prc/hirresskin.prc is NONFREE, and cannot be used"
	@echo "for commercial purposes."
	$(PAR) c -a "resource|backup" prc/hiresskin.prc PBLPHiresFonts skin PBLP nfnt*.bin

nfnt0000.bin: fontconv.exe nonfree/cilicia.pfn
	@echo "WARNING: including NONFREE fonts."
	@echo "You MUST use *_lite.prc in commercial applications."
	./fontconv nonfree/cilicia.pfn H nfnt0000.bin

nfnt0001.bin: fontconv.exe nonfree/sirach.pfn
	@echo "WARNING: including NONFREE fonts."
	@echo "You MUST use *_lite.prc in commercial applications."
	./fontconv nonfree/sirach.pfn H nfnt0001.bin

./debug/armc0001.bin : fastsearch.c
	$(ARMPREFIX)gcc -I/PalmDev/sdk-5/include/Core/System -Wall -nostartfiles -nostdlib $(ARMCCOPTS) -O3 -S -o debug/armc0001.S fastsearch.c
	$(ARMPREFIX)as -o debug/armc0001.o debug/armc0001.S
	$(ARMPREFIX)ld --section-start .text=0 -Map debug/armc0001.map --script armletldscript -o debug/armc0001.linked.o debug/armc0001.o $(LIBGCC)
	$(ARMPREFIX)objcopy -j .text -O binary debug/armc0001.linked.o debug/armc0001.bin
	$(ARMPREFIX)objcopy -j .got -O binary debug/armc0001.linked.o debug/armc0001.o.got

debug/PalmBible: ./debug/PalmBible-sections.o $(OBJS)  nfnt0000.bin nfnt0001.bin
	@echo "Linking..." && \
	m68k-palmos-gcc $(CFLAGS) ./debug/PalmBible ./debug/PalmBible-sections.o $(OBJS) ./debug/PalmBible-sections.ld -lPalmOSGlue -T text_64k && \
	m68k-palmos-objdump --section-headers ./debug/PalmBible
	m68k-palmos-objdump --disassemble ./debug/PalmBible > ./debug/PalmBible.s

debug: debug/PalmBible

#
# Everything after this is generic prc generation
#
define PROGRAM_FILE_template

$(1): prc/PalmBible_$(1).prc

./debug/bin_$(1).res: PalmBible.rcp doaddition.pl language/$(1).txt
	@echo "Compiling resource PalmBible_$(1).rcp for  ..."
	cd ./debug/ && \
	rm -rf ./$(1) && \
	mkdir ./$(1) && \
	cd .. && \
	cat ./language/$(1).txt ./PalmBible.rcp > debug/temp && \
	sed 's_\\$$$$_@backslash@_' < debug/temp | $(CPP) $(COMPILE_TIME_OPTIONS) | perl doaddition.pl > ./debug/$(1)/PalmBible_$(1).rcp && \
	pilrc -L $(1) -q ./debug/$(1)/PalmBible_$(1).rcp ./debug/$(1)
	touch ./debug/bin_$(1).res

prc/PalmBible_$(1).prc: ./debug/bin_$(1).res ./debug/PalmBible ./nonfree/cilicia.pfn ./nonfree/sirach.pfn nfnt0000.bin nfnt0001.bin debug/armc0001.bin
	@echo "Building program file PalmBible_$(1).prc..." && \
	cd ./debug/$(1) && \
	build-prc -o ../../prc/PalmBible_$(1).prc ../../PalmBible.def *.bin ../../nfnt0000.bin ../../nfnt0001.bin ../PalmBible ../../debug/armc0001.bin && \
	build-prc -o ../../prc/PalmBible_$(1)_lite.prc ../../PalmBible.def *.bin ../PalmBible && \
	rm -f NFNT* && \
	build-prc -o ../../prc/PalmBible_$(1)_xlite.prc ../../PalmBible.def *.bin ../PalmBible && \
	../../fontconv ../../nonfree/cilicia.pfn l NFNT059d.bin && \
	../../fontconv.exe ../../nonfree/sirach.pfn l NFNT059e.bin && \
	build-prc -o ../../prc/PalmBible_$(1)_big.prc ../../PalmBible.def *.bin ../PalmBible ../../debug/armc0001.bin && \
	rm -f NFNT*
	rm ./debug/bin_$(1).res
endef

$(foreach lang,$(LANGS),$(eval $(call PROGRAM_FILE_template,$(lang))))
