"""Per-routine comparison: disassemble, normalise, align, learn the DGROUP address map, score.

Normalisation (each instruction becomes a *shape* plus a list of *values*):
  - a relocated word            -> value ('seg', segment name)
  - far call 9A off:seg         -> value ('call', routine key | SEG:off)
  - near call E8 / jmp E9 out   -> value ('call', routine key | SEG:off)
  - every disp16 (non-BP) and every mov r16,imm16 -> value ('ds', (number, is_data))
    masked out of the shape on BOTH sides. is_data is a level from each side's own reading: 2 =
    strong (direct memory, indexed disp in DGROUP, `mov reg,imm; push ds`), 1 = weak (an immediate
    >= 0100h inside an original label), 0 = literal. Shifts are learned from strong operands only;
    the ORIGINAL side's level decides agreement (see Comparison._agree)
  - everything else stays in the shape as raw bytes.
Two aligned instructions match when shapes are equal and every value pair agrees. A ('ds', o)
and ('ds', r) agree when o - r equals the learned shift for (routine segment, data region of o):
see Comparison._learn. Tied shifts are reported as conflicts.
"""
from collections import Counter, defaultdict
from dataclasses import dataclass, field
from difflib import SequenceMatcher

import capstone as cs

_MD = cs.Cs(cs.CS_ARCH_X86, cs.CS_MODE_16)
_MD.detail = True
_PREFIXES = {0x26, 0x2E, 0x36, 0x3E, 0xF0, 0xF2, 0xF3}


@dataclass
class Insn:
    off: int        # segment-relative
    raw: bytes
    text: str
    shape: bytes
    values: list = field(default_factory=list)


def _opc(raw):
    i = 0
    while i < len(raw) and raw[i] in _PREFIXES:
        i += 1
    return i, (raw[i] if i < len(raw) else None)


def disasm(side, r, sync=()):
    """Instructions of routine r on side, normalised. `sync`: segment offsets where decoding must
    restart (known entry points), so data between routines cannot swallow the next entry."""
    a, b = side.span(r)
    img = side.mz.image
    seg_base = side.seg_base(r.seg)
    stops = sorted(seg_base + o for o in sync if a < seg_base + o < b)
    out, pos = [], a
    while pos < b:
        lim = next((x for x in stops if x > pos), b)
        insn = _emu_fpu(img, pos, lim, pos - seg_base) or next(_MD.disasm(img[pos:lim], pos - seg_base), None)
        if insn is None:
            raw = img[pos:pos + 1]
            out.append(Insn(pos - seg_base, raw, f"db 0x{raw[0]:02x}", b"\xff" + raw))
            pos += 1
            continue
        raw = bytes(insn.bytes)
        shape = bytearray(raw)
        values = []

        def mask(at, n):
            for k in range(at, at + n):
                shape[k] = 0

        rel_words = [k for k in range(len(raw) - 1) if pos + k in side.mz.relocs]
        for k in rel_words:
            v = int.from_bytes(raw[k:k + 2], "little")
            values.append(("seg", side.segname(v) or f"?{v:04x}"))
            mask(k, 2)
        p, op = _opc(raw)
        if op == 0x9A and len(raw) >= p + 5:
            off = int.from_bytes(raw[p + 1:p + 3], "little")
            sv = int.from_bytes(raw[p + 3:p + 5], "little")
            seg = side.segname(sv) if (pos + p + 3) in side.mz.relocs else None
            values.append(("call", _sym(side, seg, off)))
            mask(p + 1, 2)
        elif op in (0xE8, 0xE9) and len(raw) >= p + 3:
            tgt = (insn.address + len(raw) + int.from_bytes(raw[p + 1:p + 3], "little", signed=True)) & 0xFFFF
            if r.start <= tgt < r.end:
                # inside the routine being compared: routine-relative on BOTH sides (never via
                # entry_key, which only the census side can answer for the runtime's internals)
                if op == 0xE8:
                    values.append(("call", f"@+{tgt - r.start:04x}"))
                    mask(p + 1, 2)
            else:
                values.append(("call", _sym(side, r.seg, tgt)))
                mask(p + 1, 2)
        else:
            for o in insn.operands:
                if o.type == cs.x86.X86_OP_MEM and insn.disp_size == 2 and o.mem.base not in (
                        cs.x86.X86_REG_BP,) and o.mem.segment in (0, cs.x86.X86_REG_DS):
                    v = o.mem.disp & 0xFFFF
                    direct = o.mem.base == 0 and o.mem.index == 0
                    if not any(insn.disp_offset <= k < insn.disp_offset + 2 for k in rel_words):
                        values.append(("ds", (v, 2 if side.is_data_disp(v, direct) else 0)))
                        mask(insn.disp_offset, 2)
            if 0xB8 <= (op or 0) <= 0xBF and insn.imm_size == 2:
                v = int.from_bytes(raw[insn.imm_offset:insn.imm_offset + 2], "little")
                if not any(insn.imm_offset <= k < insn.imm_offset + 2 for k in rel_words):
                    # TP takes a DGROUP address as `mov reg,offset; push ds`: only that pattern is
                    # an address. A literal that merely equals a label's address (FillChar's
                    # size 0053, StackCheck's frame size) is not (measured on 17b1, 2026-12-10).
                    nxt = img[pos + len(raw)] if pos + len(raw) < b else None
                    if nxt == 0x0E:
                        # `mov reg,offset; push cs`: a string literal TP stores in the code segment
                        # just before the routine using it; compared relative to the routine
                        values.append(("cs", f"@{(v - r.start) & 0xFFFF:04x}"))
                        mask(insn.imm_offset, 2)
                        out.append(Insn(insn.address, raw, f"{insn.mnemonic} {insn.op_str}".strip(),
                                        bytes(shape), values))
                        pos += len(raw)
                        continue
                    addr = nxt == 0x1E
                    level = 2 if addr and side.is_data_imm(v) else 1 if side.is_data_imm_weak(v) else 0
                    values.append(("ds", (v, level)))
                    mask(insn.imm_offset, 2)
        out.append(Insn(insn.address, raw, f"{insn.mnemonic} {insn.op_str}".strip(), bytes(shape), values))
        pos += len(raw)
    return out


class _EmuInsn:
    """TP's 8087 emulator encoding (see _emu_fpu); INT 3Dh = FWAIT stays an ordinary INT. Decoded so that the FPU operand's
    displacement is seen; without this the following instructions mis-align."""

    def __init__(self, fpu, address, head: bytes):
        self.address = address
        self.bytes = head + bytes(fpu.bytes[1:])
        k = len(head) - 1  # bytes before the modrm, minus the ESC byte they replace
        self.override = head[1] == 0x3C
        self.mnemonic = ("emu.seg." if self.override else "emu.") + fpu.mnemonic
        self.op_str = fpu.op_str
        # INT 3Ch carries a segment override: its memory operand is never DS-relative
        self.operands = [] if self.override else fpu.operands
        self.disp_size = 0 if self.override else fpu.disp_size
        self.disp_offset = fpu.disp_offset + k if fpu.disp_size else 0
        self.imm_size, self.imm_offset = 0, 0


def _emu_fpu(img, pos, end, address):
    """INT 34h..3Bh m...: ESC (D8h + n - 34h) m...; INT 3Ch b m...: ESC (D8h | b & 7) m... with a
    segment override in b's top bits."""
    if pos + 2 < end and img[pos] == 0xCD and 0x34 <= img[pos + 1] <= 0x3C:
        if img[pos + 1] == 0x3C:
            if pos + 3 >= end:
                return None
            head, esc = img[pos:pos + 3], bytes([0xD8 | (img[pos + 2] & 7)]) + img[pos + 3:min(end, pos + 7)]
        else:
            head, esc = img[pos:pos + 2], bytes([0xD8 + img[pos + 1] - 0x34]) + img[pos + 2:min(end, pos + 6)]
        fpu = next(_MD.disasm(esc, address + len(head) - 1), None)
        if fpu is not None:
            return _EmuInsn(fpu, address, bytes(head))
    return None


def _sym(side, seg, off):
    if seg is None:
        return f"?:{off:04x}"
    key = None if seg in ("DOS", "CRT", "SYSTEM") else side.entry_key(seg, off)
    return key or f"{seg}:{off:04x}"


def _kinds(ins):
    return tuple(k for k, _ in ins.values)


def _shape_key(ins):
    return ins.shape + repr(_kinds(ins)).encode()


@dataclass
class Result:
    key: str
    name: str
    orig_size: int
    new_size: int
    exact: bool
    equal: bool
    ratio: float
    diff: list


class Comparison:
    def __init__(self, orig, new, keys, segments=()):
        self.orig, self.new = orig, new
        self.pairs = []
        for k in keys:
            ro, rn = orig.routines[k], new.routines[k]
            self.pairs.append((ro, rn, disasm(orig, ro), disasm(new, rn)))
        for name in segments:
            ro, rn = orig.segment_routine(name), new.segment_routine(name)
            sync = {r.start for side in (orig, new) for r in side.routines.values() if r.seg == name}
            self.pairs.append((ro, rn, disasm(orig, ro, sync), disasm(new, rn, sync)))
        self._learn()

    def _align(self, a, b):
        return SequenceMatcher(None, [_shape_key(x) for x in a], [_shape_key(x) for x in b], autojunk=False)

    def _learn(self):
        """One DGROUP shift per key: (owning unit, const|var region) of the original address on the
        census side (sides.CensusSide.ds_key), (routine segment, data) on a build side.

        A unit's variables (and, separately, its typed constants) are laid out contiguously in
        declaration order, so in any build they sit at the original addresses plus one constant
        shift. A per-address rename would also accept a wrong variable (Table[2] for Table[1]):
        measured on the fixtures, 2026-12-10. The shift is the most common difference over STRONG
        operands. It is *verified* only when >= 2 distinct original addresses support it: a shift
        resting on one address validates its own reference (final review C1: `in Wrong` for
        `in NoBufferSet` compared EQUAL). An unverified shift is still usable for one operand
        whose original object is a typed constant with identical bytes (see _ds_ok)."""
        seen = defaultdict(lambda: defaultdict(set))
        for ro, _rn, a, b in self.pairs:
            for tag, i1, i2, j1, j2 in self._align(a, b).get_opcodes():
                if tag != "equal":
                    continue
                for x, y in zip(a[i1:i2], b[j1:j2]):
                    for (kx, vx), (_ky, vy) in zip(x.values, y.values):
                        if kx == "ds" and vx[1] == 2:
                            seen[self.orig.ds_key(ro.seg, vx[0])][(vx[0] - vy[0]) & 0xFFFF].add(vx[0])
        self.shift, self.support, self.conflicts = {}, {}, []
        for k, c in seen.items():
            top = sorted(c.items(), key=lambda kv: -len(kv[1]))
            self.shift[k] = top[0][0]
            self.support[k] = len(top[0][1])
            if len(top) > 1 and len(top[1][1]) == len(top[0][1]):
                self.conflicts.append(f"{k[0]}/{k[1]}: tied DGROUP shifts " +
                                      ", ".join(f"{d:#06x} ({len(v)} addr)" for d, v in top))

    def shifts_report(self):
        return [f"{seg}/{reg}: shift {self.shift[(seg, reg)]:#06x} from {self.support[(seg, reg)]} distinct "
                f"address(es){'' if self.support[(seg, reg)] >= 2 else ' (UNVERIFIED: objects compared byte-wise)'}"
                for seg, reg in sorted(self.shift)]

    def _obj_same(self, vx, vy):
        """Does the original object at vx have the same initial bytes as the rebuild's at vy's
        corresponding place? Only typed constants (the const region) carry bytes to compare."""
        obj = self.orig.ds_object(vx)
        if obj is None or self.orig.ds_region(vx) != "const":
            return False
        a, b = obj
        d = vx - vy
        ob, nb = self.orig.dgroup_bytes(a, b), self.new.dgroup_bytes(a - d, b - d)
        return len(ob) == b - a and ob == nb

    def _ds_ok(self, seg, vx, vy):
        k = self.orig.ds_key(seg, vx)
        if self.shift.get(k) != (vx - vy) & 0xFFFF:
            return False
        return self.support.get(k, 0) >= 2 or self._obj_same(vx, vy)

    def _agree(self, seg, x, y):
        if _shape_key(x) != _shape_key(y):
            return False
        for (kx, vx), (_ky, vy) in zip(x.values, y.values):
            if kx == "ds":
                # Equal numbers agree. (Rejecting them under a non-zero shift, final review minor 6,
                # broke data-in-code bytes that merely decode as memory operands: System 0214 and
                # 10cd; a different object landing on the very same number is the rarer case.)
                # Otherwise only an operand the ORIGINAL reads as a DGROUP address (strong or
                # weak) may differ, and only by a verified learned shift (_ds_ok).
                if vx[0] != vy[0] and not (vx[1] >= 1 and self._ds_ok(seg, vx[0], vy[0])):
                    return False
            elif vx != vy:
                return False
        return True

    def data_check(self, globals_, file_seg):
        """GLOBAL-annotated typed constants: compare their initial bytes at the learned shift.
        A program-level or interface constant missing from the map publics is not linked (smart
        linking dropped its whole declaration section) and is not compared.
        Returns (checked, mismatched names, unchecked names, not-linked names)."""
        checked, bad, unchecked, unlinked = 0, [], [], []
        publics = {k.upper() for k in self.new.map.publics} if hasattr(self.new, "map") else None
        for g in globals_:
            if self.orig.ds_region(g.off) != "const":
                continue
            if publics is not None and g.public and g.ident and g.ident.upper() not in publics:
                unlinked.append(g.name or g.addr)
                continue
            k = self.orig.ds_key(file_seg.get(g.file), g.off)
            obj = self.orig.ds_object(g.off)
            if k not in self.shift or obj is None:
                unchecked.append(g.name or g.addr)
                continue
            d = self.shift[k]
            a, b = obj
            checked += 1
            if self.orig.dgroup_bytes(a, b) != self.new.dgroup_bytes((a - d) & 0xFFFF, (b - d) & 0xFFFF):
                bad.append(g.name or g.addr)
        return checked, bad, unchecked, unlinked

    def results(self):
        out = []
        for ro, rn, a, b in self.pairs:
            ao, bo = self.orig.span(ro), self.new.span(rn)
            exact = self.orig.mz.image[ao[0]:ao[1]] == self.new.mz.image[bo[0]:bo[1]]
            matched, diff = 0, []
            for tag, i1, i2, j1, j2 in self._align(a, b).get_opcodes():
                if tag == "equal":
                    for x, y in zip(a[i1:i2], b[j1:j2]):
                        if self._agree(ro.seg, x, y):
                            matched += 1
                            diff.append(f"  {x.off:04x} {x.text:<40} {y.off:04x} {y.text}")
                        else:
                            diff.append(f"~ {x.off:04x} {x.text:<40} {y.off:04x} {y.text}   "
                                        f"{_fmt(x.values)} vs {_fmt(y.values)}")
                else:
                    for x in a[i1:i2]:
                        diff.append(f"- {x.off:04x} {x.text}")
                    for y in b[j1:j2]:
                        diff.append(f"+ {'':<46}{y.off:04x} {y.text}")
            n = len(a) + len(b)
            ratio = 2 * matched / n if n else 1.0
            equal = matched == len(a) == len(b)
            out.append(Result(ro.key, ro.name or rn.name, ro.end - ro.start, rn.end - rn.start,
                              exact, equal, ratio, diff))
        return out


def _fmt(values):
    return "[" + ", ".join(f"ds:{v[0]:04x}{('(lit)', '(weak)', '')[v[1]]}" if k == "ds" else f"{k}:{v}"
                           for k, v in values) + "]"


def gate(orig_raw: bytes, new_raw: bytes, attribute=None, merge=16):
    """Raw whole-file comparison: list of (start, end) differing regions (file offsets)."""
    n = max(len(orig_raw), len(new_raw))
    regions, cur = [], None
    for i in range(n):
        a = orig_raw[i] if i < len(orig_raw) else None
        b = new_raw[i] if i < len(new_raw) else None
        if a != b:
            if cur and i - cur[1] <= merge:
                cur[1] = i + 1
            else:
                cur = [i, i + 1]
                regions.append(cur)
    return [tuple(r) for r in regions]
