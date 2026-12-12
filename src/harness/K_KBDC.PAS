program K_KBDC;
{ The CGA build's harness for unit Kbd: K_KBD.PAS's program with CMONKEY's runtime set (RtlSetC).
  Check: scripts/tpcmp build/pascal/K_KBDC/K_KBDC.EXE --module CMONKEY --src src/pascal/harness --only KBD }
uses Crt, Dos, RtlSetC, Kbd;
begin
  Runtime;
  if KeyPressed then
    Flush;
  if ReadScan = 1 then
    Uninstall;
end.
