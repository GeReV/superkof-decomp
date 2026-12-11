program K_Ega;
{ Unit harness: Ega (17ca) with the game runtime set; calls every routine so all are linked. }
uses Crt, Dos, RtlSet, Ega;
var B: array[1..4] of Byte;
begin
  Runtime;
  SpeakerSweep(1, 2, 3); SetSeqReg(1, 2); SetGcReg(1, 2); SetCrtcReg(1, 2);
  SetDrawPage(0); ShowPage(0); InitMode0D;
  PutPlanes(1, 2, 3, 4, 5, 6, 7, 8, B, B, B, B);
  PutPlanesMasked(1, 2, 3, 4, 5, 6, 7, 8, B, B, B, B, B);
  PutSpriteMasked(1, 2, 3, 4, 5, 6, 7, 8, @B);
  FillRect(1, 2, 3, 4, 5); FillRectPx(1, 2, 3, 4, 5);
end.
