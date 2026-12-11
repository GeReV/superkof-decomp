"""The two sides of a comparison: the original (census) and a rebuild (map + annotations).

A side answers:
  segname(para)            name of the segment at image paragraph `para` (as stored in a relocated word)
  seg_base(name)/seg_len   its image offset and length
  routines                 {key: Routine}; key = the ORIGINAL address 'ssss:oooo' (canonical on both sides)
  entry_key(seg, off)      routine key whose entry is (seg, off), or None
  is_data_disp(v, direct)  does this disp16 address DGROUP data on this side?
  is_data_imm(v)           (after `mov reg,imm; push ds`) is this imm16 a DGROUP address?
  is_data_imm_weak(v)      could this other imm16 be one (checked, never learned from)?
  ds_region(v)             which separately laid-out DGROUP region v falls in (original side)

Runtime segments (DOS, CRT, SYSTEM) are never named per routine: calls into them stay
SEG:off on both sides, so they compare equal only when the runtime links identically.
"""
import csv
import hashlib
from dataclasses import dataclass
from pathlib import Path

from . import annot as annot_mod
from . import mz as mz_mod
from . import tpmap

RUNTIME = frozenset({"DOS", "CRT", "SYSTEM"})
LOAD_SEG = 0x1000  # Ghidra's load segment for the original


class SideError(ValueError):
    pass


@dataclass(frozen=True)
class Routine:
    key: str
    name: str
    seg: str
    start: int   # segment-relative
    end: int     # exclusive


class _Base:
    def __init__(self, mz):
        self.mz = mz
        self.routines = {}
        self._entries = {}

    def _finish(self):
        self._entries = {(r.seg, r.start): r.key for r in self.routines.values()}

    def entry_key(self, seg, off):
        return self._entries.get((seg, off))

    def segment_routine(self, name) -> Routine:
        """The whole segment as one pseudo-routine (key = the segment name), trailing 00 padding
        (< 16 bytes, TP's paragraph alignment) dropped."""
        b, n = self.seg_base(name), self.seg_len(name)
        while n > 1 and self.mz.image[b + n - 1] == 0 and self.seg_len(name) - n < 15:
            n -= 1
        return Routine(name, name, name, 0, n)

    def span(self, r: Routine) -> tuple:
        b = self.seg_base(r.seg)
        return b + r.start, b + r.end


def _ends(starts_by_seg, seg_len):
    """{(seg, start): end} with end = next start in the segment, else the segment length."""
    out = {}
    for seg, starts in starts_by_seg.items():
        s = sorted(set(starts))
        for i, a in enumerate(s):
            out[(seg, a)] = s[i + 1] if i + 1 < len(s) else seg_len(seg)
    return out


class BuildSide(_Base):
    """A TPC build: EXE + /GD map + annotated sources. The first CODE segment is named MAIN."""

    def __init__(self, exe, map_path, src_dirs, module=None, allow_dropped=False):
        super().__init__(mz_mod.load(exe))
        self.map = tpmap.parse(Path(map_path).read_text("cp437"))
        code = [s for s in self.map.segments if s.cls == "CODE"]
        if not code:
            raise SideError(f"{map_path}: no CODE segment")
        self._names = {}
        for i, s in enumerate(self.map.segments):
            if s.length == 0 and s.cls == "CODE":
                continue
            self._names[s.para] = "MAIN" if s is code[0] else s.name.upper()
        self._segs = {self._names[s.para]: s for s in self.map.segments if s.para in self._names}
        scanned = [a for a in annot_mod.scan(src_dirs) if module is None or a.module == module]
        anns = [a for a in scanned if a.kind in ("FUNCTION", "UNMATCHED")]
        self.annots = [a for a in anns if a.kind == "FUNCTION"]
        self.unlinked = []
        self.dropped = []  # annotated routines with no code in this build (allow_dropped only)
        self.file_seg = {}  # linked annotated FILE.PAS -> our segment name
        for f, (mseg, _ents) in self.map.lines.items():
            s_ = self.map.seg_by_name(mseg)
            if s_ is not None and s_.para in self._names:
                self.file_seg[f] = self._names[s_.para]
        self.globals = [a for a in scanned if a.kind == "GLOBAL" and a.file in self.file_seg]
        self._check_provenance(Path(exe).parent / "SOURCES.csv", src_dirs,
                               {a.file for a in scanned if a.file in self.map.lines})
        starts, found = {}, []
        by_file = {}
        for a in anns:
            by_file.setdefault(a.file, []).append(a)
        for f, lst in by_file.items():
            lst.sort(key=lambda a: a.line)
            if f not in self.map.lines:
                # a unit this program does not use; a FILE that should be linked but is not shows
                # up as its routines missing from the report, never as a false pairing
                self.unlinked.append(f)
                continue
            mseg, ents = self.map.lines[f]
            for i, a in enumerate(lst):
                hi = lst[i + 1].line if i + 1 < len(lst) else 10 ** 9
                inside = [(p, o) for ln, p, o in ents if a.line <= ln < hi]
                if not inside and a.kind == "UNMATCHED":
                    continue
                if not inside and allow_dropped:
                    self.dropped.append(f"{a.addr} {a.name}")
                    continue
                if not inside:
                    raise SideError(f"{f}:{a.line}: annotation {a.addr} {a.name} owns no code lines")
                p, o = min(inside)
                seg = self._names.get(p)
                if seg is None:
                    raise SideError(f"{f}:{a.line}: code at {p:04x}:{o:04x} is in no known segment")
                starts.setdefault(seg, []).append(o)
                found.append((a, seg, o))
        ends = _ends(starts, self.seg_len)
        for a, seg, o in found:
            if a.kind == "UNMATCHED":
                continue
            if a.addr in self.routines:
                raise SideError(f"{a.file}:{a.line}: address {a.addr} annotated twice")
            self.routines[a.addr] = Routine(a.addr, a.name, seg, o, ends[(seg, o)])
        self._finish()
        data = self._segs.get("DATA")
        self._data_len = data.length if data else 0
        self._data_labels = {o for n, (p, o) in self.map.publics.items()
                             if data is not None and p == data.para}

    def _check_provenance(self, sources_csv, src_dirs, files):
        """Every annotated file this build links must be byte-identical to the one compiled
        (pasbuild's SOURCES.csv): otherwise line numbers pair annotations with the wrong code."""
        self.provenance = "unknown (no SOURCES.csv beside the EXE)"
        if not Path(sources_csv).exists():
            return
        with open(sources_csv, newline="") as fh:
            compiled = {row["file"]: row["sha256"] for row in csv.DictReader(fh)}
        where = {}
        for d in src_dirs:
            for p in sorted(Path(d).iterdir()):
                if p.is_file() and p.name.upper() in files and p.name.upper() not in where:
                    where[p.name.upper()] = p
        for f in sorted(files):
            p = where.get(f)
            if p is None or compiled.get(f) != hashlib.sha256(p.read_bytes()).hexdigest():
                raise SideError(f"{f}: the annotated source ({p}) is not the file this EXE was compiled "
                                f"from (SOURCES.csv); rebuild, or pass --src for the compiled copy")
        self.provenance = f"checked ({len(files)} annotated file(s) = compiled)"

    def segname(self, para):
        return self._names.get(para)

    def dgroup_bytes(self, a, b):
        d = self._segs.get("DATA")
        return self.mz.image[d.start + a:d.start + b] if d is not None and a >= 0 else b""

    def ds_object(self, v):
        return None  # unit globals are not map publics: no object extents on a build side

    def seg_base(self, name):
        return self._segs[name].start

    def seg_len(self, name):
        return self._segs[name].length

    def is_data_disp(self, v, direct):
        return direct or v < self._data_len

    def is_data_imm(self, v):
        return v < self._data_len

    def is_data_imm_weak(self, v):
        return False

    def ds_region(self, v):
        return "data"

    def ds_key(self, seg, v):
        return seg, "data"


class CensusSide(_Base):
    """The original EXE, its routines and data labels from the symbol table (symbols/), and a segment table."""

    def __init__(self, exe, funcs_csv, segments_csv, data_csv):
        super().__init__(mz_mod.load(exe))
        self._seg_by_para, paras = {}, []
        self._prefixes = []  # (label prefix, owner): DGROUP ownership by label name
        self.init_end = None  # DGROUP offset of the first variable: typed constants lie below it
        with open(segments_csv, newline="") as fh:
            for row in csv.DictReader(fh):
                if row["name"] == "DATA" and row.get("init_end"):
                    self.init_end = int(row["init_end"], 16)
                if row.get("label_prefix"):
                    self._prefixes.append((row["label_prefix"], row["name"]))
                para = int(row["orig_seg"], 16)
                self._seg_by_para[para - LOAD_SEG] = row["name"]
                paras.append((para - LOAD_SEG, row["name"]))
        if self.init_end is None:
            raise SideError(f"{segments_csv}: the DATA row has no init_end (first variable's DGROUP offset)")
        paras.sort()
        self._segs = {}
        for i, (p, n) in enumerate(paras):
            nxt = paras[i + 1][0] * 16 if i + 1 < len(paras) else len(self.mz.image)
            self._segs[n] = (p * 16, nxt - p * 16)
        starts, names = {}, {}
        with open(funcs_csv, newline="") as fh:
            for row in csv.DictReader(fh):
                s, o = (int(x, 16) for x in row["entry"].split(":"))
                seg = self._seg_by_para.get(s - LOAD_SEG)
                if seg is None:
                    raise SideError(f"census entry {row['entry']} is in no segment of {segments_csv}")
                starts.setdefault(seg, []).append(o)
                names[(seg, o)] = (row["entry"].lower(), row["name"])
        ends = _ends(starts, self.seg_len)
        for (seg, o), (key, name) in names.items():
            end = ends[(seg, o)]
            if end == self.seg_len(seg):  # last routine: drop the paragraph padding (TP pads with 00)
                b = self.seg_base(seg)
                while end - o > 1 and end > self.seg_len(seg) - 15 and self.mz.image[b + end - 1] == 0:
                    end -= 1
            self.routines[key] = Routine(key, name, seg, o, end)
        self._finish()
        self._labels = []
        self.label_name = {}
        self.owner_of = {}  # DGROUP object start -> owner, from GLOBAL annotations (set by tpcmp)
        dpara = None
        for p, n in self._seg_by_para.items():
            if n == "DATA":
                dpara = p + LOAD_SEG
        with open(data_csv, newline="") as fh:
            for row in csv.DictReader(fh):
                s, o = (int(x, 16) for x in row["address"].split(":"))
                if s == dpara:
                    self._labels.append((o, o + max(1, int(row["length"] or 1))))
                    self.label_name[o] = row["label"]
        self.dgroup_para = dpara
        self._dbase = (dpara - LOAD_SEG) * 16 if dpara is not None else None
        self._label_starts = {a for a, _ in self._labels}
        self._lo = min((a for a, _ in self._labels), default=0)
        self._hi = max((b for _, b in self._labels), default=0)

    def segname(self, para):
        return self._seg_by_para.get(para)

    def dgroup_bytes(self, a, b):
        return self.mz.image[self._dbase + a:self._dbase + b] if self._dbase is not None else b""

    def ds_object(self, v):
        """(start, end) of the labelled DGROUP object v addresses: inside it, or up to 16 bytes
        below it (a 1-based array's base)."""
        for a, b in self._labels:
            if a <= v < b:
                return a, b
        above = [(a, b) for a, b in self._labels if v < a <= v + 0x10]
        return min(above) if above else None

    def seg_base(self, name):
        return self._segs[name][0]

    def seg_len(self, name):
        return self._segs[name][1]

    def is_data_disp(self, v, direct):
        # indexed: a 1-based array's base sits just below its label, hence the small slack
        return direct or (v >= 0x100 and self._lo - 0x10 <= v <= self._hi)

    def is_data_imm(self, v):
        # called only for `mov reg,imm; push ds`; a 1-based array's base sits below its label
        return any(a - 0x10 <= v < b for a, b in self._labels)

    def is_data_imm_weak(self, v):
        # an address taken some other way than `mov reg,imm; push ds` (the runtime's
        # `mov di,offset Input`); never learned from, only checked against a learned shift
        return v >= 0x100 and any(a <= v < b for a, b in self._labels)

    def ds_region(self, v):
        """const|var: DGROUP's initialized part (typed constants) ends at init_end (segments.csv;
        EMONKEY 056a); variables follow. TP lays the two out separately, so each gets its own shift."""
        return "const" if v < self.init_end else "var"

    def ds_key(self, seg, v):
        """Shift key of DGROUP address v: (owning unit, region). Each unit's typed constants and
        its variables are contiguous blocks, so all of one owner's objects move together; the
        owner comes from the label's prefix (segments.csv label_prefix; no prefix = MAIN). A
        reference from RSC to System's Output therefore uses System's shift, not RSC's. A GLOBAL
        annotation overrides the prefix: the object belongs to the unit whose source declares it
        (hs_ScanToAscii is declared in KBD)."""
        obj = self.ds_object(v)
        owner = "MAIN"
        if obj is not None and obj[0] in self.owner_of:
            owner = self.owner_of[obj[0]]
        elif obj is not None:
            name = self.label_name.get(obj[0], "")
            for pre, unit in self._prefixes:
                if name.startswith(pre):
                    owner = unit
                    break
        else:
            owner = "?"
        return owner, self.ds_region(v)
