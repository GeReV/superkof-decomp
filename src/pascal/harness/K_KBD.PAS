program K_Kbd;
{ Milestone 1 harness: unit Kbd (17b1) linked with the game's exact runtime set (RtlSet), so
  calls into Dos/System compare as equal SEG:offset. Check: scripts/tpcmp build/pascal/K_KBD/K_KBD.EXE
  --src src/pascal/harness --only KBD }
uses Crt, Dos, RtlSet, Kbd;
begin
  Runtime;
  if KeyPressed then
    Flush;
  if ReadScan = 1 then
    Uninstall;
end.
