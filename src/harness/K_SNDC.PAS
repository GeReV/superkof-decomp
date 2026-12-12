program K_SNDC;
{ The CGA build's harness for unit Sound: K_SND.PAS's program with CMONKEY's runtime set (RtlSetC).
  Check: scripts/tpcmp build/pascal/K_SNDC/K_SNDC.EXE --module CMONKEY --src src/pascal/harness --only SOUND }
uses Crt, Dos, RtlSetC, Sound;
begin
  Runtime;
  PlayTune(Output, 1, 0); Stop; Uninstall;
end.
