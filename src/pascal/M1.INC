{ M1: EMONKEY 1000:0000..1518, CMONKEY 1000:0000..108b. Included by MONKEY.INC, shared by EMONKEY.PAS and
  CMONKEY.PAS ($DEFINE CGA). }

type
{$IFDEF CGA}
  TScreen = array[0..65534] of Byte;  { as Ega.TScreen: unit Cga declares no byte view }
{$ENDIF}
  PByteArr = ^TScreen;  { M1: byte view of a sprite frame's data (Ega.TScreen is 0-based) }

{ FUNCTION: EMONKEY 1000:0000 spr_DrawClipped }
{ FUNCTION: CMONKEY 1000:0000 spr_DrawClipped }
procedure spr_DrawClipped(var Desc: TImgDesc; var Pos: TPos);
{$IFDEF CGA}
var
  DstX, DstY, Width, Height, Unused: Integer;  { Unused: the fifth word of sub sp,0Ah }
begin
  DstX := Pos.X + 2 - game_ScrollX;
  DstY := Pos.Y + 16;
  Width := Desc.WidthBytes;
  Height := Desc.Rows;

  { the CGA build draws a sprite only when its corner is on the playfield: no clipping }
  if (DstX < 0) or (DstX > $19) or (DstY < 0) or (DstY > $AF) then
    Exit;

  Cga.PutSpriteMasked(DstX, DstY, Width, Height, Ofs(Desc.Data^), Seg(Desc.Data^));
end;
{$ELSE}
var
  DstX, DstY, SrcX, SrcY, Width, Height, Size: Integer;
begin
  DstX := Pos.X + 2 - game_ScrollX;
  DstY := Pos.Y + 16;
  SrcX := 0;
  SrcY := 0;
  Width := Desc.WidthBytes;
  Height := Desc.Rows;
  Size := Width * Height;  { dead store in the original (0040-0046) }

  if (DstX + Width - 1 < 2) or (DstX > $19) or (DstY + Height - 1 < $10) or (DstY > $AF) then
    Exit;

  if DstX < 2 then
  begin
    Dec(Width, 2 - DstX);
    SrcX := 2 - DstX;
    DstX := 2;
  end;

  if DstX + Width > $19 then
    Width := $19 - DstX + 1;

  if DstY < $10 then
  begin
    Dec(Height, $10 - DstY);
    SrcY := $10 - DstY;
    DstY := $10;
  end;

  if DstY + Height > $AF then
    Height := $AF - DstY + 1;

  if (Width = 0) or (Height = 0) then
    Exit;

  Ega.PutSpriteMasked(DstX, DstY, SrcX, SrcY, Width, Height, Desc.WidthBytes, Desc.Rows, Desc.Data);
end;
{$ENDIF}

{ FUNCTION: EMONKEY 1000:0118 obj_MoveXCollide }
{ FUNCTION: CMONKEY 1000:0078 obj_MoveXCollide }
procedure obj_MoveXCollide(var Obj: TObject);
var
  I: Byte;
  RightEdge: Integer;
begin
  if Obj.Dx > 0 then
  begin
    RightEdge := spr_Table[Obj.Sprite].Frame[Obj.Frame].WidthBytes + Obj.X - 1;

    for I := 1 to coll_BlockCount do
      if (coll_Blocks[I].Class_ = 1) and (coll_Blocks[I].Left <= Obj.Dx + RightEdge) and
        (coll_Blocks[I].Left > RightEdge) and
        (coll_Blocks[I].Top <= spr_Table[Obj.Sprite].Frame[Obj.Frame].Rows + Obj.Y - 1) and
        (coll_Blocks[I].Bottom >= Obj.Y) then
        Obj.Dx := coll_Blocks[I].Left - RightEdge - 1;
  end
  else
  begin
    for I := 1 to coll_BlockCount do
      if (coll_Blocks[I].Class_ = 1) and (coll_Blocks[I].Right >= Obj.Dx + Obj.X) and
        (coll_Blocks[I].Right < Obj.X) and
        (coll_Blocks[I].Top <= spr_Table[Obj.Sprite].Frame[Obj.Frame].Rows + Obj.Y - 1) and
        (coll_Blocks[I].Bottom >= Obj.Y) then
        Obj.Dx := Obj.X - coll_Blocks[I].Right - 1;
  end;

  Obj.X := Obj.Dx + Obj.X;
end;

{ FUNCTION: EMONKEY 1000:0354 obj_MoveYCollide }
{ FUNCTION: CMONKEY 1000:02b4 obj_MoveYCollide }
procedure obj_MoveYCollide(var Obj: TObject);
var
  BottomEdge: Integer;
  I: Byte;
begin
  if Obj.Dy > 0 then
  begin
    BottomEdge := spr_Table[Obj.Sprite].Frame[1].Rows + Obj.Y - 1;

    for I := 1 to coll_BlockCount do
      if ((coll_Blocks[I].Class_ = 2) or (coll_Blocks[I].Class_ = 1) or (coll_Blocks[I].Class_ = 4)) and
        (coll_Blocks[I].Top <= Obj.Dy + BottomEdge) and (coll_Blocks[I].Top > BottomEdge) and
        (coll_Blocks[I].Left <= spr_Table[Obj.Sprite].Frame[Obj.Frame].WidthBytes + Obj.X - 1) and
        (coll_Blocks[I].Right >= Obj.X) then
        Obj.Dy := coll_Blocks[I].Top - BottomEdge - 1;
  end
  else
  begin
    if Obj.Dy + Obj.Y < -10 then
      Obj.Dy := -10 - Obj.Y;

    for I := 1 to coll_BlockCount do
      if ((coll_Blocks[I].Class_ = 1) or (coll_Blocks[I].Class_ = 3)) and
        (coll_Blocks[I].Bottom >= Obj.Dy + Obj.Y) and (coll_Blocks[I].Bottom < Obj.Y) and
        (coll_Blocks[I].Left <= spr_Table[Obj.Sprite].Frame[Obj.Frame].WidthBytes + Obj.X - 1) and
        (coll_Blocks[I].Right >= Obj.X) then
        Obj.Dy := coll_Blocks[I].Bottom - Obj.Y + 1;
  end;

  Obj.Y := Obj.Dy + Obj.Y;
end;

{ FUNCTION: EMONKEY 1000:05dd obj_ProbeGround }
{ FUNCTION: CMONKEY 1000:053d obj_ProbeGround }
procedure obj_ProbeGround(var Obj: TObject);
var
  I: Byte;
begin
  I := 1;

  while (I <= coll_BlockCount) and not
    ((coll_Blocks[I].Left <= spr_Table[Obj.Sprite].Frame[1].WidthBytes + Obj.X - 1) and
     (coll_Blocks[I].Right >= Obj.X) and
     (coll_Blocks[I].Top = spr_Table[Obj.Sprite].Frame[1].Rows + Obj.Y)) do
    Inc(I);

  if I > coll_BlockCount then
    Obj.GroundClass := 0
  else
  begin
    Obj.GroundClass := coll_Blocks[I].Class_;
    Obj.GroundBlock := I;
  end;
end;

{ FUNCTION: EMONKEY 1000:06ad spr_MakeRecolouredCopy }
{ FUNCTION: CMONKEY 1000:060d spr_MakeRecolouredCopy }
procedure spr_MakeRecolouredCopy(SrcSprite, Sel0, Sel1, Sel2, Sel3: Byte; var Dst: TSprite);
var
  FrameIdx, Plane: Byte;
  PlaneSize: Word;
  Sel: array[0..3] of Byte;
begin
  Dst.FrameCount := spr_Table[SrcSprite].FrameCount;

  Sel[0] := Sel0;
  Sel[1] := Sel1;
  Sel[2] := Sel2;
  Sel[3] := Sel3;

  for FrameIdx := 1 to Dst.FrameCount do
    with Dst.Frame[FrameIdx] do
    begin
      WidthBytes := spr_Table[SrcSprite].Frame[FrameIdx].WidthBytes;
      Rows := spr_Table[SrcSprite].Frame[FrameIdx].Rows;
      PlaneSize := WidthBytes * Rows;

      GetMem(Data, PlaneSize * 5);
      FillChar(Data^, PlaneSize * 4, 0);
      Move(spr_Table[SrcSprite].Frame[FrameIdx].Data^, Data^, PlaneSize);

      for Plane := 0 to 3 do
        if Sel[Plane] > 0 then
          if Sel[Plane] < $FF then
            Move(PByteArr(spr_Table[SrcSprite].Frame[FrameIdx].Data)^[Sel[Plane] * PlaneSize],
              PByteArr(Data)^[(Plane + 1) * PlaneSize], PlaneSize)
          else
            FillChar(PByteArr(Data)^[(Plane + 1) * PlaneSize], PlaneSize, $FF);
    end;
end;

{$IFNDEF CGA}
{ FUNCTION: EMONKEY 1000:087b vid_ScrollInPlayfield }
procedure vid_ScrollInPlayfield;
begin
  Port[$3C4] := 2;
  Port[$3C5] := $F;

  { Hand-written assembly in the original (inc dx between the GC index and data ports, rep movsb
    with DS = ES = A000h): EGA write mode 1 latch copies. }
  asm
        mov     al, 5
        mov     dx, $3CE
        out     dx, al
        inc     dx
        mov     al, 1
        out     dx, al
        mov     bx, $3B5A
        cld
        push    ds
        mov     ax, $A000
        mov     ds, ax
        mov     es, ax
@@next: mov     si, $1A1A
        mov     di, $1B5A
@@row:  mov     cx, $18
        rep     movsb
        sub     di, $40
        sub     si, $40
        cmp     si, $025A
        jne     @@row
        mov     si, bx
        mov     cx, $18
        rep     movsb
        sub     di, $40
        sub     si, $40
        mov     cx, $18
        rep     movsb
        sub     di, $40
        sub     si, $40
        mov     cx, $18
        rep     movsb
        sub     di, $40
        sub     si, $40
        mov     cx, $18
        rep     movsb
        sub     di, $40
        sub     si, $40
        mov     cx, $18
        rep     movsb
        sub     di, $40
        sub     si, $40
        mov     cx, $18
        rep     movsb
        sub     di, $40
        sub     si, $40
        mov     cx, $18
        rep     movsb
        sub     di, $40
        sub     si, $40
        mov     cx, $18
        rep     movsb
        sub     bx, $140
        cmp     bx, $225A
        jne     @@next
        pop     ds
  end;

  Port[$3CE] := 5;
  Port[$3CF] := 0;
end;
{$ENDIF}

{ FUNCTION: EMONKEY 1000:0924 game_QuitToDos }
{ FUNCTION: CMONKEY 1000:07db game_QuitToDos }
procedure game_QuitToDos;
var
  Unused: Word;  { never referenced: the original allocates the slot (sub sp,2) }
begin
  Rsc.Close;
  Sound.Stop;
  Sound.Uninstall;
  TextMode(3);
  Kbd.Uninstall;
  Halt(0);
end;

{$IFDEF CGA}
{ FUNCTION: CMONKEY 1000:0809 evt_SpeakerSweep }
procedure SpeakerSweep(Start, Stop: Word; Step: Integer);
{ The EGA build has this in unit Ega (ega_SpeakerSweep, far, stack-checked); the CGA build's copy is
  the main program's, near and unchecked, with the same body. The callers write it unqualified. }
begin
  Port[$43] := $B6;
  Port[$61] := Port[$61] or 3;

  repeat
    Port[$42] := Lo(Start);
    Port[$42] := Hi(Start);
    Start := Start + Step;
  until ((Start > Stop) and (Step > 0)) or ((Start < Stop) and (Step < 0));

  Port[$61] := Port[$61] and $FE;
end;
{$ENDIF}

{ FUNCTION: EMONKEY 1000:0958 hud_DrawScore }
{ FUNCTION: CMONKEY 1000:0860 hud_DrawScore }
procedure hud_DrawScore;
{$IFDEF CGA}
var
  Digits: string[7];
  I, Digit: Byte;
begin
  Str(game_Score, Digits);
  Digits := Copy('00000', 1, 5 - Length(Digits)) + Digits;

  for I := 1 to 5 do
  begin
    Digit := Ord(Digits[I]) - Ord('0');
    Cga.PutImage(I * 2 + $1A, $4E, 2, $10, Ofs(hud_DigitFont[Digit]), Seg(hud_DigitFont[Digit]));
  end;
end;
{$ELSE}
var
  Digits: string[7];
  Page, I, Digit: Byte;
begin
  Str(game_Score, Digits);
  Digits := Copy('00000', 1, 5 - Length(Digits)) + Digits;

  for Page := 0 to 1 do
  begin
    Ega.SetDrawPage(1 - Ega.DrawPage);

    for I := 1 to 5 do
    begin
      Digit := Ord(Digits[I]) - Ord('0');
      Ega.PutPlanes(I * 2 + $1A, $4E, 0, 0, 2, $10, 2, $10,
        hud_DigitFont[Digit, 1], hud_DigitFont[Digit, 2], hud_DigitFont[Digit, 3], hud_DigitFont[Digit, 4]);
    end;
  end;
end;
{$ENDIF}

{ FUNCTION: EMONKEY 1000:0a6b hud_RefillEnergyBar }
{ FUNCTION: CMONKEY 1000:0914 hud_RefillEnergyBar }
procedure hud_RefillEnergyBar;
{$IFDEF CGA}
var
  Unused, I: Byte;
begin
  for I := 1 to 10 do
    Cga.PutImage(I + $1B, $76, 1, $10, Ofs(PByteArr(spr_Table[5].Frame[1].Data)^[$20]),
      Seg(PByteArr(spr_Table[5].Frame[1].Data)^[$20]));

  g_objects[1].Hp := 10;
end;
{$ELSE}
var
  Page, I: Byte;
begin
  for Page := 0 to 1 do
  begin
    Ega.SetDrawPage(1 - Ega.DrawPage);

    for I := 1 to 10 do
      Ega.PutPlanes(I + $1B, Abs(Ega.DrawPage - I mod 2) + $76, 0, 0, 1, $10, 1, $10,
        PByteArr(spr_Table[5].Frame[1].Data)^[$10], PByteArr(spr_Table[5].Frame[1].Data)^[$20],
        PByteArr(spr_Table[5].Frame[1].Data)^[$30], PByteArr(spr_Table[5].Frame[1].Data)^[$40]);
  end;

  g_objects[1].Hp := 10;
end;
{$ENDIF}

{ FUNCTION: EMONKEY 1000:0b17 hud_DrainEnergyBar }
{ FUNCTION: CMONKEY 1000:0958 hud_DrainEnergyBar }
procedure hud_DrainEnergyBar(Amount: Byte);
{$IFDEF CGA}
var
  Unused: Byte;
begin
  Cga.FillRect((g_objects[1].Hp - Amount) * 2 + $38, $75, Amount * 2, $14, 0);
  Dec(g_objects[1].Hp, Amount);
end;
{$ELSE}
var
  Page: Byte;
begin
  for Page := 0 to 1 do
  begin
    Ega.SetDrawPage(1 - Ega.DrawPage);
    Ega.FillRect(g_objects[1].Hp + $1C - Amount, $75, g_objects[1].Hp + $1B, $88, 0);
  end;

  Dec(g_objects[1].Hp, Amount);
end;
{$ENDIF}

{ FUNCTION: EMONKEY 1000:0b74 hud_ClearItemBox }
{ FUNCTION: CMONKEY 1000:0996 hud_ClearItemBox }
procedure hud_ClearItemBox;
{$IFDEF CGA}
var
  Unused: Byte;
begin
  Cga.FillRect($38, $10, $14, $29, 0);
end;
{$ELSE}
var
  Page: Byte;
begin
  for Page := 0 to 1 do
  begin
    Ega.SetDrawPage(1 - Ega.DrawPage);
    Ega.FillRect($1C, $10, $25, $38, 0);
  end;
end;
{$ENDIF}

{ FUNCTION: EMONKEY 1000:0bb3 hud_AddItem }
{ FUNCTION: CMONKEY 1000:09b6 hud_AddItem }
procedure hud_AddItem(Frame, Col, Row: Byte);
{$IFDEF CGA}
var
  Unused: Byte;
begin
  with spr_Table[$10].Frame[Frame] do
    Cga.PutImage(Col * 3 + $1D, Row * $13 + $12, WidthBytes, Rows, Ofs(PByteArr(Data)^[WidthBytes * Rows * 2]),
      Seg(PByteArr(Data)^[WidthBytes * Rows * 2]));

  hud_ItemFlags[Row * 3 + Col] := True;
end;
{$ELSE}
var
  Page: Byte;
begin
  for Page := 0 to 1 do
  begin
    Ega.SetDrawPage(1 - Ega.DrawPage);

    with spr_Table[$10].Frame[Frame] do
      Ega.PutPlanesMasked(Col * 3 + $1D, Row * $13 + $12, 0, 0, WidthBytes, Rows, WidthBytes, Rows,
        PByteArr(Data)^[WidthBytes * Rows], PByteArr(Data)^[WidthBytes * Rows * 2],
        PByteArr(Data)^[WidthBytes * Rows * 3], PByteArr(Data)^[WidthBytes * Rows * 4], Data^);
  end;

  hud_ItemFlags[Row * 3 + Col] := True;
end;
{$ENDIF}

{ FUNCTION: EMONKEY 1000:0ccb hud_EraseItemOnPage }
{ FUNCTION: CMONKEY 1000:0a56 hud_EraseItemOnPage }
procedure hud_EraseItemOnPage(Col, Row, Page: Byte);
{$IFDEF CGA}
var
  Unused: Byte;
begin
  { one screen, no pages: Page is not used, and the flag is cleared every time }
  Cga.FillRect(Col * 6 + $3A, Row * $13 + $12, 4, $10, 0);
  hud_ItemFlags[Row * 3 + Col] := False;
end;
{$ELSE}
var
  SavedPage: Byte;
begin
  SavedPage := Ega.DrawPage;  { written, never read: the restore below passes DrawPage }
  Ega.SetDrawPage(Page);
  Ega.FillRect(Col * 3 + $1D, Row * $13 + $12, Col * 3 + $1D + 1, Row * $13 + $12 + $F, 0);
  Ega.SetDrawPage(Ega.DrawPage);

  if Page = 1 then
    hud_ItemFlags[Row * 3 + Col] := False;
end;
{$ENDIF}

{ FUNCTION: EMONKEY 1000:0d56 tile_MakeRecolouredCopies }
{ FUNCTION: CMONKEY 1000:0aaa tile_MakeRecolouredCopies }
procedure tile_MakeRecolouredCopies(DstTile, SrcTile, Count, Sel0, Sel1, Sel2, Sel3: Byte);
var
  Sel: array[0..3] of Byte;
  FrameIdx, Plane: Byte;
begin
  Sel[0] := Sel0;
  Sel[1] := Sel1;
  Sel[2] := Sel2;
  Sel[3] := Sel3;

  repeat
    tile_Set[DstTile].FrameCount := tile_Set[SrcTile].FrameCount;
    tile_Set[DstTile].Attribute := tile_Set[SrcTile].Attribute;

    for FrameIdx := 0 to tile_Set[DstTile].FrameCount - 1 do
      for Plane := 0 to 3 do
        if Sel[Plane] = 0 then
          FillChar(tile_Set[DstTile].Frame[FrameIdx, Plane], $20, 0)
        else
          Move(tile_Set[SrcTile].Frame[FrameIdx, Sel[Plane] - 1], tile_Set[DstTile].Frame[FrameIdx, Plane], $20);

    Dec(Count);
    Inc(DstTile);
    Inc(SrcTile);
  until Count = 0;

  if DstTile - 1 > tile_LastIndex then
    tile_LastIndex := DstTile - 1;
end;

{ FUNCTION: EMONKEY 1000:0edb obj_Spawn }
{ FUNCTION: CMONKEY 1000:0c2f obj_Spawn }
procedure obj_Spawn(X, Y: Integer; Frame, Sprite, Kind, Hp: Byte);
begin
  Inc(obj_Count);
  g_objects[obj_Count].X := X;
  g_objects[obj_Count].Y := Y;
  g_objects[obj_Count].Frame := Frame;
  g_objects[obj_Count].Sprite := Sprite;
  g_objects[obj_Count].Hp := Hp;
  g_objects[obj_Count].Kind := Kind;
  g_objects[obj_Count].Persistent := False;

  case g_objects[obj_Count].Kind of
    KIND_BOSS_L8_SEGMENT, KIND_BOSS_L8, KIND_BOSS_L20, KIND_BOSS_L12_RIDER, KIND_BOSS_L12, KIND_BOSS_L16,
    KIND_GROWING_FIXTURE, KIND_PING_PONG_FIXTURE:
      g_objects[obj_Count].CollClass := 5;
    KIND_DOOR:
      g_objects[obj_Count].CollClass := 6;
    KIND_ITEM:
      g_objects[obj_Count].CollClass := 7;
  else
    g_objects[obj_Count].CollClass := 2;
  end;

  g_objects[obj_Count].Dx := 0;
  g_objects[obj_Count].Dy := 0;
  g_objects[obj_Count].Aux := 0;
end;

{ FUNCTION: EMONKEY 1000:101e lvl_AddParallaxLayer }
{ FUNCTION: CMONKEY 1000:0d72 lvl_AddParallaxLayer }
procedure lvl_AddParallaxLayer(BaseX, Y: Integer; Sprite: Byte);
begin
  Inc(map_ParallaxCount);
  map_ParallaxLayers[map_ParallaxCount].BaseX := BaseX;
  map_ParallaxLayers[map_ParallaxCount].Y := Y;
  map_ParallaxLayers[map_ParallaxCount].Sprite := Sprite;
end;

{ The CGA build emits tile_Draw first, then the two half-tile routines in the opposite order; each fills
  unit Cga's blit variables and calls its blit (the EGA build's versions copy within video memory). }
{$IFDEF CGA}
{ FUNCTION: CMONKEY 1000:0db6 tile_Draw }
procedure tile_Draw(Col, Y: Word; Tile, Frame: Byte);
begin
  Cga.BlitColumn := Col;
  Cga.BlitY := Y;
  Cga.BlitSrcOfs := Ofs(tile_Set[Tile].Flat[Frame]);
  Cga.BlitSrcSeg := Seg(tile_Set[Tile].Flat[Frame]);
  Cga.DrawTile;
end;

{ FUNCTION: CMONKEY 1000:0e0c tile_DrawRightHalfAtLeftEdge }
procedure tile_DrawRightHalfAtLeftEdge(Y: Word; Tile, Frame: Byte);
begin
  Cga.BlitColumn := 1;
  Cga.BlitY := Y;
  Cga.BlitSrcOfs := Ofs(tile_Set[Tile].Flat[Frame]);
  Cga.BlitSrcSeg := Seg(tile_Set[Tile].Flat[Frame]);
  Cga.DrawTileRightHalf;
end;

{ FUNCTION: CMONKEY 1000:0e62 tile_DrawLeftHalfAtRightEdge }
procedure tile_DrawLeftHalfAtRightEdge(Y: Word; Tile, Frame: Byte);
begin
  Cga.BlitColumn := $19;
  Cga.BlitY := Y;
  Cga.BlitSrcOfs := Ofs(tile_Set[Tile].Flat[Frame]);
  Cga.BlitSrcSeg := Seg(tile_Set[Tile].Flat[Frame]);
  Cga.DrawTileLeftHalf;
end;
{$ELSE}
{ FUNCTION: EMONKEY 1000:1062 tile_DrawLeftHalfAtRightEdge }
procedure tile_DrawLeftHalfAtRightEdge(Y: Word; Tile, Frame: Byte);
begin
  tile_BlitColumn := $19;
  tile_BlitY := Y;
  tile_BlitSource := tile_VramOffset[Tile, Frame];
  tile_BlitPageBase := Ega.DrawPage * $2000;

  { Hand-written assembly in the original (byte-sized 8-bit mul on the row, DS switched to A000h,
    an unrolled 16-row byte copy): copies the tile from the VRAM tile cache. }
  asm
        mov     bl, byte ptr tile_BlitY
        mov     al, $28
        mul     bl
        add     ax, tile_BlitPageBase
        add     ax, tile_BlitColumn
        mov     di, ax
        mov     si, tile_BlitSource
        push    ds
        mov     ax, $A000
        mov     ds, ax
        mov     al, [si]
        mov     [di], al
        mov     al, [si+$2]
        mov     [di+$28], al
        mov     al, [si+$4]
        db      $88, $85, $50, $00   { mov [di+$50],al with a 16-bit displacement, as the original }
        mov     al, [si+$6]
        db      $88, $85, $78, $00   { mov [di+$78],al with a 16-bit displacement, as the original }
        mov     al, [si+$8]
        mov     [di+$A0], al
        mov     al, [si+$A]
        mov     [di+$C8], al
        mov     al, [si+$C]
        mov     [di+$F0], al
        mov     al, [si+$E]
        mov     [di+$118], al
        mov     al, [si+$10]
        mov     [di+$140], al
        mov     al, [si+$12]
        mov     [di+$168], al
        mov     al, [si+$14]
        mov     [di+$190], al
        mov     al, [si+$16]
        mov     [di+$1B8], al
        mov     al, [si+$18]
        mov     [di+$1E0], al
        mov     al, [si+$1A]
        mov     [di+$208], al
        mov     al, [si+$1C]
        mov     [di+$230], al
        mov     al, [si+$1E]
        mov     [di+$258], al
        pop     ds
  end;
end;

{ FUNCTION: EMONKEY 1000:1127 tile_DrawRightHalfAtLeftEdge }
procedure tile_DrawRightHalfAtLeftEdge(Y: Word; Tile, Frame: Byte);
begin
  tile_BlitColumn := 1;
  tile_BlitY := Y;
  tile_BlitSource := tile_VramOffset[Tile, Frame];
  tile_BlitPageBase := Ega.DrawPage * $2000;

  { Hand-written assembly in the original (byte-sized 8-bit mul on the row, DS switched to A000h,
    an unrolled 16-row byte copy): copies the tile from the VRAM tile cache. }
  asm
        mov     bl, byte ptr tile_BlitY
        mov     al, $28
        mul     bl
        add     ax, tile_BlitPageBase
        add     ax, tile_BlitColumn
        mov     di, ax
        mov     si, tile_BlitSource
        push    ds
        mov     ax, $A000
        mov     ds, ax
        mov     al, [si+$1]
        mov     [di+$1], al
        mov     al, [si+$3]
        mov     [di+$29], al
        mov     al, [si+$5]
        db      $88, $85, $51, $00   { mov [di+$51],al with a 16-bit displacement, as the original }
        mov     al, [si+$7]
        db      $88, $85, $79, $00   { mov [di+$79],al with a 16-bit displacement, as the original }
        mov     al, [si+$9]
        mov     [di+$A1], al
        mov     al, [si+$B]
        mov     [di+$C9], al
        mov     al, [si+$D]
        mov     [di+$F1], al
        mov     al, [si+$F]
        mov     [di+$119], al
        mov     al, [si+$11]
        mov     [di+$141], al
        mov     al, [si+$13]
        mov     [di+$169], al
        mov     al, [si+$15]
        mov     [di+$191], al
        mov     al, [si+$17]
        mov     [di+$1B9], al
        mov     al, [si+$19]
        mov     [di+$1E1], al
        mov     al, [si+$1B]
        mov     [di+$209], al
        mov     al, [si+$1D]
        mov     [di+$231], al
        mov     al, [si+$1F]
        mov     [di+$259], al
        pop     ds
  end;
end;

{ FUNCTION: EMONKEY 1000:11ee tile_Draw }
procedure tile_Draw(Col, Y: Word; Tile, Frame: Byte);
begin
  tile_BlitColumn := Col;
  tile_BlitY := Y;
  tile_BlitSource := tile_VramOffset[Tile, Frame];
  tile_BlitPageBase := Ega.DrawPage * $2000;

  { Hand-written assembly in the original (byte-sized 8-bit mul on the row, DS switched to A000h,
    an unrolled 16-row 2-byte copy): copies the tile from the VRAM tile cache. }
  asm
        mov     bl, byte ptr tile_BlitY
        mov     al, $28
        mul     bl
        add     ax, tile_BlitPageBase
        add     ax, tile_BlitColumn
        mov     di, ax
        mov     si, tile_BlitSource
        push    ds
        mov     ax, $A000
        mov     ds, ax
        mov     al, [si]
        mov     [di], al
        mov     al, [si+$1]
        mov     [di+$1], al
        mov     al, [si+$2]
        mov     [di+$28], al
        mov     al, [si+$3]
        mov     [di+$29], al
        mov     al, [si+$4]
        db      $88, $85, $50, $00   { mov [di+$50],al with a 16-bit displacement, as the original }
        mov     al, [si+$5]
        db      $88, $85, $51, $00   { mov [di+$51],al with a 16-bit displacement, as the original }
        mov     al, [si+$6]
        db      $88, $85, $78, $00   { mov [di+$78],al with a 16-bit displacement, as the original }
        mov     al, [si+$7]
        db      $88, $85, $79, $00   { mov [di+$79],al with a 16-bit displacement, as the original }
        mov     al, [si+$8]
        mov     [di+$A0], al
        mov     al, [si+$9]
        mov     [di+$A1], al
        mov     al, [si+$A]
        mov     [di+$C8], al
        mov     al, [si+$B]
        mov     [di+$C9], al
        mov     al, [si+$C]
        mov     [di+$F0], al
        mov     al, [si+$D]
        mov     [di+$F1], al
        mov     al, [si+$E]
        mov     [di+$118], al
        mov     al, [si+$F]
        mov     [di+$119], al
        mov     al, [si+$10]
        mov     [di+$140], al
        mov     al, [si+$11]
        mov     [di+$141], al
        mov     al, [si+$12]
        mov     [di+$168], al
        mov     al, [si+$13]
        mov     [di+$169], al
        mov     al, [si+$14]
        mov     [di+$190], al
        mov     al, [si+$15]
        mov     [di+$191], al
        mov     al, [si+$16]
        mov     [di+$1B8], al
        mov     al, [si+$17]
        mov     [di+$1B9], al
        mov     al, [si+$18]
        mov     [di+$1E0], al
        mov     al, [si+$19]
        mov     [di+$1E1], al
        mov     al, [si+$1A]
        mov     [di+$208], al
        mov     al, [si+$1B]
        mov     [di+$209], al
        mov     al, [si+$1C]
        mov     [di+$230], al
        mov     al, [si+$1D]
        mov     [di+$231], al
        mov     al, [si+$1E]
        mov     [di+$258], al
        mov     al, [si+$1F]
        mov     [di+$259], al
        pop     ds
  end;
end;
{$ENDIF}

{ FUNCTION: EMONKEY 1000:1321 map_PatchLevel8AfterBoss }
{ FUNCTION: CMONKEY 1000:0eb8 map_PatchLevel8AfterBoss }
procedure map_PatchLevel8AfterBoss;
begin
  map_Tiles[16, 6] := $22;
  map_Tiles[16, 7] := $22;
  map_Tiles[17, 6] := $22;
  map_Tiles[17, 7] := $22;
  map_Tiles[15, 7] := $22;
end;

{ FUNCTION: EMONKEY 1000:133f map_DrawPlayfield }
{ FUNCTION: CMONKEY 1000:0ed6 map_DrawPlayfield }
procedure map_DrawPlayfield;
var
  ScreenCol, ScreenY: Word;
  MapCol: Integer;
  Row: Word;
  FirstCol: Integer;
  StartCol, LastRow, AnimFrame: Byte;
begin
{$IFNDEF CGA}
  Port[$3C4] := 2;
  Port[$3C5] := $F;

  { Write mode 1. The original loads DX before AL here, which no Port[] assignment produces
    (Port[] := constant loads AL first, as two lines above): hand-written assembly. }
  asm
        mov     dx, $3CE
        mov     al, 5
        out     dx, al
        mov     dx, $3CF
        mov     al, 1
        out     dx, al
  end;
{$ENDIF}

  FirstCol := game_ScrollX div 2;

  if Boolean(game_ScrollX mod 2) then
  begin
    StartCol := 1;
    LastRow := 9;
    ScreenY := $10;

    for Row := 0 to 9 do
    begin
      with tile_Set[map_Tiles[FirstCol, Row]] do
        AnimFrame := game_FrameCounter mod FrameCount;

      tile_DrawRightHalfAtLeftEdge(ScreenY, map_Tiles[FirstCol, Row], AnimFrame);

      with tile_Set[map_Tiles[FirstCol + $C, Row]] do
        AnimFrame := game_FrameCounter mod FrameCount;

      tile_DrawLeftHalfAtRightEdge(ScreenY, map_Tiles[FirstCol + $C, Row], AnimFrame);

      Inc(ScreenY, $10);
    end;
  end
  else
  begin
    StartCol := 0;
    LastRow := 9;
  end;

  ScreenCol := StartCol + 2;

  for MapCol := StartCol to $B do
  begin
    ScreenY := $10;

    for Row := 0 to 9 do
    begin
      with tile_Set[map_Tiles[FirstCol + MapCol, Row]] do
        AnimFrame := game_FrameCounter mod FrameCount;

      tile_Draw(ScreenCol, ScreenY, map_Tiles[FirstCol + MapCol, Row], AnimFrame);
      Inc(ScreenY, $10);
    end;

    Inc(ScreenCol, 2);
  end;

{$IFNDEF CGA}
  Port[$3CE] := 5;
  Port[$3CF] := 0;
{$ENDIF}
end;
