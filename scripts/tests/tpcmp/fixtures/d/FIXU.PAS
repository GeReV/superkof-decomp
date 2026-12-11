unit FixU;
{ tpcmp fixture: a small unit with globals, a 1-based array, System calls and a near call. }
{$S+}
interface

procedure Bump(N: Integer);
function Total: Word;

implementation

var
  Count: Word;
  Table: array[1..8] of Byte;
  Name: string[10];

{ FUNCTION: FIX 0001:0000 Helper }
procedure Helper(K: Byte);
begin
  Table[K] := K;
  Name := 'abc';
end;

{ FUNCTION: FIX 0001:0010 Bump }
procedure Bump(N: Integer);
begin
  Inc(Count, N);
  Helper(Count and 7 + 1);
end;

{ FUNCTION: FIX 0001:0018 Orphan }
{ FUNCTION: FIX 0001:0020 Total }
function Total: Word;
begin
  Total := Count + Table[1];
end;

{ FUNCTION: FIX 0001:0030 FixUInit }
begin
  Count := 0;
  FillChar(Table, SizeOf(Table), 0);
end.
