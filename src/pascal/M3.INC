{ M3: EMONKEY 1000:28cf..3699, CMONKEY 1000:2412..33fc. Included by MONKEY.INC, shared by EMONKEY.PAS and
  CMONKEY.PAS ($DEFINE CGA). }

{ FUNCTION: EMONKEY 1000:28cf map_LoadLevelMap }
{ FUNCTION: CMONKEY 1000:2412 map_LoadLevelMap }
procedure map_LoadLevelMap;
var
  Unused: Word;                         { never referenced: SUB SP,2 }
begin
  FillChar(map_Tiles, SizeOf(map_Tiles), 0);
  Rsc.Read(lvl_MapWidth, map_LevelMapOffset[game_Level], 2);
  Rsc.Read(map_Tiles, map_LevelMapOffset[game_Level] + 2, 10 * lvl_MapWidth);
end;

{$IFDEF CGA}
{ FUNCTION: CMONKEY 1000:247b vid_PackCgaPixels }
function vid_PackCgaPixels(P0, P1, P2, P3: Word; Phase: Byte): Word;
{ Eight pixels of one EGA picture byte, given as its four plane bytes, as one CGA word (four 2-bit pixels
  per byte, high byte first on screen). Each pixel's 4-bit colour picks a CGA value from vid_ColourMap;
  Phase and its opposite alternate along the row, so two neighbouring pixels can dither a colour. }
var
  Other: Byte;
begin
  P1 := P1 shl 1;
  P2 := P2 shl 2;
  P3 := P3 shl 3;
  Other := 1 - Phase;

  vid_PackCgaPixels :=
    (vid_ColourMap[((P0 and $01) + (P1 and $02) + (P2 and $04) + (P3 and $08)), Phase] and 3) +
    (vid_ColourMap[((P0 and $02) + (P1 and $04) + (P2 and $08) + (P3 and $10)) shr 1, Other] and 3) shl 2 +
    (vid_ColourMap[((P0 and $04) + (P1 and $08) + (P2 and $10) + (P3 and $20)) shr 2, Phase] and 3) shl 4 +
    (vid_ColourMap[((P0 and $08) + (P1 and $10) + (P2 and $20) + (P3 and $40)) shr 3, Other] and 3) shl 6 +
    (vid_ColourMap[((P0 and $10) + (P1 and $20) + (P2 and $40) + (P3 and $80)) shr 4, Phase] and 3) shl 8 +
    (vid_ColourMap[((P0 and $20) + (P1 and $40) + (P2 and $80) + (P3 and $100)) shr 5, Other] and 3) shl 10 +
    (vid_ColourMap[((P0 and $40) + (P1 and $80) + (P2 and $100) + (P3 and $200)) shr 6, Phase] and 3) shl 12 +
    (vid_ColourMap[((P0 and $80) + (P1 and $100) + (P2 and $200) + (P3 and $400)) shr 7, Other] and 3) shl 14;
end;

{ FUNCTION: CMONKEY 1000:26e1 vid_ConvertPicture }
procedure vid_ConvertPicture(var Picture: Pointer);
{ Replaces a 24x160-byte, four-plane EGA picture (planes $F00 bytes apart) by its CGA conversion, $3C00
  bytes, in a new heap block; the dither phase flips every 24 source bytes, so on every row. }
var
  Converted: Pointer;
  Unused: Word;
  I, Dst: Integer;
  Pixels: Word;
begin
  GetMem(Converted, $3C00);
  Dst := 0;

  for I := 0 to $EFF do
  begin
    Pixels := vid_PackCgaPixels(PByteArr(Picture)^[I], PByteArr(Picture)^[I + $F00], PByteArr(Picture)^[I + $1E00],
      PByteArr(Picture)^[I + $2D00], I div 24 mod 2);
    PByteArr(Converted)^[Dst + 1] := Lo(Pixels);
    PByteArr(Converted)^[Dst] := Hi(Pixels);
    Inc(Dst, 2);
  end;

  FreeMem(Picture, $3C00);
  Picture := Converted;
end;
{$ENDIF}

{ FUNCTION: EMONKEY 1000:2938 scr_DrawMapTrail }
{ FUNCTION: CMONKEY 1000:27bd scr_DrawMapTrail }
procedure scr_DrawMapTrail;
{$IFDEF CGA}
var
  I: Byte;
begin
  for I := 2 to game_Level do
    with spr_Table[31].Frame[scr_MapTrail[I, 3]] do
      Cga.PutImage(scr_MapTrail[I, 1], scr_MapTrail[I, 2], WidthBytes, Rows,
        Ofs(PByteArr(Data)^[WidthBytes * Rows * 2]), Seg(PByteArr(Data)^[WidthBytes * Rows * 2]));

  Delay(300);
  Kbd.Flush;
end;
{$ELSE}
var
  I: Byte;
begin
  Ega.SetDrawPage(Ega.ShownPage);

  for I := 2 to game_Level do
    with spr_Table[31].Frame[scr_MapTrail[I, 3]] do
      Ega.PutSpriteMasked(scr_MapTrail[I, 1], scr_MapTrail[I, 2], 0, 0, WidthBytes, Rows, WidthBytes, Rows, Data);
end;
{$ENDIF}

{ FUNCTION: EMONKEY 1000:29ea scr_LoadPicture }
{ FUNCTION: CMONKEY 1000:288a scr_LoadPicture }
procedure scr_LoadPicture(Offset: Longint);
begin
  if scr_CachedPicture <> Offset then
  begin
    Rsc.Read(vid_PictureBuffer^, Offset, $3C00);
{$IFDEF CGA}
    vid_ConvertPicture(vid_PictureBuffer);
{$ENDIF}
    scr_CachedPicture := Offset;
  end;
end;

procedure attract_RunTitleLoop;
var
{$IFDEF CGA}
  Unused: Word;                         { CGA: SUB SP,5Ch; never referenced }
{$ENDIF}
  { One 90-byte frame block (SUB SP,5Ah at 2dcb): R[1..4] indexed from -63h+9k (2af1), the movers from
    -36h+9k with k = 0..2 (2bb6), so they are two arrays of one record; TP does not fold N + 5. }
  Scene: record
    Walkers: array[1..4] of TSceneActor;
    Movers: array[0..2] of TSceneActor;
    Spare: TSceneActor;                 { R[8]: never touched }
    EdgeLeft, EdgeRight: TSceneActor;   { sprite 31 frames 7 / 8 }
  end;

  { FUNCTION: EMONKEY 1000:2a24 attract_DrawSceneFrame }
  { FUNCTION: CMONKEY 1000:28cc attract_DrawSceneFrame }
  procedure attract_DrawSceneFrame(WalkerCount, Selected: Byte);
  begin
{$IFNDEF CGA}
    Ega.SetDrawPage(1 - Ega.DrawPage);
{$ENDIF}

    repeat
    until Abs(Mem[$40:$6C] - game_LastBiosTick) >= 2;

    game_LastBiosTick := Mem[$40:$6C];

    g_objects[1].X := Scene.Walkers[1].X;
    g_objects[1].Y := Scene.Walkers[1].Y;
    g_objects[1].Frame := Scene.Walkers[1].Frame;
    g_objects[1].Sprite := Scene.Walkers[1].Sprite;

{$IFDEF CGA}
    Cga.PutPicture(Ofs(vid_PictureBuffer^), Seg(vid_PictureBuffer^));
{$ELSE}
    Ega.PutPlanes(2, 16, 0, 0, 24, 160, 24, 160, vid_PictureBuffer^, TScreen(vid_PictureBuffer^)[$F00],
      TScreen(vid_PictureBuffer^)[$1E00], TScreen(vid_PictureBuffer^)[$2D00]);
{$ENDIF}

    while WalkerCount > 0 do
    begin
      with Scene.Walkers[WalkerCount] do
      begin
        if WalkerCount = Selected then
        begin
          spr_DrawClipped(spr_Table[31].Frame[7], Scene.EdgeLeft.Pos);
          spr_DrawClipped(spr_Table[31].Frame[8], Scene.EdgeRight.Pos);
        end;

        spr_DrawClipped(spr_Table[Sprite].Frame[Frame], Pos);

        if (Sprite = 1) or (Sprite = $29) then
          p1_DrawCompanion;
      end;

      Dec(WalkerCount);
    end;

    if Selected = 0 then
    begin
      spr_DrawClipped(spr_Table[31].Frame[7], Scene.EdgeLeft.Pos);
      spr_DrawClipped(spr_Table[31].Frame[8], Scene.EdgeRight.Pos);
    end;

    for WalkerCount := 0 to 2 do
      with Scene.Movers[WalkerCount] do
      begin
        spr_DrawClipped(spr_Table[Sprite].Frame[Frame], Pos);

        if X < 1 then
          Dx := 1
        else if X > 22 then
          Dx := -1;

        if Y < 10 then
          Dy := 4
        else if Y >= 70 then
          Dy := -4;

        X := X + Dx;
        Y := Y + Dy;

        if Dx > 0 then
        begin
          if Frame = 1 then
          begin
            Frame := 2;
            Flag := 1;
          end
          else if Frame = 2 then
          begin
            if Flag = 1 then
              Frame := 3
            else
              Frame := 1;
          end
          else if Frame = 3 then
          begin
            Frame := 2;
            Flag := 0;
          end
          else
            Frame := 1;
        end
        else
        begin
          if Frame = 4 then
          begin
            Frame := 5;
            Flag := 1;
          end
          else if Frame = 5 then
          begin
            if Flag = 1 then
              Frame := 6
            else
              Frame := 4;
          end
          else if Frame = 6 then
          begin
            Frame := 5;
            Flag := 0;
          end
          else
            Frame := 4;
        end;
      end;

{$IFDEF CGA}
    Cga.ShowPlayfield;
{$ELSE}
    Ega.ShowPage(Ega.DrawPage);
{$ENDIF}
  end;

  { FUNCTION: EMONKEY 1000:2d58 attract_StepWalkerLeft }
  { FUNCTION: CMONKEY 1000:2bb2 attract_StepWalkerLeft }
  procedure attract_StepWalkerLeft;
  begin
    if Scene.Walkers[2].Frame = 1 then
    begin
      Scene.Walkers[2].Frame := 2;
      Scene.Walkers[2].Flag := 1;
      Dec(Scene.Walkers[2].X);
    end
    else if Scene.Walkers[2].Frame = 3 then
    begin
      Scene.Walkers[2].Frame := 2;
      Scene.Walkers[2].Flag := 0;
    end
    else if Scene.Walkers[2].Flag = 0 then
    begin
      Scene.Walkers[2].Frame := 1;
      Inc(Scene.Walkers[2].X);
    end
    else
      Scene.Walkers[2].Frame := 3;

    Dec(Scene.Walkers[2].X);
  end;

{ FUNCTION: EMONKEY 1000:2dc8 attract_RunTitleLoop }
{ FUNCTION: CMONKEY 1000:2c22 attract_RunTitleLoop }
begin
{$IFDEF CGA}
  vid_ColourMap := vid_ColourMaps[0];
  scr_LoadPicture($21E30);
  Cga.SetPalette(1);
{$ELSE}
  Ega.SetDrawPage(1);
  Ega.ShowPage(0);
  scr_LoadPicture($21E30);
  Ega.PutPlanes(2, 16, 0, 0, 24, 160, 24, 160, vid_PictureBuffer^, TScreen(vid_PictureBuffer^)[$F00],
    TScreen(vid_PictureBuffer^)[$1E00], TScreen(vid_PictureBuffer^)[$2D00]);
  vid_ScrollInPlayfield;
{$ENDIF}

  Kbd.Flush;
  game_ScrollX := 0;

  repeat
    Scene.EdgeLeft.X := 0;
    Scene.EdgeLeft.Y := $5D;
    Scene.EdgeRight.X := $16;
    Scene.EdgeRight.Y := $5D;

    Scene.Movers[0].X := 0;
    Scene.Movers[0].Y := 0;
    Scene.Movers[0].Sprite := 3;
    Scene.Movers[0].Frame := 1;
    Scene.Movers[1].X := 12;
    Scene.Movers[1].Y := 70;
    Scene.Movers[1].Sprite := $2A;
    Scene.Movers[1].Frame := 1;
    Scene.Movers[1].Dx := 1;
    Scene.Movers[2].X := 23;
    Scene.Movers[2].Y := 35;
    Scene.Movers[2].Sprite := $2B;
    Scene.Movers[2].Frame := 1;
    Scene.Movers[2].Dy := 4;

    { scene 1: the player walks right }
    Scene.Walkers[1].X := -2;
    Scene.Walkers[1].Y := 111;
    Scene.Walkers[1].Sprite := 1;
    Scene.Walkers[1].Frame := 1;

    while not Kbd.KeyPressed and (Scene.Walkers[1].X <= 26) do
    begin
      attract_DrawSceneFrame(1, 0);
      Scene.Walkers[1].Frame := 3 - Scene.Walkers[1].Frame;
      Inc(Scene.Walkers[1].X);
    end;

    { scene 2: the player runs left, chased }
    Scene.Walkers[1].Frame := 5;
    Scene.Walkers[1].Y := 130;
    Scene.Walkers[2].X := 27;
    Scene.Walkers[2].Y := 130;
    Scene.Walkers[2].Sprite := 14;
    Scene.Walkers[2].Frame := 3;

    while not Kbd.KeyPressed and (Scene.Walkers[2].X >= -2) do
    begin
      attract_DrawSceneFrame(2, $FF);
      Scene.Walkers[1].Frame := 11 - Scene.Walkers[1].Frame;
      Scene.Walkers[2].Frame := 7 - Scene.Walkers[2].Frame;
      Dec(Scene.Walkers[1].X, 2);
      Dec(Scene.Walkers[2].X);
    end;

    { scene 3: the player hops right }
    Scene.Walkers[1].X := -2;
    Scene.Walkers[1].Frame := 3;
    Scene.Walkers[1].Y := 110;
    Scene.Walkers[1].Dy := -8;
    Scene.Walkers[2].X := -2;
    Scene.Walkers[2].Frame := 1;

    while not Kbd.KeyPressed and (Scene.Walkers[1].X <= 26) do
    begin
      attract_DrawSceneFrame(2, $FF);
      Scene.Walkers[2].Frame := 3 - Scene.Walkers[2].Frame;
      Inc(Scene.Walkers[1].Y, Scene.Walkers[1].Dy);
      Inc(Scene.Walkers[1].Dy, 2);

      if Scene.Walkers[1].Dy > 8 then
        Scene.Walkers[1].Dy := -8;

      if Scene.Walkers[1].Dy < 0 then
        Scene.Walkers[1].Frame := 3
      else
        Scene.Walkers[1].Frame := 4;

      Inc(Scene.Walkers[1].X);
      Inc(Scene.Walkers[2].X);
    end;

    { scene 4: the player runs left, chased by three }
    Scene.Walkers[1].X := 25;
    Scene.Walkers[1].Frame := 5;
    Scene.Walkers[1].Y := 130;
    Scene.Walkers[2].X := 26;
    Scene.Walkers[2].Frame := 2;
    Scene.Walkers[2].Sprite := $23;
    Scene.Walkers[2].Y := 100;
    Scene.Walkers[3].X := 28;
    Scene.Walkers[3].Frame := 2;
    Scene.Walkers[4].Sprite := $13;
    Scene.Walkers[3].Y := 130;
    Scene.Walkers[4].X := 30;
    Scene.Walkers[4].Frame := 1;
    Scene.Walkers[3].Sprite := 10;
    Scene.Walkers[4].Y := 100;

    while not Kbd.KeyPressed and (Scene.Walkers[4].X >= -2) do
    begin
      attract_DrawSceneFrame(4, $FF);
      Scene.Walkers[1].Frame := 11 - Scene.Walkers[1].Frame;
      Dec(Scene.Walkers[1].X, 2);
      Dec(Scene.Walkers[2].X);
      Dec(Scene.Walkers[3].X);
      Dec(Scene.Walkers[4].X);
    end;

    { scene 5: reversal, the flashing player chases them right }
    Scene.Walkers[1].X := -7;
    Scene.Walkers[1].Frame := 1;
    Scene.Walkers[1].Sprite := $29;
    Scene.Walkers[2].X := -6;
    Scene.Walkers[2].Frame := 1;
    Scene.Walkers[3].X := -4;
    Scene.Walkers[3].Frame := 1;
    Scene.Walkers[4].X := -2;
    Scene.Walkers[4].Frame := 2;

    while not Kbd.KeyPressed and (Scene.Walkers[1].X <= 26) do
    begin
      attract_DrawSceneFrame(4, $FF);
      Scene.Walkers[1].Sprite := $2A - Scene.Walkers[1].Sprite;
      Scene.Walkers[1].Frame := 3 - Scene.Walkers[1].Frame;
      Inc(Scene.Walkers[1].X);
      Inc(Scene.Walkers[2].X, 2);
      Inc(Scene.Walkers[3].X, 2);
      Inc(Scene.Walkers[4].X, 2);
    end;

    { scene 6: the player runs left, a walker drifts left }
    Scene.Walkers[1].X := 26;
    Scene.Walkers[1].Frame := 5;
    Scene.Walkers[1].Sprite := 1;
    Scene.Walkers[2].X := 27;
    Scene.Walkers[2].Frame := 1;
    Scene.Walkers[2].Flag := 0;
    Scene.Walkers[2].Sprite := $1A;
    Scene.Walkers[2].Y := 80;

    while not Kbd.KeyPressed and (Scene.Walkers[2].X >= -10) do
    begin
      attract_DrawSceneFrame(2, $FF);
      Scene.Walkers[1].Frame := 11 - Scene.Walkers[1].Frame;
      attract_StepWalkerLeft;
      Dec(Scene.Walkers[1].X, 2);
    end;

    { scene 7: the player walks right with a companion }
    Scene.Walkers[1].Frame := 1;
    Scene.Walkers[1].Y := 111;
    Scene.Walkers[1].X := -2;
    Scene.Walkers[2].Sprite := 0;
    Scene.Walkers[2].Frame := 1;
    Scene.Walkers[2].Y := 114;
    Scene.Walkers[2].X := -5;

    while not Kbd.KeyPressed and (Scene.Walkers[2].X <= 26) do
    begin
      attract_DrawSceneFrame(2, 0);
      Scene.Walkers[1].Frame := 3 - Scene.Walkers[1].Frame;
      Scene.Walkers[2].Frame := 3 - Scene.Walkers[1].Frame;
      Inc(Scene.Walkers[1].X);
      Inc(Scene.Walkers[2].X);
    end;

    { scene 8: the player walks left }
    Scene.Walkers[1].X := 26;
    Scene.Walkers[1].Frame := 5;
    Scene.Walkers[1].Y := 130;

    while not Kbd.KeyPressed and (Scene.Walkers[1].X >= -2) do
    begin
      attract_DrawSceneFrame(1, $FF);
      Scene.Walkers[1].Frame := 11 - Scene.Walkers[1].Frame;
      Dec(Scene.Walkers[1].X);
    end;
  until Kbd.KeyPressed;

  game_LastKey := Kbd.ReadScan;
end;

{ FUNCTION: EMONKEY 1000:318b scr_ShowPictureWaitKey }
{ FUNCTION: CMONKEY 1000:2fa6 scr_ShowPictureWaitKey }
procedure scr_ShowPictureWaitKey(Offset: Longint; ShowTrail: Boolean);
{$IFDEF CGA}
var
  Unused: Word;                         { never referenced: SUB SP,2 }
begin
  scr_LoadPicture(Offset);
  Cga.SetPalette(0);
  Cga.PutImage(2, 16, 24, 160, Ofs(vid_PictureBuffer^), Seg(vid_PictureBuffer^));
  Kbd.Flush;

  if ShowTrail then
    scr_DrawMapTrail;

  game_LastKey := Kbd.ReadScan;
end;
{$ELSE}
var
  Unused: Word;                         { never referenced: SUB SP,2 }
begin
  Ega.ShowPage(0);
  Ega.SetDrawPage(1);
  scr_LoadPicture(Offset);
  Ega.PutPlanes(2, 16, 0, 0, 24, 160, 24, 160, vid_PictureBuffer^, TScreen(vid_PictureBuffer^)[$F00],
    TScreen(vid_PictureBuffer^)[$1E00], TScreen(vid_PictureBuffer^)[$2D00]);
  vid_ScrollInPlayfield;

  Kbd.Flush;

  if ShowTrail then
    scr_DrawMapTrail;

  game_LastKey := Kbd.ReadScan;
end;
{$ENDIF}

{ FUNCTION: EMONKEY 1000:3210 scr_ShowHelp }
{ FUNCTION: CMONKEY 1000:2ff6 scr_ShowHelp }
procedure scr_ShowHelp;
{$IFDEF CGA}
begin
  vid_ColourMap := vid_ColourMaps[3];
  scr_ShowPictureWaitKey($1A630, False);
  game_ScrollInNext := 1;

  { back to the palette of the level's tile set }
  if (tile_CachedOffset = $108E4) or (tile_CachedOffset = $14D1C) or (tile_CachedOffset = $15CC3) then
    Cga.SetPalette(1)
  else
    Cga.SetPalette(0);
end;
{$ELSE}
begin
  scr_ShowPictureWaitKey($1A630, False);
  game_ScrollInNext := 1;
  Ega.SetDrawPage(0);
end;
{$ENDIF}

{ FUNCTION: EMONKEY 1000:3230 scr_ShowVictory }
{ FUNCTION: CMONKEY 1000:3060 scr_ShowVictory }
procedure scr_ShowVictory;
{$IFDEF CGA}
begin
  vid_ColourMap := vid_ColourMaps[0];

  if snd_Enabled then
    Sound.PlayTune(snd_TuneVictory, 62, 0);

  scr_ShowPictureWaitKey($25A30, False);
  game_Level := 1;
end;
{$ELSE}
begin
  if snd_Enabled then
    Sound.PlayTune(snd_TuneVictory, 62, 0);

  scr_ShowPictureWaitKey($25A30, False);
  game_Level := 1;
  Ega.SetDrawPage(0);
end;
{$ENDIF}

{ FUNCTION: EMONKEY 1000:32a8 vid_DrawText16 }
{ FUNCTION: CMONKEY 1000:30e3 vid_DrawText16 }
procedure vid_DrawText16(Col, Row, FontSet: Byte; Text: string);
var
  I, Glyph: Byte;
begin
  for I := 1 to Length(Text) do
  begin
    if Text[I] in ['0'..'9'] then
    begin
      Glyph := Ord(Text[I]) - Ord('0');
{$IFDEF CGA}
      Cga.PutImage(Col * 2 + 2, Row * 16 + 16, 2, 16, Ofs(hud_DigitFont[Glyph]), Seg(hud_DigitFont[Glyph]));
{$ELSE}
      Ega.PutPlanes(Col * 2 + 2, Row * 16 + 16, 0, 0, 2, 16, 2, 16, hud_DigitFont[Glyph, 1],
        hud_DigitFont[Glyph, 2], hud_DigitFont[Glyph, 3], hud_DigitFont[Glyph, 4]);
{$ENDIF}
    end
    else
    begin
      if Text[I] in [#$80..#$9A] then
        Glyph := FontSet * 28 + Ord(Text[I]) - $80 + 2
      else
        Glyph := 0;

{$IFDEF CGA}
      Cga.PutImage(Col * 2 + 2, Row * 16 + 16, 2, 16, Ofs(tile_Set[Glyph]), Seg(tile_Set[Glyph]));
{$ELSE}
      Ega.PutPlanes(Col * 2 + 2, Row * 16 + 16, 0, 0, 2, 16, 2, 16, tile_Set[Glyph].Frame[0, 0],
        tile_Set[Glyph].Frame[0, 1], tile_Set[Glyph].Frame[0, 2], tile_Set[Glyph].Frame[0, 3]);
{$ENDIF}
    end;

    Inc(Col);
  end;
end;

{ FUNCTION: EMONKEY 1000:347c hs_ShowTable }
{ FUNCTION: CMONKEY 1000:323e hs_ShowTable }
procedure hs_ShowTable(Highlight: Byte);
var
  I: Byte;
  Line: string[14];
  Score: Longint;
begin
{$IFDEF CGA}
  Cga.FillRect(4, 16, 48, 160, $AA);
{$ELSE}
  Ega.SetDrawPage(1);
  Ega.ShowPage(0);
  Ega.FillRect(2, 16, 25, 175, 10);
{$ENDIF}

  vid_DrawText16(0, 0, 0, ' '#$8D#$89#$80#$89#$99#$84' '#$98#$94#$91' ');  { " ספר השיאים " }

  for I := 1 to 8 do
  begin
    Score := hs_Table[I].Score;

    if Score > 99999 then
      Score := 99999;

    Str(Score, Line);
    Line := Copy('00000', 1, 5 - Length(Line)) + Line;
    Line := hs_Table[I].Name + ' ' + Line;
    vid_DrawText16(0, I + 1, 2 - Ord(I <> Highlight), Line);
  end;

{$IFNDEF CGA}
  vid_ScrollInPlayfield;
{$ENDIF}
  game_LastKey := Kbd.ReadScan;
end;

{ FUNCTION: EMONKEY 1000:35c3 hud_SetLives }
{ FUNCTION: CMONKEY 1000:3374 hud_SetLives }
procedure hud_SetLives(Lives: Byte);
{$IFDEF CGA}
var
  I, Unused: Byte;
begin
  for I := 0 to Lives - 2 do
    Cga.PutImage(I * 2 + 28, 156, 2, 19, Ofs(TScreen(spr_Table[1].Frame[1].Data^)[$4C]),
      Seg(TScreen(spr_Table[1].Frame[1].Data^)[$4C]));

  game_Lives := Lives;
end;
{$ELSE}
var
  I, Pass: Byte;
begin
  for Pass := 0 to 1 do
  begin
    Ega.SetDrawPage(1 - Ega.DrawPage);

    for I := 0 to Lives - 2 do
      Ega.PutPlanes(I * 2 + 28, 156, 0, 0, 2, 19, 2, 19, TScreen(spr_Table[1].Frame[1].Data^)[$26],
        TScreen(spr_Table[1].Frame[1].Data^)[$4C], TScreen(spr_Table[1].Frame[1].Data^)[$72],
        TScreen(spr_Table[1].Frame[1].Data^)[$98]);
  end;

  game_Lives := Lives;
end;
{$ENDIF}

{ FUNCTION: EMONKEY 1000:366c p1_ResetFollowerTrail }
{ FUNCTION: CMONKEY 1000:33cf p1_ResetFollowerTrail }
procedure p1_ResetFollowerTrail;
begin
  p1_TrailSlot := 1;
  p1_TrailSlots[1].X := g_objects[1].X;
  p1_TrailSlots[1].Y := g_objects[1].Y;
  p1_TrailSlots[1].Frame := 1;
  p1_TrailSlots[2] := p1_TrailSlots[1];
end;
