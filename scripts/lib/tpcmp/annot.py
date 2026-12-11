"""Source annotations: { FUNCTION: EMONKEY ssss:oooo name } and { GLOBAL: EMONKEY ssss:oooo name }.

A FUNCTION annotation owns the source lines from itself to the next FUNCTION annotation in the
same file (or EOF). { UNMATCHED: MODULE name } marks rebuild-only code (a keep-alive caller): it
bounds the routine before it and is never compared. The routine's rebuild entry is the lowest map line-number address in that
span. For a routine with nested procedures, put the outer routine's annotation AFTER the nested
ones (just before its `begin`): TP emits nested routines first.
"""
import re
from dataclasses import dataclass
from pathlib import Path

_ANN = re.compile(r"\{\s*(FUNCTION|GLOBAL):\s*(\w+)\s+([0-9A-Fa-f]{4}):([0-9A-Fa-f]{4})(?:\s+([^}\s]+))?\s*\}")
# Rebuild-only code (a work-in-progress keep-alive caller): bounds the routine before it, never compared.
_UNM = re.compile(r"\{\s*UNMATCHED:\s*(\w+)\s+([^}\s]+)\s*\}")


@dataclass(frozen=True)
class Annot:
    file: str     # FILE.PAS (upper)
    line: int
    kind: str     # FUNCTION | GLOBAL
    module: str
    seg: int
    off: int
    name: str
    ident: str = ""       # GLOBAL: the Pascal identifier declared on the next line
    public: bool = False  # GLOBAL: program-level or unit interface (a map public when linked)

    @property
    def addr(self) -> str:
        return f"{self.seg:04x}:{self.off:04x}"


_IDENT = re.compile(r"^\s*([A-Za-z_]\w*)\s*[:,]")


def scan_file(path: Path) -> list:
    out = []
    # split on LF only: str.splitlines() also breaks on FF and 1C-1E, which TPC does not count
    lines = Path(path).read_bytes().decode("utf-8", "replace").split("\n")
    impl = next((i for i, t in enumerate(lines, 1) if re.match(r"\s*implementation\b", t, re.I)), None)
    for i, line in enumerate(lines, 1):
        for mm in _UNM.finditer(line):
            out.append(Annot(Path(path).name.upper(), i, "UNMATCHED", mm.group(1), 0, 0, mm.group(2)))
        for mm in _ANN.finditer(line):
            ident = ""
            if mm.group(1) == "GLOBAL":
                nxt = next((_IDENT.match(t) for t in lines[i:i + 3] if _IDENT.match(t)), None)
                ident = nxt.group(1) if nxt else ""
            # a program and its .INC files have no implementation part: all program-level
            out.append(Annot(Path(path).name.upper(), i, mm.group(1), mm.group(2),
                             int(mm.group(3), 16), int(mm.group(4), 16), mm.group(5) or "",
                             ident, impl is None or i < impl))
    return out


def scan(dirs) -> list:
    """Annotations of every .PAS in dirs; for a file name present in several dirs the FIRST dir wins."""
    seen, out = set(), []
    for d in dirs:
        for p in sorted(Path(d).iterdir()):
            if p.is_file() and p.suffix.upper() in (".PAS", ".INC") and p.name.upper() not in seen:
                seen.add(p.name.upper())
                out.extend(scan_file(p))
    return out
