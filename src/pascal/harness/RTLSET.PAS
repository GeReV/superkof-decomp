unit RtlSet;
{ The runtime set of EMONKEY's game code (step 0 of the rebuild): one call that
  reaches exactly the 39 runtime entries the game calls, so any harness that uses this unit
  links a Dos/Crt/System byte-identical to the original's. Comments name each System entry. }
{$S+,I+}
interface

procedure Runtime;

implementation

uses Crt, Dos;

type
  TRec = record A: array[1..20] of Byte; end;

var
  R: Registers;
  V: Pointer;
  P: ^TRec;
  X, Y: TRec;
  S, T: string;
  S10: string[10];
  F: file;
  B: Byte;
  W: Word;
  I: Integer;
  Re: Real;
  Buf: array[1..64] of Byte;

procedure Runtime;
begin
  Intr($10, R);                     { Dos.Intr }
  GetIntVec(9, V);                  { Dos.GetIntVec }
  SetIntVec(9, V);                  { Dos.SetIntVec }
  TextMode(CO80);                   { Crt.TextMode }
  Delay(10);                        { Crt.Delay }
  New(P);                           { System.NewPtr }
  Dispose(P);                       { System.DisposePtr }
  X := Y;                           { System.BlockMove }
  S := T;                           { System.SLoad/SStore }
  S10 := Copy(S, 2, 3);             { System.SCopy }
  S := S + T;                       { System.SConcat }
  if B in [1..5, 7, 200] then W := 1;   { System.ZBitMask }
  Re := I;                          { System.RFloat }
  Re := (Re - 1.5) * Re / 3.0;      { System.RSub/RMul/RDiv }
  I := Round(Re);                   { System.RRound }
  I := Random(10);                  { System.RandInt }
  Randomize;                        { System.InitRand }
  Str(I, S);                        { System.StrInt }
  Assign(F, 'X.DAT');               { System.AssignFile }
  Reset(F, 1);                      { System.ResetFile, InOutCheck }
  Rewrite(F, 1);                    { System.RewriteFile }
  BlockRead(F, Buf, 1);             { System.ReadBlock }
  BlockWrite(F, Buf, 1);            { System.WriteBlock }
  Seek(F, 0);                       { System.SeekFile }
  Close(F);                         { System.CloseFile }
  {$I-} Close(F); {$I+}
  W := IOResult;                    { System.GetIORes }
  Move(Buf, X, 4);                  { System.MoveMem }
  FillChar(Buf, SizeOf(Buf), 0);    { System.FillMem }
  B := Ord(UpCase(Chr(B)));         { System.UpperCase }
  WriteLn(S);                       { System.WriteStr/WriteLine }
  Halt;                             { System.HaltTurbo }
end;


end.
