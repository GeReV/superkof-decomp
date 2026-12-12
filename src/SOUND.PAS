unit Sound;
{ Super Kof sound unit: EMONKEY segment 1797 (CODE_2), 6 routines.

  A tune is a table of TuneNote = (ticks, PIT divisor; divisor 0 = rest). The INT 1Ch handler
  counts down the current note's ticks (18.2 Hz) and programs PIT channel 2 / the speaker gate.
  Sources: docs/reading/EMONKEY.records.md, docs/census/EMONKEY.game-decomp-plates.c, the asm. }
{$S+}
interface

uses Dos;

type
  TuneNote = record
    Ticks: Word;
    Divisor: Word;          { PIT channel 2 divisor; 0 = rest }
  end;

  TuneTable = array[0..1000] of TuneNote;
  PTuneTable = ^TuneTable;

var
  { GLOBAL: EMONKEY 1a0e:d6ba snd_Retrigger }
  { GLOBAL: CMONKEY 19cb:d4b2 snd_Retrigger }
  Retrigger: Boolean;
  { GLOBAL: EMONKEY 1a0e:d6bb snd_Playing }
  { GLOBAL: CMONKEY 19cb:d4b3 snd_Playing }
  Playing: Boolean;

procedure Install;
procedure Uninstall;
procedure PlayTune(var Tune; Count: Word; Repeats: Byte);
procedure Stop;

implementation

var
  { GLOBAL: EMONKEY 1a0e:d6bc snd_OldInt1C }
  { GLOBAL: CMONKEY 19cb:d4b4 snd_OldInt1C }
  OldInt1C: Pointer;
  { GLOBAL: EMONKEY 1a0e:d6c0 snd_LoopForever }
  { GLOBAL: CMONKEY 19cb:d4b8 snd_LoopForever }
  LoopForever: Boolean;
  { GLOBAL: EMONKEY 1a0e:d6c1 snd_RepeatsLeft }
  { GLOBAL: CMONKEY 19cb:d4b9 snd_RepeatsLeft }
  RepeatsLeft: Byte;
  { GLOBAL: EMONKEY 1a0e:d6c2 snd_Tune }
  { GLOBAL: CMONKEY 19cb:d4ba snd_Tune }
  CurTune: PTuneTable;
  { GLOBAL: EMONKEY 1a0e:d6c6 snd_TicksLeft }
  { GLOBAL: CMONKEY 19cb:d4be snd_TicksLeft }
  TicksLeft: Word;
  { GLOBAL: EMONKEY 1a0e:d6c8 snd_LastIndex }
  { GLOBAL: CMONKEY 19cb:d4c0 snd_LastIndex }
  LastIndex: Word;
  { GLOBAL: EMONKEY 1a0e:d6ca snd_NoteIndex }
  { GLOBAL: CMONKEY 19cb:d4c2 snd_NoteIndex }
  NoteIndex: Word;

{ FUNCTION: EMONKEY 1797:0000 snd_Int1CHandler }
{ FUNCTION: CMONKEY 17ac:0000 snd_Int1CHandler }
procedure Int1CHandler; interrupt;
var
  Divisor: Word;
begin
  inline($FB);                                  { STI }

  if Playing then
  begin
    Dec(TicksLeft);

    if TicksLeft = 0 then
    begin
      if NoteIndex > LastIndex then
      begin
        Dec(RepeatsLeft);

        if LoopForever or (RepeatsLeft > 0) then
          NoteIndex := 0
        else
        begin
          Playing := False;
          Port[$61] := Port[$61] and $FE;
        end;
      end;

      if Playing then
      begin
        TicksLeft := CurTune^[NoteIndex].Ticks;

        inline($FA);                            { CLI }
        Port[$43] := $B6;
        Divisor := CurTune^[NoteIndex].Divisor;

        if Divisor <> 0 then
        begin
          Port[$42] := Lo(Divisor);
          Port[$42] := Hi(Divisor);
          Port[$61] := Port[$61] or 3;
        end
        else
          Port[$61] := Port[$61] and $FE;

        Inc(NoteIndex);
        Retrigger := False;
      end;

      inline($FB);                              { STI }
    end
    else if Retrigger then
    begin
      { the original reads Divisor here uninitialised (it is a fresh local) }
      Port[$42] := Lo(Divisor);
      Port[$42] := Hi(Divisor);
      Port[$61] := Port[$61] or 3;
    end
    else
      Port[$61] := Port[$61] or 3;
  end;
end;

{ FUNCTION: EMONKEY 1797:00e1 snd_Install }
{ FUNCTION: CMONKEY 17ac:00e1 snd_Install }
procedure Install;
begin
  Playing := False;
  SetIntVec($1C, @Int1CHandler);
end;

{ FUNCTION: EMONKEY 1797:0102 snd_Uninstall }
{ FUNCTION: CMONKEY 17ac:0102 snd_Uninstall }
procedure Uninstall;
begin
  SetIntVec($1C, OldInt1C);
end;

{ FUNCTION: EMONKEY 1797:011e snd_PlayTune }
{ FUNCTION: CMONKEY 17ac:011e snd_PlayTune }
procedure PlayTune(var Tune; Count: Word; Repeats: Byte);
begin
  CurTune := @Tune;
  LastIndex := Count - 1;
  NoteIndex := 0;

  if Repeats = 0 then
    LoopForever := True
  else
  begin
    LoopForever := False;
    RepeatsLeft := Repeats;
  end;

  TicksLeft := 1;
  Playing := True;
end;

{ FUNCTION: EMONKEY 1797:0169 snd_Stop }
{ FUNCTION: CMONKEY 17ac:0169 snd_Stop }
procedure Stop;
begin
  Playing := False;
  inline($FA);                                  { CLI }
  Port[$61] := Port[$61] and $FE;
  inline($FB);                                  { STI }
end;

{ FUNCTION: EMONKEY 1797:0182 snd_UnitInit }
{ FUNCTION: CMONKEY 17ac:0182 snd_UnitInit }
begin
  GetIntVec($1C, OldInt1C);
  Install;
end.
