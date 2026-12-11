# Super Kof rebuild. The toolchain and the original game files are not in this repository:
# see README.md (Building) for what goes in toolchain/ and orig/.
#
#   make            build build/pascal/EMONKEY/EMONKEY.EXE
#   make check      build, then require it byte-identical to orig/EMONKEY.EXE
#   make compare    build, then compare routine by routine (scripts/tpcmp --gate)
#   make test       run the test suite (builds fixtures, harnesses and the game)
#   make resources  decode orig/MONKEY.RSC into build/resources/
#   make run        build, then play it in DOSBox-X (in build/run/, so orig/ is never written to)
#   make clean      remove build/

SRC     := src/pascal
OUT     := build/pascal/EMONKEY
EXE     := $(OUT)/EMONKEY.EXE
ORIG    := orig/EMONKEY.EXE
SOURCES := $(wildcard $(SRC)/*.PAS $(SRC)/*.INC)
RUN     := build/run
DOSBOX  ?= $(or $(TPFIDB_DOSBOX),toolchain/dosbox-x/dosbox-x)

.PHONY: all check compare test resources run clean

all: $(EXE)

$(EXE): $(SOURCES)
	scripts/pasbuild $(SRC)/EMONKEY.PAS --out $(OUT)

check: $(EXE)
	cmp $(EXE) $(ORIG)
	@echo "EMONKEY.EXE is byte-identical to the original."

compare: $(EXE)
	scripts/tpcmp $(EXE) --gate

test:
	scripts/tests/tpcmp/run-tests

resources:
	scripts/rsc-dump build/resources

# The game reads MONKEY.RSC and reads/writes SCORE.DAT in its current directory. SCORE.DAT is copied
# only once, so high scores persist across runs. Extra DOSBox-X options: make run DOSBOX_ARGS='...'
run: $(EXE)
	mkdir -p $(RUN)
	cp -f $(EXE) orig/MONKEY.RSC $(RUN)/
	if [ ! -e $(RUN)/SCORE.DAT ] && [ -e orig/SCORE.DAT ]; then cp orig/SCORE.DAT $(RUN)/; fi
	$(DOSBOX) -defaultconf -nopromptfolder $(DOSBOX_ARGS) \
	  -c "mount c $(abspath $(RUN))" -c "c:" -c "EMONKEY.EXE" -c "exit"

clean:
	rm -rf build
