#pragma description Super Kof (BUG Multisystem, 1991): MONKEY.RSC resource archive
#pragma endian little
#pragma magic [ 4D 6F 6E 6B 65 79 20 42 75 73 69 6E 65 73 73 ] @ 0x00

// MONKEY.RSC holds all of Super Kof's graphics and level maps, shared by both builds
// (EMONKEY.EXE, EGA, and CMONKEY.EXE, CGA). The file has no directory: the game reads each
// block at an offset hard-coded in the EXE. This pattern walks the blocks in file order and
// asserts each boundary those offsets imply. The layout is the one scripts/rsc-dump decodes;
// the source of each fact is the rebuild in src/pascal (MONKEY.INC, M1..M5.INC).
//
// Graphics are EGA planar, 4 bits per pixel: plane p holds bit p of each pixel's colour
// (default EGA palette), and in every byte the most significant bit is the leftmost pixel.
// The CGA build converts them to CGA when it loads them.

import std.io;
import std.mem;
import std.sys;

// The first 27 bytes: the text, ended by 1Ah (the DOS end-of-file mark, so TYPE MONKEY.RSC
// stops there). The game never reads it.
struct Header {
    char text[26];
    u8 eof_mark;
    std::assert(eof_mark == 0x1A, "header must end with 1Ah");
};

// A 16x16 bitmap: four 32-byte planes, each 2 bytes x 16 rows. Used for the digit font and
// for tile frames.
struct Bitmap16 {
    u8 plane0[32];
    u8 plane1[32];
    u8 plane2[32];
    u8 plane3[32];
} [[single_color]];

// A masked image: a projectile or a sprite frame (the game's TImgDesc, read by spr_ReadImage).
// The mask comes first: a 1 bit draws the pixel, a 0 bit leaves the background.
struct Image {
    u16 width_bytes [[comment("8 pixels per byte")]];
    u16 rows;
    u8 mask[width_bytes * rows];
    u8 plane0[width_bytes * rows];
    u8 plane1[width_bytes * rows];
    u8 plane2[width_bytes * rows];
    u8 plane3[width_bytes * rows];
} [[format("format_image")]];

fn format_image(ref Image image) {
    return std::format("{} x {} px", image.width_bytes * 8, image.rows);
};

// One entry of spr_Table: a frame count, then that many images (frames are 1-based in the game).
struct Sprite {
    u8 frame_count;
    Image frames[frame_count];
} [[format("format_sprite")]];

fn format_sprite(ref Sprite sprite) {
    return std::format("{} frame(s)", sprite.frame_count);
};

// One tile of a tile set (the game's TTile): 1 to 4 animation frames, then the tile's
// collision class (coll_AddMapBlocksAround makes classes 1, 4 and 5 solid blocks).
struct Tile {
    u8 frame_count;
    std::assert(frame_count >= 1 && frame_count <= 4, "a tile has 1 to 4 frames");
    Bitmap16 frames[frame_count];
    u8 collision_class;
} [[format("format_tile")]];

fn format_tile(ref Tile tile) {
    return std::format("{} frame(s), class {}", tile.frame_count, tile.collision_class);
};

// A tile set (tile_LoadSet): a tile count, then the tiles. Map cells index it from 0.
struct TileSet {
    u8 tile_count;
    Tile tiles[tile_count];
} [[format("format_tileset")]];

fn format_tileset(ref TileSet set) {
    return std::format("{} tiles", set.tile_count);
};

// A full-screen picture: four planes of 24 bytes x 160 rows (192 x 160 pixels), $3C00 bytes,
// cached in vid_PictureBuffer by scr_LoadPicture.
struct Picture {
    u8 plane0[0xF00];
    u8 plane1[0xF00];
    u8 plane2[0xF00];
    u8 plane3[0xF00];
} [[single_color]];

// One column of a level map: 10 rows, top first, each a 0-based index into the level's tile set.
struct MapColumn {
    u8 rows[10];
} [[single_color]];

// A level map (map_LoadLevelMap): the width in 16-pixel columns, then the cells column by column.
struct LevelMap {
    u16 width [[comment("columns of 16 pixels")]];
    MapColumn columns[width];
} [[format("format_map")]];

fn format_map(ref LevelMap map) {
    return std::format("{} columns", map.width);
};

// The whole file. The offsets asserted below are the ones the EXE hard-codes:
// tile_LevelSetOffset (DGROUP 005a), map_LevelMapOffset (DGROUP 000a) and the picture offsets.
struct MonkeyRsc {
    Header header;

    // The HUD digits 0..9 (hud_DigitFont).
    Bitmap16 digit_font[10];
    std::assert($ == 0x51B, "the projectile images start at 0x51b");

    // spr_ProjectileImages[0..5].
    Image projectiles[6];
    std::assert($ == 0x6C3, "the sprites start at 0x6c3");

    // spr_Table[0..32]. Some of them: 0 the red monkey (follower), 8 a boulder, 0xe a penguin,
    // 0xf a bird, 0x10 the items (the frame is the item), 0x15 an octopus, 0x1a the green dragon
    // (the level-20 boss), 0x1f frames 7 and 8 tree trunks. Entries 0x21..0x2b are made at
    // start-up as recoloured copies and are not in the file.
    Sprite sprites[33];
    std::assert($ == 0x108E4, "the first tile set starts at 0x108e4");

    // The six tile sets, in file order, named by the levels that use them (tile_LevelSetOffset).
    // When the level-1 set loads, the game appends recoloured copies of tiles 1..0x1c at
    // 0x1d and 0x39 (tile_MakeRecolouredCopies): those copies are not in the file.
    TileSet tileset_levels_2_to_4;
    std::assert($ == 0x12CC3, "the levels 5-8 tile set starts at 0x12cc3");
    TileSet tileset_levels_5_to_8;
    std::assert($ == 0x14D1C, "the levels 9-12 tile set starts at 0x14d1c");
    TileSet tileset_levels_9_to_12;
    std::assert($ == 0x15CC3, "the level-1 tile set starts at 0x15cc3");
    TileSet tileset_level_1;
    std::assert($ == 0x16B7E, "the levels 13-16 tile set starts at 0x16b7e");
    TileSet tileset_levels_13_to_16;
    std::assert($ == 0x188C9, "the levels 17-20 tile set starts at 0x188c9");
    TileSet tileset_levels_17_to_20;
    std::assert($ == 0x1A630, "the pictures start at 0x1a630");

    // The four pictures (scr_ShowHelp, the world map between levels, the title, the ending).
    Picture help_screen;
    Picture world_map;
    Picture title_screen;
    Picture victory_screen;
    std::assert($ == 0x29630, "the level-1 map starts at 0x29630");

    // The 20 level maps, level 1 (the lobby) first.
    LevelMap levels[20];
    std::assert($ == std::mem::size(), "the last level map ends the file");
};

MonkeyRsc monkey_rsc @ 0x00;
