# Gen 1 Kanto's second pass: the build-time FRLG/Emerald choices (FIXES K1)

Drafted and built 2026-12-05 (as built: the end of this file). expansion builds either Emerald or FireRed/LeafGreen, and chooses between
them in 226 places with `IS_FRLG` (always 0 in our game). Kanto (Gen 1) uses FRLG's maps and
scripts, but every one of these places still chooses Emerald. This lists them all, grouped by
what a player would notice, each with a recommendation. Nothing here is built yet.

## Three questions decide each place

- **K (the map is in Kanto, Gen 1):** `GetCurrentRegion() == REGION_KANTO`, a new helper
  `IsKantoMap()` in `include/regions.h`. Johto's Gen 2 Kanto is `REGION_JOHTO`, so it is not
  counted. For things of the place: music, doors, HM badges, the Safari Zone, the PC's name.
- **P (the player began in Kanto):** `IsKantoPlayer()` (already used for Red/Leaf's sprite).
  For things of the player: their pictures, their running animation.
- **E (stays Emerald's):** one thing for the whole journey (the title screen, the trainer card),
  or FRLG-only parts we don't use (link play).

## 1. Bugs: fix first

| What a player sees | Where | Recommendation |
|---|---|---|
| **The rival's first battle in Oak's lab sends out a level 2 Zigzagoon** instead of his starter (confirmed 2026-12-05, `tests/smoke/kanto_opening.replay` step s270). The battle is marked a "first battle" (`RIVAL_BATTLE_TUTORIAL`), and Emerald's first battle is Birch's Zigzagoon | `battle_controllers.c` 162 | K: no Zigzagoon in Kanto. The test gets a check of the rival's species |
| Oak's tips in that battle are missing ("Inflicting damage is key", lowering stats, the Potion, the party), and FRLG's rule that its first moves never miss | `battle_controllers.c` 293-295, 2206; `battle_controller_player.c` 1087; `battle_controller_oak_old_man.c` 340, 729; `party_menu.c` 7512; `battle_bg.c` 947, 978; `battle_util.c` 8071; `battle_move_resolution.c` 2451; `battle_ai_main.c` 6727 | K: FRLG's first battle in Kanto |
| The Old Man's catching demo in Viridian (expected, to confirm in the game): Wally's controller and picture, "WALLY" in the text | `battle_controllers.c` 293; `battle_message.c` 3556; `reshow_battle_screen.c` 28 | K: the Old Man in Kanto |
| **Leaving Fuchsia's Safari Zone warps to Hoenn's Route 121 entrance** (by reading the script; to confirm) | `data/scripts/safari_zone.inc` | K: Fuchsia's entrance from Kanto, Route 121's from Hoenn |
| The Safari Zone plays Emerald's way: 500 steps (FRLG 600), Pokéblock instead of bait and rocks, Emerald's menu and step counter | `safari_zone.c` 61; `battle_util.c` 808, 877, 927; `battle_main.c` 3996, 4205; `battle_controller_safari.c` 301; `start_menu.c` 436; `data/battle_scripts_2.s` 251 | K |
| **HMs need Emerald's badges in Kanto**: Fly needs the 6th badge (FRLG: the 3rd, Thunder), Rock Smash the 3rd (FRLG: 6th), Cut the 1st (FRLG: 2nd), Flash the 2nd (FRLG: 1st), Waterfall the 8th (FRLG: 7th) | `field_move.c` 56-119 | K: Kanto's badges, Kanto's order |

## 2. Kanto's look and sound

| What a player sees | Where | Recommendation |
|---|---|---|
| Kanto's doors may not animate: FRLG's door animations are left out of the build (to confirm) | `field_door.c` 152-187, 315-350, 354-1043 | Build them in always (each is tied to its own FRLG tile, no question needed) |
| Kanto's PCs don't light up when used (FRLG's PC tiles aren't recognised) | `field_specials.c` 1021-1053, 1147, 1159, 1206 | Recognise both, always; the screen tile by K |
| Surfing and cycling play Hoenn's music in Kanto | `overworld.c` 1338, 1373-1376; `field_effect.c` 3343; `bike.c` 1292; `field_specials.c` 5399 | K: FRLG's surf and cycling music in Kanto |
| After blacking out at home, Mom names "PROF. BIRCH"; Kanto's Pokémon Center whiteout text is Emerald's | `field_screen_effect.c` 1468-1478 | K: Oak and FRLG's script in Kanto |
| "LANETTE'S PC" / "sent to LANETTE's PC" in Kanto (FRLG: Bill's) | `battle_message.c` 3397; `script_menu.c` 774; `data/scripts/pc.inc` 47; `data/text/pc_transfer.inc` | K: Bill's in Kanto (and Johto: Bill too; Hoenn Lanette) |
| The Pokémon Center's healing monitor and the Hall of Fame machine are Emerald's sprites, placed for Emerald's tiles | `field_effect.c` 1190-1247, 1392 | K |
| The region map's title (from the Pokénav/Town Map) says HOENN | `field_region_map.c` 235; `string_util.c` 523 | K: the region's own name, from `gRegionInfo` (every region) |
| FRLG's things to look at (food, impressive machines, the TV) say nothing in Kanto | `field_control_avatar.c` 484, 527 | Always (they exist only on FRLG's tiles) |
| No map name pictures when entering a dungeon (FRLG's map previews) | `include/config/map_preview_screen.h` | **Owner: on in Kanto** (K) |

## 3. The player (began in Kanto)

| What a player sees | Where | Recommendation |
|---|---|---|
| Red/Leaf run with Emerald's running animation | `src/data/object_events/object_event_anims.h` 1454 | P |
| Red/Leaf's icon on the region map, and their picture where the game shows the player's trainer class picture (Frontier, link) | `region_map.c` 1747; `pokemon.c` 5705 | P |
| Red/Leaf on a bike: Emerald's Mach/Acro bike states (FRLG has one Bicycle) | `field_player_avatar.c` 1177, 1188 | E: works as is (to check with Kanto's Bicycle) |

## 4. Needs save space: later

| What | Where | Recommendation |
|---|---|---|
| **The Route 5 Day-Care does nothing** (its code is left out: FRLG keeps its Pokémon in SaveBlock1) | `daycare.c` 1096-1560; `include/global.h` 1215 | Its Pokémon in Kanto's own save space (`include/region_save.h`), then build it in. Like FIXES J1 (Johto's Day-Care) |
| The Trainer Tower (Seven Island) is left out | `trainer_tower.c`; `include/global.h` 1211 | With the post-game (after Sinnoh, owner) |

## 5. Owner decisions (answered 2026-12-05: each region's own Pokédex; no credits mid-game; map pictures on in Kanto)

| What | Where | Options |
|---|---|---|
| The regional Pokédex is always Hoenn's (numbers, "seen/owned", the Hoenn-dex diploma, the trainer card's star) | `pokemon.c` 4699-5110; `pokedex.c` 4540, 4590; `include/constants/pokedex.h` 1530; `trainer_card.c` 672 | (a) keep one Hoenn dex until the National Dex (as now); (b) each region's own dex while there (bigger, its own job) |
| The title screen, intro, copyright screen and credits are Emerald's; Kanto's Hall of Fame runs Emerald's credits | `title_screen.c`, `intro.c`, `expansion_intro.c`, `credits*.c`, `title_screen_frlg.c` | (a) Emerald's for the whole game (as now); (b) the region's own credits after each Hall of Fame; (c) our own, later |
| The trainer card is Emerald's (Frontier symbols, its star rules) | `trainer_card.c` 672-1524 | E: one card for the journey |

## 6. Nothing to do (port code, or FRLG-only and unused)

- Our own region code, written with `IS_FRLG` so the FireRed reference build still builds:
  `event_data.c`, `regions.c`, `save.c`, `include/region_save.h`, `include/global.h` 275,
  `include/universe.h`, `include/data.h`, `data.c`, `new_game.c`, `main_menu.c`,
  `quickstart.c`, `oak_speech.c`, `trainer_slide.c`, `include/constants/opponents.h`,
  `flags.h`, `vars.h`, `config/save.h`, the PalletTown house script, `string_util.c` 476.
- Already in every build ("was #if IS_FRLG"): FRLG's object graphics, palettes, tilesets
  and scripts; Red/Leaf's sprite (`event_objects.h` with `field_player_avatar.c`).
- FRLG-only machinery for its own screens: `bg.c` (tile allocation); the Union Room and
  Wireless Club attendants (`data/event_scripts.s` 1594-1611: link play, unused natively);
  `save_location.c` (GameCube link flags); `menu.c` 540, `hof_pc.c` (the Hall of Fame PC's look:
  could follow the Hall of Fame by K later); `debug.c` 2026 (the debug menu's cheat start);
  the trainer fan club (Lilycove, Hoenn's).

## Order of work (each a branch, the merge test, then merge)

1. Section 1, the bugs: the `IsKantoMap()` helper, the first battle (with a check of the
   rival's species in `kanto_opening.replay`), the Old Man, the Safari Zone, the HM badges.
2. Section 2 and 3: look and sound.
3. Section 4: the Route 5 Day-Care (with FIXES J1, Johto's).
4. Section 5 after the owner's answers.

## As built (2026-12-05)

The owner asked for every choice at once. Built: sections 1 to 3 all as recommended, and from
section 4 the Route 5 Day-Care (Kanto's own save space, `struct KantoOwnSave`). From section 5:
the regional Pokédex follows the map (Kanto's in Kanto; Johto still Hoenn's, FIXES K5), the
map pictures are on in Kanto, and a region's Hall of Fame goes back to the game (its
`setrespawn`) unless it is `UNIVERSE_LAST_REGION` (Hoenn), which rolls the credits.
Differences from the list:
- The bike state follows the map (K), not Emerald's: expansion's standard bike sets both bike
  flags, as FRLG's state does.
- The region's name (`{REGION}`, the region map's title) is the current region's from
  `gRegionInfo`, for every region.
- Johto's `GameClear` set its Continue to Littleroot; it now continues at New Bark Town.
- Left as they were: the trainer card, the title screen, intro and credits, the debug menu's
  cheat start, Emerald's starter bag (Hoenn only), the Trainer Tower (post-game).
Tested by `tests/smoke/kanto_opening.replay` (the rival's Charmander, FRLG's first battle,
Kanto's Hall of Fame and the return to Pallet Town); the rest by hand: FIXES K4.
