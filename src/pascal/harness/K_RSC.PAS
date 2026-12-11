program K_Rsc;
{ Unit harness: Rsc (177d) with the game runtime set. }
uses Crt, Dos, RtlSet, Rsc;
var X: array[1..4] of Byte;
begin
  Runtime;
  Open; Read(X, 5, 4); Close;
end.
