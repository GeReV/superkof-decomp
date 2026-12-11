"""Turbo Pascal 6.0 detailed map (/GD): segments, publics, line numbers.

Formats (measured on TPC 6.0 maps, 2026-12-10):
    ' 00030H 00066H 00037H TU                 CODE'
    ' 0003:0012       IPROC'                           (after 'Address  Publics by Value')
    'Line numbers for TU(TU.PAS) segment TU'
    '     9 0003:0000    10 0003:000A ...'
Anything not understood raises MapError: a silently skipped line is a silently wrong pairing.
"""
import re
from dataclasses import dataclass, field

_SEG = re.compile(r"^\s*([0-9A-F]{5})H ([0-9A-F]{5})H ([0-9A-F]{5})H (\S+)\s+(\S+)\s*$")
_PUB = re.compile(r"^\s*([0-9A-F]{4}):([0-9A-F]{4})\s+(\S+)\s*$")
_LINES_HDR = re.compile(r"^Line numbers for (\S+)\((\S+)\) segment (\S+)\s*$")
_LINE_ENT = re.compile(r"(\d+) ([0-9A-F]{4}):([0-9A-F]{4})")
_ENTRY = re.compile(r"^Program entry point at ([0-9A-F]{4}):([0-9A-F]{4})\s*$")


class MapError(ValueError):
    pass


@dataclass(frozen=True)
class Seg:
    name: str
    start: int   # linear, image-relative
    length: int
    cls: str

    @property
    def para(self) -> int:
        return self.start >> 4


@dataclass
class Map:
    segments: list = field(default_factory=list)
    publics: dict = field(default_factory=dict)   # NAME -> (para, off)
    lines: dict = field(default_factory=dict)     # FILE.PAS (upper) -> (segname, [(line, para, off)])
    entry: tuple | None = None

    def seg_by_para(self, para: int):
        for s in self.segments:
            if s.para == para and (s.length > 0 or s.cls != "CODE"):
                return s
        return None

    def seg_by_name(self, name: str):
        for s in self.segments:
            if s.name == name:
                return s
        return None


def parse(text: str) -> Map:
    m = Map()
    section = None
    cur = None
    for raw in text.splitlines():
        line = raw.rstrip()
        if not line.strip():
            continue
        if line.strip().startswith("Start") and "Length" in line:
            section = "segs"
            continue
        if "Publics by Value" in line or "Publics by Name" in line:
            section = "pubs"
            continue
        mh = _LINES_HDR.match(line)
        if mh:
            section = "lines"
            cur = (mh.group(3), [])
            m.lines[mh.group(2).upper()] = cur
            continue
        me = _ENTRY.match(line)
        if me:
            m.entry = (int(me.group(1), 16), int(me.group(2), 16))
            section = None
            continue
        if section == "segs":
            ms = _SEG.match(line)
            if not ms:
                raise MapError(f"segment line not understood: {line!r}")
            m.segments.append(Seg(ms.group(4), int(ms.group(1), 16), int(ms.group(3), 16), ms.group(5)))
        elif section == "pubs":
            mp = _PUB.match(line)
            if not mp:
                raise MapError(f"public line not understood: {line!r}")
            m.publics.setdefault(mp.group(3), (int(mp.group(1), 16), int(mp.group(2), 16)))
        elif section == "lines":
            ents = _LINE_ENT.findall(line)
            if not ents or _LINE_ENT.sub("", line).strip():
                raise MapError(f"line-number line not understood: {line!r}")
            cur[1].extend((int(a), int(b, 16), int(c, 16)) for a, b, c in ents)
        else:
            raise MapError(f"map line outside any section: {line!r}")
    if not m.segments:
        raise MapError("no segment table")
    return m
