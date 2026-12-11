{ Super Kof (BUG Multisystem, 1991): the main program's shared part, included by EMONKEY.PAS (the EGA
  build) and CMONKEY.PAS (the CGA build, which defines CGA). Segment 1000 (CODE_0) of either EXE.

  Layout: this file holds the shared declarations (types, typed constants, variables and a forward
  declaration for every top-level routine); the routines themselves live in M1..M5.INC in address
  order. Pascal emits code in source order, so the include order IS the segment layout. Nested
  routines are written inside their parent (they take the parent's frame as a hidden link word).
  Every array's index base and every variable's type was decided by the original's code (evidence
  addresses in the comments and in docs/rebuild/main-agents/); several differ from Ghidra's guesses.
  Sources: docs/reading/EMONKEY.records.md, docs/census/EMONKEY.game-decomp-plates.c, the asm. }
{$A+,S-}
{$IFDEF CGA}
uses Crt, Cga, Dos, Kbd, Sound, Rsc;
{$ELSE}
uses Crt, Dos, Ega, Kbd, Sound, Rsc;
{$ENDIF}

const
  KIND_DOOR = 0; KIND_ITEM = 1; KIND_PLAYER = 2; KIND_UNUSED_3 = 3; KIND_DYING = 4;
  KIND_PLAYER_DEAD = 5; KIND_BOUNCE_BLOCK = 6; KIND_HOMING_MISSILE = 7; KIND_SLOW_WALKER = 8;
  KIND_CHASE_HOPPER = 9; KIND_PING_PONG_FIXTURE = 10; KIND_GROWING_FIXTURE = 11;
  KIND_BOUNCING_BALL = 12; KIND_HOPPER = 13; KIND_BOMBER = 14; KIND_BOMB = 15;
  KIND_FAST_WALKER = 16; KIND_PATROLLER = 17; KIND_CEILING_DROPPER = 18; KIND_HOMING_FLYER = 19;
  KIND_BOUNCING_BLOB = 20; KIND_BOSS_L8 = 21; KIND_BOSS_L8_SEGMENT = 22; KIND_BOSS_L12 = 23;
  KIND_BOSS_L12_RIDER = 24; KIND_FUSE = 25; KIND_BOSS_L20 = 26; KIND_BOSS_L16 = 27;
  KIND_BOUNCING_FLYER = 28;

  { scan codes (set 1) }
  SC_Q = 16; SC_P = 25; SC_ENTER = 28; SC_CTRL = 29; SC_S = 31; SC_M = 50; SC_SPACE = 57; SC_F1 = 59;
  SC_UP = 72; SC_LEFT = 75; SC_PAD5 = 76; SC_RIGHT = 77; SC_DOWN = 80;

  { sound events (evt_QueueSound) }
  SND_SHOT = 0; SND_LAND = 1; SND_HIT = 2; SND_STOMP = 3; SND_DYING = 4; SND_LOCKED = 5; SND_EXTRA_LIFE = 6;

  { items: frame of sprite $10 }
  ITEM_RING = 1; ITEM_FIREBALL = 2; ITEM_BOOTS = 3; ITEM_POTION = 4; ITEM_SCROLL = 5; ITEM_KEY = 6;
  ITEM_MONKEY = 7; ITEM_MONEY_BAG = 8; ITEM_DIAMOND = 9; ITEM_RUBY = 10; ITEM_CHEST = 11;

  { HUD item slots: hud_ItemFlags[Row * 3 + Col] }
  SLOT_FIREBALL = 0; SLOT_BOOTS = 1; SLOT_SCROLL = 2; SLOT_RING = 3; SLOT_KEY = 4; SLOT_MONKEY = 5;

  { door ids with a meaning of their own (the others index map_WarpTable) }
  DOOR_HIGH_SCORES = 3; DOOR_QUIT = 4; DOOR_NEEDS_KEY = 16; DOOR_NEEDS_MONKEY = 18;

type
  TPos = record X, Y: Integer; end;

  TImgDesc = record                       { one sprite frame: 4 planes interleaved }
    Data: Pointer;
    WidthBytes: Integer;                  { Integer: obj_ProbeGround adds it to X in 16 bits, compares signed }
    Rows: Integer;
  end;

  TSprite = record                        { frame is 1-based }
    Frame: array[1..13] of TImgDesc;
    FrameCount: Byte;
  end;

{$IFDEF CGA}
  TColourMap = array[0..15, 0..1] of Byte;  { [EGA colour, dither phase] -> CGA pixel value }
{$ENDIF}
  TTileFrame = array[0..127] of Byte;     { one tile frame: four 32-byte planes (CGA: converted in place) }
  TTile = record                          { 514 bytes; tile_Set is 0-based }
    case Byte of
      0: (Frame: array[0..3, 0..3, 1..32] of Byte;   { [frame, plane] rows: 0df2..0e18 (f*80h + k*20h) }
          FrameCount: Byte;
          Attribute: Byte);
      1: (Flat: array[0..3] of TTileFrame);          { [frame, plane*32 + byte]: 5b90..5bbf }
  end;

  TWarp = record
    Level: Byte;
    X, Y: Integer;
  end;

  TParallax = record                     { Pos: passed as a TPos to spr_DrawClipped }
    case Byte of
      0: (X, Y, BaseX: Integer;
          Sprite: Byte);
      1: (Pos: TPos);
  end;

  TShot = record                         { Pos: passed as a TPos to spr_DrawClipped }
    case Byte of
      0: (X, Y: Integer;
          Image: Byte;
          Dy, Dx: ShortInt);
      1: (Pos: TPos);
  end;

  TBlock = record
    Left, Top, Right, Bottom: Integer;
    Class_: Byte;
  end;

  TTrailSlot = record
    X, Y: Integer;
    Frame: Byte;
  end;

  THiScore = record
    Name: string[6];                      { CP862 Hebrew, visual order }
    Score: Longint;
  end;

  TObject = record                        { 19 bytes; Pos: passed as a TPos to spr_DrawClipped }
    case Byte of
      0: (X, Y: Integer;
          Aux, Hp, GroundBlock, Sprite, Frame: Byte;
          SavedDx, SavedDy, Dx, Dy: ShortInt;
          BaseY: Integer;
          Kind: ShortInt;                 { KIND_*; signed: obj_KindPoints[Kind] is CBW (1e9d) }
          Persistent: Boolean;
          CollClass, GroundClass: Byte);
      1: (Pos: TPos);
  end;

  TSceneActor = record                   { attract scene; Pos: passed as TPos to spr_DrawClipped (2b4e) }
    case Byte of
      0: (X, Y: Integer;
          Flag, Sprite, Frame: Byte;
          Dy, Dx: ShortInt);
      1: (Pos: TPos);
  end;

const
  { GLOBAL: EMONKEY 1a0e:0002 tile_CachedOffset }
  { GLOBAL: CMONKEY 19cb:0002 tile_CachedOffset }
  tile_CachedOffset: Longint = -1;
  { GLOBAL: EMONKEY 1a0e:0006 scr_CachedPicture }
  { GLOBAL: CMONKEY 19cb:0006 scr_CachedPicture }
  scr_CachedPicture: Longint = -1;
  { GLOBAL: EMONKEY 1a0e:000a map_LevelMapOffset }
  { GLOBAL: CMONKEY 19cb:000a map_LevelMapOffset }
  map_LevelMapOffset: array[1..20] of Longint = (
    $29630, $29858, $29B34, $2A09A, $2A81C, $2AC92,
    $2B2E8, $2B93E, $2B9F4, $2BE74, $2C416, $2C9AE,
    $2CAAA, $2D254, $2D9D6, $2DFE6, $2E100, $2E620,
    $2EC44, $2EF02);
  { GLOBAL: EMONKEY 1a0e:005a tile_LevelSetOffset }
  { GLOBAL: CMONKEY 19cb:005a tile_LevelSetOffset }
  tile_LevelSetOffset: array[1..20] of Longint = (
    $15CC3, $108E4, $108E4, $108E4, $12CC3, $12CC3,
    $12CC3, $12CC3, $14D1C, $14D1C, $14D1C, $14D1C,
    $16B7E, $16B7E, $16B7E, $16B7E, $188C9, $188C9,
    $188C9, $188C9);
  { GLOBAL: EMONKEY 1a0e:00aa hs_HebrewKeyMap }
  { GLOBAL: CMONKEY 19cb:00aa hs_HebrewKeyMap }
  hs_HebrewKeyMap: array[0..25] of Char = (        { 0-based, index Ord(C) - Ord('A'): 6f17 sub ax,41h; [di+00aa] }
    #$99, #$90, #$81, #$82, #$97, #$8B, #$92, #$89, #$8F, #$87, #$8C, #$8A, #$96,
    #$8E, #$8D, #$94, '/', #$98, #$83, #$80, #$85, #$84, '''', #$91, #$88, #$86);
    { A..Z -> CP862 Hebrew letters of the SI-1452 layout: A=shin B=nun C=bet D=gimel E=qof F=kaf G=ayin H=yod
      I=final nun J=het K=lamed L=final kaf M=tsadi N=mem O=final mem P=pe Q='/' R=resh S=dalet T=alef
      U=vav V=he W='''' X=samekh Y=tet Z=zayin }
  { GLOBAL: EMONKEY 1a0e:00c4 lvl_SpawnRateTable }
  { GLOBAL: CMONKEY 19cb:00c4 lvl_SpawnRateTable }
  lvl_SpawnRateTable: array[1..20] of Byte = (
    100, 30, 19, 18, 17, 16, 15, 100, 15, 15, 14, 100, 14, 14, 14, 100, 14, 14, 14, 100);
  { GLOBAL: EMONKEY 1a0e:00d8 scr_MapTrail }
  { GLOBAL: CMONKEY 19cb:00d8 scr_MapTrail }
  scr_MapTrail: array[2..16, 1..3] of Byte = (  { indexed by level 2..16 (1000:296c) }
    (2, 100, 1), (4, 85, 1), (6, 70, 1), (8, 60, 2), (9, 55, 2),
    (10, 50, 2), (11, 45, 2), (12, 40, 3), (14, 39, 3), (16, 38, 3),
    (18, 37, 3), (20, 37, 4), (23, 65, 5), (22, 90, 5), (19, 115, 5));
  { GLOBAL: EMONKEY 1a0e:0105 snd_Enabled }
  { GLOBAL: CMONKEY 19cb:0105 snd_Enabled }
  snd_Enabled: Boolean = True;
  { GLOBAL: EMONKEY 1a0e:0106 game_FollowerOn }
  { GLOBAL: CMONKEY 19cb:0106 game_FollowerOn }
  game_FollowerOn: Boolean = False;
  { GLOBAL: EMONKEY 1a0e:0108 obj_KindPoints }
  { GLOBAL: CMONKEY 19cb:0108 obj_KindPoints }
  obj_KindPoints: array[6..28] of Integer = (
    0, 0, 5, 25, 0, 0, 0, 5, 5, 1, 5, 0,
    5, 5, 0, 25, 0, 30, 0, 0, 40, 35, 5);
  { GLOBAL: EMONKEY 1a0e:0136 map_WarpTable }
  { GLOBAL: CMONKEY 19cb:0136 map_WarpTable }
  map_WarpTable: array[1..19] of TWarp = (
    (Level: 2; X: 10; Y: 108), (Level: 2; X: 10; Y: 108), (Level: 2; X: 10; Y: 108),
    (Level: 2; X: 10; Y: 108), (Level: 1; X: 44; Y: 108), (Level: 17; X: 10; Y: 108),
    (Level: 16; X: 47; Y: 108), (Level: 14; X: 25; Y: 108), (Level: 12; X: 40; Y: 108),
    (Level: 13; X: 60; Y: 92), (Level: 14; X: 287; Y: 108), (Level: 19; X: 9; Y: 124),
    (Level: 17; X: 77; Y: 108), (Level: 18; X: 153; Y: 124), (Level: 17; X: 133; Y: 108),
    (Level: 19; X: 61; Y: 60), (Level: 18; X: 303; Y: 124), (Level: 20; X: 15; Y: 124),
    (Level: 18; X: 303; Y: 28));
  { GLOBAL: EMONKEY 1a0e:0196 snd_TuneTitle }
  { GLOBAL: CMONKEY 19cb:0196 snd_TuneTitle }
  snd_TuneTitle: array[1..53] of TuneNote = (
    (Ticks: 3; Divisor: 2838), (Ticks: 3; Divisor: 2838), (Ticks: 3; Divisor: 2838),
    (Ticks: 3; Divisor: 2838), (Ticks: 3; Divisor: 2529), (Ticks: 3; Divisor: 2838),
    (Ticks: 3; Divisor: 3375), (Ticks: 3; Divisor: 3375), (Ticks: 3; Divisor: 3789),
    (Ticks: 3; Divisor: 4253), (Ticks: 3; Divisor: 3789), (Ticks: 3; Divisor: 4253),
    (Ticks: 3; Divisor: 3375), (Ticks: 3; Divisor: 4253), (Ticks: 3; Divisor: 5057),
    (Ticks: 3; Divisor: 5057), (Ticks: 3; Divisor: 4253), (Ticks: 3; Divisor: 4253),
    (Ticks: 3; Divisor: 4253), (Ticks: 3; Divisor: 3375), (Ticks: 3; Divisor: 2838),
    (Ticks: 3; Divisor: 2529), (Ticks: 3; Divisor: 2838), (Ticks: 3; Divisor: 3375),
    (Ticks: 6; Divisor: 2838), (Ticks: 15; Divisor: 3789), (Ticks: 3; Divisor: 0),
    (Ticks: 3; Divisor: 2838), (Ticks: 3; Divisor: 2838), (Ticks: 3; Divisor: 2838),
    (Ticks: 3; Divisor: 2838), (Ticks: 3; Divisor: 2529), (Ticks: 3; Divisor: 2838),
    (Ticks: 3; Divisor: 3375), (Ticks: 3; Divisor: 3375), (Ticks: 3; Divisor: 3789),
    (Ticks: 3; Divisor: 4253), (Ticks: 3; Divisor: 3789), (Ticks: 3; Divisor: 4253),
    (Ticks: 3; Divisor: 3375), (Ticks: 3; Divisor: 4253), (Ticks: 3; Divisor: 5057),
    (Ticks: 3; Divisor: 5057), (Ticks: 3; Divisor: 5677), (Ticks: 3; Divisor: 5677),
    (Ticks: 3; Divisor: 4253), (Ticks: 3; Divisor: 3375), (Ticks: 3; Divisor: 3789),
    (Ticks: 3; Divisor: 3186), (Ticks: 3; Divisor: 4506), (Ticks: 3; Divisor: 3789),
    (Ticks: 21; Divisor: 4253), (Ticks: 3; Divisor: 0));
  { GLOBAL: EMONKEY 1a0e:026a snd_TuneHighScore }
  { GLOBAL: CMONKEY 19cb:026a snd_TuneHighScore }
  snd_TuneHighScore: array[1..55] of TuneNote = (
    (Ticks: 6; Divisor: 5677), (Ticks: 2; Divisor: 5677), (Ticks: 6; Divisor: 5677),
    (Ticks: 2; Divisor: 6372), (Ticks: 6; Divisor: 6751), (Ticks: 2; Divisor: 5677),
    (Ticks: 6; Divisor: 4253), (Ticks: 2; Divisor: 3789), (Ticks: 6; Divisor: 3375),
    (Ticks: 2; Divisor: 3375), (Ticks: 6; Divisor: 3375), (Ticks: 2; Divisor: 3789),
    (Ticks: 8; Divisor: 4253), (Ticks: 6; Divisor: 4253), (Ticks: 2; Divisor: 4506),
    (Ticks: 6; Divisor: 5057), (Ticks: 2; Divisor: 5057), (Ticks: 6; Divisor: 5057),
    (Ticks: 2; Divisor: 4506), (Ticks: 6; Divisor: 4253), (Ticks: 2; Divisor: 4506),
    (Ticks: 6; Divisor: 4253), (Ticks: 2; Divisor: 5057), (Ticks: 6; Divisor: 5677),
    (Ticks: 2; Divisor: 5057), (Ticks: 6; Divisor: 5677), (Ticks: 2; Divisor: 6751),
    (Ticks: 8; Divisor: 5677), (Ticks: 6; Divisor: 5677), (Ticks: 2; Divisor: 5677),
    (Ticks: 6; Divisor: 5677), (Ticks: 2; Divisor: 5677), (Ticks: 6; Divisor: 5677),
    (Ticks: 2; Divisor: 6372), (Ticks: 6; Divisor: 6751), (Ticks: 2; Divisor: 5677),
    (Ticks: 6; Divisor: 4253), (Ticks: 2; Divisor: 3789), (Ticks: 6; Divisor: 3375),
    (Ticks: 2; Divisor: 3375), (Ticks: 6; Divisor: 3375), (Ticks: 2; Divisor: 3789),
    (Ticks: 8; Divisor: 4253), (Ticks: 8; Divisor: 4253), (Ticks: 8; Divisor: 3789),
    (Ticks: 8; Divisor: 3789), (Ticks: 8; Divisor: 4253), (Ticks: 8; Divisor: 4506),
    (Ticks: 4; Divisor: 4253), (Ticks: 2; Divisor: 5677), (Ticks: 2; Divisor: 5677),
    (Ticks: 2; Divisor: 5677), (Ticks: 2; Divisor: 6751), (Ticks: 2; Divisor: 5677),
    (Ticks: 16; Divisor: 4253));
  { GLOBAL: EMONKEY 1a0e:0346 snd_TuneVictory }
  { GLOBAL: CMONKEY 19cb:0346 snd_TuneVictory }
  snd_TuneVictory: array[1..62] of TuneNote = (
    (Ticks: 4; Divisor: 6751), (Ticks: 4; Divisor: 5677), (Ticks: 6; Divisor: 5677),
    (Ticks: 2; Divisor: 5677), (Ticks: 4; Divisor: 6372), (Ticks: 4; Divisor: 5057),
    (Ticks: 6; Divisor: 5057), (Ticks: 2; Divisor: 5057), (Ticks: 2; Divisor: 4506),
    (Ticks: 2; Divisor: 4506), (Ticks: 4; Divisor: 4506), (Ticks: 4; Divisor: 5057),
    (Ticks: 4; Divisor: 4506), (Ticks: 4; Divisor: 4253), (Ticks: 4; Divisor: 3789),
    (Ticks: 8; Divisor: 3375), (Ticks: 4; Divisor: 6751), (Ticks: 4; Divisor: 5677),
    (Ticks: 6; Divisor: 5677), (Ticks: 2; Divisor: 5677), (Ticks: 4; Divisor: 6372),
    (Ticks: 4; Divisor: 5057), (Ticks: 6; Divisor: 5057), (Ticks: 2; Divisor: 5057),
    (Ticks: 2; Divisor: 4506), (Ticks: 2; Divisor: 4506), (Ticks: 4; Divisor: 4506),
    (Ticks: 4; Divisor: 5057), (Ticks: 4; Divisor: 4506), (Ticks: 4; Divisor: 3789),
    (Ticks: 4; Divisor: 4253), (Ticks: 8; Divisor: 4253), (Ticks: 4; Divisor: 3375),
    (Ticks: 4; Divisor: 4253), (Ticks: 4; Divisor: 5677), (Ticks: 4; Divisor: 6751),
    (Ticks: 4; Divisor: 6372), (Ticks: 4; Divisor: 3789), (Ticks: 8; Divisor: 3789),
    (Ticks: 2; Divisor: 4506), (Ticks: 2; Divisor: 4506), (Ticks: 4; Divisor: 4506),
    (Ticks: 4; Divisor: 5057), (Ticks: 4; Divisor: 4506), (Ticks: 4; Divisor: 4253),
    (Ticks: 4; Divisor: 3789), (Ticks: 8; Divisor: 3375), (Ticks: 4; Divisor: 3375),
    (Ticks: 4; Divisor: 4253), (Ticks: 4; Divisor: 5677), (Ticks: 4; Divisor: 6751),
    (Ticks: 4; Divisor: 6372), (Ticks: 4; Divisor: 3789), (Ticks: 8; Divisor: 3789),
    (Ticks: 2; Divisor: 4506), (Ticks: 2; Divisor: 4506), (Ticks: 4; Divisor: 4506),
    (Ticks: 4; Divisor: 5057), (Ticks: 4; Divisor: 4506), (Ticks: 4; Divisor: 3789),
    (Ticks: 4; Divisor: 4253), (Ticks: 8; Divisor: 4253));

{$IFDEF CGA}
const
  { Four colour maps, one per picture/tile-set palette: for each 16-colour EGA index, the 2-bit CGA value
    for each dither phase. The game assigns one to vid_ColourMap before converting a picture or tile set. }
  { GLOBAL: CMONKEY 19cb:043e vid_ColourMaps }
  vid_ColourMaps: array[0..3] of TColourMap = (
    ((0, 0), (1, 1), (0, 1), (3, 1), (2, 1), (2, 2), (2, 2), (3, 3),
     (0, 1), (1, 3), (2, 3), (3, 1), (2, 1), (3, 2), (3, 3), (3, 3)),
    ((0, 0), (0, 1), (0, 1), (3, 1), (2, 1), (2, 2), (2, 2), (3, 3),
     (0, 0), (1, 1), (2, 3), (3, 1), (2, 1), (3, 2), (3, 3), (3, 3)),
    ((0, 0), (2, 2), (2, 2), (2, 2), (2, 2), (2, 2), (2, 2), (3, 3),
     (0, 0), (1, 3), (1, 1), (3, 1), (2, 1), (3, 2), (3, 3), (3, 3)),
    ((0, 0), (0, 0), (0, 0), (0, 0), (1, 1), (0, 0), (0, 0), (2, 2),
     (0, 0), (0, 0), (0, 0), (0, 0), (1, 1), (0, 0), (0, 0), (3, 3)));
{$ENDIF}

var
  { GLOBAL: EMONKEY 1a0e:056a hs_File }
  { GLOBAL: CMONKEY 19cb:05ea hs_File }
  hs_File: file;
  { GLOBAL: EMONKEY 1a0e:05ea tile_Set }
  { GLOBAL: CMONKEY 19cb:066a tile_Set }
  tile_Set: array[0..84] of TTile;
{$IFNDEF CGA}
  { GLOBAL: EMONKEY 1a0e:b094 tile_VramOffset }
  tile_VramOffset: array[0..84, 0..3] of Word;  { EGA: where each tile frame sits in video memory }
{$ENDIF}
  { GLOBAL: EMONKEY 1a0e:b33c map_Tiles }
  { GLOBAL: CMONKEY 19cb:b114 map_Tiles }
  map_Tiles: array[0..200, 0..9] of Byte;
  { GLOBAL: EMONKEY 1a0e:bb16 spr_ProjectileImages }
  { GLOBAL: CMONKEY 19cb:b8ee spr_ProjectileImages }
  spr_ProjectileImages: array[0..5] of TImgDesc;
  { GLOBAL: EMONKEY 1a0e:bb46 p1_CompanionPos }
  { GLOBAL: CMONKEY 19cb:b91e p1_CompanionPos }
  p1_CompanionPos: TPos;
  { GLOBAL: EMONKEY 1a0e:bb4a g_objects }
  { GLOBAL: CMONKEY 19cb:b922 g_objects }
  g_objects: array[0..15] of TObject;
  { GLOBAL: EMONKEY 1a0e:bc7a map_ParallaxLayers }
  { GLOBAL: CMONKEY 19cb:ba52 map_ParallaxLayers }
  map_ParallaxLayers: array[1..5] of TParallax;
  { GLOBAL: EMONKEY 1a0e:bc9e obj_Projectiles }
  { GLOBAL: CMONKEY 19cb:ba76 obj_Projectiles }
  obj_Projectiles: array[1..5] of TShot;
  { GLOBAL: EMONKEY 1a0e:bcc2 spr_Table }
  { GLOBAL: CMONKEY 19cb:ba9a spr_Table }
  spr_Table: array[0..43] of TSprite;
  { GLOBAL: EMONKEY 1a0e:cece coll_Blocks }
  { GLOBAL: CMONKEY 19cb:cca6 coll_Blocks }
  coll_Blocks: array[1..40] of TBlock;
  { GLOBAL: EMONKEY 1a0e:d036 p1_TrailSlots }
  { GLOBAL: CMONKEY 19cb:ce0e p1_TrailSlots }
  p1_TrailSlots: array[1..2] of TTrailSlot;
  { GLOBAL: EMONKEY 1a0e:d040 hs_Table }
  { GLOBAL: CMONKEY 19cb:ce18 hs_Table }
  hs_Table: array[1..8] of THiScore;
  { GLOBAL: EMONKEY 1a0e:d098 hud_DigitFont }
  { GLOBAL: CMONKEY 19cb:ce70 hud_DigitFont }
  hud_DigitFont: array[0..9, 1..4, 1..32] of Byte;
  { GLOBAL: EMONKEY 1a0e:d598 game_EntryX }
  { GLOBAL: CMONKEY 19cb:d370 game_EntryX }
  game_EntryX: Word;
  { GLOBAL: EMONKEY 1a0e:d59a game_EntryY }
  { GLOBAL: CMONKEY 19cb:d372 game_EntryY }
  game_EntryY: Word;
  { GLOBAL: EMONKEY 1a0e:d59c lvl_MapWidth }
  { GLOBAL: CMONKEY 19cb:d374 lvl_MapWidth }
  lvl_MapWidth: Integer;
  { GLOBAL: EMONKEY 1a0e:d59e tile_BlitColumn }
  tile_BlitColumn: Word;  { CGA: declared but never referenced (unit Cga has its own); keeps the layout }
  { GLOBAL: EMONKEY 1a0e:d5a0 tile_BlitY }
  tile_BlitY: Word;       { CGA: as tile_BlitColumn }
  { GLOBAL: EMONKEY 1a0e:d5a2 Unused_d5a2 }
  Unused_d5a2: Word;  { never referenced }
  { GLOBAL: EMONKEY 1a0e:d5a4 Unused_d5a4 }
  Unused_d5a4: Word;  { never referenced }
  { GLOBAL: EMONKEY 1a0e:d5a6 game_ScrollX }
  { GLOBAL: CMONKEY 19cb:d37e game_ScrollX }
  game_ScrollX: Integer;
{$IFNDEF CGA}
  { GLOBAL: EMONKEY 1a0e:d5a8 tile_BlitPageBase }
  tile_BlitPageBase: Word;
  { GLOBAL: EMONKEY 1a0e:d5aa tile_BlitSource }
  tile_BlitSource: Word;
{$ENDIF}
  { GLOBAL: EMONKEY 1a0e:d5ac game_FrameCounter }
  { GLOBAL: CMONKEY 19cb:d380 game_FrameCounter }
  game_FrameCounter: Word;
  { GLOBAL: EMONKEY 1a0e:d5ae game_EndCountdown }
  { GLOBAL: CMONKEY 19cb:d382 game_EndCountdown }
  game_EndCountdown: Byte;
  { GLOBAL: EMONKEY 1a0e:d5af p1_InvincibleTimer }
  { GLOBAL: CMONKEY 19cb:d383 p1_InvincibleTimer }
  p1_InvincibleTimer: Byte;
  { GLOBAL: EMONKEY 1a0e:d5b0 p1_SuperJumpTimer }
  { GLOBAL: CMONKEY 19cb:d384 p1_SuperJumpTimer }
  p1_SuperJumpTimer: Byte;
  { GLOBAL: EMONKEY 1a0e:d5b1 obj_ProjectileCount }
  { GLOBAL: CMONKEY 19cb:d385 obj_ProjectileCount }
  obj_ProjectileCount: Byte;
  { GLOBAL: EMONKEY 1a0e:d5b2 tile_LastIndex }
  { GLOBAL: CMONKEY 19cb:d386 tile_LastIndex }
  tile_LastIndex: Byte;
  { GLOBAL: EMONKEY 1a0e:d5b3 coll_BlockCount }
  { GLOBAL: CMONKEY 19cb:d387 coll_BlockCount }
  coll_BlockCount: Byte;
  { GLOBAL: EMONKEY 1a0e:d5b4 game_LastKey }
  { GLOBAL: CMONKEY 19cb:d388 game_LastKey }
  game_LastKey: Byte;
  { GLOBAL: EMONKEY 1a0e:d5b5 obj_Count }
  { GLOBAL: CMONKEY 19cb:d389 obj_Count }
  obj_Count: Byte;
  { GLOBAL: EMONKEY 1a0e:d5b6 evt_QueueCount }
  { GLOBAL: CMONKEY 19cb:d38a evt_QueueCount }
  evt_QueueCount: Byte;
  { GLOBAL: EMONKEY 1a0e:d5b7 map_ParallaxCount }
  { GLOBAL: CMONKEY 19cb:d38b map_ParallaxCount }
  map_ParallaxCount: Byte;
  { GLOBAL: EMONKEY 1a0e:d5b8 game_EntryMode }
  { GLOBAL: CMONKEY 19cb:d38c game_EntryMode }
  game_EntryMode: Byte;
  { GLOBAL: EMONKEY 1a0e:d5b9 game_Lives }
  { GLOBAL: CMONKEY 19cb:d38d game_Lives }
  game_Lives: Byte;
  { GLOBAL: EMONKEY 1a0e:d5ba game_EntryFrame }
  { GLOBAL: CMONKEY 19cb:d38e game_EntryFrame }
  game_EntryFrame: Byte;
  { GLOBAL: EMONKEY 1a0e:d5bb lvl_SpawnRate }
  { GLOBAL: CMONKEY 19cb:d38f lvl_SpawnRate }
  lvl_SpawnRate: Byte;
  { GLOBAL: EMONKEY 1a0e:d5bc game_UnusedFlag }
  { GLOBAL: CMONKEY 19cb:d390 game_UnusedFlag }
  game_UnusedFlag: Byte;
  { GLOBAL: EMONKEY 1a0e:d5bd p1_TrailSlot }
  { GLOBAL: CMONKEY 19cb:d391 p1_TrailSlot }
  p1_TrailSlot: Byte;
  { GLOBAL: EMONKEY 1a0e:d5be game_LoopIndex }
  { GLOBAL: CMONKEY 19cb:d392 game_LoopIndex }
  game_LoopIndex: Byte;
{$IFDEF CGA}
  { GLOBAL: CMONKEY 19cb:d393 game_LoopIndex2 }
  game_LoopIndex2: Byte;                        { the statement part's inner loop (7607..7638) }
{$ENDIF}
  { GLOBAL: EMONKEY 1a0e:d5bf game_Level }
  { GLOBAL: CMONKEY 19cb:d394 game_Level }
  game_Level: Byte;
  { GLOBAL: EMONKEY 1a0e:d5c0 evt_Queue }
  { GLOBAL: CMONKEY 19cb:d396 evt_Queue }
  evt_Queue: array[1..4] of Byte;
  { GLOBAL: EMONKEY 1a0e:d5c4 game_HelpRequest }
  { GLOBAL: CMONKEY 19cb:d39a game_HelpRequest }
  game_HelpRequest: Byte;
  { GLOBAL: EMONKEY 1a0e:d5c5 game_ScoreChanged }
  { GLOBAL: CMONKEY 19cb:d39b game_ScoreChanged }
  game_ScoreChanged: Byte;
  { GLOBAL: EMONKEY 1a0e:d5c6 game_ScrollInNext }
  { GLOBAL: CMONKEY 19cb:d39c game_ScrollInNext }
  game_ScrollInNext: Byte;
  { GLOBAL: EMONKEY 1a0e:d5c8 game_Score }
  { GLOBAL: CMONKEY 19cb:d39e game_Score }
  game_Score: Longint;
  { GLOBAL: EMONKEY 1a0e:d5cc game_NextLifeScore }
  { GLOBAL: CMONKEY 19cb:d3a2 game_NextLifeScore }
  game_NextLifeScore: Longint;
  { GLOBAL: EMONKEY 1a0e:d5d0 lvl_PresentFlags }
  { GLOBAL: CMONKEY 19cb:d3a6 lvl_PresentFlags }
  lvl_PresentFlags: array[1..85] of Boolean;
  { GLOBAL: EMONKEY 1a0e:d626 hud_ItemFlags }
  { GLOBAL: CMONKEY 19cb:d3fc hud_ItemFlags }
  hud_ItemFlags: array[0..5] of Boolean;
  { GLOBAL: EMONKEY 1a0e:d62c game_LastBiosTick }
  { GLOBAL: CMONKEY 19cb:d402 game_LastBiosTick }
  game_LastBiosTick: Byte;
{$IFDEF CGA}
  { GLOBAL: CMONKEY 19cb:d404 vid_ColourMap }
  vid_ColourMap: TColourMap;                    { the current one of vid_ColourMaps }
{$ENDIF}
  { GLOBAL: EMONKEY 1a0e:d62e vid_PictureBuffer }
  { GLOBAL: CMONKEY 19cb:d424 vid_PictureBuffer }
  vid_PictureBuffer: Pointer;
{$IFDEF CGA}
  { GLOBAL: CMONKEY 19cb:d428 p1_CompanionPhase }
  p1_CompanionPhase: Byte;  { 0/1: the companion's animation frame, flipped per draw (EGA: the draw page) }
{$ENDIF}

{ Each forward is labelled with its EMONKEY entry, as "1000:xxxx"; a routine only the CGA build has is labelled
  with its CMONKEY entry, as "C 1000:xxxx". }

{ --- M1 --- }
{ 1000:0000 } procedure spr_DrawClipped(var Desc: TImgDesc; var Pos: TPos); far; forward;
{ 1000:0118 } procedure obj_MoveXCollide(var Obj: TObject); far; forward;
{ 1000:0354 } procedure obj_MoveYCollide(var Obj: TObject); far; forward;
{ 1000:05dd } procedure obj_ProbeGround(var Obj: TObject); far; forward;
{ 1000:06ad } procedure spr_MakeRecolouredCopy(SrcSprite, Sel0, Sel1, Sel2, Sel3: Byte; var Dst: TSprite); far; forward;
{$IFNDEF CGA}
{ 1000:087b } procedure vid_ScrollInPlayfield; forward;
{$ENDIF}
{ 1000:0924 } procedure game_QuitToDos; forward;
{$IFDEF CGA}
{ C 1000:0809 } procedure SpeakerSweep(Start, Stop: Word; Step: Integer); forward;
{$ENDIF}
{ 1000:0958 } procedure hud_DrawScore; forward;
{ 1000:0a6b } procedure hud_RefillEnergyBar; forward;
{ 1000:0b17 } procedure hud_DrainEnergyBar(Amount: Byte); forward;
{ 1000:0b74 } procedure hud_ClearItemBox; forward;
{ 1000:0bb3 } procedure hud_AddItem(Frame, Col, Row: Byte); forward;
{ 1000:0ccb } procedure hud_EraseItemOnPage(Col, Row, Page: Byte); forward;
{ 1000:0d56 } procedure tile_MakeRecolouredCopies(DstTile, SrcTile, Count, Sel0, Sel1, Sel2, Sel3: Byte); forward;
{ 1000:0edb } procedure obj_Spawn(X, Y: Integer; Frame, Sprite, Kind, Hp: Byte); forward;
{ 1000:101e } procedure lvl_AddParallaxLayer(BaseX, Y: Integer; Sprite: Byte); forward;
{ 1000:1062 } procedure tile_DrawLeftHalfAtRightEdge(Y: Word; Tile, Frame: Byte); forward;
{ 1000:1127 } procedure tile_DrawRightHalfAtLeftEdge(Y: Word; Tile, Frame: Byte); forward;
{ 1000:11ee } procedure tile_Draw(Col, Y: Word; Tile, Frame: Byte); forward;
{ 1000:1321 } procedure map_PatchLevel8AfterBoss; forward;
{ 1000:133f } procedure map_DrawPlayfield; forward;

{ --- M2 --- }
{ 1000:1519 } procedure evt_Beep(Divisor, DurationMs: Word); forward;
{ 1000:1542 } procedure evt_PlaySoundEffect(Effect: Byte); forward;
{ 1000:1611 } procedure evt_QueueSound(Event: Byte); forward;
{ 1000:1631 } procedure coll_BuildObjectBlocks; forward;
{ 1000:1743 } procedure coll_AddMapBlocksAround(ObjIdx: Byte); forward;
{ 1000:199f } function coll_FindTouchedEnemyOrItem: Byte; forward;
{ 1000:1a62 } function coll_FindDoorAtPlayer: Byte; forward;
{ 1000:1b52 } procedure p1_DrawCompanion; forward;
{ 1000:1c24 } procedure lvl_EnterDoor(ObjIdx: Byte); forward;
{ 1000:1da5 } function coll_PlayerTouchesDeadly: Boolean; forward;
{ 1000:1e5b } procedure obj_HitAndScore(ObjIdx, Dmg: Byte); forward;
{ 1000:1f06 } procedure p1_DrainEnergy(Amount: Byte); forward;
{ 1000:1f25 } procedure obj_UpdateProjectiles; forward;
{ 1000:25b7 } procedure obj_TrySpawnRandomEnemy; forward;

{ --- M3 --- }
{ 1000:28cf } procedure map_LoadLevelMap; forward;
{$IFDEF CGA}
{ C 1000:247b } function vid_PackCgaPixels(P0, P1, P2, P3: Word; Phase: Byte): Word; forward;
{ C 1000:26e1 } procedure vid_ConvertPicture(var Picture: Pointer); forward;
{$ENDIF}
{ 1000:2938 } procedure scr_DrawMapTrail; forward;
{ 1000:29ea } procedure scr_LoadPicture(Offset: Longint); forward;
{ 1000:2dc8 } procedure attract_RunTitleLoop; forward;
{ 1000:318b } procedure scr_ShowPictureWaitKey(Offset: Longint; ShowTrail: Boolean); forward;
{ 1000:3210 } procedure scr_ShowHelp; forward;
{ 1000:3230 } procedure scr_ShowVictory; forward;
{ 1000:32a8 } procedure vid_DrawText16(Col, Row, FontSet: Byte; Text: string); forward;
{ 1000:347c } procedure hs_ShowTable(Highlight: Byte); forward;
{ 1000:35c3 } procedure hud_SetLives(Lives: Byte); forward;
{ 1000:366c } procedure p1_ResetFollowerTrail; forward;

{ --- M4 --- }
{ 1000:369a } procedure game_PlayRoom; forward;

{ --- M5 --- }
{$IFDEF CGA}
{ C 1000:5813 } procedure tile_ConvertFrame(var Frame: TTileFrame); forward;
{ C 1000:58a9 } procedure tile_ConvertTile(var Tile: Byte); forward;
{$ELSE}
{ 1000:5af8 } procedure tile_UploadToVram; forward;
{$ENDIF}
{ 1000:5bfd } procedure tile_LoadSet(Offset: Longint); forward;
{ 1000:5dab } procedure lvl_SetupLevel; forward;
{ 1000:6d02 } procedure hud_LoseLife; forward;
{ 1000:6e30 } procedure spr_LoadGraphics; forward;
{ 1000:6f00 } function hs_LatinToHebrew(C: Char): Char; forward;
{ 1000:6fc1 } procedure hs_EnterName(Rank: Byte); forward;
{$IFDEF CGA}
{ C 1000:6ffe } procedure spr_ConvertImage(var Desc: TImgDesc); forward;
{ C 1000:729b } procedure spr_MaskColours(var Desc: TImgDesc); forward;
{ C 1000:7322 } procedure hud_ConvertDigitFont; forward;
{$ENDIF}
{ 1000:72af } procedure hud_DrawScreenLayout; forward;

{$I M1.INC}
{$I M2.INC}
{$I M3.INC}
{$I M4.INC}
{$I M5.INC}
