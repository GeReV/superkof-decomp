# Symbols of the original EMONKEY.EXE

Addresses are `segment:offset` as the program is loaded at segment `1000` (so DGROUP is `1a0e`), the
same form as the `{ FUNCTION: … }` and `{ GLOBAL: … }` annotations in `src/pascal`.

| file | rows | columns |
|---|---|---|
| `functions.csv` | 243 | `entry,name`: every routine, the game's own and the Turbo Pascal runtime's |
| `data.csv` | 184 | `address,length,label`: every named data object, initialized data and variables |
| `segments.csv` | 9 | `orig_seg,name,label_prefix,note`: the code segments and DGROUP, the rebuild unit each one became, and the label prefix that marks a data object as that unit's |

`scripts/tpcmp` reads all three to find where each original routine and data object begins and ends.
A routine runs from its entry to the next one, so `functions.csv` must list every routine, runtime
included.

`functions.csv` and `data.csv` are exported from the project's Ghidra analysis. Names in the
`System_`, `Crt_` and `Dos_` namespaces are the Turbo Pascal runtime's (from Function ID, or role names
where it has none); the rest are this project's names for the game's code and data. `data.csv` leaves
out objects that have no name. `segments.csv` is hand-written.
