# Fixes and loose ends: the one list

Everything known to be broken, missing, guessed or untested. **This is the only list**: add new
items here and strike them through (with date and commit) when done. `STATUS.md` points here.
Music stand-ins have their own detailed list, `docs/MUSIC_PLACEHOLDERS.md` (J30).

Grouped by region (regrouped 2026-12-04, architecture review C4). Each item has an ID that never
changes: a new item takes the next number of its group, and a done item keeps its number in
"Done". Within a group the order is the order to work on it, in four kinds: **fix** (breaks saves
or blocks play), **check** (built but never tried in the game), **polish** (accuracy against
Heart & Soul), **later** (comes with maps not imported yet, or a big separate job).

## H. The handheld and the builds

- **H1 (check). The handheld fixes of 2026-12-04, not yet tried on the device** (docs/BUILDING.md):
  X and Y now match the labels (the package's own `gamecontrollerdb.txt`), the help overlay's
  text is readable (`scale = 1`), and holding Select + Start for ~2 s quits. The sound fix
  (32000 Hz) is confirmed. Then a 15-30 minute play: memory and frame time from `--perf`. If the
  card shows "dirty" again after a menu shutdown, the firmware does not unmount it cleanly: work
  around it (e.g. sync the log and save after writing).

## J. Johto and Gen 2 Kanto

**Fix**

- **J1. Johto's Day-Care shares Hoenn's data.** The Route 34 Day-Care uses `gSaveBlock1Ptr->daycare`,
  Route 117's: a Pokémon left in one is in the other. Johto needs its own Day-Care in `gJohtoSave`.
  Fix before real saves exist; it changes the save layout.
- **J2. Goldenrod Game Corner has no coin seller.** The clerk's script
  (`GoldenrodCity_GameCorner_EventScript_CoinsClerk`) was never written in the port, so the clerk
  does nothing; coins can't be bought and the prize Pokémon are out of reach.
- **J3. A Route 34 door does nothing**: the port pointed it at Kanto's `Route7_EventScript_Door`.
  Small; can go with J2.

**Check**

- **J4. A Ruins of Alph puzzle solved to the end.** Only opening one, moving and rotating pieces was
  tried: the wall opening and the reward are unconfirmed.
- **J5. The gift and egg scripts**: `givenamedmon` (Bill's Eevee now; Kenya, Shuckie, Dratini, Voltorb
  later) and `giveoddegg` (the Day-Care's Odd Egg). Only "it builds and the map loads" is confirmed.
- **J6. The story through J2a-J4**: Elm's errand through Whitney (trainers, Gyms, Team Rocket in
  Slowpoke Well and Goldenrod). The story replay is shelved; the biggest unknown.
- **J7. J5 (Route 35 to Ecruteak) and the Bug-Catching Contest**: every map loads and draws
  (`johto_j5j8_maps_*.replay`, 2026-12-04); the contest itself never run. Check a full contest:
  enter with 6 Pokémon, save during it, catch, retire, get judged, and the party comes back; and a
  white-out during it.
- **J8. J6 (Routes 38-41, Olivine, Cianwood, Whirl Islands)**: every map loads and draws (2026-12-04);
  events never run. Worth trying: the Tentacool gift in Cianwood's Pokémon Center
  (`Common_EventScript_GiftMon`), Baoba's Gold/Silver choice on Route 39, the lighthouse, the
  S.S. Aqua's menu, and Whirlpool (HM09, added 2026-12-04, never used in the game).
- **J9. J7 (Mahogany, Lake of Rage, the Rocket hideout)**: every map loads and draws (2026-12-04);
  events never run. Worth trying: the red Gyarados, the hideout with Lance (the first map imported
  under a new name), the Magikarp fisherman.
- **J10. J8 (Route 44, Ice Path, Blackthorn, Dragon's Den, Route 45)**: every map loads and draws
  (2026-12-04); events never run.
- **J11. J9 (Routes 26-27, Tohjo Falls, Victory Road, Indigo Plateau, the Pokémon League)**: every map
  loads and draws (`johto_j9_maps.replay`, 2026-12-04); the Elite Four, Lance, the Hall of Fame and
  Tohjo Falls' Celebi scene (our `CheckCelebi`) never run. The Hall of Fame is HG/SS's room with
  the port's scripts: whether it saves a Hall of Fame entry and what happens after (credits, back
  to New Bark) is untested.
- **J12. J10 (Bellchime Trail, Tin Tower, Routes 47-48, Cliff Cave, the Embedded Tower, the Safari
  Zone, Route 28, Mt. Silver)**: every map loads and draws (`johto_j10_maps.replay`, 2026-12-04);
  nothing played. Ho-Oh on Tin Tower's roof (day and night roofs: which one the game sends you
  to is untested), the Embedded Tower (Kyogre/Groudon/Rayquaza in HG/SS), Moltres in Mt. Silver
  (as in HG/SS), Red on the summit (day and night summits), Baoba's four challenges (our
  `BaobaCheckMon`), the Safari Zone's rules (balls, steps).
- **J13. Gen 2 Kanto (overlap slice, K2-K4: every HG/SS Kanto map)**: every map loads and draws
  (`gs_kanto_*.replay`, 2026-12-04); nothing played. Silver's battle in Mt. Moon starts on entry
  (the port's team: Ursaluna Bloodmoon Lv64; which team he uses follows Johto's own starter,
  `VAR_STARTER_MON`), Zapdos at the Power Plant (Route 10), Mewtwo's Cerulean Cave, Kanto's Gym
  Leaders, the Power Plant's missing part, Bill's house.
  K3: the Magnet Train (Goldenrod ↔ Saffron) and the S.S. Aqua (Olivine ↔ Vermilion) are linked
  again but never ridden; Steven's Hoenn starter in Silph Co. (our `MULTI_HOENN_STARTERS`); the
  Snorlax on Route 11/12 and the Poké Flute channel; Celadon's Game Corner and store. The harbor
  menus still offer Southern/Birth/Faraway Island, Slateport and the Battle Frontier, which the
  importer cut (Hoenn's maps): choosing one leaves you in the port. Worth trying:
  the Ice Path's sliding floors, the Dragon's Shrine quiz, and the double battle in Dragon's Den with
  Silver as partner (his team depends on Johto's starter).

**Polish**

- **J14. Tileset animations are off** for every Johto tileset (water, flowers, Ilex Forest, Slowpoke
  Well do not move); the port's animation code is not imported.
- **J15. Wild Pokémon use the all-day tables only**; the morning/day/night ones wait for
  `OW_TIME_OF_DAY_ENCOUNTERS`.
- **J16. Our values where the port's were missing or broken:**
  - Haircut friendship (Goldenrod Underground): +3 (older brother), +5 (younger) are guesses.
  - Department Store elevator: the port's "Floor 0" button shows as "B1F".
  - Odd Egg: 14% shiny for everyone; the port's testers'-names list that forced a shiny is left out.
  - Kenya (Route 31 errand) is given only with room in the party (her errand needs her carried);
    the other gift Pokémon go to the PC when the party is full (the port had no PC case).
  - Sprout Tower's pillar sway: the pace (about 1.3 s a sway) is ours.
- **J17. The Bug-Catching Contest is the port's simpler version**: no time limit (HG/SS: 20 minutes;
  it ends when you talk to the attendant), Safari Balls (HG/SS: 20 Sport Balls), judged on max HP
  alone (HG/SS scores level, IVs, HP and species), the same three rival results every time, any day
  (HG/SS: Tuesday, Thursday, Saturday), and you may not swap a new catch for the one you hold.
- **J18. The S.S. Aqua's destinations need the owner's decision.** As the port wrote it, it goes to
  Vermilion and, with their tickets, Emerald's Southern, Birth and Faraway Islands; after beating
  Red, also Slateport and the Battle Frontier, which is a way from Johto into Hoenn. Does that fit
  the one-journey plan (Kanto → Johto → Hoenn)?
- **J19. The Magikarp fisherman** (Lake of Rage) wants a level 100 Magikarp, the port's rule; HG/SS
  judges the Magikarp's length.
- **J20. Nuzlocke mode**: the port's is not in our game (its checks are off). Owner to decide whether
  to have one at all.
- **J21. Johto's trainers can have mid-battle lines** (`sJohtoTrainerSlides`); none are written yet.
- **J22. Johto's Elite Four battle backgrounds are Hoenn's** (`include/constants/map_types.h`): Will
  fights on Phoebe's, Koga and Karen on Sidney's, Bruno and Lance on the plain one. Copy in the
  port's (graphics and the battle-background table): owner, 2026-12-04, use the port's, reuse nothing.
- **J23. The Safari Zone has 6 areas, HG/SS has 12**, and none of HG/SS's area-arranging or object
  placing. The port's set is the one we have; Baoba's challenges ask for Hoenn Pokémon (the
  port's lists) rather than HG/SS's.

**Later**

- **J24. The Route 34 Day-Care's Eevee does nothing**: its script is Ecruteak City's
  (`EcruteakCity_EventScript_Eevee`). Comes with Ecruteak.
- **J25. Exits to maps not imported yet** lead back to themselves (warps) or are left out
  (connections). Now: Route 40 → the Battle Frontier (the port's leads to its own Trainer Hill;
  HG/SS's Frontier is ours to build); Gen 2 Kanto: Vermilion's north edge (the port's
  "MAP_TREES"). The importer lists them each run. The port's own additions are cut for good
  (`CUT_WARPS` in `import_gs.py`): see J27.
- **J26. Johto's links into Gen 2 Kanto** come back as its maps are imported (decided 2026-12-04,
  `docs/UNIVERSE_DECISIONS.md`: Gen 2 Kanto is separate, nothing of ours is reused). Route 22 is in
  (Route 26 North and the reception gate lead to it again); Ecruteak's door → the port's Battle
  Frontier still waits.
- **J27. smithk200's own additions are cut** (owner decision 2026-12-04, `docs/UNIVERSE_DECISIONS.md`):
  the Fighting Dojo's VIP room, EV-training Pokémon, nurse and Ability changer; Route 4's Pokémon
  Center; Route 19's Kyogre cave; Seafoam's Groudon cave; the Kanto Safari Zone; New Bark's
  "world hub" and Tin Tower doors; Ecruteak's Battle Tower door; the S.S. Aqua's extra
  destinations. Their doors lead back to themselves; the buildings still show on the maps
  (Route 4's Pokémon Center, Fuchsia's Safari Zone gate). Redraw those tiles, or put a sign or
  a locked-door message on them, when the maps are polished.
- **J28. Swaps inside HG/SS events, to put back**: Bill's grandfather (Route 25) asks for Spinda,
  Roselia and Lotad where HG/SS has Lickitung, Oddish and Staryu (and has a leftover test script
  giving all five); wild Pokémon lists add later Pokémon (Annihilape in Cerulean Cave, Spheal,
  Snorunt in Seafoam).
- **J29. The region map, Pokédex area screen and name signs** should say Kanto in Gen 2 Kanto (its
  sub-region, `GetCurrentSubregion`, is ready; the screens do not read it yet).
- **J30. Music is stand-ins**: every one is in `docs/MUSIC_PLACEHOLDERS.md` (62 map/scene songs,
  10 trainer encounter tunes, the battle music). Needs HG/SS's songs and about 760 instrument
  samples; smithk200's HQ-Mixer is GPLv3 and must not be taken.
- **J31. Route 7 (Gen 2 Kanto) uses metatile 902**, past the end of `gTileset_Gs_SaffronCity` (230):
  the game reads past that tileset's tables there (smithk200's map has it too). Find the tile it
  should be. `tools/universe/check_metatiles.py` lists such maps; the others it lists are the
  RS Safari Zone layouts, which no map uses.

## K. Gen 1 Kanto

- **K4. To play by hand: Kanto's second pass** (2026-12-05; the replays cover the rival's first
  battle and the Hall of Fame): the Old Man's catching demo in Viridian; the Safari Zone (bait,
  rocks, 600 steps, the exit to Fuchsia); the Route 5 Day-Care (leave a Pokémon, walk, take it
  back); a door opening in Pallet and Viridian; a PC lighting up; Bill's PC in its texts; Surf
  and Bicycle music; a blackout's "PROF. OAK"; Fly needing the Thunder Badge; the Pokédex's
  Kanto numbers; a map picture entering Mt. Moon. `docs/plans/kanto-second-pass.md`.
- **K5. Not done in the second pass** (`docs/plans/kanto-second-pass.md`, "As built"): the
  Trainer Tower (with the post-game, after Sinnoh); Johto's own Pokédex and Johto's HM badges
  (Johto still has Hoenn's dex and Emerald's badges: J-list when Johto is played); the credits
  after the last region are Emerald's until the game has its own.
- **K2 (later). A real way into and out of Kanto** (Mom's truck is a test; the owner wants it only
  at Kanto's end eventually).

## G. The whole game

- **G1 (later). The start room**: no way back in; not yet redrawn in Porymap.
- **G3 (later). The big data files per region** (scalability review 3): put off until the owner
  starts on their own art. Porymap edits only the single files, so splitting needs a choice:
  keep them single (with a tool showing one region's part), split with a "split back" tool and a
  build check, or split only `wild_encounters.json` (`docs/reviews/2026-12-04-scalability.md`).
- **G2 (later). Fly to every region from one world map**: the owner wants, in the end, to fly
  to any town of any region and do things in every region. The numbers allow it (C code reads
  any region's flags with `FlagGetIn`; the Fly map already reads Kanto's for Kanto's places,
  `src/region_map.c`); what is missing is a world map with every region's towns and a way
  between regions' maps (`docs/UNIVERSE_DECISIONS.md`, "The same numbers in every region").
- **G4. Emerald's "Champion" system flags are shared by every region**: `FLAG_SYS_GAME_CLEAR`
  and `FLAG_IS_CHAMPION` are Emerald's numbers, the same in every region. Johto's Hall of Fame
  sets `FLAG_IS_CHAMPION` (`data/maps/PokemonLeague_HallOfFame/scripts.inc`), and Gen 1 Kanto's
  scripts read `FLAG_SYS_GAME_CLEAR` (Lance's and Agatha's rooms, Celadon, One Island), so
  clearing one region changes what another shows. Found 2026-12-04 while adding
  `FLAG_REGION_CLEARED_*` (one per region, `include/constants/universe.h`), which new code uses
  instead; the old uses still need sorting into each region's own flag.

## Done

- ~~K1. The second pass: the 226 build-time FRLG/Emerald choices~~: 2026-12-05, FRLG's in Gen 1
  Kanto, Emerald's elsewhere (`docs/plans/kanto-second-pass.md`); to play by hand: K4.
- ~~K3. The Kanto rival's first battle sends out Birch's level 2 Zigzagoon~~: fixed 2026-12-05
  with K1; `tests/smoke/kanto_opening.replay` checks his Charmander.
- ~~GitHub's build fails since the learnsets merge~~ (found 2026-12-05): a clean build's
  `teachable_learnsets.h` had an unmatched `#endif`; fixed 2026-12-05.

- ~~Continue crashes on a map with no people~~ (found 2026-12-04, never listed): 171 maps,
  Johto's bedroom among them; fixed with the region table (`docs/UPSTREAM_MODIFICATIONS.md`,
  `src/overworld.c` fourth change).
- ~~16 regions do not fit in separate number blocks~~ (scalability review, question 2): the
  same numbers in every region, 2026-12-04 (`docs/UNIVERSE_DECISIONS.md`).
- ~~Kanto's special-area maps load their neighbour~~ (found 2026-12-04, never listed): a
  left-out FRLG map still took a number; fixed with the map folders (`docs/UNIVERSE_DECISIONS.md`).
- ~~H2. Phase 0B size checks S2-S6~~: passed (S3 dropped), 2026-12-04; results in
  `docs/UNIVERSE_DECISIONS.md`, "Past 32 MB is safe".
- ~~Badges, the starter and "got a Pokémon" shared between regions~~ (was 3): each region's own,
  2026-12-04, 902b6fa63e (the region template).
- ~~Gen 2 Kanto's maps tagged as Johto~~ (was 13d): Gen 2 Kanto is Johto's Kanto sub-region,
  2026-12-04, 799d9ee242; the screens that should show it are J29.
- ~~FRLG Kanto's trainers share Emerald's table~~ (part of the old Kanto M4): Kanto's own table,
  2026-12-04, 72a775620a.
- ~~No Whirlpool~~: HM09 added 2026-12-04 (to try: J8).
- ~~Two Indigo Plateaus~~ (was 13c): decided 2026-12-04, both stay, the Gen 2 one is the port's.

## Trivial (do when touching the file)

- `data/maps/NewBarkTown/scripts.inc` has no newline at its end (a harmless assembler warning).
