# Super Kof — decompilation

A source reconstruction of **Super Kof** (Hebrew for "Super Monkey"), a 1991 MS-DOS action game by
BUG Multisystem Ltd. The game was written in Borland Turbo Pascal 6.0. The Pascal source in this repository
compiles with Turbo Pascal 6.0 to an `EMONKEY.EXE` (the EGA build) that is **byte-identical** to the original.

No game files are included. To use anything here you need your own copy of the game.

| file | sha256 |
|---|---|
| `EMONKEY.EXE` | `bf70835a5f7eff9fbd4fd95486b720d775e8f130ba1380ed689f13c04c9fda2b` |
| `MONKEY.RSC` | `1f4cd6138edd51f6a53f088ee43038a800698c2f44cc5c5b4fe2a198e0b2f58f` |

Put them in `orig/` at the repository root (that directory is git-ignored).

## Layout

| path | what |
|---|---|
| `src/pascal/EMONKEY.PAS` | the main program: shared types, typed constants and variables at their original addresses, a `forward` declaration for every routine, and the statement part |
| `src/pascal/M1.INC` … `M5.INC` | the main program's routines, in their original address order |
| `src/pascal/RSC.PAS` | unit: the `MONKEY.RSC` resource loader |
| `src/pascal/SOUND.PAS` | unit: PC-speaker tunes driven from the timer interrupt (INT 1Ch) |
| `src/pascal/KBD.PAS` | unit: the keyboard interrupt handler (INT 9) |
| `src/pascal/EGA.PAS` | unit: EGA mode 0Dh graphics (register access, page flipping, planar and masked blits, filled rectangles; also a PC-speaker sweep) |
| `scripts/rsc-dump` | decodes `MONKEY.RSC` into PNG images and a JSON inventory |
| `symbols/` | the original executable's symbol table: every routine and named data object, by address (see `symbols/README.md`) |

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
scripts/rsc-dump out/                    # reads orig/MONKEY.RSC and orig/EMONKEY.EXE
scripts/rsc-dump --rsc PATH --exe PATH --scale 2 out/
```

It writes the four full-screen pictures (help, map, title, victory), every sprite and its frames, the tile sets, the 20 level maps rendered
in full, and `inventory.json` with every offset and size. Every layout boundary is checked: a mismatch stops
with an error rather than rendering garbage.

## Building

Building needs Turbo Pascal 6.0 and DOSBox-X, which are not distributed here. The build and comparison tools
will be added in a later commit.

## License

The contents of this repository are released under the MIT License (see `LICENSE`). Super Kof itself,
its executables and its resource files belong to their copyright holders and are not part of this
repository.
