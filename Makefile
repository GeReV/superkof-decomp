# Super Kof rebuild. The toolchain and the original game files are not in this repository:
# see README.md (Building) for what goes in toolchain/ and orig/.
#
# Both builds of the game come from the same sources: EMONKEY (EGA) and CMONKEY (CGA, CGA defined).
#
#   make            build build/pascal/{EMONKEY,CMONKEY}/*.EXE
#   make check      build, then require both byte-identical to orig/EMONKEY.EXE and orig/CMONKEY.EXE
#   make compare    build, then compare both routine by routine (scripts/tpcmp --gate)
#   make test       run the test suite (builds fixtures, harnesses and both games)
#   make resources  decode orig/MONKEY.RSC into build/resources/
#   make run        build, then play the EGA build in DOSBox-X (in build/run/, so orig/ is never written to);
#                   make run GAME=CMONKEY plays the CGA build on an emulated CGA card
#   make clean      remove build/

SRC     := src/pascal
GAMES   := EMONKEY CMONKEY
EXES    := $(foreach g,$(GAMES),build/pascal/$(g)/$(g).EXE)
SOURCES := $(wildcard $(SRC)/*.PAS $(SRC)/*.INC)
GAME    ?= EMONKEY
RUN     := build/run
DOSBOX  ?= $(or $(TPFIDB_DOSBOX),toolchain/dosbox-x/dosbox-x)

# The emulated video card per build: EMONKEY needs EGA (DOSBox-X's default SVGA covers it), CMONKEY sets
# CGA mode 4.
MACHINE_EMONKEY :=
MACHINE_CMONKEY := -set machine=cga

.PHONY: all check compare test resources run clean

all: $(EXES)

build/pascal/%.EXE: $(SOURCES)
	scripts/pasbuild $(SRC)/$(notdir $*).PAS --out $(dir $@)

check: $(EXES)
	cmp build/pascal/EMONKEY/EMONKEY.EXE orig/EMONKEY.EXE
	@echo "EMONKEY.EXE is byte-identical to the original."
	cmp build/pascal/CMONKEY/CMONKEY.EXE orig/CMONKEY.EXE
	@echo "CMONKEY.EXE is byte-identical to the original."

compare: $(EXES)
	scripts/tpcmp build/pascal/EMONKEY/EMONKEY.EXE --gate
	scripts/tpcmp build/pascal/CMONKEY/CMONKEY.EXE --module CMONKEY --gate

test:
	scripts/tests/tpcmp/run-tests

resources:
	scripts/rsc-dump build/resources

# The game reads MONKEY.RSC and reads/writes SCORE.DAT in its current directory. SCORE.DAT is copied
# only once, so high scores persist across runs. Extra DOSBox-X options: make run DOSBOX_ARGS='...'
run: build/pascal/$(GAME)/$(GAME).EXE
	mkdir -p $(RUN)
	cp -f $< orig/MONKEY.RSC $(RUN)/
	if [ ! -e $(RUN)/SCORE.DAT ] && [ -e orig/SCORE.DAT ]; then cp orig/SCORE.DAT $(RUN)/; fi
	$(DOSBOX) -defaultconf -nopromptfolder $(MACHINE_$(GAME)) $(DOSBOX_ARGS) \
	  -c "mount c $(abspath $(RUN))" -c "c:" -c "$(GAME).EXE" -c "exit"

clean:
	rm -rf build
