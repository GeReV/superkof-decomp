{ M2: EMONKEY 1000:1519..28ce, CMONKEY 1000:108c..2411. Included by MONKEY.INC, shared by EMONKEY.PAS and
  CMONKEY.PAS ($DEFINE CGA). }

{ FUNCTION: EMONKEY 1000:1519 evt_Beep }
{ FUNCTION: CMONKEY 1000:108c evt_Beep }
procedure evt_Beep(Divisor, DurationMs: Word);
begin
  Port[$43] := $B6;
  Port[$61] := Port[$61] or 3;
  Port[$42] := Lo(Divisor);
  Port[$42] := Hi(Divisor);
  Delay(DurationMs);
  Port[$61] := Port[$61] and $FE;
end;

{ FUNCTION: EMONKEY 1000:1542 evt_PlaySoundEffect }
{ FUNCTION: CMONKEY 1000:10b5 evt_PlaySoundEffect }
procedure evt_PlaySoundEffect(Effect: Byte);
begin
  if snd_Enabled then
    if not Sound.Playing then
      case Effect of
        SND_SHOT: SpeakerSweep(3000, 1000, -2);
        SND_LAND: SpeakerSweep(10000, 9000, -1);
        SND_HIT: SpeakerSweep(9000, 13000, 4);
        SND_STOMP: SpeakerSweep(9000, 13000, 2);
        SND_DYING: SpeakerSweep(10, 10000, 100);
        SND_LOCKED: SpeakerSweep(1000, 2000, 20);
        SND_EXTRA_LIFE:
          begin
            evt_Beep(4000, 100);
            evt_Beep(3000, 100);
            evt_Beep(2000, 100);
          end;
      end;
end;

{ FUNCTION: EMONKEY 1000:1611 evt_QueueSound }
{ FUNCTION: CMONKEY 1000:1177 evt_QueueSound }
procedure evt_QueueSound(Event: Byte);
begin
  if evt_QueueCount < 4 then
  begin
    Inc(evt_QueueCount);
    evt_Queue[evt_QueueCount] := Event;
  end;
end;

{ FUNCTION: EMONKEY 1000:1631 coll_BuildObjectBlocks }
{ FUNCTION: CMONKEY 1000:1197 coll_BuildObjectBlocks }
procedure coll_BuildObjectBlocks;
var
  I: Byte;
begin
  coll_BlockCount := obj_Count - 1;

  for I := 2 to obj_Count do
    with g_objects[I] do
    begin
      coll_Blocks[I - 1].Left := X;
      coll_Blocks[I - 1].Right := spr_Table[Sprite].Frame[Frame].WidthBytes + X - 1;
      coll_Blocks[I - 1].Top := Y;
      coll_Blocks[I - 1].Bottom := spr_Table[Sprite].Frame[Frame].Rows + Y - 1;
      coll_Blocks[I - 1].Class_ := CollClass;
    end;
end;

{ FUNCTION: EMONKEY 1000:1743 coll_AddMapBlocksAround }
{ FUNCTION: CMONKEY 1000:12a9 coll_AddMapBlocksAround }
procedure coll_AddMapBlocksAround(ObjIdx: Byte);
var
  Col, Row, ColMin, RowMin, ColMax, RowMax: Integer;
begin
  ColMin := g_objects[ObjIdx].X div 2 - 1;
  ColMax := (g_objects[ObjIdx].X +
    spr_Table[g_objects[ObjIdx].Sprite].Frame[g_objects[ObjIdx].Frame].WidthBytes - 1) div 2 + 1;
  RowMin := g_objects[ObjIdx].Y div 16 - 1;
  RowMax := (g_objects[ObjIdx].Y +
    spr_Table[g_objects[ObjIdx].Sprite].Frame[g_objects[ObjIdx].Frame].Rows - 1) div 16 + 1;

  if RowMin < 0 then
    RowMin := 0;

  if RowMax > 9 then
    RowMax := 9;

  if ColMin < 0 then
    ColMin := 0;

  if ColMax > lvl_MapWidth then
    ColMax := lvl_MapWidth;

  for Col := ColMin to ColMax do
    for Row := RowMin to RowMax do
      if (tile_Set[map_Tiles[Col, Row]].Attribute = 1) or (tile_Set[map_Tiles[Col, Row]].Attribute = 4) or
        (tile_Set[map_Tiles[Col, Row]].Attribute = 5) then
      begin
        Inc(coll_BlockCount);
        coll_Blocks[coll_BlockCount].Left := Col * 2;
        coll_Blocks[coll_BlockCount].Top := Row * 16;
        coll_Blocks[coll_BlockCount].Right := Col * 2 + 1;
        coll_Blocks[coll_BlockCount].Bottom := Row * 16 + 15;
        coll_Blocks[coll_BlockCount].Class_ := tile_Set[map_Tiles[Col, Row]].Attribute;
      end;
end;

{ FUNCTION: EMONKEY 1000:199f coll_FindTouchedEnemyOrItem }
{ FUNCTION: CMONKEY 1000:1505 coll_FindTouchedEnemyOrItem }
function coll_FindTouchedEnemyOrItem: Byte;
var
  I: Byte;
begin
  I := 1;

  while (I < obj_Count) and not
    (((coll_Blocks[I].Class_ = 2) or (coll_Blocks[I].Class_ = 7)) and
     (coll_Blocks[I].Right >= g_objects[1].X) and (coll_Blocks[I].Left <= g_objects[1].X + 1) and
     (coll_Blocks[I].Bottom >= g_objects[1].Y) and (coll_Blocks[I].Top <= g_objects[1].Y + 18)) do
    Inc(I);

  if I >= obj_Count then
    coll_FindTouchedEnemyOrItem := 0
  else
    coll_FindTouchedEnemyOrItem := I + 1;
end;

{ FUNCTION: EMONKEY 1000:1a62 coll_FindDoorAtPlayer }
{ FUNCTION: CMONKEY 1000:15c8 coll_FindDoorAtPlayer }
function coll_FindDoorAtPlayer: Byte;
var
  I: Byte;
begin
  I := 1;

  while (I < obj_Count) and not
    ((coll_Blocks[I].Class_ = 6) and (coll_Blocks[I].Right >= g_objects[1].X) and
     (coll_Blocks[I].Left <= spr_Table[g_objects[1].Sprite].Frame[g_objects[1].Frame].WidthBytes + g_objects[1].X - 1) and
     (coll_Blocks[I].Bottom >= g_objects[1].Y) and
     (coll_Blocks[I].Top <= spr_Table[g_objects[1].Sprite].Frame[g_objects[1].Frame].Rows + g_objects[1].Y - 1)) do
    Inc(I);

  if I >= obj_Count then
    coll_FindDoorAtPlayer := 0
  else
    coll_FindDoorAtPlayer := I + 1;
end;

{ FUNCTION: EMONKEY 1000:1b52 p1_DrawCompanion }
{ FUNCTION: CMONKEY 1000:16b8 p1_DrawCompanion }
procedure p1_DrawCompanion;
var
  FrameBase, SpriteIdx: Byte;
begin
  if g_objects[1].Frame <> 13 then
  begin
    p1_CompanionPos.Y := g_objects[1].Y;

    if (g_objects[1].Frame <= 4) or (g_objects[1].Frame = 9) or (g_objects[1].Frame = 11) then
    begin
      p1_CompanionPos.X := g_objects[1].X - 1;
      FrameBase := {$IFDEF CGA} 1 {$ELSE} 0 {$ENDIF};
    end
    else
    begin
      p1_CompanionPos.X := g_objects[1].X + 2;
      FrameBase := {$IFDEF CGA} 3 {$ELSE} 2 {$ENDIF};
    end;

    if g_objects[1].Frame = 9 then
      Dec(p1_CompanionPos.Y)
    else if g_objects[1].Frame = 10 then
    begin
      Inc(p1_CompanionPos.X, 2);
      Dec(p1_CompanionPos.Y);
    end
    else if (g_objects[1].Frame = 4) or (g_objects[1].Frame = 8) then
      Dec(p1_CompanionPos.Y, 3)
    else if (g_objects[1].Frame = 11) or (g_objects[1].Frame = 12) then
      Inc(p1_CompanionPos.Y, 10);

    if g_objects[1].Sprite = 1 then
      SpriteIdx := 32
    else
      SpriteIdx := 39;

{$IFDEF CGA}
    spr_DrawClipped(spr_Table[SpriteIdx].Frame[FrameBase + p1_CompanionPhase], p1_CompanionPos);
    p1_CompanionPhase := 1 - p1_CompanionPhase;
{$ELSE}
    spr_DrawClipped(spr_Table[SpriteIdx].Frame[FrameBase + Ega.DrawPage + 1], p1_CompanionPos);
{$ENDIF}
  end;
end;

{ FUNCTION: EMONKEY 1000:1c24 lvl_EnterDoor }
{ FUNCTION: CMONKEY 1000:1798 lvl_EnterDoor }
procedure lvl_EnterDoor(ObjIdx: Byte);
var
  Step, DoorFrame: Byte;
begin
{$IFNDEF CGA}
  Ega.SetDrawPage(1 - Ega.DrawPage);
{$ENDIF}

  for Step := 1 to spr_Table[g_objects[ObjIdx].Sprite].FrameCount + 1 do
  begin
    DoorFrame := Step;

    if DoorFrame > spr_Table[g_objects[ObjIdx].Sprite].FrameCount then
      Dec(DoorFrame);

{$IFNDEF CGA}
    Ega.SetDrawPage(1 - Ega.DrawPage);
{$ENDIF}
    map_DrawPlayfield;
    spr_DrawClipped(spr_Table[g_objects[ObjIdx].Sprite].Frame[DoorFrame], g_objects[ObjIdx].Pos);
    spr_DrawClipped(spr_Table[g_objects[1].Sprite].Frame[g_objects[1].Frame], g_objects[1].Pos);
    p1_DrawCompanion;
{$IFDEF CGA}
    Delay(200);
    Cga.ShowPlayfield;
{$ELSE}
    Ega.ShowPage(Ega.DrawPage);
    Delay(200);
{$ENDIF}
  end;

  if g_objects[ObjIdx].Aux = DOOR_QUIT then
    game_QuitToDos;

  with map_WarpTable[g_objects[ObjIdx].Aux] do
  begin
    game_Level := Level;
    game_EntryY := Y;
    game_EntryX := X;
  end;

  game_EntryFrame := g_objects[1].Frame;
  game_EntryMode := 2;
end;

{ FUNCTION: EMONKEY 1000:1da5 coll_PlayerTouchesDeadly }
{ FUNCTION: CMONKEY 1000:18f1 coll_PlayerTouchesDeadly }
function coll_PlayerTouchesDeadly: Boolean;
var
  I: Byte;
begin
  I := 1;

  if p1_InvincibleTimer > 0 then
    coll_PlayerTouchesDeadly := False
  else
  begin
    while (I <= coll_BlockCount) and not
      ((coll_Blocks[I].Class_ = 5) and
       (coll_Blocks[I].Right >= g_objects[1].X) and (coll_Blocks[I].Left <= g_objects[1].X + 1) and
       (coll_Blocks[I].Bottom >= g_objects[1].Y) and (coll_Blocks[I].Top <= g_objects[1].Y + 18)) do
      Inc(I);

    if I > coll_BlockCount then
      coll_PlayerTouchesDeadly := False
    else
      coll_PlayerTouchesDeadly := True;
  end;
end;

{ FUNCTION: EMONKEY 1000:1e5b obj_HitAndScore }
{ FUNCTION: CMONKEY 1000:19a7 obj_HitAndScore }
procedure obj_HitAndScore(ObjIdx, Dmg: Byte);
begin
  if g_objects[ObjIdx].Hp > Dmg then
  begin
    Dec(g_objects[ObjIdx].Hp, Dmg);
    Inc(game_Score, obj_KindPoints[g_objects[ObjIdx].Kind] * Dmg);
  end
  else
  begin
    Inc(game_Score, obj_KindPoints[g_objects[ObjIdx].Kind] * (g_objects[ObjIdx].Hp + 1));
    g_objects[ObjIdx].Hp := 0;
  end;

  game_ScoreChanged := 1;
end;

{ FUNCTION: EMONKEY 1000:1f06 p1_DrainEnergy }
{ FUNCTION: CMONKEY 1000:1a52 p1_DrainEnergy }
procedure p1_DrainEnergy(Amount: Byte);
begin
  if g_objects[1].Hp > Amount then
    hud_DrainEnergyBar(Amount)
  else
    hud_DrainEnergyBar(g_objects[1].Hp);
end;

{ FUNCTION: EMONKEY 1000:1f25 obj_UpdateProjectiles }
{ FUNCTION: CMONKEY 1000:1a71 obj_UpdateProjectiles }
procedure obj_UpdateProjectiles;
var
  I, Target: Byte;
  HitLeft, HitRight: ShortInt;
begin
  for I := obj_ProjectileCount downto 1 do
    with obj_Projectiles[I] do
    begin
      HitLeft := 0;
      HitRight := 1;

      if Dx > 0 then
        HitLeft := -1
      else if Dx < 0 then
        HitRight := 2
      else
        HitRight := 0;

      spr_DrawClipped(spr_ProjectileImages[Image {$IFNDEF CGA} + Ega.DrawPage {$ENDIF}], Pos);

      Target := obj_Count;

      while (Target > 1) and
        ((g_objects[Target].Kind = KIND_DYING) or (g_objects[Target].Kind = KIND_PLAYER_DEAD) or
         (g_objects[Target].Kind = KIND_ITEM) or
         (g_objects[Target].X > HitRight + X) or (g_objects[Target].Y > Y + 11) or
         (g_objects[Target].Kind = KIND_BOMB) or (g_objects[Target].Kind = KIND_DOOR) or
         (g_objects[Target].X + spr_Table[g_objects[Target].Sprite].Frame[g_objects[Target].Frame].WidthBytes - 1
           < HitLeft + X) or
         (g_objects[Target].Y + spr_Table[g_objects[Target].Sprite].Frame[g_objects[Target].Frame].Rows - 1 < Y)) do
        Dec(Target);

      if Target > 1 then
      begin
        obj_HitAndScore(Target, 1);
        obj_Projectiles[I] := obj_Projectiles[obj_ProjectileCount];
        Dec(obj_ProjectileCount);
        evt_QueueSound(SND_HIT);
      end
      else
      begin
        X := X + Dx;
        Y := Y + Dy;

        if (X < game_ScrollX - 1) or (X - game_ScrollX > 24) or (Y < -16) then
        begin
          obj_Projectiles[I] := obj_Projectiles[obj_ProjectileCount];
          Dec(obj_ProjectileCount);
        end;
      end;
    end;
end;

procedure obj_TrySpawnRandomEnemy;
var
  I: Byte;

  { FUNCTION: EMONKEY 1000:21f3 spawn_FlyerSprite3 }
  { FUNCTION: CMONKEY 1000:1d36 spawn_FlyerSprite3 }
  procedure spawn_FlyerSprite3;
  begin
    with g_objects[obj_Count] do
    begin
      Kind := KIND_BOUNCING_FLYER;
      Sprite := Random(2) * 39 + 3;
      Hp := 1;
      CollClass := 2;
      Dy := 4;
    end;
  end;

  { FUNCTION: EMONKEY 1000:224d spawn_FlyerSprite2B }
  { FUNCTION: CMONKEY 1000:1d90 spawn_FlyerSprite2B }
  procedure spawn_FlyerSprite2B;
  begin
    with g_objects[obj_Count] do
    begin
      Kind := KIND_BOUNCING_FLYER;
      Sprite := 43;
      Hp := 2;
      CollClass := 2;
      Dy := 4;
    end;
  end;

  { FUNCTION: EMONKEY 1000:2297 spawn_FlyerSpriteC }
  { FUNCTION: CMONKEY 1000:1dda spawn_FlyerSpriteC }
  procedure spawn_FlyerSpriteC;
  begin
    with g_objects[obj_Count] do
    begin
      Kind := KIND_BOUNCING_FLYER;
      Sprite := 12;
      Hp := 1;
      CollClass := 2;
      Dy := 4;
    end;
  end;

  { FUNCTION: EMONKEY 1000:22e1 spawn_SlowWalkerSprite2 }
  { FUNCTION: CMONKEY 1000:1e24 spawn_SlowWalkerSprite2 }
  procedure spawn_SlowWalkerSprite2;
  begin
    with g_objects[obj_Count] do
    begin
      Kind := KIND_SLOW_WALKER;
      Sprite := 2;
      Hp := 2;
      CollClass := 2;
    end;
  end;

  { FUNCTION: EMONKEY 1000:2323 spawn_FastWalker }
  { FUNCTION: CMONKEY 1000:1e66 spawn_FastWalker }
  procedure spawn_FastWalker;
  begin
    with g_objects[obj_Count] do
    begin
      Kind := KIND_FAST_WALKER;
      Sprite := 14;
      Hp := 3;
      CollClass := 2;
    end;
  end;

  { FUNCTION: EMONKEY 1000:2365 spawn_SlowWalkerSprite7 }
  { FUNCTION: CMONKEY 1000:1ea8 spawn_SlowWalkerSprite7 }
  procedure spawn_SlowWalkerSprite7;
  begin
    with g_objects[obj_Count] do
    begin
      Kind := KIND_SLOW_WALKER;
      Sprite := Random(2) * 31 + 7;
      Hp := 2;
      CollClass := 2;
    end;
  end;

  { FUNCTION: EMONKEY 1000:23b7 spawn_SlowWalkerSprite21 }
  { FUNCTION: CMONKEY 1000:1efa spawn_SlowWalkerSprite21 }
  procedure spawn_SlowWalkerSprite21;
  begin
    with g_objects[obj_Count] do
    begin
      Kind := KIND_SLOW_WALKER;
      Sprite := 33;
      Hp := 2;
      CollClass := 2;
    end;
  end;

  { FUNCTION: EMONKEY 1000:23f9 spawn_ChaseHopper }
  { FUNCTION: CMONKEY 1000:1f3c spawn_ChaseHopper }
  procedure spawn_ChaseHopper;
  var
    Unused: Byte;  { never referenced: the original's frame has 2 bytes more (sub sp,6 at 23fc) }
  begin
    with g_objects[obj_Count] do
    begin
      Kind := KIND_CHASE_HOPPER;
      Sprite := 29;
      Hp := 6;
      CollClass := 2;
    end;
  end;

  { FUNCTION: EMONKEY 1000:243b spawn_BouncingBall }
  { FUNCTION: CMONKEY 1000:1f7e spawn_BouncingBall }
  procedure spawn_BouncingBall(Variant: Byte);
  begin
    with g_objects[obj_Count] do
    begin
      Kind := KIND_BOUNCING_BALL;
      Sprite := Variant * 20 + 8;
      Hp := 0;
      CollClass := 2;
      Dy := 14;
      Dx := ShortInt(X < g_objects[1].X) - ShortInt(X > g_objects[1].X);
      Y := 0;
    end;
  end;

  { FUNCTION: EMONKEY 1000:24c5 spawn_Hopper }
  { FUNCTION: CMONKEY 1000:2008 spawn_Hopper }
  procedure spawn_Hopper;
  begin
    with g_objects[obj_Count] do
    begin
      Aux := 0;
      Kind := KIND_HOPPER;
      Sprite := Random(2) * 25 + 9;
      Hp := 3;
      CollClass := 2;
    end;
  end;

  { FUNCTION: EMONKEY 1000:251f spawn_Bomber }
  { FUNCTION: CMONKEY 1000:2062 spawn_Bomber }
  procedure spawn_Bomber(Variant: Byte);
  begin
    with g_objects[obj_Count] do
    begin
      Kind := KIND_BOMBER;
      Sprite := Variant * 25 + 10;
      Hp := 2;
      CollClass := 2;
      Aux := 0;
    end;
  end;

  { FUNCTION: EMONKEY 1000:2575 spawn_HomingFlyer }
  { FUNCTION: CMONKEY 1000:20b8 spawn_HomingFlyer }
  procedure spawn_HomingFlyer;
  begin
    with g_objects[obj_Count] do
    begin
      Kind := KIND_HOMING_FLYER;
      Sprite := 19;
      Hp := 4;
      CollClass := 2;
    end;
  end;

{ FUNCTION: EMONKEY 1000:25b7 obj_TrySpawnRandomEnemy }
{ FUNCTION: CMONKEY 1000:20fa obj_TrySpawnRandomEnemy }
begin
  if lvl_SpawnRate <> 100 then
    if Random(lvl_SpawnRate) = 0 then
      if obj_Count < 15 then
      begin
        Inc(obj_Count);

        with g_objects[obj_Count] do
        begin
          Dx := 0;
          Dy := 0;
          Frame := 1;
          X := Random(2) * 28 + (game_ScrollX - 4);
          Y := Random(140);
          Persistent := False;

          case game_Level of
            2..4:
              case Random(10) of
                0..4: spawn_FlyerSprite3;
                5, 6: spawn_SlowWalkerSprite2;
                7, 8: spawn_SlowWalkerSprite7;
                9: spawn_BouncingBall(0);
              end;
            5..7:
              case Random(10) of
                0..5: spawn_FlyerSpriteC;
                6..8: spawn_Bomber(0);
                9: spawn_Hopper;
              end;
            9..11:
              case Random(10) of
                0..4: spawn_FastWalker;
                5..8: spawn_Bomber(1);
                9: spawn_BouncingBall(1);
              end;
            13..15:
              case Random(10) of
                0..4: spawn_SlowWalkerSprite21;
                5, 6: spawn_BouncingBall(0);
                7, 8: spawn_FlyerSprite3;
                9: spawn_HomingFlyer;
              end;
            17..19:
              case Random(13) of
                0, 1: spawn_FlyerSpriteC;
                2..5: spawn_FlyerSprite2B;
                6..8: spawn_Bomber(Random(2));
                9: spawn_Hopper;
                10: spawn_ChaseHopper;
                11, 12: spawn_HomingFlyer;
              end;
          end;

          coll_BlockCount := 0;

          if (X div 2 > lvl_MapWidth) or (X < 0) then
            Dec(obj_Count)
          else
          begin
            coll_AddMapBlocksAround(obj_Count);
            I := 1;

            while (I <= coll_BlockCount) and not
              ((coll_Blocks[I].Left <= spr_Table[Sprite].Frame[1].WidthBytes + X - 1) and
               (coll_Blocks[I].Top <= spr_Table[Sprite].Frame[1].Rows + Y - 1) and
               (coll_Blocks[I].Right >= X) and (coll_Blocks[I].Bottom >= Y)) do
              Inc(I);

            if I <= coll_BlockCount then
              Dec(obj_Count);
          end;
        end;
      end;
end;
