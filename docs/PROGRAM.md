# How Super Kof works

An overview of `EMONKEY.EXE`, written from reading its code and decoding its resources. Names are the ones in
`src/pascal` and `symbols/`; an address is given where it helps someone following along in a disassembler.

Nothing here was confirmed by playing unless it says so. Where a statement is an argument over the code rather
than something read directly from it, it says so too.

## 1. Start-up

`entry` (the main program's statement part) runs once:

1. Unit initialisation: System, Crt, EGA, the keyboard handler (INT 9), the sound handler (INT 1Ch), the resource
   loader.
2. Open `MONKEY.RSC`, and allocate the 15360-byte picture buffer `vid_PictureBuffer`.
3. Reinstall the sound handler (`snd_Install`), `Randomize`, switch to EGA mode 0Dh (`ega_InitMode0D`).
4. Draw the screen frame and HUD boxes (`hud_DrawScreenLayout`).
5. Read `SCORE.DAT` (88 bytes: 8 entries of a `string[6]` name and a `Longint` score) into `hs_Table`, or blank
   the table if it cannot be opened.
6. Load the digit font, the projectile images and sprites 0..0x20 (`spr_LoadGraphics`), then build the 11
   recoloured sprites 0x21..0x2b (`spr_MakeRecolouredCopy`).

The program's variables are **not** zeroed at start-up. Everything above the initialised data (from
`1a0e:0570`) starts with whatever was in memory, until the program writes it: neither the Turbo Pascal runtime
nor `entry` clears it.

## 2. The cycle

```
NEW GAME:   level := 1, object table emptied, the player spawned as object 1
ROOM LOOP:  lvl_SetupLevel sets up level game_Level
            if level = 1 (the lobby):
                high-score check (hs_EnterName if the last score ranks 1..8)
                new-game reset: score 0, 6 lives, start position (0x40, 0x32), item and boss flags,
                    HUD items, follower off, timers; the lobby/title tune
                attract_RunTitleLoop until any key
            place the player according to game_EntryMode;  game_PlayRoom plays the room
            if the player's energy is 0: lose a life (hud_LoseLife), refill the bar, cancel timed items
            if 1 < level <= 16: show the world map with the trail travelled (scr_ShowPictureWaitKey)
            lives left ? ROOM LOOP : NEW GAME
```

`entry` never returns; the only orderly exit is `game_QuitToDos` (section 6). There is **no game-over screen**:
with no lives left the loop starts a new game, whose level-1 pass runs the high-score check and the title. So
**every return to level 1 ends the game**: losing the last life, Ctrl+Q, the victory screen, level 2's left
edge, or warp door 5. The lobby itself cannot kill the player (see section 3).

The title loop (`attract_RunTitleLoop`) shows the title picture and plays eight scripted scenes (the player
chased by creatures, then chasing them while flashing) over three bouncing sprites, until any key; the key is
discarded.

## 3. Rooms, levels and lives

- **Levels:** `game_Level` = 1..20, and level 1 is the lobby. Each level is one room. `game_PlayRoom` runs one
  stay in it and reports how it was left in `game_EntryMode`.
- **Edges:** walking off the left edge (level > 1) enters the previous level at its right end; walking off the
  right edge (level < 20) enters the next level at x = 1. Level 1's left edge and level 20's right edge are
  closed.
- **Doors and warps:** doors are objects of kind `KIND_DOOR` with an id in `Aux`. Pressing Down on the ground at a
  door:
  - id 3 shows the high-score board (`hs_ShowTable`);
  - id 4 quits (`lvl_EnterDoor`, then `game_QuitToDos`);
  - door 0x10 needs the key and door 0x12 the monkey (`DOOR_NEEDS_KEY`, `DOOR_NEEDS_MONKEY`: the HUD slots
    `SLOT_KEY` and `SLOT_MONKEY`), otherwise they play the
    "locked" sound;
  - any other door plays the door animation (`lvl_EnterDoor`) and moves to the target in the 20-entry warp table
    `map_WarpTable` (level, x, y). Entry 5 leads to level 1.
- **Respawn:** `game_EntryX`/`game_EntryY`/`game_EntryFrame` hold where the player entered the room (a new game:
  0x40, 0x32, frame 1). After a death the player respawns there.
- **Bosses** on levels 8, 12, 16 and 20 (`KIND_BOSS_L8`, `KIND_BOSS_L12`, `KIND_BOSS_L16`, `KIND_BOSS_L20`), gated
  by the "boss present" flags `lvl_PresentFlags[1..4]` that a new game sets and each boss clears when it dies.
  The level-20 boss (the green dragon) starts `game_EndCountdown` at 20; when it runs out, `scr_ShowVictory` shows
  the ending picture and the game returns to level 1.
- **Lives** (`game_Lives`): 6 at the start of a game. A life is lost when the player's energy (`Hp`, a 10-segment
  bar) reaches 0, or when the player falls below y 0xa5. Enemy contact costs half the enemy's hp plus 1; a hazard
  tile drains the whole bar. An extra life comes each time the score passes `game_NextLifeScore` (10000, then
  +10000 each time), up to 6. The potion (`ITEM_POTION`) refills the bar, or gives a life when the bar is already full.
- **The lobby is safe** (an argument over the data): its random-spawn rate is off, `lvl_SetupLevel` places only
  its three doors (ids 1, 3, 4: "start the journey", "high scores", "quit"), its map has no hazard tiles, and its
  walls and floor are closed, so there is no pit.

## 4. One frame of `game_PlayRoom`

1. **Pace:** busy-wait until the BIOS tick count has moved at least 2 since `game_LastBiosTick` (at most about 9
   frames a second).
2. **Level-edge exits** (above).
3. **Back page:** draw on the page not shown (`ega_SetDrawPage(1 − ega_DrawPage)`).
4. **Item timers:** invincibility (`p1_InvincibleTimer`) and super jump (`p1_SuperJumpTimer`) count down; the HUD
   icon blinks at 20 and is cleared at 0.
5. **Scroll** `game_ScrollX` to keep the player in window columns 8..0xe (level 20 locks at 0x32).
6. **Playfield** (`map_DrawPlayfield`); `game_FrameCounter` + 1.
7. **Doors**, drawn as a background layer.
8. **Projectiles** (`obj_UpdateProjectiles`).
9. **Parallax** layers (added by `lvl_AddParallaxLayer`).
10. **Collision block 1** := the player's box.
11. **Object loop**, from `obj_Count` down to 1 (`game_LoopIndex`): an object that falls off the bottom is deleted
    (for the player, a death); then a dispatch on the object's kind to one of 26 behaviours; then a common tail
    that culls non-persistent objects outside the window, draws the object (the player with its companion,
    `p1_DrawCompanion`) and **polls the keyboard**.
12. **Follower** (object 0) trails the player two steps behind once the monkey item (`ITEM_MONKEY`) has set `game_FollowerOn`.
13. **Show** the page (`ega_ShowPage`), or scroll the playfield in after a room start or the help screen
    (`vid_ScrollInPlayfield`).
14. **End-game countdown** (`game_EndCountdown`).
15. **Help screen** (`scr_ShowHelp`) after F1.
16. **Score** redraw (`hud_DrawScore`) and the extra-life check.
17. **Sound events:** play up to 4 queued sound codes (`evt_PlaySoundEffect`).
18. **Random spawn** (`obj_TrySpawnRandomEnemy`), then the next frame.

## 5. Keys

| key | effect |
|---|---|
| Left / Right | walk |
| Up | jump from the ground (dy −9, or −11 with super jump); holding it while rising jumps higher |
| Down | use a door, standing on the ground |
| Space / keypad 5 | fire sideways / upward (needs the fireball item; at most 5 shots on screen) |
| M | smart bomb: 4 damage to every live enemy (needs the scroll) |
| Ctrl+P | pause until the next key |
| Ctrl+Q | in a level: back to the lobby (ends the game); in the lobby: quit to DOS |
| Ctrl+S | sound on/off (restarts the lobby tune on level 1) |
| F1 | help screen |
| any key | ends the title loop and every full-screen picture |
| letters | the 6-letter Hebrew name entry after a high score (no Backspace or Esc) |

The help picture shows the same keys in Hebrew: jump (קפוץ), left (שמאל), right (ימינה), enter a door (כניסה
לדלת), shoot upward (ירייה מעלה), shoot (ירייה), magic (קסם), music (מוזיקה), quit (סיום).

## 6. Exits

`game_QuitToDos` (Ctrl+Q in the lobby, or door 4): close `MONKEY.RSC`, stop the music, restore INT 1Ch, text mode
3, restore INT 9, `Halt(0)`. A runtime I/O error while reading or closing `SCORE.DAT` halts through the runtime
with INT 9 and INT 1Ch still hooked: there is no `ExitProc`. The `Halt` after the main loop is never reached.

## 7. Content

From the resources (`make resources` renders them):

- **Pictures:** the help screen, the world map (a volcano, snowy mountains, a castle over the water), the title
  ("סופר קוף" over a road through a forest) and the ending (a castle gate, "סוף", "the end", and two monkeys).
- **Some sprites:** 0, a small red monkey (the follower); 0x1a, the green dragon, the level-20 boss (frames 1–4
  fly and breathe fire, 5–9 explode); 0xe, a penguin (frames 5–8 melt: its death); 8, a brown boulder (level 16's
  bounce blocks, and the ball the level-16 boss throws); 0xf, a bird; 0x15, a red octopus; 0x1f frames 7 and 8,
  tree trunks.
- **The lobby map** carries the credits "כתבו אודי ויובל אהרוני", "written by Udi and Yuval Aharoni", and the
  three door labels "התחלת המסע" (start the journey), "ספר השיאים" (the book of records) and "סיום" (end).
- **Items** (sprite 0x10, the frame is the item, `ITEM_*`): 1 a ring (invincibility for 200 frames), 2 a fireball
  (the weapon), 3 boots (super jump for 255 frames), 4 a potion (energy, or a life), 5 a scroll (the smart bomb),
  6 a key, 7 a red monkey (the follower; it also opens door 0x12), and the treasures 8 a money bag (250 points),
  9 a diamond (500), 10 a ruby (1000) and 11 a chest (2000).
- Tile 1 of the level-1 set is the blue wall brick; its recoloured copies 0x1d and 0x39 are the red and magenta
  bricks of the lobby's walls.

## 8. Defects and oddities

All found by reading the code; none has been observed in play.

| # | defect | where |
|---|---|---|
| 1 | Erasing a HUD icon on both pages (a timer running out, the smart bomb) does not restore the draw page, so the rest of that frame is drawn on the displayed page and the page alternation shifts by one frame | `hud_EraseItemOnPage` |
| 2 | A consequence of 1, in principle: the end screen runs only on a page-0 frame among the countdown's last three frames. Missing them needs both item timers to expire in adjacent frames inside that window (an argument, not observed); the dragon would be dead but the ending would never show | `game_PlayRoom` |
| 3 | An object that falls off the bottom while outside the cull window is deleted twice: a live object is lost, and the count can reach 0 (a spawn then overwrites the player's slot; on the levels with no random spawns, 1, 8, 12, 16 and 20, the game hangs) | `game_PlayRoom` |
| 4 | `KIND_DYING` and `KIND_HOMING_MISSILE` delete themselves and then fall into the common tail with the reused slot | `game_PlayRoom` |
| 5 | `KIND_BOMBER` stores dy := 8 into the last object even when its bomb was not spawned (the table was full): at most a downward jerk of that object | `game_PlayRoom` |
| 6 | The door test reads object 0's `Aux` before checking that the index is above 0. Nothing ever writes that byte and memory is not zeroed, so if it happens to be 3, Down on the ground anywhere opens the high-score board (with the wrong tile set outside the lobby) | `game_PlayRoom` |
| 7 | Left collision sets dx := X − R − 1, which is ≥ 0: an object moving left into a block is pushed right instead of stopped | `obj_MoveXCollide` |
| 8 | The extra-life threshold is set once per program run, so a second game inherits the first game's threshold | `entry` |
| 9 | With 6 lives the threshold does not advance, so after losing a life the next score change awards one at once | `game_PlayRoom` |
| 10 | The keyboard is polled once per object, not once per frame: several key actions per frame, and Ctrl+P pauses in the middle of the object loop | `game_PlayRoom` |
| 11 | An I/O error on `SCORE.DAT` halts with the interrupt handlers still installed | `entry` |
| 12 | The points product is truncated to 16 bits before it is added, and a kill pays for hp + 1 hits | `obj_HitAndScore` |
| 13 | `kbd_KeyDown` has 83 entries but the handler indexes it by any scancode up to 7Fh, so higher scancodes (F11/F12, the E0h/E1h prefix bytes) write past it, as far as `ega_DstOffset` | `kbd_Int9Handler` |
| 14 | Index 0 of `kbd_KeyDown` is the high byte of the saved INT 9 vector: scancode 00h writes 1 there and 80h writes 0, and the vector restored at exit would be wrong | `kbd_Int9Handler` |
| 15 | The name entry never range-checks its rank (its callers pass 1..8), and shows the first 5 digits of a score ≥ 100000 while the board clamps it to 99999 | `hs_EnterName` |
| 16 | For a narrow rectangle the edge masks are combined as a union instead of an intersection (no caller draws one) | `ega_FillRectPx` |
| 17 | Leaving the room (a fall or energy death) during the 20-frame countdown after the dragon dies loses the win for the rest of that game: the countdown is reset when the room starts again, and the boss flag is already cleared, so the dragon is not placed again | `game_PlayRoom`, `entry` |
| 18 | Latent, with no caller known to trigger them: a tile set of 0 tiles reads 256 and one of over 85 overruns the table (`tile_LoadSet`, `tile_MakeRecolouredCopies`); a tile or parallax sprite with 0 frames divides by zero (`map_DrawPlayfield`, `game_PlayRoom`); `obj_Spawn` has no cap of its own (its callers keep the count below 15); a 16-bit image size wraps (`spr_ReadImage`); `rsc_Read` copies past its 16000-byte buffer for a large count; `hud_DrawScore` draws only 5 digits; `ega_FillRect` wraps when x2 < x1 | as listed |
| 19 | Level 18's warp row (0x13) lands at y 0x1c where every other row lands 2 below its door (0x2c here): the player appears 16 px high and drops onto the floor. A one-digit slip | `map_WarpTable` |
| 20 | Harmless: the score-table blank loop runs over 10 entries for 8; the rank scan reads an "entry 0" that is part of `p1_TrailSlots`; `game_EntryMode` := 2 is stored twice; a redundant trail loop in the setup | `entry`, `game_PlayRoom` |

**Dead code and unused data:** the player's kind is only ever 2 or 5, so `entry`'s test for kind 3 never
matters; `obj_UpdateProjectiles` skips a kind 5 that is never there; `snd_Retrigger` is only ever 0;
`KIND_HOPPER`'s `Aux` is only ever 0; `game_UnusedFlag` is written once in `entry` and never read; the HUD's flags for the two
timed items (`hud_ItemFlags[SLOT_BOOTS]`, `[SLOT_RING]`) are set but never read (those items act through their timers); the
second `snd_Install` in `entry` only repeats the unit's own.

## 9. The CGA build

`CMONKEY.EXE` is the same program built from the same sources with `CGA` defined: `src/pascal/CMONKEY.PAS` against
`EMONKEY.PAS`, both including `MONKEY.INC`. This document describes the EGA build. The CGA build differs as
follows.

- **Graphics.** Unit `Cga` (CGA mode 4, 320×200, 4 colours) replaces `Ega`. It has one screen and no page
  flipping: frames are drawn into a $3F40-byte buffer, and `Cga.ShowPlayfield` copies the buffer to video memory.
  Pictures appear at once, with no scroll-in.
- **Conversion at load time.** The graphics in `MONKEY.RSC` are EGA planar data. The CGA build converts them as
  it loads them:
  - `vid_ConvertPicture` converts each picture;
  - `tile_ConvertFrame` converts each tile frame, in place;
  - `spr_ConvertImage` converts each sprite frame at start-up, with its mask bits doubled;
  - `hud_ConvertDigitFont` converts the digit font.

  Each pixel's 4-bit EGA colour is looked up in one of four 16-colour maps (`vid_ColourMaps`, the CGA build's
  extra 128 bytes of typed constants). A map gives two CGA values per colour, and the two alternate along a row,
  which dithers colours that CGA lacks. The level's tile set chooses the map and the palette (`tile_LoadSet`,
  `scr_ShowHelp`, the statement part).
- **The speaker sweep** is a routine of the main program, not of the graphics unit.
- **Behaviour.** P pauses without Ctrl. F1 asks for help whatever state the player is in. A sprite is drawn
  unclipped, and only when its top-left corner is on the playfield. The companion's two animation frames alternate
  on a counter of their own, instead of following the draw page.

## 10. Still open

These need the game running, ideally under the DOSBox-X debugger (`make run` starts it):

- whether the draw-page shift of defect 1 is visible;
- what the out-of-range keyboard writes of defect 13 do on an enhanced keyboard;
- whether defects 3, 5 and 6 can be seen in normal play.

And some things the binary cannot answer, only the authors could: why the sound handler is installed twice, why
the speaker sweep lives in the EGA unit, why the energy bar's segments are staggered, and why the keyboard is
polled inside the object loop.
