{ M4: EMONKEY 1000:369a..5af7, CMONKEY 1000:33fd..5812. Included by MONKEY.INC, shared by EMONKEY.PAS and
  CMONKEY.PAS ($DEFINE CGA). }

{ FUNCTION: EMONKEY 1000:369a game_PlayRoom }
{ FUNCTION: CMONKEY 1000:33fd game_PlayRoom }
procedure game_PlayRoom;
type
  PObj = ^TObject;
var
  J: Byte;
begin
  obj_ProjectileCount := 0;
  evt_QueueCount := 0;

  for game_LoopIndex := 1 to 2 do
    with p1_TrailSlots[game_LoopIndex] do
    begin
      X := g_objects[1].X;
      Y := g_objects[1].Y;
      Frame := g_objects[1].Frame;
    end;

  p1_ResetFollowerTrail;

  game_HelpRequest := 0;
  game_EndCountdown := 0;
  g_objects[1].Sprite := 1;

  repeat
    repeat
    until Abs(Mem[$40:$6C] - game_LastBiosTick) >= 2;

    game_LastBiosTick := Mem[$40:$6C];

    if (g_objects[1].X <= -1) and (game_Level > 1) then
    begin
      game_EntryMode := 0;
      Dec(game_Level);
      Exit;
    end
    else if (game_Level < 20) and (g_objects[1].X >= lvl_MapWidth * 2 - 1) then
    begin
      Inc(game_Level);
      game_EntryMode := 1;
      Exit;
    end;

{$IFNDEF CGA}
    Ega.SetDrawPage(1 - Ega.DrawPage);
{$ENDIF}

    if p1_InvincibleTimer > 0 then
    begin
      Dec(p1_InvincibleTimer);

      if p1_InvincibleTimer = 20 then
        hud_EraseItemOnPage(0, 1, 0);

      if p1_InvincibleTimer = 0 then
      begin
        hud_EraseItemOnPage(0, 1, 1);
        g_objects[1].Sprite := 1;
      end;
    end;

    if p1_SuperJumpTimer > 0 then
    begin
      Dec(p1_SuperJumpTimer);

      if p1_SuperJumpTimer = 20 then
        hud_EraseItemOnPage(1, 0, 0);

      if p1_SuperJumpTimer = 0 then
        hud_EraseItemOnPage(1, 0, 1);
    end;

    if (game_Level = 20) and (g_objects[1].X > 50) then
    begin
      if game_ScrollX < 50 then
        Inc(game_ScrollX);
    end
    else if g_objects[1].X - game_ScrollX > 14 then
      game_ScrollX := g_objects[1].X - 14
    else if g_objects[1].X - 8 < game_ScrollX then
      game_ScrollX := g_objects[1].X - 8;

    if game_ScrollX < 0 then
      game_ScrollX := 0;

    if game_ScrollX div 2 + 12 >= lvl_MapWidth then
      game_ScrollX := (lvl_MapWidth - 12) * 2;

    map_DrawPlayfield;
    Inc(game_FrameCounter);

    for game_LoopIndex := 2 to obj_Count do
      with g_objects[game_LoopIndex] do
        if Kind = KIND_DOOR then
          spr_DrawClipped(spr_Table[Sprite].Frame[Frame], Pos);

    obj_UpdateProjectiles;

    for game_LoopIndex := 1 to map_ParallaxCount do
      with map_ParallaxLayers[game_LoopIndex] do
      begin
        X := BaseX + Round((1 - 1 / spr_Table[Sprite].FrameCount) * game_ScrollX);
        spr_DrawClipped(spr_Table[Sprite].Frame[game_ScrollX mod spr_Table[Sprite].FrameCount + 1], Pos);
      end;

    coll_Blocks[1].Left := g_objects[1].X;
    coll_Blocks[1].Top := g_objects[1].Y;
    coll_Blocks[1].Right := spr_Table[g_objects[1].Sprite].Frame[g_objects[1].Frame].WidthBytes + g_objects[1].X - 1;
    coll_Blocks[1].Bottom := spr_Table[g_objects[1].Sprite].Frame[g_objects[1].Frame].Rows + g_objects[1].Y - 1;
    coll_Blocks[1].Class_ := 3;

    for game_LoopIndex := obj_Count downto 1 do
      with g_objects[game_LoopIndex] do
      begin
        if game_LoopIndex = 1 then
          coll_BlockCount := 0
        else
          coll_BlockCount := 1;

        if (Y > $A5) and (Kind <> KIND_BOUNCING_BLOB) then
        begin
          if game_LoopIndex = 1 then
          begin
            if g_objects[1].Kind = KIND_PLAYER then
            begin
              g_objects[1].Hp := 0;
              game_EntryMode := 3;
              Exit;
            end;
          end
          else
          begin
            g_objects[game_LoopIndex] := g_objects[obj_Count];
            Dec(obj_Count);
          end;
        end
        else
          case Kind of
            KIND_DYING:
              begin
                if (Aux <> 255) or (game_FrameCounter mod 2 = 0) then
                  Inc(Frame);

                if Frame > spr_Table[Sprite].FrameCount then
                begin
                  g_objects[game_LoopIndex] := g_objects[obj_Count];
                  Dec(obj_Count);
                end;

                evt_QueueSound(SND_DYING);
              end;
            KIND_PLAYER_DEAD:
              begin
                Dec(Y, 4);

                if Y < -10 then
                begin
                  game_EntryMode := 3;
                  Exit;
                end;
              end;
            KIND_ITEM:
              if Hp = 0 then
              begin
                g_objects[game_LoopIndex] := g_objects[obj_Count];
                Dec(obj_Count);
              end;
            KIND_PLAYER:
              if Hp = 0 then
              begin
                Frame := 13;
                Sprite := 1;
                Kind := 5;
              end
              else
              begin
                if Frame >= 9 then
                  if Frame = 11 then
                    Frame := 1
                  else if Frame = 12 then
                    Frame := 5
                  else if Frame = 9 then
                    Frame := 1
                  else
                    Frame := 5;

                if p1_InvincibleTimer > 0 then
                  Sprite := 42 - Sprite;

                coll_BuildObjectBlocks;
                coll_AddMapBlocksAround(game_LoopIndex);

                if Dy < 14 then
                  if Kbd.KeyDown[SC_UP] and (Dy < 0) then
                    Inc(Dy)
                  else
                    Inc(Dy, 2);

                Dx := Ord(Kbd.KeyDown[SC_RIGHT]) - Ord(Kbd.KeyDown[SC_LEFT]);

                if Dx <> 0 then
                  obj_MoveXCollide(PObj(@X)^);

                if Dy <> 0 then
                  obj_MoveYCollide(PObj(@X)^);

                obj_ProbeGround(PObj(@X)^);

                if (GroundClass = 1) or (GroundClass = 4) then
                begin
                  if (Frame = 4) or (Frame = 8) then
                    evt_QueueSound(SND_LAND);

                  if Dx > 0 then
                  begin
                    if Frame <> 1 then
                      Frame := 1
                    else
                      Frame := 2;
                  end
                  else if Dx < 0 then
                  begin
                    if Frame <> 5 then
                      Frame := 5
                    else
                      Frame := 6;
                  end
                  else if Frame <= 4 then
                    Frame := 1
                  else
                    Frame := 5;

                  if Kbd.KeyDown[SC_UP] then
                    Dy := -9 - Ord(p1_SuperJumpTimer > 0) * 2;
                end
                else
                begin
                  if Dx > 0 then
                    Frame := 4
                  else if Dx < 0 then
                    Frame := 8
                  else if Frame < 5 then
                    Frame := 4
                  else
                    Frame := 8;

                  if Dy < 0 then
                    Dec(Frame);
                end;

                if GroundClass = 2 then
                begin
                  Dy := -9 - Ord(p1_SuperJumpTimer > 0) * 2;

                  if (g_objects[GroundBlock + 1].Kind <> KIND_ITEM) and (g_objects[GroundBlock + 1].Hp > 0) then
                    obj_HitAndScore(GroundBlock + 1, 2);

                  evt_QueueSound(SND_STOMP);
                end;

                if Kbd.KeyDown[SC_M] and hud_ItemFlags[SLOT_SCROLL] then
                begin
                  for J := 2 to obj_Count do
                    if (g_objects[J].Kind <> KIND_DYING) and (g_objects[J].Kind <> KIND_PLAYER_DEAD) and
                      (g_objects[J].Kind <> KIND_ITEM) and (g_objects[J].Kind <> KIND_DOOR) then
                      obj_HitAndScore(J, 4);

                  hud_EraseItemOnPage(2, 0, 0);
                  hud_EraseItemOnPage(2, 0, 1);
                end;

                if Kbd.KeyDown[SC_DOWN] and ((GroundClass = 1) or (GroundClass = 4)) then
                begin
                  Aux := coll_FindDoorAtPlayer;

                  if g_objects[Aux].Aux = DOOR_HIGH_SCORES then
                  begin
                    if snd_Enabled then
                      Sound.PlayTune(snd_TuneHighScore, 55, 0);

                    hs_ShowTable(1);

                    if snd_Enabled then
                      Sound.PlayTune(snd_TuneTitle, 53, 0);
                  end
                  else if Aux > 0 then
                    if ((g_objects[Aux].Aux <> DOOR_NEEDS_MONKEY) or hud_ItemFlags[SLOT_MONKEY]) and
                      ((g_objects[Aux].Aux <> DOOR_NEEDS_KEY) or hud_ItemFlags[SLOT_KEY]) then
                    begin
                      lvl_EnterDoor(Aux);
                      Exit;
                    end
                    else
                      evt_QueueSound(SND_LOCKED);
                end;

                if (Kbd.KeyDown[SC_SPACE] or Kbd.KeyDown[SC_PAD5]) and hud_ItemFlags[SLOT_FIREBALL] and
                  (obj_ProjectileCount < 5) then
                begin
                  if Frame <= 4 then
                    Frame := 9
                  else
                    Frame := 10;

                  if Kbd.KeyDown[SC_PAD5] then
                    Inc(Frame, 2);

                  Inc(obj_ProjectileCount);
                  obj_Projectiles[obj_ProjectileCount].Y := Y + 5;

                  if (Frame = 11) or (Frame = 12) then
                  begin
                    obj_Projectiles[obj_ProjectileCount].Dy := -16;
                    obj_Projectiles[obj_ProjectileCount].Dx := 0;
                    obj_Projectiles[obj_ProjectileCount].X := X + 12 - Frame;
                    obj_Projectiles[obj_ProjectileCount].Image := 4;
                    Dec(obj_Projectiles[obj_ProjectileCount].Y, 20);
                  end
                  else
                  begin
                    obj_Projectiles[obj_ProjectileCount].Dy := 0;

                    if Frame = 9 then
                    begin
                      obj_Projectiles[obj_ProjectileCount].Dx := 2;
                      obj_Projectiles[obj_ProjectileCount].X := X + 3;
                      obj_Projectiles[obj_ProjectileCount].Image := 0;
                    end
                    else
                    begin
                      obj_Projectiles[obj_ProjectileCount].Dx := -2;
                      obj_Projectiles[obj_ProjectileCount].X := X - 3;
                      obj_Projectiles[obj_ProjectileCount].Image := 2;
                    end;
                  end;

                  evt_QueueSound(SND_SHOT);
                  Kbd.KeyDown[SC_SPACE] := False;
                  Kbd.KeyDown[SC_PAD5] := False;
                end;

                if coll_PlayerTouchesDeadly then
                  p1_DrainEnergy(Hp)
                else
                begin
                  Aux := coll_FindTouchedEnemyOrItem;

                  if Aux > 0 then
                    if g_objects[Aux].Kind = KIND_ITEM then
                    begin
                      g_objects[Aux].Hp := 0;

                      case g_objects[Aux].Frame of
                        ITEM_RING:
                          begin
                            hud_AddItem(ITEM_RING, 0, 1);
                            p1_InvincibleTimer := 200;
                          end;
                        ITEM_FIREBALL:
                          hud_AddItem(ITEM_FIREBALL, 0, 0);
                        ITEM_BOOTS:
                          begin
                            hud_AddItem(ITEM_BOOTS, 1, 0);
                            p1_SuperJumpTimer := 255;
                          end;
                        ITEM_POTION:
                          if (g_objects[1].Hp = 10) and (game_Lives < 6) then
                          begin
                            hud_SetLives(game_Lives + 1);
                            evt_QueueSound(SND_EXTRA_LIFE);
                          end
                          else
                            hud_RefillEnergyBar;
                        ITEM_SCROLL:
                          hud_AddItem(ITEM_SCROLL, 2, 0);
                        ITEM_KEY:
                          hud_AddItem(ITEM_KEY, 1, 1);
                        ITEM_MONKEY:
                          begin
                            hud_AddItem(ITEM_MONKEY, 2, 1);
                            game_FollowerOn := True;
                            p1_ResetFollowerTrail;
                          end;
                        ITEM_MONEY_BAG:
                          Inc(game_Score, 250);
                        ITEM_DIAMOND:
                          Inc(game_Score, 500);
                        ITEM_RUBY:
                          Inc(game_Score, 1000);
                        ITEM_CHEST:
                          Inc(game_Score, 2000);
                      end;

                      if (g_objects[Aux].Frame <> ITEM_RING) and (g_objects[Aux].Frame <> ITEM_BOOTS) then
                        lvl_PresentFlags[g_objects[Aux].Aux] := False;

                      if g_objects[Aux].Frame >= ITEM_MONEY_BAG then
                        game_ScoreChanged := 1;
                    end
                    else
                    begin
                      if (p1_InvincibleTimer = 0) and (g_objects[Aux].Hp > 0) then
                        p1_DrainEnergy(g_objects[Aux].Hp div 2 + 1);

                      g_objects[Aux].Hp := 0;
                    end;
                end;
              end;
            KIND_CHASE_HOPPER:
              if Hp = 0 then
              begin
                Frame := 7;
                Kind := 4;
              end
              else
              begin
                coll_AddMapBlocksAround(game_LoopIndex);

                if Dy < 14 then
                  Inc(Dy, 2);

                Dx := Ord(g_objects[1].X > X) - Ord(g_objects[1].X < X);

                if Dx <> 0 then
                  obj_MoveXCollide(PObj(@X)^);

                if Dy <> 0 then
                  obj_MoveYCollide(PObj(@X)^);

                obj_ProbeGround(PObj(@X)^);

                if (GroundClass = 1) or (GroundClass = 4) then
                begin
                  if (Frame = 3) or (Frame = 6) then
                    evt_QueueSound(SND_LAND);

                  if Dx > 0 then
                  begin
                    if Frame <> 1 then
                      Frame := 1
                    else
                      Frame := 2;
                  end
                  else if Dx < 0 then
                  begin
                    if Frame <> 4 then
                      Frame := 4
                    else
                      Frame := 5;
                  end
                  else if Frame < 4 then
                    Frame := 1
                  else
                    Frame := 4;

                  if (g_objects[1].Y + 15 < Y) and ((g_objects[1].X + 1 < X) or (X + 1 < g_objects[1].X)) and
                    (Random(3) = 0) then
                    Dy := -11;
                end
                else if Dx > 0 then
                  Frame := 3
                else if Dx < 0 then
                  Frame := 6
                else if Frame < 4 then
                  Frame := 3
                else
                  Frame := 6;
              end;
            KIND_SLOW_WALKER:
              if Hp = 0 then
              begin
                Frame := 5;
                Kind := 4;
              end
              else
              begin
                if g_objects[1].X + 1 < X then
                  Dx := -1
                else if g_objects[1].X > X then
                  Dx := 1
                else
                  Dx := 0;

                if Dy < 14 then
                  Inc(Dy, 2);

                coll_AddMapBlocksAround(game_LoopIndex);
                obj_ProbeGround(PObj(@X)^);

                if (GroundClass = 1) or (GroundClass = 4) then
                  if Dx > 0 then
                  begin
                    if Frame = 1 then
                      Frame := 2
                    else
                    begin
                      obj_MoveXCollide(PObj(@X)^);
                      Frame := 1;
                    end;
                  end
                  else if Dx < 0 then
                    if Frame = 3 then
                      Frame := 4
                    else
                    begin
                      obj_MoveXCollide(PObj(@X)^);
                      Frame := 3;
                    end;

                if Dy <> 0 then
                  obj_MoveYCollide(PObj(@X)^);
              end;
            KIND_FAST_WALKER:
              if Hp = 0 then
              begin
                Frame := 5;
                Kind := 4;
              end
              else
              begin
                if g_objects[1].X + 1 < X then
                  Dx := -1
                else if g_objects[1].X > X then
                  Dx := 1
                else
                  Dx := 0;

                if Dy < 14 then
                  Inc(Dy, 2);

                coll_AddMapBlocksAround(game_LoopIndex);
                obj_ProbeGround(PObj(@X)^);

                if (GroundClass = 1) or (GroundClass = 4) then
                begin
                  if Dx > 0 then
                  begin
                    if Frame = 1 then
                      Frame := 2
                    else
                      Frame := 1;
                  end
                  else if Dx < 0 then
                    if Frame = 3 then
                      Frame := 4
                    else
                      Frame := 3;
                end
                else if Dx > 0 then
                  Frame := 1
                else if Dx < 0 then
                  Frame := 3;

                if Dy <> 0 then
                  obj_MoveYCollide(PObj(@X)^);

                obj_MoveXCollide(PObj(@X)^);
              end;
            KIND_PATROLLER:
              begin
                coll_AddMapBlocksAround(game_LoopIndex);

                if Dx < 0 then
                begin
                  if Frame < 3 then
                    Inc(Frame)
                  else
                    Frame := 1;
                end
                else if (Frame > 3) and (Frame < 6) then
                  Inc(Frame)
                else
                  Frame := 4;

                SavedDx := Dx;
                obj_MoveXCollide(PObj(@X)^);

                if SavedDx = 0 then
                  SavedDx := -2;

                if Dx = 0 then
                  Dx := -SavedDx;
              end;
            KIND_BOUNCING_BALL:
              begin
                Hp := 1;

                if Dx < 0 then
                begin
                  Inc(Frame);

                  if Frame > spr_Table[Sprite].FrameCount then
                    Frame := 1;
                end
                else if Dx > 0 then
                begin
                  Dec(Frame);

                  if Frame = 0 then
                    Frame := spr_Table[Sprite].FrameCount;
                end;

                SavedDy := Dy;
                SavedDx := Dx;

                if Dy < 14 then
                  Inc(Dy, 2);

                coll_AddMapBlocksAround(game_LoopIndex);
                obj_MoveXCollide(PObj(@X)^);
                obj_MoveYCollide(PObj(@X)^);
                obj_ProbeGround(PObj(@X)^);

                if (GroundClass = 1) or (GroundClass = 4) then
                  Dy := -Round(SavedDy * 0.9);

                if (Dx = 0) and (Dy <> 0) then
                  Dx := -SavedDx;
              end;
            KIND_HOPPER:
              if Hp = 0 then
              begin
                Frame := 2;
                Kind := 4;
              end
              else
              begin
                Dx := Ord(g_objects[1].X > X) - Ord(g_objects[1].X < X);

                if Dy < 14 then
                  Inc(Dy, 2);

                coll_AddMapBlocksAround(game_LoopIndex);

                if Aux = 0 then
                  obj_MoveXCollide(PObj(@X)^);

                obj_MoveYCollide(PObj(@X)^);
                obj_ProbeGround(PObj(@X)^);

                if (GroundClass = 1) or (GroundClass = 4) then
                begin
                  Dy := -15;
                  Aux := 0;
                end;
              end;
            KIND_BOSS_L8:
              if Hp = 0 then
              begin
                Frame := 3;
                Kind := 4;

                for J := 3 to obj_Count do
                begin
                  g_objects[J].Kind := 25;
                  g_objects[J].Aux := J - 2;
                end;

                map_PatchLevel8AfterBoss;
                lvl_PresentFlags[1] := False;
              end
              else
              begin
                if Dy < 14 then
                  Inc(Dy, 2);

                coll_AddMapBlocksAround(game_LoopIndex);

                SavedDx := Dx;

                if SavedDx = 0 then
                  SavedDx := Random(2) * 2 - 1;

                obj_MoveXCollide(PObj(@X)^);
                obj_MoveYCollide(PObj(@X)^);

                if Dx = 0 then
                  Dx := -SavedDx;

                if Dx > 0 then
                  Frame := 1
                else
                  Frame := 2;

                obj_ProbeGround(PObj(@X)^);

                if (GroundClass = 1) or (GroundClass = 4) then
                  Dy := -12;
              end;
            KIND_BOSS_L8_SEGMENT:
              begin
                X := g_objects[game_LoopIndex - 1].X;
                Y := g_objects[game_LoopIndex - 1].Y;
              end;
            KIND_FUSE:
              if Aux = 0 then
              begin
                Frame := 2;
                Kind := 4;
              end
              else
                Dec(Aux);
            KIND_BOSS_L12:
              if Hp = 0 then
              begin
                lvl_PresentFlags[2] := False;
                Aux := 255;
                Frame := 3;
                Kind := 4;
              end
              else
              begin
                if Frame = 1 then
                begin
                  Frame := 2;

                  if (Random(4) = 0) and (obj_Count < 15) then
                  begin
                    obj_Spawn(X - 1, Y + 5, 1, 10, 14, 2);
                    g_objects[obj_Count].Aux := 0;
                  end;
                end
                else if Frame = 3 then
                begin
                  Frame := 2;
                  Aux := 1;
                end
                else if Frame = 2 then
                  if Aux = 1 then
                  begin
                    Aux := 0;
                    Frame := 1;
                  end
                  else
                    Frame := 3;

                if Y >= 85 then
                  Dy := -2;

                if Y <= 70 then
                  Dy := 2;

                Inc(Y, Dy);

                if Hp < 7 then
                  Sprite := 37;
              end;
            KIND_HOMING_MISSILE:
              if (X < 42) or (Hp = 0) then
              begin
                g_objects[game_LoopIndex] := g_objects[obj_Count];
                Dec(obj_Count);
              end
              else
              begin
                Dec(X);

                if Frame < 3 then
                  Inc(Y, 3)
                else if Frame = 4 then
                  Inc(Y)
                else if g_objects[1].Y < Y then
                  Dec(Y)
                else if g_objects[1].Y > Y then
                  Inc(Y);

                if Frame < 5 then
                  Inc(Frame);
              end;
            KIND_BOSS_L20:
              if Hp = 0 then
              begin
                Frame := 5;
                Kind := 4;
                X := 65;
                lvl_PresentFlags[4] := False;
                Aux := 255;
                game_EndCountdown := 20;
              end
              else
              begin
                if Frame = 2 then
                begin
                  if Aux = 1 then
                  begin
                    Frame := 3;
                    Aux := 0;
                  end
                  else if Random(2) = 0 then
                    Frame := 1
                  else
                    Frame := 4;
                end
                else if Frame = 3 then
                begin
                  Frame := 2;
                  Aux := 0;
                end
                else
                begin
                  Frame := 2;
                  Aux := 1;
                end;

                if (Frame = 4) and (obj_Count < 15) then
                begin
                  obj_Spawn(X - 1, Y + 28, 1, 30, 7, 3);
                  g_objects[obj_Count].Dy := 8;
                end;

                if Frame = 4 then
                begin
                  X := 63;
                  Aux := 1;
                end
                else if Frame = 1 then
                  X := 65
                else
                  X := 64;

                if Y >= 80 then
                  Dy := -2;

                if Y <= 66 then
                  Dy := 2;

                Y := Y + Dy;
              end;
            KIND_BOSS_L16:
              if Hp = 0 then
              begin
                Frame := 4;
                lvl_PresentFlags[3] := False;
                Aux := 255;
                Kind := 4;
              end
              else if Frame = 2 then
                Frame := 3
              else if Frame = 3 then
              begin
                if Random(7) = 0 then
                  Frame := 1;
              end
              else if Frame = 1 then
              begin
                Frame := 2;

                if obj_Count < 15 then
                begin
                  obj_Spawn(X, Y, 1, 8, 12, 0);
                  g_objects[obj_Count].Dy := Random(20) - 10;
                  g_objects[obj_Count].SavedDy := g_objects[obj_Count].Dy;
                  g_objects[obj_Count].Dx := -1;
                end;
              end;
            KIND_BOMBER:
              if Aux > 0 then
              begin
                Dec(Aux);

                if Hp = 0 then
                begin
                  Frame := 5;
                  Kind := 4;
                end;
              end
              else
              begin
                Dy := (Ord(g_objects[1].Y - 40 > Y) - Ord(g_objects[1].Y - 40 < Y)) * 3;
                Dx := Ord(g_objects[1].X > X) - Ord(g_objects[1].X < X);
                coll_AddMapBlocksAround(game_LoopIndex);

                if Dx < 0 then
                  Frame := 2
                else
                  Frame := 1;

                obj_MoveXCollide(PObj(@X)^);
                obj_MoveYCollide(PObj(@X)^);

                if ((g_objects[1].Y > Y) and (X = g_objects[1].X)) or (Hp = 0) then
                begin
                  if Frame = 1 then
                  begin
                    Frame := 3;

                    if obj_Count < 15 then
                      obj_Spawn(X + 1, Y, 1, Sprite + 1, 15, 1);
                  end
                  else if Frame = 2 then
                  begin
                    Frame := 4;

                    if obj_Count < 15 then
                      obj_Spawn(X, Y, 1, Sprite + 1, 15, 1);
                  end;

                  g_objects[obj_Count].Dy := 8;
                  Aux := 10;

                  if Hp = 0 then
                  begin
                    Frame := 5;
                    Kind := 4;
                  end;
                end;
              end;
            KIND_BOSS_L12_RIDER:
              if g_objects[2].Kind = KIND_DYING then
              begin
                g_objects[game_LoopIndex] := g_objects[obj_Count];
                Dec(obj_Count);
              end
              else
                Y := g_objects[2].Y + 17 + g_objects[2].Dy;
            KIND_HOMING_FLYER:
              if Hp = 0 then
              begin
                Frame := 3;
                Kind := 4;
              end
              else
              begin
                Dy := (Ord(g_objects[1].Y + 5 > Y) - Ord(g_objects[1].Y + 5 < Y)) * 2;
                Dx := Ord(g_objects[1].X > X) - Ord(g_objects[1].X < X);
                X := X + Dx;
                obj_MoveYCollide(PObj(@X)^);

                if Dx > 0 then
                  Frame := 2
                else
                  Frame := 1;
              end;
            KIND_BOUNCING_BLOB:
              begin
                Inc(Frame);

                if Frame > spr_Table[Sprite].FrameCount then
                  Frame := 1;

                if Dy < 0 then
                  Inc(Dy)
                else
                  Inc(Dy, 2);

                if Y > 165 then
                  Dy := -14;

                obj_MoveYCollide(PObj(@X)^);
              end;
            KIND_CEILING_DROPPER:
              if Aux > 0 then
              begin
                Dec(Aux);

                if Hp = 0 then
                begin
                  Frame := 3;
                  Kind := 4;
                end;

                if Aux = 0 then
                  Frame := 1;
              end
              else if (X = g_objects[1].X) or (X + 1 = g_objects[1].X) or (Hp = 0) then
              begin
                Frame := 2;

                if obj_Count < 15 then
                begin
                  obj_Spawn(X + 1, Y + 10, 1, 20, 15, 2);
                  g_objects[obj_Count].Dy := 8;
                end;

                Aux := 3;

                if Hp = 0 then
                begin
                  Frame := 3;
                  Kind := 4;
                end;
              end;
            KIND_BOMB:
              begin
                coll_AddMapBlocksAround(game_LoopIndex);
                obj_MoveYCollide(PObj(@X)^);

                if (Dy = 0) or (Hp = 0) then
                begin
                  g_objects[game_LoopIndex] := g_objects[obj_Count];
                  Dec(obj_Count);
                end;
              end;
            KIND_GROWING_FIXTURE:
              begin
                if Frame > 1 then
                begin
                  Inc(Frame);

                  if Frame > spr_Table[Sprite].FrameCount then
                    Frame := 1;
                end;

                if (game_LoopIndex + game_FrameCounter) mod 10 = 0 then
                  Frame := 2;

                Y := BaseY - spr_Table[Sprite].Frame[Frame].Rows;
              end;
            KIND_PING_PONG_FIXTURE:
              if Frame = 2 then
              begin
                if Aux = 1 then
                  Frame := 1
                else
                  Frame := 3;
              end
              else if Frame = 3 then
              begin
                Frame := 2;
                Aux := 1;
              end
              else if Frame = 1 then
                if (game_LoopIndex + game_FrameCounter) mod 12 = 0 then
                begin
                  Frame := 2;
                  Aux := 0;
                end;
            KIND_BOUNCING_FLYER:
              if Hp = 0 then
              begin
                Frame := 7;
                Kind := 4;
              end
              else
              begin
                coll_AddMapBlocksAround(game_LoopIndex);
                SavedDx := Dx;
                SavedDy := Dy;
                obj_MoveXCollide(PObj(@X)^);
                obj_MoveYCollide(PObj(@X)^);

                if SavedDx = 0 then
                  SavedDx := -Ord(g_objects[1].X > X) + Ord(g_objects[1].X < X);

                if SavedDy = 0 then
                  SavedDy := (-Ord(g_objects[1].Y > Y) + Ord(g_objects[1].Y < Y)) * 4;

                if Dx = 0 then
                  Dx := -SavedDx;

                if Dy = 0 then
                  Dy := -SavedDy;

                if Dy > 0 then
                  Dy := 4
                else if Dy < 0 then
                  Dy := -4;

                if ((X = game_ScrollX) and (Dx < 0)) or ((game_ScrollX + 23 = X) and (Dx > 0)) then
                  Dx := -Dx;

                if ((Y <= 5) and (Dy < 0)) or ((Y >= 145) and (Dy > 0)) then
                  Dy := -Dy;

                if Dx > 0 then
                  if Aux = 1 then
                  begin
                    Frame := 1;
                    Aux := 0;
                  end
                  else if Frame < 3 then
                    Inc(Frame)
                  else
                  begin
                    Frame := 2;
                    Aux := 1;
                  end;

                if Dx < 0 then
                  if Aux = 1 then
                  begin
                    Frame := 4;
                    Aux := 0;
                  end
                  else if (Frame > 3) and (Frame < 6) then
                    Inc(Frame)
                  else
                  begin
                    Frame := 5;
                    Aux := 1;
                  end;
              end;
          end;

        if (game_LoopIndex > 1) and (not Persistent) and
          ((game_ScrollX - X > 5) or (X - game_ScrollX - 23 > 5)) then
        begin
          g_objects[game_LoopIndex] := g_objects[obj_Count];
          Dec(obj_Count);
        end;

        if game_LoopIndex = 1 then
          if g_objects[1].Frame = 10 then
            Dec(g_objects[1].X, 2)
          else if (g_objects[1].Frame = 11) or (g_objects[1].Frame = 12) then
            Dec(g_objects[1].Y, 10);

        if (game_LoopIndex <= obj_Count) and (Kind <> KIND_DOOR) then
          spr_DrawClipped(spr_Table[Sprite].Frame[Frame], Pos);

        if game_LoopIndex = 1 then
          p1_DrawCompanion;

        if game_LoopIndex = 1 then
          if g_objects[1].Frame = 10 then
            Inc(g_objects[1].X, 2)
          else if (g_objects[1].Frame = 11) or (g_objects[1].Frame = 12) then
            Inc(g_objects[1].Y, 10);

        if Kbd.KeyPressed then
        begin
          game_LastKey := Kbd.ReadScan;

{$IFDEF CGA}
          { the CGA build pauses on P alone and shows help in any state }
          if game_LastKey = SC_P then
            game_LastKey := Kbd.ReadScan
          else if game_LastKey = SC_F1 then
            game_HelpRequest := 1
{$ELSE}
          if (game_LastKey = SC_P) and Kbd.KeyDown[SC_CTRL] then
            game_LastKey := Kbd.ReadScan
          else if (game_LastKey = SC_F1) and (g_objects[1].Kind = KIND_PLAYER) then
            game_HelpRequest := 1
{$ENDIF}
          else if (game_LastKey = SC_Q) and Kbd.KeyDown[SC_CTRL] then
          begin
            if game_Level = 1 then
              game_QuitToDos
            else
            begin
              game_Level := 1;
              Exit;
            end;
          end
          else if (game_LastKey = SC_S) and Kbd.KeyDown[SC_CTRL] then
          begin
            snd_Enabled := not snd_Enabled;

            if not snd_Enabled then
              Sound.Stop
            else if game_Level = 1 then
              Sound.PlayTune(snd_TuneTitle, 53, 0);
          end;
        end;
      end;

    with p1_TrailSlots[p1_TrailSlot] do
      if game_FollowerOn and (g_objects[1].Kind = KIND_PLAYER) then
      begin
        if (g_objects[1].X <> X) or (g_objects[1].Y <> Y) or (g_objects[0].Frame = 3) or (g_objects[0].Frame = 6) then
        begin
          Inc(p1_TrailSlot);

          if p1_TrailSlot > 2 then
            p1_TrailSlot := 1;

          g_objects[0].X := p1_TrailSlots[p1_TrailSlot].X;
          g_objects[0].Y := p1_TrailSlots[p1_TrailSlot].Y + 3;
          g_objects[0].Frame := p1_TrailSlots[p1_TrailSlot].Frame;

          if g_objects[0].Frame >= 4 then
            if g_objects[0].Frame >= 7 then
            begin
              if (g_objects[0].Frame = 9) or (g_objects[0].Frame = 11) then
                g_objects[0].Frame := 1
              else if (g_objects[0].Frame = 10) or (g_objects[0].Frame = 12) then
                g_objects[0].Frame := 4
              else
                g_objects[0].Frame := 6;
            end
            else
              Dec(g_objects[0].Frame);

          p1_TrailSlots[p1_TrailSlot].X := g_objects[1].X;
          p1_TrailSlots[p1_TrailSlot].Y := g_objects[1].Y;
          p1_TrailSlots[p1_TrailSlot].Frame := g_objects[1].Frame;
        end;

        spr_DrawClipped(spr_Table[g_objects[0].Sprite].Frame[g_objects[0].Frame], g_objects[0].Pos);
      end;

{$IFDEF CGA}
    Cga.ShowPlayfield;

    if game_EndCountdown > 0 then
    begin
      Dec(game_EndCountdown);

      if game_EndCountdown < 3 then
      begin
        scr_ShowVictory;
        Exit;
      end;
    end;

    if game_HelpRequest <> 0 then
    begin
      scr_ShowHelp;
      game_HelpRequest := 0;
    end;
{$ELSE}
    if game_ScrollInNext <> 0 then
    begin
      game_ScrollInNext := 0;
      vid_ScrollInPlayfield;
      Ega.DrawPage := 0;
    end
    else
      Ega.ShowPage(Ega.DrawPage);

    if game_EndCountdown > 0 then
    begin
      Dec(game_EndCountdown);

      if (game_EndCountdown < 3) and (Ega.DrawPage = 0) then
      begin
        scr_ShowVictory;
        Exit;
      end;
    end;

    if (game_HelpRequest <> 0) and (Ega.DrawPage = 0) then
    begin
      scr_ShowHelp;
      game_HelpRequest := 0;
    end;
{$ENDIF}

    if game_ScoreChanged <> 0 then
    begin
      hud_DrawScore;
      game_ScoreChanged := 0;

      if (game_Score > game_NextLifeScore) and (game_Lives < 6) then
      begin
        hud_SetLives(game_Lives + 1);
        evt_QueueSound(SND_EXTRA_LIFE);
        game_NextLifeScore := game_NextLifeScore + 10000;
      end;
    end;

    for game_LoopIndex := 1 to evt_QueueCount do
      evt_PlaySoundEffect(evt_Queue[game_LoopIndex]);

    evt_QueueCount := 0;

    if g_objects[1].Kind = KIND_PLAYER then
      obj_TrySpawnRandomEnemy;
  until False;
end;
