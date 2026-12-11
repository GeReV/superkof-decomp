program EMonkey;
{ Super Kof (BUG Multisystem, 1991), EGA build: the main program, EMONKEY segment 1000 (CODE_0).

  Both builds share everything but the statement part: MONKEY.INC holds the declarations, the
  forwards and the routines (M1..M5.INC), with $IFDEF CGA where the CGA build (CMONKEY.PAS)
  differs. The statement part stays in each program file: TP 6.0 refuses a statement part in an
  include file, wholly or in part.
  Compiles to a byte-identical EMONKEY.EXE (2026-12-10). }
{$I MONKEY.INC}

{ FUNCTION: EMONKEY 1000:73d3 entry }
begin
  Rsc.Open;
  GetMem(vid_PictureBuffer, 15360);
  game_LastBiosTick := 0;
  Sound.Install;
  Randomize;

  Ega.InitMode0D;
  game_UnusedFlag := 0;
  hud_DrawScreenLayout;

  Assign(hs_File, 'score.dat');
  {$I-} Reset(hs_File, 1); {$I+}
  if IOResult = 0 then
  begin
    BlockRead(hs_File, hs_Table, 88, game_FrameCounter);
    System.Close(hs_File);
  end
  else
    for game_LoopIndex := 1 to 10 do      { 10, not 8: entries 9 and 10 overrun into hud_DigitFont }
    begin
      hs_Table[game_LoopIndex].Name := '      ';
      hs_Table[game_LoopIndex].Score := 0;
    end;

  spr_LoadGraphics;
  spr_MakeRecolouredCopy(7, 1, 1, 3, 4, spr_Table[$21]);
  spr_MakeRecolouredCopy(9, 2, 1, 3, 4, spr_Table[$22]);
  spr_MakeRecolouredCopy(10, 0, 2, 3, 4, spr_Table[$23]);
  spr_MakeRecolouredCopy(11, 0, 2, 3, 4, spr_Table[$24]);
  spr_MakeRecolouredCopy(24, 2, 1, 3, 4, spr_Table[$25]);
  spr_MakeRecolouredCopy(7, 1, 3, 2, 2, spr_Table[$26]);
  spr_MakeRecolouredCopy(17, 255, 2, 3, 4, spr_Table[$28]);
  spr_MakeRecolouredCopy(3, 2, 1, 3, 4, spr_Table[$2A]);
  spr_MakeRecolouredCopy(3, 1, 2, 1, 4, spr_Table[$2B]);
  spr_MakeRecolouredCopy(32, 1, 2, 3, 2, spr_Table[$27]);
  spr_MakeRecolouredCopy(1, 1, 2, 3, 2, spr_Table[$29]);

  g_objects[0].Sprite := 0;
  game_Score := 0;
  game_NextLifeScore := 10000;

  repeat
    game_Level := 1;
    obj_Count := 0;
    obj_Spawn(5, 80, 1, 1, KIND_PLAYER, 10);

    repeat
      game_ScoreChanged := 1;
      lvl_SetupLevel;

      if game_Level = 1 then
      begin
        hud_RefillEnergyBar;

        game_LoopIndex := 9;

        while (hs_Table[game_LoopIndex - 1].Score < game_Score) and (game_LoopIndex > 1) do
          Dec(game_LoopIndex);

        if game_LoopIndex < 9 then
          hs_EnterName(game_LoopIndex);

        if snd_Enabled then
          Sound.PlayTune(snd_TuneTitle, 53, 0);

        game_FrameCounter := 0;
        game_EntryMode := 2;
        game_Score := 0;
        game_EntryY := 50;
        game_EntryX := 64;
        game_EntryFrame := 1;
        game_EntryMode := 2;

        hud_SetLives(6);
        FillChar(lvl_PresentFlags, 85, True);
        FillChar(hud_ItemFlags, 6, False);
        hud_ClearItemBox;
        game_FollowerOn := False;
        p1_SuperJumpTimer := 0;
        p1_InvincibleTimer := 0;

        attract_RunTitleLoop;
      end;

      if game_EntryMode = 0 then
      begin
        game_EntryX := lvl_MapWidth * 2 - 3;
        game_EntryY := g_objects[1].Y;
        game_EntryFrame := g_objects[1].Frame;
      end
      else if game_EntryMode = 1 then
      begin
        game_EntryX := 1;
        game_EntryY := g_objects[1].Y;
        game_EntryFrame := g_objects[1].Frame;
      end;

      game_ScrollInNext := 1;
      g_objects[1].Y := game_EntryY;
      g_objects[1].X := game_EntryX;
      g_objects[1].Frame := game_EntryFrame;

      Ega.SetDrawPage(0);
      Ega.ShowPage(0);
      game_PlayRoom;

      if g_objects[1].Hp = 0 then
      begin
        hud_LoseLife;
        hud_RefillEnergyBar;

        if p1_SuperJumpTimer > 0 then
        begin
          hud_EraseItemOnPage(1, 0, 1);
          hud_EraseItemOnPage(1, 0, 0);
          p1_SuperJumpTimer := 0;
        end;

        if p1_InvincibleTimer > 0 then
        begin
          hud_EraseItemOnPage(0, 1, 1);
          hud_EraseItemOnPage(0, 1, 0);
          p1_InvincibleTimer := 0;
        end;
      end;

      if g_objects[1].Kind <> KIND_UNUSED_3 then
        g_objects[1].Kind := KIND_PLAYER;

      if (game_Level > 1) and (game_Level <= 16) then
        scr_ShowPictureWaitKey($1E230, True);
    until game_Lives = 0;
  until False;
end.
