# Symbols of the original executables

One directory per executable: `EMONKEY/` (the EGA build) and `CMONKEY/` (the CGA build). Each holds the three
files below.

`CMONKEY/` was derived from `EMONKEY/` (2026-12-11), not from a separate analysis. The two builds' routines were paired
by aligning their instruction streams, segment by segment. In the main program, the routine sequence was aligned
by body similarity, since both builds emit routines in source order. Routines with no EGA counterpart were named
once read: the CGA unit's, and the main program's seven CGA-only routines (`snd_SpeakerSweep`, `vid_PackCgaPixels`,
`vid_ConvertPicture`, `tile_ConvertFrame`, `spr_ConvertImage`, `spr_MaskColours`, `hud_ConvertDigitFont`). The
rebuilt `CMONKEY.EXE` is identical to the original, and its annotations pair with every routine listed here.
- **Data labels:** a typed constant is placed by byte equality. The CGA build has 128 bytes of extra main-program
  typed constants at `19cb:043e` (`vid_ColourMaps`, four 16-colour maps for converting EGA graphics), so
  everything from `kbd_NoBufferSet` on sits 0x80 higher. A variable is placed by the
  operands of aligned instructions, which must agree; the variable layouts differ (the EGA build's
  `tile_VramOffset` and EGA-unit variables are absent).
- **Not carried over:** labels with no confirming operand.

Addresses are `segment:offset` as the program is loaded at segment `1000` (so DGROUP is `1a0e`), the
same form as the `{ FUNCTION: … }` and `{ GLOBAL: … }` annotations in `src/pascal`.

| file | rows | columns |
|---|---|---|
| `functions.csv` | 243 | `entry,name`: every routine, the game's own and the Turbo Pascal runtime's |
| `data.csv` | 184 | `address,length,label`: every named data object, initialized data and variables |
| `segments.csv` | 9 | `orig_seg,name,label_prefix,init_end,note`: the code segments and DGROUP, the rebuild unit each one became, and the label prefix that marks a data object as that unit's; `init_end` (DATA row only) is DGROUP's first variable, below which lie the typed constants |

`scripts/tpcmp --module EMONKEY` (the default) reads all three to find where each original routine and data object begins and ends.
A routine runs from its entry to the next one, so `functions.csv` must list every routine, runtime
included.

`functions.csv` and `data.csv` are exported from the project's Ghidra analysis. Names in the
`System_`, `Crt_` and `Dos_` namespaces are the Turbo Pascal runtime's (from Function ID, or role names
where it has none); the rest are this project's names for the game's code and data. `data.csv` leaves
out objects that have no name. `segments.csv` is hand-written.
