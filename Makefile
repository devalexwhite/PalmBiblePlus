# $Id: Makefile,v 1.69 2009/01/12 01:56:56 rramirez Exp $
# Palm Bible+ for Palm OS 5 - Build & PumpkinOS Simulator System

#### Toolchain & simulator auto-detection (modeled on palm-markdown) ####

ROOT_DIR          := $(CURDIR)
DEFAULT_TOOLS_DIR := $(if $(wildcard $(ROOT_DIR)/tools/sysroot),$(ROOT_DIR)/tools,/home/aaw/Projects/Balatro/tools)
TOOLS_DIR         ?= $(DEFAULT_TOOLS_DIR)
SYSROOT           ?= $(TOOLS_DIR)/sysroot
SDK_DIR           ?= $(TOOLS_DIR)/palm-os-sdk/sdk-5r4
PALMONE_DIR       ?= $(TOOLS_DIR)/palm-os-sdk/PalmOne
PUMPKIN_DIR       ?= $(TOOLS_DIR)/PumpkinOS

BUILD_DIR         := $(ROOT_DIR)/build
SDK_SHIM_DIR      := $(BUILD_DIR)/sdk_inc
SDK_SHIM_STAMP    := $(BUILD_DIR)/sdk_inc.stamp

export GCC_EXEC_PREFIX := $(SYSROOT)/usr/lib/gcc-lib/
export PATH := $(SYSROOT)/usr/bin:$(SYSROOT)/usr/m68k-palmos/bin:$(SYSROOT)/usr/arm-palmos/bin:$(PATH)

HOST_CC := env -u GCC_EXEC_PREFIX PATH=/usr/bin:/bin /usr/bin/gcc
CPP     := env -u GCC_EXEC_PREFIX PATH=/usr/bin:/bin /usr/bin/cpp -E -P -xc
PILRC   ?= $(if $(wildcard $(PUMPKIN_DIR)/tools/pilrc),$(PUMPKIN_DIR)/tools/pilrc,pilrc)

#### Developer configuration section ####

# Sony SDK root directory (optional; only needed if -DSUPPORT_SONY is enabled)
SONYSDK_ROOT ?= /sdk-5/Sony

# Sony, Handera and other support declares
#   -DSUPPORT_SONY
#   -DSUPPORT_DIA_SONY
#   -DSUPPORT_DIA
#   -DSUPPORT_DIA_HANDERA
SUPPORT_SONY ?= -DSUPPORT_DIA

# Other 68k compile flags (e.g., -palmos5)
PALMOSVER ?=

# Compile time options
COMPILE_TIME_OPTIONS ?= -D OPT_FULL

# Preferred additional Bible+ languages for `make some`
EXTRAS ?= es nl

# The list of all languages. Add new ones at the end.
LANGS = big5 de en es fr gb id it ko nl pl pt ru sjis sk sv

# The par program (optional, only used by hiresskin/cliefonts/tarball targets)
PAR ?= par

# Default PRC files for verification and PumpkinOS simulator targets
PRC_OUT     ?= prc/PalmBible_en.prc
SIM_PRC     ?= prc/PalmBible_en_xlite.prc
SAMPLE_PDB  := $(BUILD_DIR)/SampleKJV.pdb

# The list of sources. Add new filenames at the end.
SRCS = main.c snapshot.c Menu.c frmMain.c resize.c DIA.c frmSearch.c frmAbout.c frmGoto.c frmSearchResult.c frmBookmark.c \
       frmPref.c viewer.c reader.c history.c bookmark.c info.c decode.c rotate.c rotatebitmap.c util.c render.c grayfont.c \
       config.c charmap.c crossref.c database.c recordReader.c colorbox.c frmDeleteVer.c frmSkinChooser.c fastgoto.c \
       frmAddBookmark.c frmVersionInfo.c keyboard.c keyboardform.c prefsdisplay.c prefslayout.c prefsperformance.c \
       prefsinterface.c prefsfonts.c prefsbookmarkscolors.c prefsnavigation.c Hebrew.c unzip.c zfile.c hires.c \
       cpuspeed.c BooleanSearch.c frmExportToMemo.c frmVersionOrder.c hsext.c

#### System configuration section ####

ARMPREFIX = arm-palmos-
ARMCCOPTS = -fPIC -ffixed-r9
LIBGCC    =

SDK_INCLUDES := \
	-isystem $(SDK_SHIM_DIR)/sdk \
	-isystem $(SDK_SHIM_DIR)/sdk/Core \
	-isystem $(SDK_SHIM_DIR)/sdk/Core/Hardware \
	-isystem $(SDK_SHIM_DIR)/sdk/Core/System \
	-isystem $(SDK_SHIM_DIR)/sdk/Core/UI \
	-isystem $(SDK_SHIM_DIR)/sdk/Dynamic \
	-isystem $(SDK_SHIM_DIR)/sdk/Extensions/ExpansionMgr \
	-isystem $(SDK_SHIM_DIR)/sdk/Libraries \
	-isystem $(SDK_SHIM_DIR)/sdk/Libraries/PalmOSGlue

CFLAGS = $(PALMOSVER) $(SUPPORT_SONY) -Inonfree/Handera -Inonfree $(COMPILE_TIME_OPTIONS) \
         -isystem $(SDK_SHIM_DIR)/palmone \
         $(SDK_INCLUDES) \
         -isystem $(SYSROOT)/usr/m68k-palmos/include \
         -Wall -O2

LDFLAGS = -B$(SYSROOT)/usr/m68k-palmos/lib/ \
          -L$(SYSROOT)/usr/m68k-palmos/lib \
          -L$(SDK_DIR)/lib/m68k-palmos-coff

ARM_CFLAGS = $(SDK_INCLUDES) \
             -isystem $(SYSROOT)/usr/share/prc-tools/include \
             -Wall -nostartfiles -nostdlib $(ARMCCOPTS) -O3

.DELETE_ON_ERROR:
.SUFFIXES:
.SUFFIXES: .c .o

OBJS   = $(patsubst %.c,debug/%.o,$(SRCS))
DEPDIR = .depend
df     = $(DEPDIR)/$(*F)

.PHONY: default all some clean actual_clean debug hiresskin cliefonts armlet \
        sample-bible verify-prc run run-t3 run-t3-landscape run-launcher screenshot $(LANGS)

default: en

some: debug hiresskin en $(EXTRAS)

all: debug hiresskin cliefonts $(BUILD_DIR)/fixrec0 $(BUILD_DIR)/tsktopdr $(LANGS)

$(DEPDIR) $(BUILD_DIR) prc:
	@mkdir -p $@

$(SDK_SHIM_STAMP): scripts/gen_sdk_inc.py | $(BUILD_DIR)
	python3 $(ROOT_DIR)/scripts/gen_sdk_inc.py "$(SDK_SHIM_DIR)" "$(SDK_DIR)/include" "$(PALMONE_DIR)/Incs"
	@touch $@

actual_clean:
	rm -rf nfnt*.bin *~ flags.h charmap.c
	rm -rf $(DEPDIR) $(BUILD_DIR) tars
	find debug -mindepth 1 ! -name 'README.TXT' -exec rm -rf {} +
	find prc -mindepth 1 ! -name 'README.TXT' -exec rm -rf {} +

clean: actual_clean

# Host helper utilities (compiled with host gcc, without m68k GCC_EXEC_PREFIX)
$(BUILD_DIR)/fontconv: fontconv.c palmtypes.h | $(BUILD_DIR)
	$(HOST_CC) -Wall -O2 -o $@ fontconv.c

$(BUILD_DIR)/mkcharmap: mkcharmap.c | $(BUILD_DIR)
	$(HOST_CC) -Wall -O2 -o $@ mkcharmap.c

$(BUILD_DIR)/fixrec0: fixrec0.c info.h | $(BUILD_DIR)
	$(HOST_CC) -Wall -O2 -o $@ fixrec0.c

$(BUILD_DIR)/tsktopdr: tsktopdr.c | $(BUILD_DIR)
	$(HOST_CC) -Wall -O2 -o $@ tsktopdr.c

cliefonts: nonfree/cilicia.pfn nonfree/sirach.pfn $(BUILD_DIR)/fontconv | $(BUILD_DIR) prc
	$(BUILD_DIR)/fontconv nonfree/cilicia.pfn 2 $(BUILD_DIR)/ciliciaLRHR.pft
	$(BUILD_DIR)/fontconv -l $(BUILD_DIR)/ciliciaLRHR.pft l $(BUILD_DIR)/ciliciaLR.pft
	$(BUILD_DIR)/fontconv nonfree/cilicia.pfn l $(BUILD_DIR)/ciliciaHR.pft
	$(BUILD_DIR)/fontconv nonfree/sirach.pfn 2 $(BUILD_DIR)/sirachLRHR.pft
	$(BUILD_DIR)/fontconv -l $(BUILD_DIR)/sirachLRHR.pft l $(BUILD_DIR)/sirachLR.pft
	$(BUILD_DIR)/fontconv nonfree/sirach.pfn l $(BUILD_DIR)/sirachHR.pft
	$(PAR) c $(BUILD_DIR)/cilicia.pdb Cilicia Font Font $(BUILD_DIR)/ciliciaLR.pft $(BUILD_DIR)/ciliciaHR.pft
	$(PAR) c $(BUILD_DIR)/sirach.pdb  Sirach  Font Font $(BUILD_DIR)/sirachLR.pft  $(BUILD_DIR)/sirachHR.pft
	cp clieread.html $(BUILD_DIR)
	cd $(BUILD_DIR) && zip ../prc/cliefonts.zip *.pdb clieread.html

armlet: debug/armc0001.bin

# Rule for building flags.h from flags.in
flags.h: flags.in gen_flags_h.pl
	perl gen_flags_h.pl < flags.in > flags.h

charmap.c: $(BUILD_DIR)/mkcharmap
	$(BUILD_DIR)/mkcharmap > charmap.c

# Auto-dependencies for 68k objects
debug/%.o: %.c flags.h $(SDK_SHIM_STAMP) | $(DEPDIR)
	@mkdir -p debug
	@echo "Compiling $<..."
	m68k-palmos-gcc -MMD $(CFLAGS) -c $< -o $@
	@sed -e 's/$*\.o/debug\/$*.o/' < $*.d > $(df).d
	@sed -e 's/#.*//' -e 's/^[^:]*: *//' -e 's/ *\\$$//' \
	     -e '/^$$/ d' -e 's/$$/ :/' < $*.d >> $(df).d
	@rm -f $*.d

-include $(SRCS:%.c=$(DEPDIR)/%.d)

# Rule for building multi-section linker script and assembler stub
debug/PalmBible-sections.s debug/PalmBible-sections.ld: PalmBible.def
	@mkdir -p debug
	@echo "Building Linker Script..."
	cd debug && m68k-palmos-multigen ../PalmBible.def

debug/PalmBible-sections.o: debug/PalmBible-sections.s
	@echo "Building Assembler Stub..."
	m68k-palmos-gcc -c $< -o $@

hiresskin: prc/hiresskin.prc

prc/hiresskin.prc: nfnt0000.bin nfnt0001.bin | prc
	@echo "Warning: prc/hiresskin.prc is NONFREE, and cannot be used for commercial purposes."
	$(PAR) c -a "resource|backup" prc/hiresskin.prc PBLPHiresFonts skin PBLP nfnt*.bin

nfnt0000.bin: $(BUILD_DIR)/fontconv nonfree/cilicia.pfn
	@echo "WARNING: including NONFREE fonts. You MUST use *_lite.prc in commercial applications."
	$(BUILD_DIR)/fontconv nonfree/cilicia.pfn H nfnt0000.bin

nfnt0001.bin: $(BUILD_DIR)/fontconv nonfree/sirach.pfn
	@echo "WARNING: including NONFREE fonts. You MUST use *_lite.prc in commercial applications."
	$(BUILD_DIR)/fontconv nonfree/sirach.pfn H nfnt0001.bin

debug/armc0001.bin: fastsearch.c armletldscript $(SDK_SHIM_STAMP)
	@mkdir -p debug
	$(ARMPREFIX)gcc $(ARM_CFLAGS) -S -o debug/armc0001.S fastsearch.c
	$(ARMPREFIX)as -o debug/armc0001.o debug/armc0001.S
	$(ARMPREFIX)ld --section-start .text=0 -Map debug/armc0001.map --script armletldscript -o debug/armc0001.linked.o debug/armc0001.o $(LIBGCC)
	$(ARMPREFIX)objcopy -j .text -O binary debug/armc0001.linked.o debug/armc0001.bin
	$(ARMPREFIX)objcopy -j .got -O binary debug/armc0001.linked.o debug/armc0001.o.got

debug/PalmBible: debug/PalmBible-sections.o debug/PalmBible-sections.ld $(OBJS)
	@echo "Linking..."
	m68k-palmos-gcc $(LDFLAGS) debug/PalmBible-sections.o $(OBJS) debug/PalmBible-sections.ld -lPalmOSGlue -T text_64k -o $@
	m68k-palmos-objdump --section-headers $@

debug: debug/PalmBible

# Generic per-language PRC generation
define PROGRAM_FILE_template

$(1): prc/PalmBible_$(1).prc

debug/bin_$(1).res: PalmBible.rcp Palmbible_Res.h doaddition.pl language/$(1).txt
	@echo "Compiling resource PalmBible_$(1).rcp..."
	rm -rf debug/$(1)
	mkdir -p debug/$(1)
	cat language/$(1).txt PalmBible.rcp > debug/temp
	sed 's_\\$$$$_@backslash@_' < debug/temp | $(CPP) $(COMPILE_TIME_OPTIONS) | perl doaddition.pl > debug/$(1)/PalmBible_$(1).rcp
	$(PILRC) -L $(1) -q debug/$(1)/PalmBible_$(1).rcp debug/$(1)
	touch debug/bin_$(1).res

prc/PalmBible_$(1).prc: debug/bin_$(1).res debug/PalmBible nonfree/cilicia.pfn nonfree/sirach.pfn nfnt0000.bin nfnt0001.bin debug/armc0001.bin $(BUILD_DIR)/fontconv | prc
	@echo "Building program file PalmBible_$(1).prc..."
	cd debug/$(1) && \
	NON_NFNT=$$$$(ls *.bin | grep -v '^NFNT') && \
	build-prc -o ../../prc/PalmBible_$(1).prc ../../PalmBible.def *.bin ../../nfnt0000.bin ../../nfnt0001.bin ../PalmBible ../../debug/armc0001.bin && \
	build-prc -o ../../prc/PalmBible_$(1)_lite.prc ../../PalmBible.def *.bin ../PalmBible && \
	build-prc -o ../../prc/PalmBible_$(1)_xlite.prc ../../PalmBible.def $$$$NON_NFNT ../PalmBible && \
	$(BUILD_DIR)/fontconv ../../nonfree/cilicia.pfn l $(BUILD_DIR)/NFNT059d.bin && \
	$(BUILD_DIR)/fontconv ../../nonfree/sirach.pfn l $(BUILD_DIR)/NFNT059e.bin && \
	build-prc -o ../../prc/PalmBible_$(1)_big.prc ../../PalmBible.def $$$$NON_NFNT $(BUILD_DIR)/NFNT059d.bin $(BUILD_DIR)/NFNT059e.bin ../PalmBible ../../debug/armc0001.bin
	@ls -lh prc/PalmBible_$(1)*.prc
endef

$(foreach lang,$(LANGS),$(eval $(call PROGRAM_FILE_template,$(lang))))

sample-bible: $(SAMPLE_PDB)

$(SAMPLE_PDB): scripts/gen_sample_bible.py | $(BUILD_DIR)
	python3 $(ROOT_DIR)/scripts/gen_sample_bible.py $@

verify-prc: $(PRC_OUT)
	python3 $(ROOT_DIR)/scripts/verify_prc.py $(PRC_OUT)
	python3 $(ROOT_DIR)/scripts/verify_prc.py $(SIM_PRC)

run: $(PRC_OUT) $(SAMPLE_PDB)
	@chmod +x $(ROOT_DIR)/scripts/run_sim.sh
	PUMPKIN_DIR="$(PUMPKIN_DIR)" PALM_BIBLE_PRC="$(ROOT_DIR)/$(SIM_PRC)" $(ROOT_DIR)/scripts/run_sim.sh

run-t3: $(PRC_OUT) $(SAMPLE_PDB)
	@chmod +x $(ROOT_DIR)/scripts/run_sim.sh
	PUMPKIN_DIR="$(PUMPKIN_DIR)" PALM_BIBLE_PRC="$(ROOT_DIR)/$(SIM_PRC)" $(ROOT_DIR)/scripts/run_sim.sh --t3

run-t3-landscape: $(PRC_OUT) $(SAMPLE_PDB)
	@chmod +x $(ROOT_DIR)/scripts/run_sim.sh
	PUMPKIN_DIR="$(PUMPKIN_DIR)" PALM_BIBLE_PRC="$(ROOT_DIR)/$(SIM_PRC)" $(ROOT_DIR)/scripts/run_sim.sh --t3-landscape

run-launcher: $(PRC_OUT) $(SAMPLE_PDB)
	@chmod +x $(ROOT_DIR)/scripts/run_sim.sh
	PUMPKIN_DIR="$(PUMPKIN_DIR)" PALM_BIBLE_PRC="$(ROOT_DIR)/$(SIM_PRC)" $(ROOT_DIR)/scripts/run_sim.sh --launcher

screenshot: $(PRC_OUT) $(SAMPLE_PDB)
	@chmod +x $(ROOT_DIR)/scripts/capture_screenshot.sh $(ROOT_DIR)/scripts/run_sim.sh
	PUMPKIN_DIR="$(PUMPKIN_DIR)" PALM_BIBLE_PRC="$(ROOT_DIR)/$(SIM_PRC)" $(ROOT_DIR)/scripts/capture_screenshot.sh "$(ROOT_DIR)/screenshots/running.png"
