program K_Snd;
{ Unit harness: Sound (1797) with the game runtime set. }
uses Crt, Dos, RtlSet, Sound;
begin
  Runtime;
  PlayTune(Output, 1, 0); Stop; Uninstall;
end.
