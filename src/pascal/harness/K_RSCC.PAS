program K_RSCC;
{ The CGA build's harness for unit Rsc: K_RSC.PAS's program with CMONKEY's runtime set (RtlSetC).
  Check: scripts/tpcmp build/pascal/K_RSCC/K_RSCC.EXE --module CMONKEY --src src/pascal/harness --only RSC }
uses Crt, Dos, RtlSetC, Rsc;
var X: array[1..4] of Byte;
begin
  Runtime;
  Open; Read(X, 5, 4); Close;
end.
