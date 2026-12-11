# The Turbo Pascal runtime

Turbo Pascal links its runtime library into every program: the `System` unit, and here also `Crt` and `Dos`.
In `EMONKEY.EXE` these are the last three code segments, after the game's own units:

| segment | unit | length |
|---|---|---|
| `1862` | Dos (only the routines the game uses) | 150 bytes |
| `186c` | Crt | 1556 bytes |
| `18ce` | System | 5109 bytes |

The rebuild does not reconstruct this code; it comes from the compiler. That only works if the compiler is the one
the game was built with and the game's runtime was not modified. This page shows that both hold: **Turbo Pascal 6.0,
release 10-23-1990, links a runtime identical to the original's.** The later 6.0 release (6-11-1991) is not needed.

## The test

`src/pascal/harness/RTL0.PAS` is a program that does nothing but call, through `RTLSET.PAS`, exactly the 39 runtime
routines the game's code calls. Turbo Pascal links only the routines a program reaches, so RTL0 gets the same
subset of `Dos`, `Crt` and `System` as the game. Built with the 10-23-1990 compiler and compared segment by segment:

```sh
scripts/pasbuild src/pascal/harness/RTL0.PAS
scripts/tpcmp build/pascal/RTL0/RTL0.EXE --no-routines --segment DOS --segment CRT --segment SYSTEM
```

| segment | original | RTL0 | result |
|---|---|---|---|
| DOS | 150 bytes | 150 bytes | EXACT: the same bytes |
| CRT | 1556 bytes | 1556 bytes | EQUAL |
| SYSTEM | 5109 bytes | 5109 bytes | EQUAL |

EQUAL means the bytes are the same once relocated segment words and data addresses are mapped: RTL0 is a small
program, so its data segment is laid out differently from the game's and the runtime's variables sit at other
offsets.

## The raw check

`tpcmp` does that mapping, so it is fair to ask what it hides. `scripts/rtl-rawcheck` walks the raw bytes of the
three segments with no normalisation:

```sh
scripts/rtl-rawcheck build/pascal/RTL0/RTL0.EXE
```

It finds that every differing 16-bit word is one of two kinds:

- **a relocated segment word**, relocated in both files: 3 in CRT, 3 in SYSTEM (both files have exactly 6
  relocations in these segments);
- **a data-segment address moved by one constant per region**: the runtime's typed constants (below offset `056a`
  of the original data segment) by +`0526`, 86 words, all in SYSTEM; its variables by +`d408`, 73 words in CRT and
  9 in SYSTEM.

No other byte differs. The two shifts are just the difference between the two programs' data-segment layouts.
The tool learns the shifts rather than being told them, and fails if a region needs a second one or a byte is left
unexplained; the test suite runs it on RTL0 and on a copy with one byte flipped.

## The CGA build

`CMONKEY.EXE` links the same runtime from the same compiler. Its runtime segments are `17df` (Dos), `1829` (Crt)
and `188b` (System). The only difference is the `Dos` subset: the CGA build does not call `Intr`, so its `Dos`
segment holds 42 bytes instead of 150. `src/pascal/harness/RTL0C.PAS` is RTL0 built against `RTLSETC.PAS`, which is
`RTLSET` with CGA defined and the `Intr` call left out:

```sh
scripts/pasbuild src/pascal/harness/RTL0C.PAS
scripts/tpcmp build/pascal/RTL0C/RTL0C.EXE --module CMONKEY --no-routines --segment DOS --segment CRT --segment SYSTEM
scripts/rtl-rawcheck --module CMONKEY build/pascal/RTL0C/RTL0C.EXE
```

Results: DOS EXACT (42 bytes), CRT EQUAL (1556 bytes) and SYSTEM EQUAL (5109 bytes). The raw check finds the same
6 relocations and the same word counts as for EMONKEY, with shifts of +`05a6` for constants and +`d1e2` for
variables. The constant shift is EMONKEY's plus 80h: CMONKEY's data segment has 128 extra bytes of typed constants,
the CGA colour maps. The variable shift is EMONKEY's minus 226h.

## What follows

- Whether the rebuilt `EMONKEY.EXE` and `CMONKEY.EXE` are identical depends only on the game's own code and data
  layout. They are.
- A test program that uses `RtlSet` links the same runtime as the game, so its calls into `System`, `Crt` and `Dos`
  land on routines `tpcmp` can match by name. This is what the unit harnesses in `src/pascal/harness/` (`K_*.PAS`)
  are built on: each one links a single game unit against the game's exact runtime.

Last checked 2026-12-11: both results above were reproduced.
