{ M5: EMONKEY 1000:5af8..73d2, CMONKEY 1000:5813..73d0. Included by MONKEY.INC, shared by EMONKEY.PAS and
  CMONKEY.PAS ($DEFINE CGA). }

{$IFDEF CGA}
{ FUNCTION: CMONKEY 1000:5813 tile_ConvertFrame }
procedure tile_ConvertFrame(var Frame: TTileFrame);
{ A tile frame's four 32-byte EGA planes, replaced in place by its 64 bytes of CGA pixels (16x16 at 2 bits);
  the dither phase flips every two bytes, so on every row. }
var
  Dst, I: Integer;
  Plane: array[0..3, 0..31] of Byte;
  Pixels: Word;
begin
  Move(Frame, Plane, $80);
  Dst := 0;

  for I := 0 to 31 do
  begin
    Pixels := vid_PackCgaPixels(Plane[0, I], Plane[1, I], Plane[2, I], Plane[3, I],
      I div 2 mod 2);
    Frame[Dst + 1] := Lo(Pixels);
    Frame[Dst] := Hi(Pixels);
    Inc(Dst, 2);
  end;
end;

{ FUNCTION: CMONKEY 1000:58a9 tile_ConvertTile }
procedure tile_ConvertTile(var Tile: Byte);
{ The CGA build's counterpart of tile_UploadToVram (same place in the source): there is no tile memory to upload
  to, so each frame of the tile is converted to CGA pixels instead. Tile is a var parameter in the original too:
  tile_LoadSet passes its loop variable by address (lea di,[bp-1]). }
var
  FrameIdx: Byte;
begin
  for FrameIdx := 0 to tile_Set[Tile].FrameCount - 1 do
    tile_ConvertFrame(tile_Set[Tile].Flat[FrameIdx]);
end;
{$ELSE}
{ FUNCTION: EMONKEY 1000:5af8 tile_UploadToVram }
procedure tile_UploadToVram;
var
  Tile, FrameIdx, Plane, ByteIdx: Byte;
  Addr, VramOfs: Word;
begin
  VramOfs := $4000;

  for Tile := 0 to tile_LastIndex do
    for FrameIdx := 0 to tile_Set[Tile].FrameCount - 1 do begin
      tile_VramOffset[Tile, FrameIdx] := VramOfs;

      for Plane := 0 to 3 do begin
        Port[$3C4] := 2;
        Port[$3C5] := 1 shl Plane;

        Addr := VramOfs;

        for ByteIdx := 0 to 31 do begin
          Mem[$A000:Addr] := tile_Set[Tile].Flat[FrameIdx, Plane * 32 + ByteIdx];
          Inc(Addr);
        end;
      end;

      VramOfs := Addr;
    end;
end;
{$ENDIF}

{ FUNCTION: EMONKEY 1000:5bfd tile_LoadSet }
{ FUNCTION: CMONKEY 1000:590a tile_LoadSet }
procedure tile_LoadSet(Offset: Longint);
var
  I: Byte;
  Start: Longint;
begin
  if tile_CachedOffset <> Offset then begin
    tile_CachedOffset := Offset;
    Start := Offset;

    Rsc.Read(tile_LastIndex, Offset, 1);
    Dec(tile_LastIndex);
    Inc(Offset);

    for I := 0 to tile_LastIndex do begin
      Rsc.Read(tile_Set[I].FrameCount, Offset, 1);
      Inc(Offset);
      Rsc.Read(tile_Set[I].Frame, Offset, tile_Set[I].FrameCount * 128);
      Inc(Offset, tile_Set[I].FrameCount * 128);
      Rsc.Read(tile_Set[I].Attribute, Offset, 1);
      Inc(Offset);
    end;

    if Start = $15CC3 then begin
      tile_MakeRecolouredCopies($1D, 1, $1C, 3, 2, 1, 4);
      tile_MakeRecolouredCopies($39, 1, $1C, 1, 2, 1, 4);
{$IFDEF CGA}
      vid_ColourMap := vid_ColourMaps[2];
    end
    else if Start = $14D1C then
      vid_ColourMap := vid_ColourMaps[1]
    else
      vid_ColourMap := vid_ColourMaps[0];

    for I := 0 to tile_LastIndex do
      tile_ConvertTile(I);
{$ELSE}
    end;

    tile_UploadToVram;
{$ENDIF}
  end;
end;

procedure lvl_SetupLevel;
var
  Unused: Word;   { [bp-2]: allocated, never referenced }

  { FUNCTION: EMONKEY 1000:5d5c lvl_PlaceItemIfPresent }
  { FUNCTION: CMONKEY 1000:5ad5 lvl_PlaceItemIfPresent }
  procedure lvl_PlaceItemIfPresent(ItemId: Byte; X, Y: Integer; Frame: Byte);
  begin
    if lvl_PresentFlags[ItemId] then begin
      obj_Spawn(X, Y, Frame, $10, KIND_ITEM, 1);
      g_objects[obj_Count].Persistent := True;
      g_objects[obj_Count].Aux := ItemId;
    end;
  end;

{ FUNCTION: EMONKEY 1000:5dab lvl_SetupLevel }
{ FUNCTION: CMONKEY 1000:5b24 lvl_SetupLevel }
begin
  Sound.Stop;
  map_ParallaxCount := 0;
  g_objects[1].Dx := 0;
  g_objects[1].Dy := 0;
  obj_Count := 1;

  lvl_SpawnRate := lvl_SpawnRateTable[game_Level];
  tile_LoadSet(tile_LevelSetOffset[game_Level]);
  map_LoadLevelMap;

  case game_Level of
    1: begin
      obj_Spawn(64, 106, 1, 17, 0, 0);
      g_objects[obj_Count].Persistent := True;
      g_objects[obj_Count].Aux := 1;
      obj_Spawn(78, 106, 1, 17, 0, 0);
      g_objects[obj_Count].Persistent := True;
      g_objects[obj_Count].Aux := DOOR_HIGH_SCORES;
      obj_Spawn(94, 106, 1, 17, 0, 0);
      g_objects[obj_Count].Persistent := True;
      g_objects[obj_Count].Aux := DOOR_QUIT;
    end;
    2: begin
      obj_Spawn(10, 106, 1, 17, 0, 0);
      g_objects[obj_Count].Persistent := True;
      g_objects[obj_Count].Aux := 5;

      lvl_PlaceItemIfPresent(5, 20, 128, ITEM_FIREBALL);
      lvl_PlaceItemIfPresent(6, 57, 61, ITEM_MONEY_BAG);
    end;
    3: begin
      lvl_AddParallaxLayer(40, 20, 4);
      lvl_AddParallaxLayer(45, 10, 4);
      lvl_AddParallaxLayer(88, 20, 4);
      lvl_AddParallaxLayer(90, 10, 4);

      lvl_PlaceItemIfPresent(7, 73, 29, ITEM_MONEY_BAG);
      lvl_PlaceItemIfPresent(8, 131, 100, ITEM_MONEY_BAG);
      lvl_PlaceItemIfPresent(9, 215, 60, ITEM_DIAMOND);
      lvl_PlaceItemIfPresent(10, 267, 100, ITEM_MONEY_BAG);
    end;
    4: begin
      obj_Spawn(30, 80, 1, 6, 10, 0);
      g_objects[obj_Count].Persistent := True;
      obj_Spawn(132, 96, 1, 6, 10, 0);
      g_objects[obj_Count].Persistent := True;
      obj_Spawn(133, 96, 1, 6, 10, 0);
      g_objects[obj_Count].Persistent := True;
      obj_Spawn(134, 96, 1, 6, 10, 0);
      g_objects[obj_Count].Persistent := True;

      lvl_PlaceItemIfPresent(11, 21, 125, ITEM_SCROLL);
      lvl_PlaceItemIfPresent(12, 47, 125, ITEM_MONEY_BAG);
      lvl_PlaceItemIfPresent(13, 109, 109, ITEM_MONEY_BAG);
      lvl_PlaceItemIfPresent(14, 123, 125, ITEM_RING);
      lvl_PlaceItemIfPresent(15, 181, 125, ITEM_DIAMOND);
      lvl_PlaceItemIfPresent(16, 255, 125, ITEM_POTION);
      lvl_PlaceItemIfPresent(17, 297, 13, ITEM_DIAMOND);
    end;
    5: begin
      obj_Spawn(200, 80, 1, 13, 11, 0);
      g_objects[obj_Count].Persistent := True;
      g_objects[obj_Count].BaseY := 144;
      obj_Spawn(205, 80, 1, 13, 11, 0);
      g_objects[obj_Count].Persistent := True;
      g_objects[obj_Count].BaseY := 144;
      obj_Spawn(210, 80, 1, 13, 11, 0);
      g_objects[obj_Count].Persistent := True;
      g_objects[obj_Count].BaseY := 144;

      lvl_PlaceItemIfPresent(18, 49, 54, ITEM_DIAMOND);
      lvl_PlaceItemIfPresent(19, 87, 22, ITEM_MONEY_BAG);
      lvl_PlaceItemIfPresent(20, 167, 70, ITEM_DIAMOND);
      lvl_PlaceItemIfPresent(21, 202, 124, ITEM_RUBY);
      lvl_PlaceItemIfPresent(22, 141, 38, ITEM_MONEY_BAG);
    end;
    6: begin
      obj_Spawn(115, 80, 1, 13, 11, 0);
      g_objects[obj_Count].Persistent := True;
      g_objects[obj_Count].BaseY := 144;

      lvl_PlaceItemIfPresent(23, 25, 40, ITEM_DIAMOND);
      lvl_PlaceItemIfPresent(24, 55, 38, ITEM_MONEY_BAG);
      lvl_PlaceItemIfPresent(25, 171, 12, ITEM_SCROLL);
      lvl_PlaceItemIfPresent(26, 211, 12, ITEM_POTION);
      lvl_PlaceItemIfPresent(27, 285, 60, ITEM_RUBY);
      lvl_PlaceItemIfPresent(28, 305, 30, ITEM_DIAMOND);
    end;
    7: begin
      lvl_PlaceItemIfPresent(29, 27, 77, ITEM_MONEY_BAG);
      lvl_PlaceItemIfPresent(30, 71, 125, ITEM_RUBY);
      lvl_PlaceItemIfPresent(31, 127, 77, ITEM_RING);
      lvl_PlaceItemIfPresent(32, 179, 125, ITEM_DIAMOND);
      lvl_PlaceItemIfPresent(33, 255, 61, ITEM_SCROLL);
      lvl_PlaceItemIfPresent(34, 300, 13, ITEM_DIAMOND);
    end;
    8: begin
      if lvl_PresentFlags[1] then begin
        obj_Spawn(30, 100, 1, 22, 21, 10);
        g_objects[obj_Count].Persistent := True;
        obj_Spawn(30, 100, 1, 23, 22, 0);
        g_objects[obj_Count].Persistent := True;
        obj_Spawn(30, 100, 1, 23, 22, 0);
        g_objects[obj_Count].Persistent := True;
        obj_Spawn(30, 100, 1, 23, 22, 0);
        g_objects[obj_Count].Persistent := True;
        obj_Spawn(30, 100, 1, 23, 22, 0);
        g_objects[obj_Count].Persistent := True;
      end
      else
        map_PatchLevel8AfterBoss;
    end;
    9: begin
      lvl_PlaceItemIfPresent(35, 27, 101, ITEM_RUBY);
      lvl_PlaceItemIfPresent(36, 61, 61, ITEM_MONEY_BAG);
      lvl_PlaceItemIfPresent(37, 85, 125, ITEM_MONEY_BAG);
      lvl_PlaceItemIfPresent(38, 147, 77, ITEM_DIAMOND);
      lvl_PlaceItemIfPresent(39, 223, 45, ITEM_RUBY);
    end;
    10: begin
      obj_Spawn(85, 80, 1, 15, 17, 0);
      g_objects[obj_Count].Persistent := True;

      lvl_PlaceItemIfPresent(40, 21, 29, ITEM_DIAMOND);
      lvl_PlaceItemIfPresent(41, 103, 45, ITEM_MONEY_BAG);
      lvl_PlaceItemIfPresent(42, 111, 45, ITEM_SCROLL);
      lvl_PlaceItemIfPresent(43, 131, 45, ITEM_POTION);
      lvl_PlaceItemIfPresent(44, 147, 45, ITEM_RUBY);
      lvl_PlaceItemIfPresent(45, 189, 125, ITEM_MONEY_BAG);
      lvl_PlaceItemIfPresent(46, 187, 125, ITEM_MONEY_BAG);
    end;
    11: begin
      lvl_PlaceItemIfPresent(47, 33, 93, ITEM_MONEY_BAG);
      lvl_PlaceItemIfPresent(48, 19, 29, ITEM_RUBY);
      lvl_PlaceItemIfPresent(49, 75, 13, ITEM_DIAMOND);
      lvl_PlaceItemIfPresent(50, 105, 125, ITEM_RUBY);
      lvl_PlaceItemIfPresent(51, 219, 45, ITEM_MONEY_BAG);
      lvl_PlaceItemIfPresent(52, 263, 93, ITEM_DIAMOND);

      obj_Spawn(75, 16, 1, 21, 20, 3);
      g_objects[obj_Count].Persistent := True;
    end;
    12: begin
      if lvl_PresentFlags[2] then begin
        obj_Spawn(30, 85, 1, 24, 23, 15);
        g_objects[obj_Count].Persistent := True;
        obj_Spawn(30, 100, 1, 25, 24, 0);
        g_objects[obj_Count].Persistent := True;
      end;

      obj_Spawn(40, 106, 1, 17, 0, 0);
      g_objects[obj_Count].Persistent := True;
      g_objects[obj_Count].Aux := 8;
    end;
    13: begin
      obj_Spawn(56, 16, 1, 18, 18, 3);
      g_objects[obj_Count].Persistent := True;
      obj_Spawn(60, 16, 1, 18, 18, 3);
      g_objects[obj_Count].Persistent := True;
      obj_Spawn(64, 16, 1, 18, 18, 3);
      g_objects[obj_Count].Persistent := True;
      obj_Spawn(78, 16, 1, 21, 20, 3);
      g_objects[obj_Count].Persistent := True;
      obj_Spawn(60, 90, 1, 40, 0, 0);
      g_objects[obj_Count].Persistent := True;
      g_objects[obj_Count].Aux := 11;

      lvl_PlaceItemIfPresent(53, 100, 77, ITEM_POTION);
      lvl_PlaceItemIfPresent(54, 178, 93, ITEM_RUBY);
      lvl_PlaceItemIfPresent(55, 308, 125, ITEM_DIAMOND);
      lvl_PlaceItemIfPresent(56, 386, 109, ITEM_KEY);
      lvl_PlaceItemIfPresent(57, 11, 90, ITEM_RING);
    end;
    14: begin
      obj_Spawn(25, 106, 1, 40, 0, 0);
      g_objects[obj_Count].Persistent := True;
      g_objects[obj_Count].Aux := 9;
      obj_Spawn(287, 106, 1, 40, 0, 0);
      g_objects[obj_Count].Persistent := True;
      g_objects[obj_Count].Aux := 10;

      lvl_PlaceItemIfPresent(58, 65, 45, ITEM_MONEY_BAG);
      lvl_PlaceItemIfPresent(59, 113, 128, ITEM_RUBY);
      lvl_PlaceItemIfPresent(60, 205, 77, ITEM_SCROLL);
      lvl_PlaceItemIfPresent(61, 255, 77, ITEM_DIAMOND);
      lvl_PlaceItemIfPresent(62, 307, 125, ITEM_MONEY_BAG);
      lvl_PlaceItemIfPresent(63, 377, 29, ITEM_RUBY);
    end;
    15: begin
      lvl_PlaceItemIfPresent(64, 41, 25, ITEM_RUBY);
      lvl_PlaceItemIfPresent(65, 125, 0, ITEM_BOOTS);
      lvl_PlaceItemIfPresent(66, 208, 59, ITEM_DIAMOND);
      lvl_PlaceItemIfPresent(67, 256, 107, ITEM_MONEY_BAG);
    end;
    16: begin
      if lvl_PresentFlags[3] then begin
        obj_Spawn(22, 84, 1, 27, 27, 20);
        g_objects[obj_Count].Persistent := True;
      end;

      obj_Spawn(24, 112, 1, 8, 6, 0);
      g_objects[obj_Count].Persistent := True;
      obj_Spawn(25, 102, 1, 8, 6, 0);
      g_objects[obj_Count].Persistent := True;
      obj_Spawn(26, 112, 1, 8, 6, 0);
      g_objects[obj_Count].Persistent := True;
      obj_Spawn(47, 106, 1, 40, 0, 0);
      g_objects[obj_Count].Persistent := True;
      g_objects[obj_Count].Aux := 6;
    end;
    17: begin
      obj_Spawn(10, 106, 1, 17, 0, 0);
      g_objects[obj_Count].Persistent := True;
      g_objects[obj_Count].Aux := 7;
      obj_Spawn(77, 106, 1, 17, 0, 0);
      g_objects[obj_Count].Persistent := True;
      g_objects[obj_Count].Aux := 12;
      obj_Spawn(133, 106, 1, 17, 0, 0);
      g_objects[obj_Count].Persistent := True;
      g_objects[obj_Count].Aux := 14;

      lvl_PlaceItemIfPresent(68, 39, 107, ITEM_RUBY);
      lvl_PlaceItemIfPresent(69, 101, 107, ITEM_MONEY_BAG);
      lvl_PlaceItemIfPresent(70, 123, 43, ITEM_RUBY);
      lvl_PlaceItemIfPresent(71, 175, 110, ITEM_CHEST);
      lvl_PlaceItemIfPresent(72, 235, 27, ITEM_SCROLL);
    end;
    18: begin
      obj_Spawn(153, 122, 1, 17, 0, 0);
      g_objects[obj_Count].Persistent := True;
      g_objects[obj_Count].Aux := 15;
      obj_Spawn(303, 122, 1, 17, 0, 0);
      g_objects[obj_Count].Persistent := True;
      g_objects[obj_Count].Aux := DOOR_NEEDS_KEY;
      obj_Spawn(303, 42, 1, 17, 0, 0);
      g_objects[obj_Count].Persistent := True;
      g_objects[obj_Count].Aux := DOOR_NEEDS_MONKEY;

      lvl_PlaceItemIfPresent(73, 37, 75, ITEM_RUBY);
      lvl_PlaceItemIfPresent(74, 79, 59, ITEM_RING);
      lvl_PlaceItemIfPresent(75, 173, 27, ITEM_POTION);
      lvl_PlaceItemIfPresent(76, 243, 126, ITEM_CHEST);
      lvl_PlaceItemIfPresent(77, 255, 126, ITEM_CHEST);
      lvl_PlaceItemIfPresent(78, 261, 126, ITEM_CHEST);
    end;
    19: begin
      obj_Spawn(9, 122, 1, 17, 0, 0);
      g_objects[obj_Count].Persistent := True;
      g_objects[obj_Count].Aux := 13;
      obj_Spawn(61, 58, 1, 17, 0, 0);
      g_objects[obj_Count].Persistent := True;
      g_objects[obj_Count].Aux := 17;

      lvl_PlaceItemIfPresent(79, 7, 30, ITEM_BOOTS);
      lvl_PlaceItemIfPresent(80, 17, 126, ITEM_CHEST);
      lvl_PlaceItemIfPresent(81, 61, 128, ITEM_MONKEY);
      lvl_PlaceItemIfPresent(82, 85, 80, ITEM_RUBY);
      lvl_PlaceItemIfPresent(83, 107, 27, ITEM_DIAMOND);
      lvl_PlaceItemIfPresent(84, 113, 128, ITEM_MONEY_BAG);
    end;
    20: begin
      if lvl_PresentFlags[4] then begin
        obj_Spawn(65, 83, 1, 26, 26, 25);
        g_objects[obj_Count].Persistent := True;
        obj_Spawn(15, 122, 1, 17, 0, 0);
        g_objects[obj_Count].Persistent := True;
        g_objects[obj_Count].Aux := 19;
      end;
    end;
  end;
end;

{ FUNCTION: EMONKEY 1000:6d02 hud_LoseLife }
{ FUNCTION: CMONKEY 1000:6a7b hud_LoseLife }
procedure hud_LoseLife;
{$IFDEF CGA}
var
  Unused: Byte;
begin
  Dec(game_Lives);

  if game_Lives > 0 then
    Cga.FillRect((game_Lives - 1) * 4 + $38, 156, 4, 19, 0);
end;
{$ELSE}
var
  I: Byte;
begin
  Dec(game_Lives);

  if game_Lives > 0 then
    for I := 0 to 1 do begin
      Ega.SetDrawPage(1 - Ega.DrawPage);
      Ega.FillRect((game_Lives - 1) * 2 + 28, 156, (game_Lives - 1) * 2 + 29, 174, 0);
    end;
end;
{$ENDIF}

procedure spr_LoadGraphics;
var
  I: Byte;
  RscPos: Longint;      { MONKEY.RSC offset of the next record }
  Unused: Longint;   { [bp-0Ah]: allocated, never referenced }
  Sprite: Byte;

  { FUNCTION: EMONKEY 1000:6d5e spr_ReadImage }
  { FUNCTION: CMONKEY 1000:6ab0 spr_ReadImage }
  procedure spr_ReadImage(var Img: TImgDesc);
  begin
    Rsc.Read(Img.WidthBytes, RscPos, 2);
    Inc(RscPos, 2);
    Rsc.Read(Img.Rows, RscPos, 2);
    Inc(RscPos, 2);

    GetMem(Img.Data, Img.WidthBytes * Img.Rows * 5);
    Rsc.Read(Img.Data^, RscPos, Img.WidthBytes * Img.Rows * 5);
    Inc(RscPos, Img.WidthBytes * Img.Rows * 5);
  end;

{ FUNCTION: EMONKEY 1000:6e30 spr_LoadGraphics }
{ FUNCTION: CMONKEY 1000:6b82 spr_LoadGraphics }
begin
  Rsc.Read(hud_DigitFont, 27, 1280);

  RscPos := 1307;

  for I := 0 to 5 do
    spr_ReadImage(spr_ProjectileImages[I]);

  Sprite := 0;

  repeat
    Rsc.Read(spr_Table[Sprite].FrameCount, RscPos, 1);
    Inc(RscPos);

    for I := 1 to spr_Table[Sprite].FrameCount do
      spr_ReadImage(spr_Table[Sprite].Frame[I]);

    Inc(Sprite);
  until Sprite > 32;
end;

{ FUNCTION: EMONKEY 1000:6f00 hs_LatinToHebrew }
{ FUNCTION: CMONKEY 1000:6c52 hs_LatinToHebrew }
function hs_LatinToHebrew(C: Char): Char;
begin
  if (C >= 'A') and (C <= 'Z') then
    hs_LatinToHebrew := hs_HebrewKeyMap[Ord(C) - Ord('A')]
  else
    case C of
      ',': hs_LatinToHebrew := #$9A;   { tav }
      '.': hs_LatinToHebrew := #$95;   { final tsadi }
      '/': hs_LatinToHebrew := '.';
      ';': hs_LatinToHebrew := #$93;   { final pe }
      '`': hs_LatinToHebrew := ';';
    else
      hs_LatinToHebrew := C;
    end;
end;

{ FUNCTION: EMONKEY 1000:6fc1 hs_EnterName }
{ FUNCTION: CMONKEY 1000:6d13 hs_EnterName }
procedure hs_EnterName(Rank: Byte);
var
  Text: {$IFDEF CGA} string {$ELSE} string[8] {$ENDIF};  { CGA: a full 255-character string }
  Pos: Byte;
  Ch: Char;
  Written: Word;
begin
  if snd_Enabled then
    Sound.PlayTune(snd_TuneHighScore, 55, 0);

  if Rank < 8 then
    Move(hs_Table[Rank], hs_Table[Rank + 1], (8 - Rank) * 11);

  hs_Table[Rank].Score := game_Score;

{$IFDEF CGA}
  Cga.FillRect(4, 16, 48, 160, $55);
{$ELSE}
  Ega.ShowPage(0);
  Ega.SetDrawPage(1);
  Ega.FillRect(2, 16, 25, 175, 10);
{$ENDIF}

  vid_DrawText16(3, 1, 1, #$9A#$91#$90#$8B#$90);                         { nikhnasta (you entered) }
  vid_DrawText16(1, 2, 1, #$8D#$89#$80#$89#$99#$84' '#$98#$94#$91#$8C);   { la-sefer ha-si'im (the record book) }

  Str(hs_Table[Rank].Score, Text);
  Text := Copy('00000', 1, 5 - Length(Text)) + Text;

  if Length(Text) > 5 then
    Text := Copy(Text, 1, 5);

  vid_DrawText16(5, 3, 1, #$8D#$92);                                     { im (with) }
  vid_DrawText16(0, 4, 1, #$9A#$85#$83#$85#$97#$90' ' + Text);              { nekudot (points) }
  vid_DrawText16(5, 7, 1, #$8A#$8E#$99);                                 { shimkha (your name) }

{$IFNDEF CGA}
  vid_ScrollInPlayfield;
  Ega.SetDrawPage(0);
{$ENDIF}

  Text := '      ';
  Pos := 6;

  repeat
    vid_DrawText16(3, 8, 2, Text);
{$IFDEF CGA}
    Cga.FillRect(Pos * 4 + 16 - 4, 157, 4, 3, $FF);
{$ELSE}
    Ega.FillRect(Pos * 2 + 8 - 2, 157, Pos * 2 + 8 - 1, 159, 9);
{$ENDIF}

    game_LastKey := Kbd.ReadScan;

    if (game_LastKey = SC_LEFT) and (Pos > 1) then
      Dec(Pos)
    else if (game_LastKey = SC_RIGHT) and (Pos < 6) then
      Inc(Pos)
    else if game_LastKey = SC_ENTER then
      Pos := 7
    else begin
      Ch := hs_LatinToHebrew(UpCase(Kbd.ScanToAscii[game_LastKey]));

      if Ch in [' ', #$80..#$9A] then begin
        Text[Pos] := Ch;

        if Pos > 1 then
          Dec(Pos);
      end;
    end;
  until Pos = 7;

  hs_Table[Rank].Name := Text;

  Assign(hs_File, 'score.dat');
  {$I-} Rewrite(hs_File, 1); {$I+}
  if IOResult = 0 then begin
    BlockWrite(hs_File, hs_Table, 88, Written);
    System.Close(hs_File);
  end;

  hs_ShowTable(Rank);
end;

{$IFDEF CGA}
{ FUNCTION: CMONKEY 1000:6ffe spr_ConvertImage }
procedure spr_ConvertImage(var Desc: TImgDesc);
{ A sprite frame (one mask plane, then four colour planes, WidthBytes * Rows bytes each) replaced by its CGA
  form in a new heap block: the mask with each bit doubled and inverted (EGA mask: 1 = draw; the CGA mask is ANDed with
  the screen, so after inversion 1 = keep the background), then the colour
  pixels; the dither phase flips on every row. }
var
  NewData: Pointer;
  Unused, B: Byte;
  Size, I, Dst: Integer;
  Pixels: Word;
begin
  with Desc do
  begin
    Size := WidthBytes * Rows;
    GetMem(NewData, Size * 4);
    Dst := 0;

    for I := 0 to Size - 1 do
    begin
      B := PByteArr(Data)^[I];
      PByteArr(NewData)^[Dst + 1] := (B and 1) + (B and 1) shl 1 + (B and 2) shl 1 + (B and 2) shl 2 +
        (B and 4) shl 2 + (B and 4) shl 3 + (B and 8) shl 3 + (B and 8) shl 4;
      PByteArr(NewData)^[Dst] := (B and $10) shr 4 + (B and $10) shr 3 + (B and $20) shr 3 + (B and $20) shr 2 +
        (B and $40) shr 2 + (B and $40) shr 1 + (B and $80) shr 1 + (B and $80);
      PByteArr(NewData)^[Dst] := $FF - PByteArr(NewData)^[Dst];
      PByteArr(NewData)^[Dst + 1] := $FF - PByteArr(NewData)^[Dst + 1];
      Inc(Dst, 2);
    end;

    for I := 0 to Size - 1 do
    begin
      Pixels := vid_PackCgaPixels(PByteArr(Data)^[Size + I], PByteArr(Data)^[Size * 2 + I],
        PByteArr(Data)^[Size * 3 + I], PByteArr(Data)^[Size * 4 + I], I div WidthBytes mod 2);
      PByteArr(NewData)^[Dst + 1] := Lo(Pixels);
      PByteArr(NewData)^[Dst] := Hi(Pixels);
      Inc(Dst, 2);
    end;

    FreeMem(Data, Size * 5);
    Data := NewData;
  end;
end;

{ FUNCTION: CMONKEY 1000:729b spr_MaskColours }
procedure spr_MaskColours(var Desc: TImgDesc);
{ Clears the colour pixels of a converted sprite frame where its mask does not draw. }
var
  Size, I: Integer;
  Mask: Byte;
begin
  with Desc do
  begin
    Size := WidthBytes * Rows * 2;

    for I := 0 to Size - 1 do
    begin
      Mask := $FF - PByteArr(Desc.Data)^[I];
      PByteArr(Desc.Data)^[Size + I] := PByteArr(Desc.Data)^[Size + I] and Mask;
    end;
  end;
end;

{ FUNCTION: CMONKEY 1000:7322 hud_ConvertDigitFont }
procedure hud_ConvertDigitFont;
var
  I: Byte;
  Unused: Word;
begin
  vid_ColourMap := vid_ColourMaps[2];

  for I := 0 to 9 do
    tile_ConvertFrame(TTileFrame(hud_DigitFont[I]));
end;
{$ENDIF}

{ FUNCTION: EMONKEY 1000:72af hud_DrawScreenLayout }
{ FUNCTION: CMONKEY 1000:7362 hud_DrawScreenLayout }
procedure hud_DrawScreenLayout;
{$IFDEF CGA}
begin
  Cga.FillRect(0, 0, $50, $C8, $55);
  Cga.FillRect(3, 12, $4A, $A8, $AA);
  Cga.FillRect($38, $75, $14, $14, 0);
  Cga.FillRect($38, $9A, $14, $19, 0);
  hud_ClearItemBox;
end;
{$ELSE}
var
  I: Byte;
begin
  for I := 0 to 1 do begin
    Ega.SetDrawPage(I);
    Ega.ShowPage(1 - I);

    Ega.FillRect(0, 0, 39, 199, 7);
    Ega.FillRectPx(14, 14, 209, 177, 8);
    Ega.FillRectPx(222, 115, 305, 138, 8);
    Ega.FillRectPx(222, 154, 305, 176, 8);
    Ega.FillRectPx(222, 74, 305, 99, 8);
    Ega.FillRectPx(222, 14, 305, 58, 8);

    Ega.FillRect(28, 156, 37, 174, 0);
    Ega.FillRect(28, 117, 37, 136, 0);
    Ega.FillRect(28, 76, 37, 97, 0);
    Ega.FillRect(28, 16, 37, 56, 0);
  end;
end;
{$ENDIF}
