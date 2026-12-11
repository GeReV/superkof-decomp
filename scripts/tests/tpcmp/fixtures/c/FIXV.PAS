unit FixV;
{ tpcmp fixture: shifts System and DGROUP. }
interface
var Pad: array[1..40] of Byte;
procedure Spin;
implementation
procedure Spin;
begin
  Pad[3] := 1;
end;
begin
  Spin;
end.
