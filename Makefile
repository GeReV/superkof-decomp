# Super Kof rebuild. The toolchain and the original game files are not in this repository:
# see README.md (Building) for what goes in toolchain/ and orig/.
#
#   make            build build/pascal/EMONKEY/EMONKEY.EXE
#   make check      build, then require it byte-identical to orig/EMONKEY.EXE
#   make compare    build, then compare routine by routine (scripts/tpcmp --gate)
#   make test       run the test suite (builds fixtures, harnesses and the game)
#   make resources  decode orig/MONKEY.RSC into build/resources/
#   make clean      remove build/

SRC     := src/pascal
OUT     := build/pascal/EMONKEY
EXE     := $(OUT)/EMONKEY.EXE
ORIG    := orig/EMONKEY.EXE
SOURCES := $(wildcard $(SRC)/*.PAS $(SRC)/*.INC)

.PHONY: all check compare test resources clean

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

clean:
	rm -rf build
