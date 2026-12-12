unit Ega;
{ Super Kof EGA unit: EMONKEY segment 17ca (CODE_4), 13 routines.

  Mode 0Dh (320x200x16, 40 bytes per row, 4 planes, 8 KB per page at A000h + page*200h).
  Pictures are 4 separate plane buffers (1-based byte arrays); sprites are one plane-interleaved
  buffer drawn through the bit-mask register. ega_PutPlanes' copy and ega_PutSpriteMasked's
  body are built-in assembler in the original (lds/rep movsb, register juggling no TP 6
  statement produces); everything else is ordinary Pascal.
  Sources: docs/reading/EMONKEY.records.md, docs/census/EMONKEY.game-decomp-plates.c, the asm. }
{$S+}
interface

uses Dos;

type
  TScreen = array[0..65534] of Byte;
  TPlane = array[1..65534] of Byte;

var
  { GLOBAL: EMONKEY 1a0e:d73a ega_DrawPtr }
  DrawPtr: ^TScreen;
  { GLOBAL: EMONKEY 1a0e:d73e ega_DrawPage }
  DrawPage: Byte;
  { GLOBAL: EMONKEY 1a0e:d73f ega_ShownPage }
  ShownPage: Byte;

procedure SpeakerSweep(Start, Stop: Word; Step: Integer);
procedure SetSeqReg(Index, Value: Byte);
procedure SetGcReg(Index, Value: Byte);
procedure SetCrtcReg(Index, Value: Byte);
procedure SetDrawPage(Page: Byte);
procedure ShowPage(Page: Byte);
procedure InitMode0D;
procedure PutPlanes(DstX, DstY, SrcX, SrcY: Integer; Width, Height, Stride, Rows: Integer;
  var P0, P1, P2, P3);
procedure PutPlanesMasked(DstX, DstY, SrcX, SrcY: Integer; Width, Height, Stride, Rows: Integer;
  var P0, P1, P2, P3, Mask);
procedure PutSpriteMasked(DstX, DstY, SrcX, SrcY: Integer; Width, Height, Stride, Rows: Integer;
  Src: Pointer);
procedure FillRect(X1, Y1, X2, Y2, Color: Byte);
procedure FillRectPx(X1, Y1, X2, Y2: Integer; Color: Byte);

implementation

var
  { GLOBAL: EMONKEY 1a0e:d740 ega_SrcStride }
  SrcStride: Integer;
  { GLOBAL: EMONKEY 1a0e:d742 ega_SrcRows }
  SrcRows: Integer;
  { GLOBAL: EMONKEY 1a0e:d744 ega_DstX }
  GDstX: Integer;
  { GLOBAL: EMONKEY 1a0e:d746 ega_DstY }
  GDstY: Integer;
  { GLOBAL: EMONKEY 1a0e:d748 ega_SrcX }
  GSrcX: Integer;
  { GLOBAL: EMONKEY 1a0e:d74a ega_SrcY }
  GSrcY: Integer;
  { GLOBAL: EMONKEY 1a0e:d74c ega_SrcOffset }
  SrcOffset: Integer;
  { GLOBAL: EMONKEY 1a0e:d74e ega_DstOffset }
  DstOffset: Integer;
  { GLOBAL: EMONKEY 1a0e:d750 ega_Height }
  GHeight: Word;
  { GLOBAL: EMONKEY 1a0e:d752 ega_Width }
  GWidth: Word;
  { GLOBAL: EMONKEY 1a0e:d754 ega_Plane0 }
  Plane0: ^TPlane;
  { GLOBAL: EMONKEY 1a0e:d758 ega_Plane1 }
  Plane1: ^TPlane;
  { GLOBAL: EMONKEY 1a0e:d75c ega_Plane2 }
  Plane2: ^TPlane;
  { GLOBAL: EMONKEY 1a0e:d760 ega_Plane3 }
  Plane3: ^TPlane;
  { GLOBAL: EMONKEY 1a0e:d764 ega_MaskPtr }
  MaskPtr: ^TPlane;

{ FUNCTION: EMONKEY 17ca:0000 ega_SpeakerSweep }
procedure SpeakerSweep(Start, Stop: Word; Step: Integer);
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

{ FUNCTION: EMONKEY 17ca:0058 ega_SetSeqReg }
procedure SetSeqReg(Index, Value: Byte);
begin
  Port[$3C4] := Index;
  Port[$3C5] := Value;
end;

{ FUNCTION: EMONKEY 17ca:0074 ega_SetGcReg }
procedure SetGcReg(Index, Value: Byte);
begin
  Port[$3CE] := Index;
  Port[$3CF] := Value;
end;

{ FUNCTION: EMONKEY 17ca:0090 ega_SetCrtcReg }
procedure SetCrtcReg(Index, Value: Byte);
begin
  inline($FA);                                  { CLI }
  Port[$3D4] := Index;
  Port[$3D5] := Value;
  inline($FB);                                  { STI }
end;

{ FUNCTION: EMONKEY 17ca:00ae ega_SetDrawPage }
procedure SetDrawPage(Page: Byte);
begin
  DrawPage := Page;
  DrawPtr := Ptr(Page * 512 + $A000, 0);
end;

{ FUNCTION: EMONKEY 17ca:00d9 ega_ShowPage }
procedure ShowPage(Page: Byte);
begin
  SetCrtcReg($0D, 0);
  SetCrtcReg($0C, Page * 32);
  ShownPage := Page;
end;

{ FUNCTION: EMONKEY 17ca:0108 ega_InitMode0D }
procedure InitMode0D;
var
  R: Registers;
begin
  R.AH := 0;
  R.AL := $0D;
  Intr($10, R);

  SetDrawPage(0);
  ShowPage(0);
end;

{ FUNCTION: EMONKEY 17ca:013d ega_PutPlanes }
procedure PutPlanes(DstX, DstY, SrcX, SrcY: Integer; Width, Height, Stride, Rows: Integer;
  var P0, P1, P2, P3);
var
  Y: Integer;
begin
  SrcStride := Stride;
  SrcRows := Rows;
  GHeight := Height;
  GWidth := Width;

  Plane0 := @P0;
  Plane1 := @P1;
  Plane2 := @P2;
  Plane3 := @P3;

  SrcOffset := SrcY * SrcStride + SrcX;
  DstOffset := 40 * DstY + DstX;

  inline($FC);                                  { CLD }

  for Y := SrcY to SrcY + GHeight - 1 do
  begin
    asm
      mov al,2
      mov dx,3C4h
      out dx,al
      mov al,1
      mov dx,3C5h
      out dx,al
      mov ax,SrcOffset
      mov bx,DstOffset
      mov cx,GWidth
      mov dx,ds
      les di,DrawPtr
      lds si,Plane0
      add si,ax
      add di,bx
      rep movsb
      mov ds,dx
      mov al,2
      mov dx,3C5h
      out dx,al
      mov ax,SrcOffset
      mov cx,GWidth
      mov dx,ds
      les di,DrawPtr
      lds si,Plane1
      add si,ax
      add di,bx
      rep movsb
      mov ds,dx
      mov al,4
      mov dx,3C5h
      out dx,al
      mov ax,SrcOffset
      mov cx,GWidth
      mov dx,ds
      les di,DrawPtr
      lds si,Plane2
      add si,ax
      add di,bx
      rep movsb
      mov ds,dx
      mov al,8
      mov dx,3C5h
      out dx,al
      mov ax,SrcOffset
      mov cx,GWidth
      mov dx,ds
      les di,DrawPtr
      lds si,Plane3
      add si,ax
      add di,bx
      rep movsb
      mov ds,dx
    end;

    Inc(SrcOffset, SrcStride);
    Inc(DstOffset, 40);
  end;
end;

{ FUNCTION: EMONKEY 17ca:0285 ega_PutPlanesMasked }
procedure PutPlanesMasked(DstX, DstY, SrcX, SrcY: Integer; Width, Height, Stride, Rows: Integer;
  var P0, P1, P2, P3, Mask);
var
  SrcOff, DstOff, X, Y: Integer;
  Latch: Byte;
begin
  SrcStride := Stride;
  SrcRows := Rows;
  GHeight := Height;
  GWidth := Width;

  Plane0 := @P0;
  Plane1 := @P1;
  Plane2 := @P2;
  Plane3 := @P3;
  MaskPtr := @Mask;

  Port[$3C4] := 2;

  SrcOff := SrcY * SrcStride + SrcX + 1;
  DstOff := 40 * DstY + DstX;

  for Y := SrcY to SrcY + GHeight - 1 do
  begin
    SrcOffset := SrcOff;
    DstOffset := DstOff;
    Inc(SrcOff, SrcStride);
    Inc(DstOff, 40);

    for X := SrcX to SrcX + GWidth - 1 do
    begin
      SetGcReg(8, MaskPtr^[SrcOffset]);
      Latch := DrawPtr^[DstOffset];

      Port[$3C5] := 1;
      DrawPtr^[DstOffset] := Plane0^[SrcOffset];
      Port[$3C5] := 2;
      DrawPtr^[DstOffset] := Plane1^[SrcOffset];
      Port[$3C5] := 4;
      DrawPtr^[DstOffset] := Plane2^[SrcOffset];
      Port[$3C5] := 8;
      DrawPtr^[DstOffset] := Plane3^[SrcOffset];

      Inc(SrcOffset);
      Inc(DstOffset);
    end;
  end;

  SetGcReg(8, $FF);
end;

{ FUNCTION: EMONKEY 17ca:044f ega_PutSpriteMasked }
procedure PutSpriteMasked(DstX, DstY, SrcX, SrcY: Integer; Width, Height, Stride, Rows: Integer;
  Src: Pointer);
begin
  GDstX := DstX;
  GDstY := DstY;
  GSrcX := SrcX;
  GSrcY := SrcY;
  GWidth := Width;
  GHeight := Height;
  SrcStride := Stride;
  SrcRows := Rows;

  Plane0 := Src;
  SrcOffset := DrawPage * 8192;

  Port[$3CE] := 5;
  Port[$3CF] := 0;

  asm
      mov dx,3C4h
      mov al,2
      out dx,al
      inc dx
      mov al,1
      out dx,al
      les si,Plane0
      mov bl,byte ptr SrcStride
      mov al,byte ptr GSrcY
      mul bl
      add al,byte ptr GSrcX
      adc ah,0
      add si,ax
      mov al,byte ptr SrcRows
      mul bl
      mov dx,ax
      mov al,byte ptr GDstY
      mov bl,40
      mul bl
      add al,byte ptr GDstX
      adc ah,0
      add ax,SrcOffset
      mov di,ax
      mov bl,byte ptr GWidth
      mov bh,byte ptr SrcStride
      sub bh,bl
      push ds
      push si
      push di
      push dx
      mov cx,GHeight
      push cx
      mov ax,0A000h
      mov ds,ax
  @P0Row:
      push cx
      mov cl,bl
      mov ch,0
  @P0Byte:
      push dx
      mov dx,3CEh
      mov al,8
      out dx,al
      inc dx
      mov al,es:[si]
      out dx,al
      pop dx
      add si,dx
      mov al,[di]
      mov al,es:[si]
      mov [di],al
      sub si,dx
      inc si
      inc di
      loop @P0Byte
      add di,40
      mov al,bl
      xor ah,ah
      sub di,ax
      mov al,bh
      add si,ax
      pop cx
      loop @P0Row
      push dx
      mov dx,3C4h
      mov al,2
      out dx,al
      inc dx
      mov al,2
      out dx,al
      pop dx
      pop cx
      pop ax
      add dx,ax
      pop di
      pop si
      push si
      push di
      push ax
      push cx
  @P1Row:
      push cx
      mov cl,bl
      mov ch,0
  @P1Byte:
      push dx
      mov dx,3CEh
      mov al,8
      out dx,al
      inc dx
      mov al,es:[si]
      out dx,al
      pop dx
      add si,dx
      mov al,[di]
      mov al,es:[si]
      mov [di],al
      sub si,dx
      inc si
      inc di
      loop @P1Byte
      add di,40
      mov al,bl
      xor ah,ah
      sub di,ax
      mov al,bh
      add si,ax
      pop cx
      loop @P1Row
      push dx
      mov dx,3C4h
      mov al,2
      out dx,al
      inc dx
      mov al,4
      out dx,al
      pop dx
      pop cx
      pop ax
      add dx,ax
      pop di
      pop si
      push si
      push di
      push ax
      push cx
  @P2Row:
      push cx
      mov cl,bl
      mov ch,0
  @P2Byte:
      push dx
      mov dx,3CEh
      mov al,8
      out dx,al
      inc dx
      mov al,es:[si]
      out dx,al
      pop dx
      add si,dx
      mov al,[di]
      mov al,es:[si]
      mov [di],al
      sub si,dx
      inc si
      inc di
      loop @P2Byte
      add di,40
      mov al,bl
      xor ah,ah
      sub di,ax
      mov al,bh
      add si,ax
      pop cx
      loop @P2Row
      push dx
      mov dx,3C4h
      mov al,2
      out dx,al
      inc dx
      mov al,8
      out dx,al
      pop dx
      pop cx
      pop ax
      add dx,ax
      pop di
      pop si
      push si
      push di
      push ax
      push cx
  @P3Row:
      push cx
      mov cl,bl
      mov ch,0
  @P3Byte:
      push dx
      mov dx,3CEh
      mov al,8
      out dx,al
      inc dx
      mov al,es:[si]
      out dx,al
      pop dx
      add si,dx
      mov al,[di]
      mov al,es:[si]
      mov [di],al
      sub si,dx
      inc si
      inc di
      loop @P3Byte
      add di,40
      mov al,bl
      xor ah,ah
      sub di,ax
      mov al,bh
      add si,ax
      pop cx
      loop @P3Row
      pop ax
      pop ax
      pop ax
      pop ax
      pop ds
  end;

  Port[$3C4] := 2;
  Port[$3C5] := $0F;
  Port[$3CE] := 8;
  Port[$3CF] := $FF;
end;

{ FUNCTION: EMONKEY 17ca:0628 ega_FillRect }
procedure FillRect(X1, Y1, X2, Y2, Color: Byte);
var
  Ofs, EndOfs: Word;
begin
  EndOfs := Y2 * 40 + X1;

  SetSeqReg(2, Color);
  Ofs := Y1 * 40 + X1;

  while Ofs <= EndOfs do
  begin
    FillChar(DrawPtr^[Ofs], X2 - X1 + 1, $FF);
    Ofs := Ofs + 40;
  end;

  SetSeqReg(2, 15 - Color);
  Ofs := Y1 * 40 + X1;

  while Ofs <= EndOfs do
  begin
    FillChar(DrawPtr^[Ofs], X2 - X1 + 1, 0);
    Ofs := Ofs + 40;
  end;
end;

{ FUNCTION: EMONKEY 17ca:0709 ega_FillRectPx }
procedure FillRectPx(X1, Y1, X2, Y2: Integer; Color: Byte);
var
  Ofs, LeftOfs, RightOfs: Word;
  LeftCol, RightCol, Y, Latch, Mask: Byte;
begin
  LeftOfs := 40 * Y1 + X1 div 8;
  LeftCol := X1 div 8;

  if X1 mod 8 > 0 then
  begin
    Mask := $FF shr (X1 mod 8);
    SetGcReg(8, Mask);

    Ofs := LeftOfs;
    SetSeqReg(2, Color);

    for Y := Y1 to Y2 do
    begin
      Latch := DrawPtr^[Ofs];
      DrawPtr^[Ofs] := $FF;
      Ofs := Ofs + 40;
    end;

    Ofs := LeftOfs;
    SetSeqReg(2, 15 - Color);

    for Y := Y1 to Y2 do
    begin
      Latch := DrawPtr^[Ofs];
      DrawPtr^[Ofs] := 0;
      Ofs := Ofs + 40;
    end;

    Inc(LeftCol);
  end;

  RightOfs := 40 * Y1 + X2 div 8;
  RightCol := X2 div 8;

  if X2 mod 8 < 7 then
  begin
    Mask := $FF shl (7 - X2 mod 8);
    SetGcReg(8, Mask);

    Ofs := RightOfs;
    SetSeqReg(2, Color);

    for Y := Y1 to Y2 do
    begin
      Latch := DrawPtr^[Ofs];
      DrawPtr^[Ofs] := $FF;
      Ofs := Ofs + 40;
    end;

    Ofs := RightOfs;
    SetSeqReg(2, 15 - Color);

    for Y := Y1 to Y2 do
    begin
      Latch := DrawPtr^[Ofs];
      DrawPtr^[Ofs] := 0;
      Ofs := Ofs + 40;
    end;

    Dec(RightCol);
  end;

  SetGcReg(8, $FF);
  Latch := DrawPtr^[0];

  if LeftCol <= RightCol then
    FillRect(LeftCol, Y1, RightCol, Y2, Color);
end;

{ FUNCTION: EMONKEY 17ca:0969 ega_UnitInit }
begin
end.
