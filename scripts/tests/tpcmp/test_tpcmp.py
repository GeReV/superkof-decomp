"""tpcmp tests: real TPC 6.0 builds of the fixtures under fixtures/{a,b,c,d}."""
import os
import re
import subprocess
from pathlib import Path

import pytest

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
FIX = HERE / "fixtures"
TPCMP = REPO / "scripts/tpcmp"
PASBUILD = REPO / "scripts/pasbuild"


@pytest.fixture(scope="session")
def builds(tmp_path_factory):
    root = Path(os.environ.get("TPCMP_FIXTURE_OUT") or tmp_path_factory.mktemp("fix"))
    out = {}
    for name, d in (("a", "a"), ("a2", "a"), ("b", "b"), ("c", "c"), ("d", "d")):
        o = root / name
        r = subprocess.run([str(PASBUILD), str(FIX / d / "FIX.PAS"), "--out", str(o)],
                           capture_output=True, text=True, timeout=300)
        assert r.returncode == 0, r.stderr
        out[name] = o / "FIX.EXE"
    return out


def tpcmp(new, orig_exe, orig_dir, new_dir, *extra):
    r = subprocess.run([str(TPCMP), str(new), "--orig-exe", str(orig_exe), "--orig-src", str(orig_dir),
                        "--src", str(new_dir), *extra], capture_output=True, text=True, timeout=300)
    return r.returncode, r.stdout + r.stderr


def rows(out):
    return {ln.split()[0]: ln.split()[-1] for ln in out.splitlines() if re.match(r"[0-9a-f]{4}:[0-9a-f]{4} ", ln)}


def test_identical(builds):
    rc, out = tpcmp(builds["a2"], builds["a"], FIX / "a", FIX / "a", "--gate")
    assert rc == 0, out
    assert rows(out) == {"0001:0000": "EXACT", "0001:0010": "EXACT", "0001:0020": "EXACT", "0001:0030": "EXACT"}
    assert "GATE: files identical" in out


def test_one_insn_changed(builds):
    rc, out = tpcmp(builds["b"], builds["a"], FIX / "a", FIX / "b", "--diff", "Total")
    assert rc == 1, out
    r = rows(out)
    assert r["0001:0000"] == r["0001:0010"] == r["0001:0030"] == "EXACT"
    assert r["0001:0020"].endswith("%")
    # the changed operand shows as a DS mismatch line (Table[1] vs Table[2])
    assert any(ln.startswith("~") or ln.startswith("-") for ln in out.split("== 0001:0020")[1].splitlines())


def test_reloc_masked(builds):
    rc, out = tpcmp(builds["c"], builds["a"], FIX / "a", FIX / "c")
    assert rc == 0, out
    r = rows(out)
    assert set(r.values()) <= {"EXACT", "EQUAL"}
    assert "EQUAL" in r.values()  # System's paragraph (and DGROUP) moved: equal only after normalising
    rc, out = tpcmp(builds["c"], builds["a"], FIX / "a", FIX / "c", "--gate")
    assert rc == 1 and "GATE: files differ" in out


def test_missing_code(builds):
    rc, out = tpcmp(builds["d"], builds["a"], FIX / "a", FIX / "d")
    assert rc == 3
    assert "Orphan" in out and "owns no code lines" in out


def test_missing_code_allowed_is_listed(builds):
    """--allow-dropped (work in progress): the routine is listed as DROPPED, never silently skipped."""
    rc, out = tpcmp(builds["d"], builds["a"], FIX / "a", FIX / "d", "--allow-dropped")
    assert "DROPPED" in out and "Orphan" in out, out


def test_census_side_reads_original():
    """The census side pairs the original's own routines with themselves: KBD keys exist, ends are sane."""
    import sys
    sys.path.insert(0, str(REPO / "scripts/lib"))
    from tpcmp import sides
    s = REPO / "symbols/EMONKEY"
    c = sides.CensusSide(REPO / "orig/EMONKEY.EXE", s / "functions.csv", s / "segments.csv", s / "data.csv")
    k = {r.key: (r.start, r.end) for r in c.routines.values() if r.seg == "KBD"}
    assert k == {"17b1:0000": (0, 0xaa), "17b1:00aa": (0xaa, 0xd2), "17b1:00d2": (0xd2, 0xe4),
                 "17b1:00e4": (0xe4, 0x120), "17b1:0120": (0x120, 0x164), "17b1:0164": (0x164, 0x180),
                 "17b1:0180": (0x180, 0x190)}


def test_milestones_regression(tmp_path):
    """Step 0 and the four game units stay at 100%: guards every normaliser change against the real game."""
    for prog, extra in (("RTL0", ["--no-routines"]), ("K_KBD", ["--only", "KBD", "--segment", "KBD"]),
                        ("K_SND", ["--only", "SOUND", "--segment", "SOUND"]),
                        ("K_RSC", ["--only", "RSC", "--segment", "RSC"]),
                        ("K_EGA", ["--only", "EGA", "--segment", "EGA"])):
        o = tmp_path / prog
        r = subprocess.run([str(PASBUILD), str(REPO / f"src/pascal/harness/{prog}.PAS"), "--out", str(o)],
                           capture_output=True, text=True, timeout=300)
        assert r.returncode == 0, r.stderr
        r = subprocess.run([str(TPCMP), str(o / f"{prog}.EXE"), "--src", str(REPO / "src/pascal/harness"),
                            "--segment", "DOS", "--segment", "CRT", "--segment", "SYSTEM", *extra],
                           capture_output=True, text=True, timeout=300)
        assert r.returncode == 0, r.stdout + r.stderr
        assert "-- " in r.stdout and " 0/" not in r.stdout, r.stdout


def test_whole_game_is_byte_identical(tmp_path):
    """The rebuilt EMONKEY.EXE is the original, byte for byte (2026-12-10); every routine EXACT."""
    o = tmp_path / "EMONKEY"
    r = subprocess.run([str(PASBUILD), str(REPO / "src/pascal/EMONKEY.PAS"), "--out", str(o)],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, r.stderr
    assert (o / "EMONKEY.EXE").read_bytes() == (REPO / "orig/EMONKEY.EXE").read_bytes()
    r = subprocess.run([str(TPCMP), str(o / "EMONKEY.EXE"), "--gate", *[a for g in (
        "MAIN", "RSC", "SOUND", "KBD", "EGA", "DOS", "CRT", "SYSTEM") for a in ("--segment", g)]],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, r.stdout + r.stderr
    assert "-- 110/110 equal, 110 exact" in r.stdout and "GATE: files identical" in r.stdout, r.stdout


# ---- final-review fixes (2026-12-10) -------------------------------------------------------

def _kbd_variant(tmp_path, edit):
    """Copy KBD.PAS + the harness into tmp, apply edit(text) to KBD.PAS, build K_KBD there."""
    d = tmp_path / "src"
    d.mkdir()
    for p in [*(REPO / "src/pascal/harness").glob("*.PAS"), *(REPO / "src/pascal/harness").glob("*.INC")]:
        (d / p.name).write_bytes(p.read_bytes())
    (d / "KBD.PAS").write_text(edit((REPO / "src/pascal/KBD.PAS").read_text()))
    o = tmp_path / "out"
    r = subprocess.run([str(PASBUILD), str(d / "K_KBD.PAS"), "--out", str(o)],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, r.stderr
    return d, o / "K_KBD.EXE"


def _kbd_cmp(d, exe, *extra):
    r = subprocess.run([str(TPCMP), str(exe), "--src", str(d), "--only", "KBD", *extra],
                       capture_output=True, text=True, timeout=300)
    return r.returncode, r.stdout + r.stderr


def test_wrong_typed_constant_object(tmp_path):
    """C1: a reference to a different typed constant must not be EQUAL via a self-validating shift."""
    d, exe = _kbd_variant(tmp_path, lambda t: t.replace(
        "Caps, Num, Scroll }", "Caps, Num, Scroll }\n  Wrong: set of Byte = [1];").replace(
        "in NoBufferSet)", "in Wrong)"))
    rc, out = _kbd_cmp(d, exe)
    assert rc == 1, out
    assert rows(out)["17b1:0000"] != "EQUAL", out


def test_typed_constant_bytes(tmp_path):
    """C1b: a typed constant's initial bytes are compared (spec 5.3 Data)."""
    d, exe = _kbd_variant(tmp_path, lambda t: t.replace("[29, 42, 54, 56, 58, 69, 70]", "[1, 2, 3]"))
    rc, out = _kbd_cmp(d, exe)
    assert rc == 1, out
    assert "kbd_NoBufferSet" in out and "DATA MISMATCH" in out, out


def test_unlinked_section_not_compared(tmp_path):
    """Smart linking drops a whole declaration section nobody references: K_KBD never touches the
    ScanToAscii section, so its typed constants are 'not linked', not a DATA MISMATCH."""
    d, exe = _kbd_variant(tmp_path, lambda t: t)
    rc, out = _kbd_cmp(d, exe, "--segment", "SYSTEM")  # SYSTEM teaches a MAIN/const-like shift
    assert rc == 0, out
    assert "DATA MISMATCH" not in out, out
    line = next(x for x in out.splitlines() if x.startswith("data not linked"))
    assert "kbd_ScanToAscii" in line and "kbd_CharToScan" in line, out


def test_unmatched_bounds_previous_routine(tmp_path):
    """Rebuild-only code after a routine must not be counted as that routine's tail."""
    def add(marker):
        def edit(t):
            extra = (marker + "procedure Extra; begin Port[$60] := 1 end;\n\n"
                     "{ FUNCTION: EMONKEY 17b1:0180 kbd_UnitInit }\nbegin\n  Install;\n  Extra;\nend.")
            i = t.index("{ FUNCTION: EMONKEY 17b1:0180 kbd_UnitInit }")
            return t[:i] + extra + "\n"
        return edit
    for marker, want in (("", "%"), ("{ UNMATCHED: EMONKEY Extra }\n", "EQUAL")):
        (tmp_path / str(len(marker))).mkdir()
        d, exe = _kbd_variant(tmp_path / str(len(marker)), add(marker))
        rc, out = _kbd_cmp(d, exe)
        assert rows(out)["17b1:0164"].endswith(want), out


def test_code_segment_string_is_routine_relative(tmp_path):
    """`mov di,ofs; push cs` addresses a string literal stored just before the routine: compared
    relative to the routine, so moving the whole routine (here: rebuild-only code in front of it)
    keeps it EQUAL."""
    d = tmp_path / "src"
    d.mkdir()
    for p in [*(REPO / "src/pascal/harness").glob("*.PAS"), *(REPO / "src/pascal/harness").glob("*.INC")]:
        (d / p.name).write_bytes(p.read_bytes())
    t = (REPO / "src/pascal/RSC.PAS").read_text()
    t = t.replace("{ FUNCTION: EMONKEY 177d:0025 rsc_Open }",
                  "{ UNMATCHED: EMONKEY Extra }\nprocedure Extra; begin Port[$60] := 1 end;\n\n"
                  "{ FUNCTION: EMONKEY 177d:0025 rsc_Open }")
    t = t.replace("{ FUNCTION: EMONKEY 177d:018b rsc_UnitInit }\nbegin\nend.",
                  "{ FUNCTION: EMONKEY 177d:018b rsc_UnitInit }\nbegin\n  Extra;\nend.")
    (d / "RSC.PAS").write_text(t)
    o = tmp_path / "out"
    r = subprocess.run([str(PASBUILD), str(d / "K_RSC.PAS"), "--out", str(o)],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, r.stderr
    r = subprocess.run([str(TPCMP), str(o / "K_RSC.EXE"), "--src", str(d), "--only", "RSC", "--segment", "SYSTEM"],
                       capture_output=True, text=True, timeout=300)
    assert rows(r.stdout)["177d:0025"] == "EQUAL", r.stdout


def test_nothing_compared_is_an_error(builds):
    """I1: zero routines and zero segments, or an --only naming no rebuild segment, is exit 3."""
    r = subprocess.run([str(TPCMP), str(builds["a"]), "--orig-exe", str(builds["a"]), "--orig-src",
                        str(FIX / "a"), "--src", str(FIX / "a"), "--only", "NOSUCH"],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 3, r.stdout + r.stderr


def test_source_changed_after_build(tmp_path):
    """I2: annotations read from a source other than the one compiled -> exit 3, never a mispairing."""
    d, exe = _kbd_variant(tmp_path, lambda t: t)
    (d / "KBD.PAS").write_text("\n" * 25 + (d / "KBD.PAS").read_text())
    rc, out = _kbd_cmp(d, exe)
    assert rc == 3, out
    assert "KBD.PAS" in out, out


def test_src_dir_wins_over_repo(tmp_path):
    """I2: a --src copy of a unit is the one annotations are read from (as pasbuild compiles it)."""
    d, exe = _kbd_variant(tmp_path, lambda t: "{ shifted }\n" * 25 + t)
    rc, out = _kbd_cmp(d, exe)
    assert rc == 0, out


def test_rtl_rawcheck(tmp_path):
    """docs/RUNTIME.md's raw check: RTL0's runtime differs from the original only by relocations and one data shift per
    region; one flipped byte is caught."""
    o = tmp_path / "RTL0"
    r = subprocess.run([str(PASBUILD), str(REPO / "src/pascal/harness/RTL0.PAS"), "--out", str(o)],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, r.stderr
    check = REPO / "scripts/rtl-rawcheck"
    r = subprocess.run([str(check), str(o / "RTL0.EXE")], capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, r.stdout + r.stderr
    assert "CRT     reloc 3, var 73" in r.stdout and "SYSTEM  reloc 3, const 86, var 9" in r.stdout, r.stdout
    assert "shift const: +0526" in r.stdout and "shift var: +d408" in r.stdout, r.stdout
    exe = bytearray((o / "RTL0.EXE").read_bytes())
    hdr = int.from_bytes(exe[8:10], "little") * 16
    exe[hdr + 0x380 + 0x100] ^= 1                      # a byte inside CRT (at 0380h in RTL0's map)
    (o / "RTL0.EXE").write_bytes(exe)
    r = subprocess.run([str(check), str(o / "RTL0.EXE")], capture_output=True, text=True, timeout=120)
    assert r.returncode == 1 and "UNEXPLAINED CRT+0100" in r.stdout, r.stdout


# ---- two builds: --module (CMONKEY, 2026-12-11) ---------------------------------------------

def test_module_defaults(builds):
    """--module CMONKEY reads orig/CMONKEY.EXE and symbols/CMONKEY/, and says so before comparing."""
    r = subprocess.run([str(TPCMP), str(builds["a"]), "--module", "CMONKEY"],
                       capture_output=True, text=True, timeout=300)
    out = r.stdout + r.stderr
    assert r.returncode != 0, out  # a fixture is not CMONKEY
    assert "original: orig/CMONKEY.EXE, symbols/CMONKEY/" in out, out


def test_annotations_keyed_by_module(tmp_path):
    """Each build's check reads only its own annotations: KBD relabelled CMONKEY compares under --module
    CMONKEY (against EMONKEY's tables here) and is invisible to --module EMONKEY."""
    def relabel(t):  # drop KBD's real CMONKEY annotations, then turn the EMONKEY ones into CMONKEY ones
        t = "\n".join(ln for ln in t.split("\n") if ": CMONKEY " not in ln)
        return t.replace("{ FUNCTION: EMONKEY", "{ FUNCTION: CMONKEY").replace("{ GLOBAL: EMONKEY", "{ GLOBAL: CMONKEY")

    d, exe = _kbd_variant(tmp_path, relabel)
    tables = ["--orig", str(REPO / "orig/EMONKEY.EXE"),
              *[a for f in ("funcs", "data", "segments") for a in
                (f"--{f}", str(REPO / f"symbols/EMONKEY/{'functions' if f == 'funcs' else f}.csv"))]]
    rc, out = _kbd_cmp(d, exe, "--module", "CMONKEY", *tables)
    assert rc == 0, out
    assert "-- 7/7 equal" in out, out
    rc, out = _kbd_cmp(d, exe, "--module", "EMONKEY", *tables)
    assert rc == 3 and "no annotated routine" in out, out


def test_census_side_reads_cmonkey():
    """symbols/CMONKEY/ loads against orig/CMONKEY.EXE: every routine, KBD at the EMONKEY offsets in 17c6, and
    kbd_ScanToAscii's typed constant 0x80 higher (the CGA build's extra colour maps sit at 043e, before KBD's)."""
    import sys
    sys.path.insert(0, str(REPO / "scripts/lib"))
    from tpcmp import sides
    s = REPO / "symbols/CMONKEY"
    c = sides.CensusSide(REPO / "orig/CMONKEY.EXE", s / "functions.csv", s / "segments.csv", s / "data.csv")
    with open(s / "functions.csv") as fh:
        assert len(c.routines) == sum(1 for _ in fh) - 1 == 246
    k = sorted(r.key for r in c.routines.values() if r.seg == "KBD")
    assert k == ["17c6:0000", "17c6:00aa", "17c6:00d2", "17c6:00e4", "17c6:0120", "17c6:0164", "17c6:0180"]
    assert c.label_name[0x0554] == "kbd_ScanToAscii" and c.init_end == 0x05EA
    assert c.dgroup_bytes(0x0554, 0x0554 + 84) == (REPO / "orig/EMONKEY.EXE").read_bytes()[
        0x480 + (0x1A0E - 0x1000) * 16 + 0x04D4:][:84]


def test_rtl0c_runtime_is_cmonkeys(tmp_path):
    """Step 0 for the CGA build: RTL0C (RtlSetC: EMONKEY's runtime set without Dos.Intr) links a Dos, Crt and
    System equal to CMONKEY's, and the raw byte walk explains every difference."""
    o = tmp_path / "RTL0C"
    r = subprocess.run([str(PASBUILD), str(REPO / "src/pascal/harness/RTL0C.PAS"), "--out", str(o)],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, r.stderr
    r = subprocess.run([str(TPCMP), str(o / "RTL0C.EXE"), "--module", "CMONKEY", "--no-routines",
                        "--segment", "DOS", "--segment", "CRT", "--segment", "SYSTEM"],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, r.stdout + r.stderr
    r = subprocess.run([str(REPO / "scripts/rtl-rawcheck"), str(o / "RTL0C.EXE"), "--module", "CMONKEY"],
                       capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, r.stdout + r.stderr


def test_units_match_cmonkey(tmp_path):
    """RSC, SOUND and KBD are shared unchanged: each CGA harness (K_*C = {$DEFINE CGA} + the EGA harness, RtlSetC)
    compares every routine EXACT/EQUAL against CMONKEY, and the unit segment as a whole."""
    for prog, seg, n in (("K_RSCC", "RSC", 4), ("K_SNDC", "SOUND", 6), ("K_KBDC", "KBD", 7)):
        o = tmp_path / prog
        r = subprocess.run([str(PASBUILD), str(REPO / f"src/pascal/harness/{prog}.PAS"), "--out", str(o)],
                           capture_output=True, text=True, timeout=300)
        assert r.returncode == 0, r.stderr
        r = subprocess.run([str(TPCMP), str(o / f"{prog}.EXE"), "--module", "CMONKEY",
                            "--src", str(REPO / "src/pascal/harness"), "--only", seg, "--segment", seg,
                            "--segment", "DOS", "--segment", "CRT", "--segment", "SYSTEM"],
                           capture_output=True, text=True, timeout=300)
        assert r.returncode == 0, r.stdout + r.stderr
        assert f"-- {n + 4}/{n + 4} equal" in r.stdout, r.stdout


def test_cga_unit_matches_cmonkey(tmp_path):
    """Unit Cga (CMONKEY 17e2) is complete: K_CGA compares all 11 routines and the segment EQUAL."""
    o = tmp_path / "K_CGA"
    r = subprocess.run([str(PASBUILD), str(REPO / "src/pascal/harness/K_CGA.PAS"), "--out", str(o)],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, r.stderr
    r = subprocess.run([str(TPCMP), str(o / "K_CGA.EXE"), "--module", "CMONKEY", "--src", str(REPO / "src/pascal/harness"),
                        "--only", "CGA", "--segment", "CGA"], capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, r.stdout + r.stderr
    assert "-- 12/12 equal" in r.stdout and "cga_UnitInit" in r.stdout, r.stdout


def test_cmonkey_entry_maps_annotations(tmp_path):
    """CMONKEY.PAS ({$DEFINE CGA} + MONKEY.INC) compiles, and its `FUNCTION: CMONKEY` annotations pair with every
    main-segment routine of symbols/CMONKEY (the 7 CGA-only ones included), all EXACT; exit 3 would mean the
    annotations came from a source other than the one compiled."""
    o = tmp_path / "CMONKEY"
    r = subprocess.run([str(PASBUILD), str(REPO / "src/pascal/CMONKEY.PAS"), "--out", str(o)],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, r.stderr
    r = subprocess.run([str(TPCMP), str(o / "CMONKEY.EXE"), "--module", "CMONKEY", "--only", "MAIN"],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, r.stdout + r.stderr
    main = {ln.split()[0]: ln.split()[1] for ln in r.stdout.splitlines() if ln.startswith("1000:")}
    names = {ln.split(",")[0]: ln.split(",")[1].strip()
             for ln in (REPO / "symbols/CMONKEY/functions.csv").read_text().splitlines()[1:] if ln.startswith("1000:")}
    assert set(main) == set(names), set(main) ^ set(names)
    for n in ("evt_SpeakerSweep", "vid_PackCgaPixels", "vid_ConvertPicture", "tile_ConvertFrame",
              "spr_ConvertImage", "spr_MaskColours", "hud_ConvertDigitFont", "tile_ConvertTile"):
        assert n in main.values(), n
    assert f"-- {len(names)}/{len(names)} equal, {len(names)} exact" in r.stdout, r.stdout


def test_cmonkey_is_byte_identical(tmp_path):
    """The rebuilt CMONKEY.EXE (the CGA build: CMONKEY.PAS, same sources with CGA defined) is the original, byte for
    byte (2026-12-11); every routine and segment EXACT."""
    o = tmp_path / "CMONKEY"
    r = subprocess.run([str(PASBUILD), str(REPO / "src/pascal/CMONKEY.PAS"), "--out", str(o)],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, r.stderr
    assert (o / "CMONKEY.EXE").read_bytes() == (REPO / "orig/CMONKEY.EXE").read_bytes()
    r = subprocess.run([str(TPCMP), str(o / "CMONKEY.EXE"), "--module", "CMONKEY", "--gate", *[a for g in (
        "MAIN", "RSC", "SOUND", "KBD", "CGA", "DOS", "CRT", "SYSTEM") for a in ("--segment", g)]],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, r.stdout + r.stderr
    assert "-- 114/114 equal, 114 exact" in r.stdout and "GATE: files identical" in r.stdout, r.stdout


def test_rtl_rawcheck_cmonkey(tmp_path):
    """The raw runtime check against CMONKEY: RTL0C's runtime differs only by relocations and one shift per region
    (constants +80h and variables -226h relative to EMONKEY's); one flipped byte is caught."""
    o = tmp_path / "RTL0C"
    r = subprocess.run([str(PASBUILD), str(REPO / "src/pascal/harness/RTL0C.PAS"), "--out", str(o)],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, r.stderr
    check = REPO / "scripts/rtl-rawcheck"
    r = subprocess.run([str(check), "--module", "CMONKEY", str(o / "RTL0C.EXE")],
                       capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, r.stdout + r.stderr
    assert "DOS     identical" in r.stdout and "SYSTEM  reloc 3, const 86, var 9" in r.stdout, r.stdout
    assert "shift const: +05a6" in r.stdout and "shift var: +d1e2" in r.stdout, r.stdout
    exe = bytearray((o / "RTL0C.EXE").read_bytes())
    hdr = int.from_bytes(exe[8:10], "little") * 16
    m = re.search(r"^ *([0-9A-F]{5})H [0-9A-F]{5}H [0-9A-F]{5}H CRT ", (o / "RTL0C.MAP").read_text(), re.M)
    assert m, "no CRT segment in RTL0C.MAP"
    exe[hdr + int(m.group(1), 16) + 0x100] ^= 1        # a byte inside CRT
    (o / "RTL0C.EXE").write_bytes(exe)
    r = subprocess.run([str(check), "--module", "CMONKEY", str(o / "RTL0C.EXE")],
                       capture_output=True, text=True, timeout=120)
    assert r.returncode == 1 and "UNEXPLAINED CRT+0100" in r.stdout, r.stdout


def test_cmonkey_globals_match_symbols():
    """Every `GLOBAL: CMONKEY` annotation names a data.csv row with the same label, and the main-program objects the
    CGA code references are annotated (game_UnusedFlag d390 is written, evt_Queue d396 is read as d395 + index)."""
    ann = {}
    for f in list((REPO / "src/pascal").glob("*.PAS")) + list((REPO / "src/pascal").glob("*.INC")):
        for m in re.finditer(r"\{ GLOBAL: CMONKEY ([0-9a-f]{4}:[0-9a-f]{4}) (\w+) \}", f.read_text(errors="replace")):
            ann[m.group(1)] = m.group(2)
    rows = {ln.split(",")[0]: ln.split(",")[2].strip()
            for ln in (REPO / "symbols/CMONKEY/data.csv").read_text().splitlines()[1:]}
    assert {a: n for a, n in ann.items() if rows.get(a) != n} == {}
    assert ann.get("19cb:d390") == "game_UnusedFlag" and ann.get("19cb:d396") == "evt_Queue", ann


def test_cmonkey_only_annotation_invisible_to_emonkey(tmp_path):
    """A CMONKEY annotation on code the EGA build does not have (here: an annotation alone, before kbd_KeyPressed)
    leaves an EMONKEY run exactly as it was: same exit code, same rows."""
    def cga_only(t):
        k = "{ FUNCTION: EMONKEY 17b1:00aa"
        assert t.count(k) == 1
        return t.replace(k, "{ FUNCTION: CMONKEY 17c6:0300 kbd_CgaOnly }\n" + k)

    base = tmp_path / "base"
    base.mkdir()
    d0, exe0 = _kbd_variant(base, lambda t: t)
    rc0, out0 = _kbd_cmp(d0, exe0)
    var = tmp_path / "var"
    var.mkdir()
    d1, exe1 = _kbd_variant(var, cga_only)
    rc1, out1 = _kbd_cmp(d1, exe1)
    assert rc0 == 0 and rc1 == rc0, out1
    assert rows(out1) == rows(out0) and "kbd_CgaOnly" not in out1, out1


def test_module_from_exe_name(tmp_path):
    """Without --module, a build named like an original (CMONKEY.EXE) is compared with that original; any other name
    still defaults to EMONKEY."""
    o = tmp_path / "CMONKEY"
    r = subprocess.run([str(PASBUILD), str(REPO / "src/pascal/CMONKEY.PAS"), "--out", str(o)],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, r.stderr
    r = subprocess.run([str(TPCMP), str(o / "CMONKEY.EXE"), "--only", "CGA"], capture_output=True, text=True,
                       timeout=300)
    assert r.returncode == 0 and "original: orig/CMONKEY.EXE, symbols/CMONKEY/" in r.stdout, r.stdout + r.stderr
