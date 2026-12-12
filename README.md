# Super Kof — decompilation

A source reconstruction of **Super Kof** (Hebrew for "Super Monkey"), a 1991 MS-DOS action game by Udi and Yuval Aharoni, published by BUG Multisystem Ltd.

![Intro screen](.github/screenshot.png)

[Super Kof on MobyGames](https://www.mobygames.com/game/41041/super-kof/)

The game was written in Borland Turbo Pascal 6.0. The Pascal source in this repository
compiles with Turbo Pascal 6.0 to both of the game's executables, each **byte-identical** to the original:
`EMONKEY.EXE` (the EGA build) and `CMONKEY.EXE` (the CGA build: 320×200, 4 colours). The two builds come from one
source tree: `CMONKEY.PAS` defines `CGA`, and the CGA side of the shared code sits under `{$IFDEF CGA}`.

No game files are included. To use anything here you need your own copy of the game.

| file          | sha256                                                             |
| ------------- | ------------------------------------------------------------------ |
| `EMONKEY.EXE` | `bf70835a5f7eff9fbd4fd95486b720d775e8f130ba1380ed689f13c04c9fda2b` |
| `CMONKEY.EXE` | `718bc8c83ca1c20a49974a9168912508b42c03b949b339e061e68e1ab01afc62` |
| `MONKEY.RSC`  | `1f4cd6138edd51f6a53f088ee43038a800698c2f44cc5c5b4fe2a198e0b2f58f` |

Put them in `orig/` at the repository root (that directory is git-ignored).

## Layout

| path                                | what                                                                                                                                                         |
| ----------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| `docs/PROGRAM.md`                   | how the game works: start-up, the game cycle, levels and lives, one frame, keys, content, known defects                                                      |
| `docs/RUNTIME.md`                   | why the runtime in the rebuild is the original's: the test and the raw byte check
| `src/pascal/EMONKEY.PAS`, `CMONKEY.PAS` | the two main programs (EGA; CGA, which defines `CGA`): each includes `MONKEY.INC` and holds its own statement part                                      |
| `src/pascal/MONKEY.INC`             | the shared main program: types, typed constants and variables at their original addresses, a `forward` declaration for every routine                         |
| `src/pascal/M1.INC` … `M5.INC`      | the main program's routines, in their original address order; the CGA build's differences under `{$IFDEF CGA}`                                               |
| `src/pascal/RSC.PAS`                | unit: the `MONKEY.RSC` resource loader                                                                                                                       |
| `src/pascal/SOUND.PAS`              | unit: PC-speaker tunes driven from the timer interrupt (INT 1Ch)                                                                                             |
| `src/pascal/KBD.PAS`                | unit: the keyboard interrupt handler (INT 9)                                                                                                                 |
| `src/pascal/EGA.PAS`                | unit: EGA mode 0Dh graphics (register access, page flipping, planar and masked blits, filled rectangles; also a PC-speaker sweep)                            |
| `src/pascal/CGA.PAS`                | unit (CGA build only): CGA mode 4 graphics (an off-screen buffer copied to the screen, tile and sprite blits, filled rectangles, palette)                       |
| `scripts/pasbuild`, `scripts/tpcmp` | build a program of `src/pascal`; compare a build with the original (see Building)                                                                            |
| `scripts/rsc-dump`                  | decodes `MONKEY.RSC` into PNG images and a JSON inventory                                                                                                    |
| `scripts/rtl-rawcheck`              | byte-walks the runtime segments of a build against the original (see `docs/RUNTIME.md`)
| `scripts/ghidra/ImportSymbols.java` | a Ghidra script that applies `symbols/EMONKEY/` or `symbols/CMONKEY/` to an import of that EXE (see Ghidra)
| `imhex/`                            | ImHex patterns for `MONKEY.RSC` and `SCORE.DAT` (see ImHex)
| `symbols/`                          | the original executables' symbol tables (`symbols/EMONKEY/`, `symbols/CMONKEY/`): every routine and named data object, by address (see `symbols/README.md`) |

Each routine carries an annotation naming the original routine it reproduces, by segment:offset in the
original executable:

```pascal
{ FUNCTION: EMONKEY 1000:0000 spr_DrawClipped }
```

Each global has a matching `{ GLOBAL: EMONKEY 1a0e:xxxx name }`. Hebrew text in the game is stored in CP862
in visual (reversed) order; the source writes those bytes as `#$xx` codes, with the readable text in a comment.

## Extracting the resources

`rsc-dump` is a single-file Python script (Python 3.11+, standard library only; it runs under
[uv](https://docs.astral.sh/uv/) via its shebang, or as `python3 scripts/rsc-dump`).

```sh
make resources                           # -> build/resources/
scripts/rsc-dump out/                    # reads orig/MONKEY.RSC and orig/EMONKEY.EXE
scripts/rsc-dump --rsc PATH --exe PATH --scale 2 out/
```

It writes the four full-screen pictures (help, map, title, victory), every sprite and its frames, the tile sets, the 20 level maps rendered
in full, and `inventory.json` with every offset and size. Every layout boundary is checked: a mismatch stops
with an error rather than rendering garbage.

## Building

The build runs Borland's command-line compiler under DOSBox-X. Neither is distributed here.

You need:

- GNU make, for the targets below (optional: the scripts can be run directly);
- [uv](https://docs.astral.sh/uv/), which runs the Python tools and fetches their one dependency (capstone, for `tpcmp`);
- Turbo Pascal 6.0, the 10-23-1990 release. Only two files are used. Put them in `toolchain/tp60-1990/`:

  | file        | sha256                                                             |
  | ----------- | ------------------------------------------------------------------ |
  | `TPC.EXE`   | `2feaeb1bb125eccc44470755440098500fae8239fc74291da71b233f9445473d` |
  | `TURBO.TPL` | `65079b04179d219cc7ef02ba6c4c344f43c8ab3e741b61eb1e992f4dc3156b33` |

- DOSBox-X, as `toolchain/dosbox-x/dosbox-x`, or named by the `TPFIDB_DOSBOX` environment variable (tested with 2026.10.01). It only hosts the compiler, which it runs headless.

```sh
make            # -> build/pascal/EMONKEY/EMONKEY.EXE and build/pascal/CMONKEY/CMONKEY.EXE (+ .MAP, TPC.LOG)
make check      # build, then require both byte-identical to orig/EMONKEY.EXE and orig/CMONKEY.EXE
make compare    # build, then compare both routine by routine (below)
make test       # the test suite
make resources  # decode orig/MONKEY.RSC into build/resources/
make run        # build, then play the EGA build in DOSBox-X (from build/run/, so orig/ is never written to)
make run GAME=CMONKEY   # the same for the CGA build, on an emulated CGA card
make clean      # remove build/
```

`make` rebuilds when a file in `src/pascal` changes. `make run` copies `MONKEY.RSC` and, once, `SCORE.DAT` beside the
built EXE, so high scores persist between runs; pass extra DOSBox-X options with `DOSBOX_ARGS='...'`. Underneath, `scripts/pasbuild FILE.PAS` builds any
program of `src/pascal`, the harnesses included.

### Comparing with the original

`scripts/tpcmp` compares a build with the original routine by routine. It reports each one as EXACT (same
bytes), EQUAL (same after relocations, call targets and data addresses are mapped through `symbols/EMONKEY/`), or a
match percentage, with an instruction diff on request. It is what guided the work while the build was not
yet identical.

```sh
scripts/tpcmp build/pascal/EMONKEY/EMONKEY.EXE --gate        # summary; --gate also compares the files raw
scripts/tpcmp build/pascal/EMONKEY/EMONKEY.EXE --diff 1000:0000
scripts/tpcmp build/pascal/CMONKEY/CMONKEY.EXE --module CMONKEY --gate   # the CGA build, against symbols/CMONKEY/
```

`src/pascal/harness/` holds small programs that link one unit at a time against the game's exact set of
runtime routines (`RTLSET.PAS`). They were used to match each unit before the whole program was identical,
and the tests still build them. `docs/RUNTIME.md` shows that this runtime set links byte-identical to the
game's, which is what the harnesses rely on.

### Tests

```sh
make test       # or: scripts/tests/tpcmp/run-tests [pytest args]
```

The suite builds the fixtures, the harnesses and the whole game, so it needs the toolchain and `orig/`.
Two tests assert that the builds are byte-identical to `orig/EMONKEY.EXE` and `orig/CMONKEY.EXE`.

`scripts/lib/tpbuild/` comes from the author's tp-fidb project and is published here under this
repository's license.

## ImHex

`imhex/monkey_rsc.hexpat` and `imhex/score_dat.hexpat` are [ImHex](https://imhex.werwolv.net/) patterns for the
game's two data files. Open the file in ImHex, then load the pattern in the Pattern Editor (or copy it into ImHex's
`patterns` folder: `monkey_rsc.hexpat` then offers itself for `MONKEY.RSC`, by its header).

- `monkey_rsc.hexpat` walks `MONKEY.RSC` block by block: the header, the digit font, the projectile images, the
  33 sprites, the six tile sets (named by the levels that use them), the four pictures and the 20 level maps. It
  asserts every block boundary the EXE's hard-coded offsets imply, and that the last map ends the file.
- `score_dat.hexpat` shows the eight high-score entries, each with its name decoded from CP862 into Hebrew in
  reading order (the file stores it reversed, in screen order).

## Ghidra

`scripts/ghidra/ImportSymbols.java` names every routine and data object of `symbols/EMONKEY/` in a Ghidra import
of `EMONKEY.EXE`. Import the file with the default options (it then loads at segment `1000`, the base the
addresses assume), copy the script into a Ghidra script directory such as `~/ghidra_scripts`, run
`ImportSymbols` from the Script Manager and pick the `symbols/EMONKEY/` directory. Routines the analysis missed are
created; a runtime name such as `System.SCopy` goes into a `System` namespace. Run it before or after
auto-analysis. For the CGA build, use `CMONKEY.EXE` and `symbols/CMONKEY/` the same way. Headless:

```sh
analyzeHeadless PROJECT_DIR PROJECT -import orig/EMONKEY.EXE \
    -scriptPath scripts/ghidra -postScript ImportSymbols.java symbols/EMONKEY
```

The script checks every address first and changes nothing if one lies outside the program, which is what
a different load base gives. Tested with Ghidra 12.3 (a local build).

## License

The contents of this repository are released under the MIT License (see `LICENSE`). Super Kof itself,
its executables and its resource files belong to their copyright holders and are not part of this
repository.
