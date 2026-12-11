unit Rsc;
{ Super Kof resource unit: EMONKEY segment 177d (CODE_1), 4 routines.

  MONKEY.RSC is read through one 16000-byte window: Read copies `count` bytes at file offset
  `offset` into `dest`, reloading the window when the range falls outside it.
  Sources: docs/reading/EMONKEY.records.md, docs/census/EMONKEY.game-decomp-plates.c, the asm. }
{$S+}
interface

const
  WindowSize = $3E80;     { 16000 }

procedure Open;
procedure Close;
procedure Read(var Dest; Offset: Longint; Count: Word);

implementation

type
  TWindow = array[1..WindowSize] of Byte;

var
  { GLOBAL: EMONKEY 1a0e:d632 rsc_Buffer }
  { GLOBAL: CMONKEY 19cb:d42a rsc_Buffer }
  Buffer: ^TWindow;
  { GLOBAL: EMONKEY 1a0e:d636 rsc_WindowStart }
  { GLOBAL: CMONKEY 19cb:d42e rsc_WindowStart }
  WindowStart: Longint;
  { GLOBAL: EMONKEY 1a0e:d63a rsc_File }
  { GLOBAL: CMONKEY 19cb:d432 rsc_File }
  RscFile: file;

{ FUNCTION: EMONKEY 177d:0025 rsc_Open }
{ FUNCTION: CMONKEY 1792:0025 rsc_Open }
procedure Open;
begin
  Assign(RscFile, 'monkey.rsc');
  {$I-}
  Reset(RscFile, 1);
  {$I+}
  if IOResult > 0 then
  begin
    WriteLn('Unable to open MONKEY.RSC');
    Halt(0);
  end;

  GetMem(Buffer, WindowSize);
  WindowStart := -1;
end;

{ FUNCTION: EMONKEY 177d:0096 rsc_Close }
{ FUNCTION: CMONKEY 1792:0096 rsc_Close }
procedure Close;
begin
  System.Close(RscFile);
  FreeMem(Buffer, WindowSize);
end;

{ FUNCTION: EMONKEY 177d:00c2 rsc_Read }
{ FUNCTION: CMONKEY 1792:00c2 rsc_Read }
procedure Read(var Dest; Offset: Longint; Count: Word);
var
  Got: Word;
begin
  if (WindowStart = -1) or (Offset < WindowStart) or (Count + Offset > WindowStart + WindowSize) then
  begin
    Seek(RscFile, Offset);
    WindowStart := Offset;
    BlockRead(RscFile, Buffer^, WindowSize, Got);
  end;

  Move(Buffer^[Offset - WindowStart + 1], Dest, Count);
end;

{ FUNCTION: EMONKEY 177d:018b rsc_UnitInit }
{ FUNCTION: CMONKEY 1792:018b rsc_UnitInit }
begin
end.
