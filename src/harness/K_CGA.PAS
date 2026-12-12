program K_Cga;
{ Harness: unit Cga (CMONKEY 17e2) with CMONKEY's runtime set (RtlSetC). Check: scripts/tpcmp
  build/pascal/K_CGA/K_CGA.EXE --module CMONKEY --src src/pascal/harness --only CGA }
uses Crt, Dos, RtlSetC, Cga;
begin
  Runtime;
  DrawTile;
  DrawTileLeftHalf;
  DrawTileRightHalf;
  ShowPlayfield;
  FillRect(0, 0, 1, 2, 0);
  PutSpriteMasked(0, 0, 1, 1, 0, 0);
  PutImage(0, 0, 1, 2, 0, 0);
  PutPicture(0, 0);
  InitMode04;
  SetPalette(1);
end.
