"""MZ (DOS EXE) header, load image and relocation table."""
import struct
from dataclasses import dataclass
from pathlib import Path


class MzError(ValueError):
    pass


@dataclass(frozen=True)
class Mz:
    raw: bytes            # the whole file
    hdr_size: int         # bytes (e_cparhdr * 16)
    image: bytes          # the load image (header stripped, cut at the page count)
    relocs: frozenset     # image offsets of relocated (segment) words
    reloc_list: tuple     # (seg, off) in table order
    cs_ip: tuple          # (cs, ip)
    ss_sp: tuple          # (ss, sp)
    minalloc: int
    maxalloc: int


def parse(raw: bytes) -> Mz:
    if len(raw) < 28 or raw[:2] not in (b"MZ", b"ZM"):
        raise MzError("not an MZ executable")
    (_sig, cblp, cp, crlc, cparhdr, minalloc, maxalloc, ss, sp, _csum, ip, cs,
     lfarlc, _ovno) = struct.unpack_from("<14H", raw, 0)
    size = cp * 512 - ((512 - cblp) if cblp else 0)
    hdr = cparhdr * 16
    if size > len(raw) or hdr > size:
        raise MzError(f"header says {size} bytes, file has {len(raw)}")
    rl = []
    for i in range(crlc):
        off, seg = struct.unpack_from("<HH", raw, lfarlc + 4 * i)
        rl.append((seg, off))
    image = raw[hdr:size]
    relocs = frozenset(seg * 16 + off for seg, off in rl)
    return Mz(raw, hdr, image, relocs, tuple(rl), (cs, ip), (ss, sp), minalloc, maxalloc)


def load(path) -> Mz:
    return parse(Path(path).read_bytes())
