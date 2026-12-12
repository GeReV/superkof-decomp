#pragma description Super Kof (BUG Multisystem, 1991): SCORE.DAT high-score table
#pragma endian little

// SCORE.DAT is the high-score table of Super Kof, shared by both builds (EMONKEY.EXE, EGA, and
// CMONKEY.EXE, CGA). The game reads and writes it whole, in one 88-byte BlockRead or BlockWrite
// of hs_Table: array[1..8] of THiScore (src/pascal/MONKEY.INC). If the file is missing, the
// game starts with blank names and zero scores.
//
// Names are Turbo Pascal string[6]: a length byte, then 6 characters. Hebrew letters are
// CP862 (DOS Hebrew), 80h..9Ah, stored in VISUAL order: the bytes run left to right as the
// letters appear on screen, so the logical (reading) order is the reverse.

import std.io;
import std.mem;
import std.sys;

// One CP862 character as a UTF-8 string. Hebrew letters 80h..9Ah map to U+05D0..U+05EA,
// final forms included; a space is a space, and any other byte is shown as \xNN.
fn cp862(u8 c) {
    match (c) {
        (0x80): return "א";
        (0x81): return "ב";
        (0x82): return "ג";
        (0x83): return "ד";
        (0x84): return "ה";
        (0x85): return "ו";
        (0x86): return "ז";
        (0x87): return "ח";
        (0x88): return "ט";
        (0x89): return "י";
        (0x8A): return "ך";
        (0x8B): return "כ";
        (0x8C): return "ל";
        (0x8D): return "ם";
        (0x8E): return "מ";
        (0x8F): return "ן";
        (0x90): return "נ";
        (0x91): return "ס";
        (0x92): return "ע";
        (0x93): return "ף";
        (0x94): return "פ";
        (0x95): return "ץ";
        (0x96): return "צ";
        (0x97): return "ק";
        (0x98): return "ר";
        (0x99): return "ש";
        (0x9A): return "ת";
        (0x20): return " ";
        (_): return std::format("\\x{:02X}", c);
    }
};

// A name in reading order: the stored characters reversed. hs_EnterName fills the name from its
// right-hand end, so the space padding comes last in reading order.
fn hebrew_name(ref auto name, u8 length) {
    str result = "";
    s32 i = length;
    while (i > 0) {
        i = i - 1;
        result = result + cp862(name[i]);
    }
    return result;
};

struct HiScore {
    u8 name_length [[comment("Pascal string[6]: the characters in use")]];
    std::assert(name_length <= 6, "a name is at most 6 characters");
    u8 name[6] [[comment("CP862, visual order (reverse to read)")]];
    s32 score;
} [[format("format_hiscore")]];

fn format_hiscore(ref HiScore entry) {
    return std::format("{:>6}  {}", entry.score, hebrew_name(entry.name, entry.name_length));
};

HiScore high_scores[8] @ 0x00;

std::assert(std::mem::size() == 88, "SCORE.DAT is 8 entries of 11 bytes");
