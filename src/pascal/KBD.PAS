unit Kbd;
{ Super Kof keyboard unit: EMONKEY segment 17b1 (CODE_3), 7 routines.

  An INT 9 handler keeps a down/up flag per scan code (1-based: KeyDown[k] is scan code k) and a
  16-entry ring of make codes. Shift, Ctrl, Alt and the lock keys are tracked but never queued.
  Sources: docs/reading/EMONKEY.records.md, docs/census/EMONKEY.game-decomp-plates.c, the asm. }
{$S+}
interface

uses Dos;

const
  { GLOBAL: EMONKEY 1a0e:043e kbd_NoBufferSet }
  { GLOBAL: CMONKEY 19cb:04be kbd_NoBufferSet }
  NoBufferSet: set of Byte = [29, 42, 54, 56, 58, 69, 70];  { Ctrl, LShift, RShift, Alt, Caps, Num, Scroll }
{ Smart linking keeps or drops a whole declaration section (tested), so CharToScan, which nothing
  references, is in the original only because it shares this section with ScanToAscii (main uses it),
  and NoBufferSet must be in a section of its own: K_KBD, which never touches ScanToAscii, keeps
  only NoBufferSet's 32 bytes. }
const
  { GLOBAL: EMONKEY 1a0e:045e kbd_CharToScan }
  { GLOBAL: CMONKEY 19cb:04de kbd_CharToScan }
  CharToScan: array[#9..#126] of Byte = (
    15, 0, 0, 0, 28, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 57, 2, 40, 4, 5, 6, 8, 40, 10,
    11, 9, 13, 51, 12, 52, 53, 11, 2, 3, 4, 5, 6, 7, 8, 9,
    10, 39, 39, 51, 13, 52, 53, 3, 30, 48, 46, 32, 18, 33, 34, 35,
    23, 36, 37, 38, 50, 49, 24, 25, 16, 19, 31, 20, 22, 47, 17, 45,
    21, 44, 26, 43, 27, 7, 12, 41, 30, 48, 46, 32, 18, 33, 34, 35,
    23, 36, 37, 38, 50, 49, 24, 25, 16, 19, 31, 20, 22, 47, 17, 45,
    21, 44, 26, 43, 27, 41);
  { GLOBAL: EMONKEY 1a0e:04d4 kbd_ScanToAscii }
  { GLOBAL: CMONKEY 19cb:0554 kbd_ScanToAscii }
  ScanToAscii: array[1..84] of Char = (
    #27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-',
    '=', #8, #9, 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o',
    'p', '[', ']', #13, #0, 'a', 's', 'd', 'f', 'g', 'h', 'j',
    'k', 'l', ';', '''', '`', #0, '\', 'z', 'x', 'c', 'v', 'b',
    'n', 'm', ',', '.', '/', #0, #0, #0, ' ', #0, #0, #0,
    #0, #0, #0, #0, #0, #0, #0, #0, #0, #0, '7', '8',
    '9', '-', '4', '5', '6', '+', '1', '2', '3', '0', '.', #0);

var
  { GLOBAL: EMONKEY 1a0e:d6cc kbd_OldInt9 }
  { GLOBAL: CMONKEY 19cb:d4c4 kbd_OldInt9 }
  OldInt9: Pointer;
  { GLOBAL: EMONKEY 1a0e:d6d0 kbd_KeyDown }
  { GLOBAL: CMONKEY 19cb:d4c8 kbd_KeyDown }
  KeyDown: array[1..83] of Boolean;

function KeyPressed: Boolean;
procedure Flush;
function ReadScan: Byte;
procedure Install;
procedure Uninstall;

implementation

var
  { GLOBAL: EMONKEY 1a0e:d724 kbd_Ring }
  { GLOBAL: CMONKEY 19cb:d51c kbd_Ring }
  Ring: array[1..16] of Byte;
  { GLOBAL: EMONKEY 1a0e:d734 kbd_RingRead }
  { GLOBAL: CMONKEY 19cb:d52c kbd_RingRead }
  RingRead: Byte;
  { GLOBAL: EMONKEY 1a0e:d735 kbd_RingWrite }
  { GLOBAL: CMONKEY 19cb:d52d kbd_RingWrite }
  RingWrite: Byte;
  { GLOBAL: EMONKEY 1a0e:d736 kbd_Port61Ack }
  { GLOBAL: CMONKEY 19cb:d52e kbd_Port61Ack }
  Port61Ack: Byte;
  { GLOBAL: EMONKEY 1a0e:d737 kbd_LastScan }
  { GLOBAL: CMONKEY 19cb:d52f kbd_LastScan }
  LastScan: Byte;
  { GLOBAL: EMONKEY 1a0e:d738 kbd_Port61Saved }
  { GLOBAL: CMONKEY 19cb:d530 kbd_Port61Saved }
  Port61Saved: Byte;

{ FUNCTION: EMONKEY 17b1:0000 kbd_Int9Handler }
{ FUNCTION: CMONKEY 17c6:0000 kbd_Int9Handler }
procedure Int9Handler; interrupt;
begin
  LastScan := Port[$60];

  Port61Saved := Port[$61];
  Port61Ack := Port61Saved or $80;
  Port[$61] := Port61Ack;
  Port[$61] := Port61Saved;
  Port[$20] := $20;

  if (LastScan and $80) > 0 then
    KeyDown[LastScan and $7F] := False
  else
  begin
    KeyDown[LastScan] := True;

    if not (LastScan in NoBufferSet) then
    begin
      Ring[RingWrite] := LastScan and $7F;
      Inc(RingWrite);

      if RingWrite > 16 then
        RingWrite := 1;

      if RingWrite = RingRead then
      begin
        Inc(RingRead);

        if RingRead > 16 then
          RingRead := 1;
      end;
    end;
  end;
end;

{ FUNCTION: EMONKEY 17b1:00aa kbd_KeyPressed }
{ FUNCTION: CMONKEY 17c6:00aa kbd_KeyPressed }
function KeyPressed: Boolean;
begin
  if RingWrite <> RingRead then
    KeyPressed := True
  else
    KeyPressed := False;
end;

{ FUNCTION: EMONKEY 17b1:00d2 kbd_Flush }
{ FUNCTION: CMONKEY 17c6:00d2 kbd_Flush }
procedure Flush;
begin
  RingWrite := RingRead;
end;

{ FUNCTION: EMONKEY 17b1:00e4 kbd_ReadScan }
{ FUNCTION: CMONKEY 17c6:00e4 kbd_ReadScan }
function ReadScan: Byte;
begin
  repeat
  until RingWrite <> RingRead;

  ReadScan := Ring[RingRead];
  Inc(RingRead);

  if RingRead > 16 then
    RingRead := 1;
end;

{ FUNCTION: EMONKEY 17b1:0120 kbd_Install }
{ FUNCTION: CMONKEY 17c6:0120 kbd_Install }
procedure Install;
begin
  FillChar(KeyDown, SizeOf(KeyDown), 0);
  GetIntVec(9, OldInt9);
  SetIntVec(9, @Int9Handler);

  RingRead := 1;
  RingWrite := 1;
end;

{ FUNCTION: EMONKEY 17b1:0164 kbd_Uninstall }
{ FUNCTION: CMONKEY 17c6:0164 kbd_Uninstall }
procedure Uninstall;
begin
  SetIntVec(9, OldInt9);
end;

{ FUNCTION: EMONKEY 17b1:0180 kbd_UnitInit }
{ FUNCTION: CMONKEY 17c6:0180 kbd_UnitInit }
begin
  Install;
end.
