# Pokémon Universe decisions

Each entry records a decision of ours (the owner's, or Claude's design agreed with the owner)
that was not obvious, the alternatives, and why. Newest at the bottom. Dates are when the
decision was made. The native port's own decisions, up to 2026-11-29, are in
`docs/DECISIONS.md`.

## 2026-12-02: No intro and no Birch speech: the game starts at the title screen and New Game is the boy JOEY

The owner's first change to the game itself (Pokemon Universe, `CLAUDE.md`).
Two settings in `include/config/general.h`, under the guard and on for the
native build: `SKIP_INTRO` sends the copyright screen to the title screen
(no RHH intro, no opening movie; the title is ready at frame 599, not 3864),
and `NEW_GAME_SKIP_BIRCH` makes New Game expansion's quickstart new game,
whose player is now the boy JOEY (`config/quickstart.h`, `src/quickstart.c`).
Reusing quickstart rather than writing a second path. The naming screen,
which the skip leaves out, is where the game seeds its random number
generator and draws the trainer ID (`SeedRngAndSetTrainerId`); quickstart
now calls it, or every game had trainer ID 00000 and the same randomness.

The replays lose dumps 03_gender and 04_naming and expect JOEY. Their other
changes are the randomness and timing that follow: the trainer ID, the
starter's nature and gender, which wild Pokemon the debug-menu replay meets
and where, a wandering NPC's step. The expectations were regenerated on the
64-bit build, not the 32-bit one (`CLAUDE.md` H1: always 64-bit); the
AArch64 build agrees with them exactly.

Found on the way, not fixed: the 32-bit build plays one Pokemon cry in the
first battle 2 frames longer than the 64-bit and AArch64 builds
(`Task_DuckBGMForPokemonCry` ends a snapshot later); with the replay's
mashing that grows to 56 frames by the battle's end. It was there before
(the frame counts of 20_battle_end, 18449 against 18393), hidden because
the frame fact is not compared and the save screen's wandering aide happened
to stand still. Now the 32-bit opening replay fails on `25_saved.ppm` only.
Not yet known: why (x87's excess precision in the 32-bit sound code is a
guess, unchecked) and which width matches the GBA.

## 2026-12-03: The GBA ROM build is not kept

The owner's decision: this is a native game for the handheld, and the GBA
ROM is not needed. `CLAUDE.md` H10 now says so. Port fixes keep the
`PLATFORM_NATIVE` guard (it marks what the port changed, which an upgrade
of expansion needs to know); game changes (maps, scripts, gameplay) are
made directly, without the guard or `#line`, and listed in
`GAME_CHANGES.md`. The GBA ROM may stop building or change; nothing
checks it any more.


## 2026-12-03: CI checks only the 64-bit native game

The owner's decision, following "The GBA ROM build is not kept": nothing
checks the GBA ROM or a 32-bit build any more. Upstream's
`.github/workflows/build.yml` (the Emerald, FireRed and LeafGreen ROMs) is
deleted. From `.github/workflows/native.yml` the jobs `gba` (the ROM and its
sha1), `native32`, `native32-san` and `cross-width` (gate h) are removed,
with the `ROM_SHA1` variable. Kept: the per-push job (64-bit build, the
platform gate, both 64-bit replays), `native64` and `native64-san`, and
`windows.yml` and `release.yml`, which build at 64 bits only.

What stays on purpose: the link-time data checks of the 64-bit build
(`check_data_layout.py`, `check_relocations.py`), which assemble the data a
second time with 4-byte addresses as the reference the 64-bit data is
compared with. They check the 64-bit game, not a 32-bit one, and are why
`gcc-multilib` is still a prerequisite. Also kept, for now: `BITS=32` in the
makefiles, the platform gate's unit tests at both widths, and the save
converter. Whether the save keeps a 32-bit layout at all is decided with the
save redesign for the merged regions (Kanto plan, step G).

## 2026-12-03: FireRed builds natively as a reference

Kanto comes from expansion's own FireRed data (the owner's choice: its maps,
events and dialogue were compared with pret/pokefirered and match, but for
FireRed's Quest Log and a few shared texts). Before that data joins the
Emerald build (the Kanto plan), FireRed is built natively on its own, as a
reference to compare Kanto against: `tools/build-native.sh --os linux --game
firered`, or `make -f Makefile.native native BITS=64 GAME_VERSION=FIRERED`.
It is not a release target.

- Each game builds into its own directories (`build/native64-firered/`,
  `platform/build/64-firered-nosan/`, ...): the same sources compile
  differently under `IS_FRLG`, and make would not notice a switch.
  `MAP_VERSION` follows `GAME_VERSION`, as in expansion's Makefile, and the
  platform library is compiled with the game's version (it had `-DEMERALD`).
- The save: FRLG's SaveBlock1 is 88 bytes too large at 64 bits, so a native
  FRLG build frees the Union Room chat (`include/config/save.h`); Emerald's
  save is unchanged. The save converter's tables are Emerald's, and FRLG's
  layout differs in more places, so an FRLG build refuses a save of the
  other width (`SAVE_CONVERT_ERR_UNSUPPORTED`) instead of converting it.
- What playing it found, each fixed under the guard
  (`UPSTREAM_MODIFICATIONS.md`, "Kanto 2026-12-03"): a NULL map group read on
  a new game, two reads past graphics (the sign box, 1x1 doors), a write past
  `gObjectEvents` in `applymovement`, five Game Corner lines the x86
  assembler split; and, in Emerald, a read past the night music table when
  warping into the truck at night, reachable since the start room.
- Checked: from power-on to the first rival battle (intro, Oak's speech,
  Pallet Town, Oak's scene, Bulbasaur, the battle) on x86-64 plain and
  sanitized with no report, and on AArch64 under qemu with all 397 dumps equal
  to x86-64's. Emerald's two replays pass plain and sanitized on x86-64.
  On AArch64 they match up to the replay's restart, which re-executes the
  binary: that needs qemu's binfmt registration, absent on the owner's WSL.

## 2026-12-03: Kanto in the Emerald build

Kanto (expansion's FRLG maps and story) is built into the Emerald game, so one
program holds both regions (the plan's M1 and M2). Done the way Super Emerald
does it (expansion 1.17.2, as here): the map tool's Emerald mode keeps Kanto's
maps, and both games' tilesets and character sprites are in every build.
Crossroads (Hoenn and Kanto, both stories) and Super Emerald were studied
first; **the owner has permission to use both projects' code** (2026-12-03),
and parts of Super Emerald's map tool change and flag generator are adapted
here, credited where they are used.

Two choices differ from Super Emerald's:

- **Kanto's flags and vars are in SaveBlock3**, not after Emerald's in
  SaveBlock1: at 64 bits SaveBlock1 has 104 bytes left, and Kanto needs about
  800. Emerald's save layout is unchanged, so the save converter, its pinned
  layout tables and existing saves are not affected.
- **Kanto's numbers are a fixed offset from FRLG's** (flag `0x960 + n - 0x20`,
  var `0x4100 + n - 0x4000`), not the next free number, so a name keeps its
  number when the list changes, and saves stay valid.

Checked: Emerald's two replays pass, plain and sanitized, with every screen
as before; the debug menu warps to Pallet Town (group 37), whose map,
characters and doors work, with no sanitizer report, and the same frames on
AArch64 under qemu; the standalone FireRed build plays as before.

Not done yet (the plan's M3 to M5): names both games define are shared, so
Kanto's badges are Hoenn's, and Kanto's starter is `VAR_STARTER_MON`; the player
is Brendan or May in Kanto; Kanto's trainers, wild Pokémon, music, region map
and the C code's ~200 `IS_FRLG` choices are not switched by region; there is
no way into Kanto but the debug menu.

## 2026-12-03: A save sized for the whole game

The GBA's save chip was 128 KiB: two save slots of 14 sectors and four special
sectors. Kanto's progress had to be squeezed into SaveBlock3's 116-byte gaps
(1,624 bytes in all, half of it used by Kanto), which leaves no room for Johto
or the regions after it. The game is native, so the save need not fit the
GBA's chip. Asked to plan for the finished game (all nine regions, every
Pokémon, the side quests), the owner chose a layout that never has to move:

| Part | Sectors per slot | Today | Room for |
|---|---|---|---|
| SaveBlock2 | 1 | 1 | |
| SaveBlock1 | 8 | 4 | a bag with every generation's items, more |
| PC storage | 32 | 9 | about 52 boxes (one of every Pokémon and more) |
| Regions | 20 | 1 used (Kanto) | 2 sectors (7,936 bytes) for each region of `enum Region`, about five times Kanto's story |
| Spare | 3 | | |

Two slots of 64 sectors (sectors 0-127), the Hall of Fame and the other
special sectors at 128-131 (room to 191), and 64 spare sectors: 256 sectors,
1 MiB, about twice the estimate for a finished game (~420 KB). The emulated
chip (`platform/flash.h`) and its window at 0E000000h (`gba_memmap.h`, both
linker scripts) grow to match; nothing else is mapped there below the code.

- Each region's space is in the save slot, so it is saved and loaded with the
  rest of the slot and can never disagree with it.
- `gSaveRegions` is an ordinary variable, not `EWRAM_DATA`: EWRAM has about
  30 KiB left. The native build keeps it below 4 GiB (CLAUDE.md H12).
- The save file's layout id is 2. A layout 1 file (every save before this) is
  refused with a message saying it is from an older version: the owner does
  not keep old saves, so there is no converter for it.
- Not done here: more PC boxes and a Hall of Fame per region are game features
  for later; their space is reserved.
- To check on the handheld: the save file is stored whole on every frame that
  writes flash, now 1 MiB instead of 128 KiB. If a save stutters on the
  RG35XXSP's SD card, store only the sectors that changed. Link and Battle
  Frontier saves write a slot one sector every few frames, so they take about
  four times longer than before (64 sectors instead of 14).

## 2026-12-03: Johto from Heart & Soul

Johto (and, later, the Kanto of the Gen 2 story) comes from **Pokémon Heart &
Soul** (HnS, PokemonHnS-Development/pokemonHnS), a complete, playtested Johto on
pokeemerald, through **smithk200's port of it onto expansion 1.16.3**
(smithk200/Gold-And-Silver-Gen-3-Decomp), which is close to our 1.17. Neither
repository has a license file; the owner has permission to use both (said
2026-12-03). Their maps, scripts, tilesets, sprites, trainers and the C code in
`src/johto.c` are theirs, adapted: credit both whenever Johto is mentioned.
HnS is the reference for what is correct; the port is what we copy from.

How it is imported, as Kanto was (`tools/universe/import_gs.py`, a list of maps
in `tools/universe/gs_maps.json`, our script changes kept as patches in
`tools/universe/gs_patches/`):

- **Flags and vars of its own.** The port reuses Emerald's numbers (its
  `FLAG_HIDE_KURT_1` is 0x382), which would clash with Hoenn. Its own flags and
  vars are renumbered after Kanto's (`tools/universe/gen_johto_ids.py`:
  `flags_johto.h` from 0x1240, `vars_johto.h` from 0x4200) and stored in
  Johto's region save space (`gJohtoSave`). Names both games share (badges,
  `VAR_STARTER_MON`, `FLAG_SYS_POKEMON_GET`) stay shared for now: the same open
  question as Kanto's M3.
- **Its tilesets are converted.** The port draws three layers per metatile (12
  tiles; a "triple layer" engine change) and splits tiles 640/384 between the
  primary and secondary tilesets, as FRLG does, for every tileset that is not
  Hoenn's. Of its 47,969 three-layer metatiles 7 use all three layers, so the
  importer keeps the two that are used, with the layer type that draws them on
  the same backgrounds, and our engine stays two-layer. The split cannot be
  converted (the primary tilesets have 640 tiles), so a layout can now ask for
  FRLG's split without FRLG's other formats (`MapLayout.frlgTilesetSplit`,
  `layout_version` `"gs"`).
- **Trainers, for now, in Emerald's spare slots.** Emerald's trainer table has
  9 free slots below `MAX_TRAINERS_COUNT`, each with its flag; the three
  Cherrygrove rival battles use 855-857. Each region's own trainer table is
  Kanto's M4 problem, and Johto's 287 trainers need it.
- **Not taken:** smithk200's music engine (HQ-Mixer, GPLv3). Johto's songs are
  stand-ins until its music is imported another way.

Its Kanto (HGSS's) will be imported as well, as a Kanto of its own: the Gen 2
story is replayed in full, including exploring its Kanto; FRLG's Kanto stays
the Gen 1 Kanto (the owner's decision, 2026-12-03).

J1, the first slice (New Bark Town, Elm's lab, Route 29, Cherrygrove City and
their houses, 14 maps), is reached through the debug menu's warp (group 77,
map 4: the player's bedroom) and plays through to Silver's first battle
(`tests/smoke/johto_j1.replay`).

## 2026-12-03: Each region's own trainers (Johto first)

Emerald's trainer table had 6 free slots, and every trainer's "beaten" flag sits in a
fixed block of Emerald's save (`TRAINER_FLAGS_START` + id). The Gen 2 port keeps its 415
trainers (Johto and HGSS's Kanto) in Emerald's slots and often under Emerald's names.

- **A table per region, found by id range.** Johto's trainers are `gJohtoTrainers`, ids
  `JOHTO_TRAINERS_START` (0x1000) + the port's own number. That is far from Emerald's ids
  (0-854), the partners' (864-865) and the special ones (0xFF00-), and, like Johto's flags,
  a trainer keeps its id when others are added. Numbers the Gen 2 maps do not use are empty
  entries (863 entries, 415 used). Every lookup goes through `GetTrainerStructFromId` /
  `GetTrainerTableEntry`, which pick the table.
- **"Beaten" flags in the region's save space**, after its other flags
  (`JOHTO_TRAINER_FLAGS_START` 0x1b80, in `gJohtoSave.trainerFlags`), through
  `GetTrainerFlagId`: scripts and the debug menu see them as ordinary flags.
- **Names**: the port's, but `TRAINER_GS_<name>` where Emerald has the same name (128 of
  them); the importer renames them in the maps' scripts.
- **Pictures and classes** the port has and we lack are copied (36 pictures, 7 classes);
  where FRLG already has the same class (Biker, Burglar, Juggler, Super Nerd, Team Rocket)
  FRLG's is used. HeartGold's encounter music is not imported: the nearest of ours stands in.
- Generated by `tools/universe/gen_johto_trainers.py`; run it before `import_gs.py`.
- Kanto (FRLG) can get the same when its trainers need it (M4): another id range, another
  flag block.
- **Mid-battle lines** (trainer slides): Johto's trainers have a table of their own,
  `sJohtoTrainerSlides` in `src/trainer_slide.c`, empty for now (Heart & Soul gives none,
  and neither does Emerald); a line is added there as
  `[TRAINER_GS_X - JOHTO_TRAINERS_START] = { [TRAINER_SLIDE_BEFORE_FIRST_TURN] = COMPOUND_STRING("...") }`.
- Not done: rematches and Match Call for Johto's trainers (their tables are indexed by
  Emerald's ids).

## 2026-12-03: Johto's sprites come from the port by a tool

About 320 overworld sprites are still to come, so `tools/universe/gs_sprites.py` copies
each sprite the imported maps name and we lack (its picture, palette, picture table and
graphics info, the last rewritten with named fields) into generated `*_gs.h` files and
`graphics/object_events/{pics,palettes}/gs/`. Run it after `import_gs.py`. A sprite of
the same name that we already have is ours (no copy). Palette tags keep the port's
numbers unless one clashes with ours, which stops the tool. J1's seven hand-made sprites
stay as they are.

Movement types the port invented without code are mapped to existing ones. So far
`MOVEMENT_TYPE_TOWER_BEAM` (Sprout Tower's pillar) is `MOVEMENT_TYPE_NONE`, and the pillar
sways by an animation of ours instead (`ANIM_OVERRIDES` in the tool,
`object_event_anims_gs.h`): the port has the five frames but no code to play them.

## 2026-12-03: The player in Johto is JOEY

Asked whether Johto's player should be Red or Ethan, the owner chose neither:
the player is JOEY, the same player who travels the whole game. Johto has no
hero of its own; the player keeps their name and look from the region the game
began in (Brendan's sprite from Hoenn, Red's from Kanto: `IsKantoPlayer()`).
Johto's scripts that would name or dress a new hero are not used.

## 2026-12-03: Map sections are 16 bits

A map section (the named place a map belongs to: its name sign, the region map, a Pokémon's
"met at") was one byte, 256 in all, and Emerald, Kanto and Johto's first maps had used 216 of
them. The owner asked for a limit about 20 times bigger.

`mapsec_u8_t`, the type expansion gives map sections, is now a `u16` (its name is kept so
expansion's code needs no renaming). A Pokémon's met location cannot simply grow, since it is
inside every Pokémon's data; it takes 5 spare bits (after move 3) on top of its byte, 13 bits in
all, so a Pokémon is no bigger. That sets the limit: **8189 sections** (8192 less the three
special met locations, now at the top: 8189 egg, 8190 in-game trade, 8191 fateful encounter).
A build check refuses more.

Old test saves: a Pokémon whose met location was a special value (0xFD-0xFF) now shows a
place's name instead, and TV shows already recorded may show garbled text. New saves are fine.

## 2026-12-04: Gen 2 Kanto is wholly separate; take smithk200's, reuse nothing

Owner's decision, answering J9's two questions (two Indigo Plateaus; Johto's links into our
Kanto and Hoenn maps): "The gen 2 version of kanto will be completely separated. Use the ones from
smith's game, don't reuse."

- Every Gen 2 place comes from smithk200's port, even where FRLG's Kanto (or Emerald) has the same
  place: Route 22-23, Victory Road, Indigo Plateau and the League, and later all of HGSS Kanto.
  None of our FRLG or Emerald maps is reused for the Gen 2 story.
- Both Leagues stay: FRLG's for the Gen 1 story, the port's (J9) for the Gen 2 story.
- An imported map whose id we already have comes in as `MAP_GS_<name>` (its layout, map section
  and heal location likewise), as the importer already does.
- Johto's links go only to Gen 2 maps. The cut links come back by themselves when their
  destination is imported: Route 26 North and the reception gate to the port's Route 22 (it will
  be `MAP_GS_ROUTE22`), Ecruteak's door to the port's Battle Frontier maps.
- Stand-ins borrowed from our games (Hoenn's Elite Four battle backgrounds, FRLG/Emerald music)
  are to be replaced with the port's (`docs/FIXES.md`); the music needs HG/SS's songs, not
  smithk200's GPLv3 mixer.

## 2026-12-04: none of smithk200's own features are kept

Owner's decision, after K3: "do not keep unique features smith added like the VIP region". Only
what HG/SS has comes in from the port; smithk200's own additions are left out.

- Cut for good (`CUT_WARPS` / `CUT_OBJECTS` in `tools/universe/import_gs.py`; their doors lead
  back to themselves): Saffron's Fighting Dojo VIP room (a Battle Point tutor) and the Dojo's
  EV-training Pokémon, nurse and Ability changer; the Pokémon Center on Route 4; the Kyogre cave
  on Route 19 and the Groudon cave in Seafoam; the Kanto Safari Zone (closed in HG/SS); New Bark's
  "world hub" and Tin Tower shortcut doors; Ecruteak's Battle Tower door.
- The S.S. Aqua's sailors ask "board?" (HG/SS) instead of offering Hoenn's islands, Slateport and
  the Battle Frontier (patches in `tools/universe/gs_patches/`).
- Kept because HG/SS has them: Steven's Hoenn starter in Silph Co., Cerulean Cave and Mewtwo,
  Blaine's Gym in the Seafoam Islands, Route 40's way to the Battle Frontier (ours to build later:
  the port's leads to its own Trainer Hill, so it stays cut until then).
- Smaller swaps inside HG/SS events (Bill's grandfather's Pokémon, wild Pokémon lists) are listed
  in `docs/FIXES.md` to put back one by one.

## 2026-12-04: The region template

After the architecture review (`docs/reviews/2026-12-04-architecture.md`), the owner chose "a
clean region template: keep each one separate and matching in setup", to be met by Kanto first
and then tested by adding Sinnoh. The template is `docs/REGION_TEMPLATE.md`. The owner's answers
to its open questions:

- **Gen 2 Kanto is a sub-region of Johto** (the Gen 2 story is one region with two
  sub-regions, as Kanto has the Sevii Islands): it keeps Johto's save space and flags, but the
  region map, Pokédex and name signs can say Kanto.
- **Every region we add prefixes all its names** (maps, layouts, map sections, heal
  locations): all of the Gen 2 maps become `MAP_GS_*`, not just the clashing ones. Hoenn and Gen
  1 Kanto keep expansion's own names.
- **Badges: 8 per region, obedience by region.** Each region has its own badges in its save
  space; obedience, HM use and the trainer card go by the region the player is in.
- **Kanto, core first:** the numbering scheme, Kanto's own trainer table, badges, starter and
  "got a Pokémon" now; the ~212 build-time FRLG/Emerald choices (`IS_FRLG`: wild Pokémon, music,
  region map, ...) in a second pass, sorted by what a player would notice.

Numbering (Claude's design, from two limits found while checking): flags go in a 4096-flag block
per region at `0x6000 + (R-1)*0x1000` (special flags are at 0x4000 and the test build's at
0x5000); a hidden item stores its flag in 13 bits counted from Hoenn's hidden-item flags, which
cannot reach that far, so a hidden item on a region's map counts its flag from the region's
block instead. Each block's storage in the save is unchanged, so saves made before stay valid.

## 2026-12-04: The merge test set: the PC and the handheld

The owner: the game ships as two builds, the PC's (x86-64 Linux, played in
WSL) and the handheld's (AArch64, the RG35XXSP), so a merge proves those two
and nothing else. `tools/test-merge.sh` runs the set (about 15 minutes; longer after a clean build):

- PC: a plain and a sanitized build (H11); `run.sh`, `run_debug_menu.sh`
  and every region replay on both, with no sanitizer reports; `make check`
  (expansion's own tests); the platform tests.
- Handheld, under qemu-aarch64 (H9): the build and its package; `run.sh`,
  `run_debug_menu.sh` and every region replay, each with the same frame
  count as on the PC; a save carried PC -> handheld -> PC (the stages of
  `tests/smoke/run_cross_os.sh`, which was made for Windows).

Not in the set: Windows, macOS, 32-bit builds (H1) and the GBA ROM (H10).
GitHub's checks follow the same rule (next entry).
Before this, the set lived only in a session's scratch folder and did not
include the handheld; the save scripts still expected save layout 1 (it
is 2 since expansion 1.17.2) and were corrected.

## 2026-12-04: The GitHub checks: the PC and the handheld

The owner: trim GitHub's checks to the two builds the game ships as. "The PC"
is the Linux x86-64 build run from WSL (the window `./pokemoninfinite` opens),
not the Windows `.exe`.

- `native.yml` keeps the PC's jobs (every push to main or `ci/**`: the build,
  the platform gate and both replays; nightly: the suite, plain and
  sanitized) and gains `handheld` (every push and nightly): the AArch64 build
  and its package, both replays under qemu-aarch64. Its packages (`native-setup`,
  input `aarch64`): `gcc-13-multilib` and `libc6-dev-i386` (the plain
  `gcc-multilib` cannot be installed beside the AArch64 cross-compiler).
- The PC job runs the platform gate's 64-bit parts only: no 32-bit lint or
  unit tests (no 32-bit build ships, H1). The -m32 data-layout probe stays
  in the build (it checks the GBA struct layout, not a 32-bit game), so the
  handheld job installs the 32-bit headers too.
- Removed: `windows.yml` (the Windows build and its tests), `release.yml` (a
  release archive for Linux and Windows) and the two actions only they used
  (`windows-cross-setup`, `delete-run-artifacts`). The Windows and macOS code
  stays in the platform layer; `.github/release/` (the archive's README and
  launcher) is kept for a release, should one be wanted.
- The merged branches were deleted on GitHub as well (12 of them);
  `work/macos` and `work/spike`, the port's own unmerged work, were deleted
  later the same day (owner); their last commits are the tags `archive/macos`
  and `archive/spike`.

## 2026-12-04: Past 32 MB is safe (Phase 0B, S1-S6 done)

The game had grown past the GBA's 32 MB without a test made for it. With
`SIZE_TEST_PAD_MB=256` (256 MB of filler linked first in the read-only data,
so every map, script, picture and song sits past 288 MB), on the PC and the
handheld (qemu):

- S2: every region replay, run.sh and run_debug_menu.sh pass with the same
  frame counts as unpadded: every map loads past 32 MB (S2 asked for one).
- S3: dropped (owner): everything is linked in; separate region files only
  if optional or downloadable regions are ever wanted.
- S4: nothing assumes 32 MB. The limits left: code below 32 MB (script tag
  bit; `gba_regions.ld` asserts it; 3.3 MB, 26.3 MB in the sanitized test
  build), everything below 4 GB (H12), allocation-site labels within 512 MiB
  (malloc). The debug menu's ROM size now shows the image and the room
  below 4 GB.
- S5: frame time unchanged (1.2-1.4 ms of work a frame, padded or not),
  peak memory 12 MiB either way (pages load as they are touched).
- S6: `make check` on the padded build: 5438 passed, 9 assumptions failed,
  as unpadded.

How the sizes scale to 9 regions: `docs/reviews/2026-12-04-scalability.md`.

## 2026-12-04: Johto is frozen

The owner: we no longer take anything from smithk200's port. Every Johto and Gen 2 Kanto map is
in (397), the game builds without the port, and none of the port's own features are wanted, so
re-running the import has nothing left to give. Keeping it as the only place our changes may live
(patches and cut lists, the rule while importing) would have meant no map could be fixed in
Porymap and every fix had to be written as a patch.

So the imported files are ours now, edited by hand. `tools/universe/import_gs.py`,
`gs_sprites.py`, `gen_johto_ids.py` and `gen_johto_trainers.py` (with `gs_maps.json` and
`gs_patches/`) stay as the record of how Johto came in; each refuses to run unless
`JOHTO_REIMPORT=yes-overwrite-hand-edits` is set. The 19 files they made say "Johto is frozen
... edit by hand" in place of "do not edit by hand". The region template now says: an imported
region keeps its importer rule while it is being imported and is frozen once complete. This
replaces the review's B1 (one command to re-import).

## 2026-12-04: No outside updates; every region treated the same

The owner: we do not take updates from anyone else again, expansion included
(pinned at 1.17.2 for good). And every region is treated the same, Hoenn
included. So expansion's code is ours to change like any other; keeping
expansion's files untouched for an easier upgrade is no longer a reason to
leave something as it is. (Logging changes in `GAME_CHANGES.md` and
`UPSTREAM_MODIFICATIONS.md` goes on, as the record of what differs from
expansion; trimming `UPGRADING.md` and the like is for later.)

## 2026-12-04: Map folders: the same for every region, room for 16 regions

The scalability review (`docs/reviews/2026-12-04-scalability.md`, 1a): maps
are found by folder (map group) and number, both stored as *signed* bytes
in the saved warps and the warp functions, so only folders 0-126 worked;
104 were in use with 3 of the 9 regions. The owner: room for 16 regions, no
cap on a region's size, every region the same.

- Folder and map numbers are unsigned bytes everywhere they are kept or
  passed (`WarpData`, `HealLocation`, the warp functions; 29 places):
  folders 0-254. The save's size is unchanged.
- Every region has the same four folders, `gMapGroup_<Region>_Outdoor`
  (towns, routes), `_Indoor` (buildings), `_Dungeons`, `_Special` (frontier,
  safari, ships, islands), plus one `gMapGroup_Shared` (the link rooms and
  our test room). A folder holds 254 maps, then carries on in `_2`.
  `tools/universe/map_folders.py` files the maps; `tools/mapjson` refuses
  other names, a folder over 254 maps and a map at `MAP_DYNAMIC`'s number.
  104 folders became 13: about 5 a region, so 16 regions take ~80 of 253,
  and a region can hold ~1,000 maps before it needs a second folder of a kind.
- Append-only, as before: folders keep their places, new ones go at the end.
- Code that read meaning into a folder now asks the folder's kind
  (`GetMapGroupFolder`: the Pokédex area screen) or the map's region (Johto's
  rival name, `IsGen2Map`); Hoenn's legendary weather checked "folder 0" and
  now names Hoenn's towns folder.
- Found on the way, broken since Kanto came in: a map left out of the build
  (FRLG's copies of the link rooms, Birth Island and Navel Rock) was still
  numbered, so every later map of its folder was one off: all 54 of Kanto's
  special areas (Trainer Tower, the Sevii specials) loaded their neighbour,
  and Kanto's Pokémon Centers' link-room doors led past their folder. Now a
  left-out map takes no number and its name stands for Emerald's map
  (`MAP_UNION_ROOM_FRLG` is `MAP_UNION_ROOM`): one set of link rooms.
- `tools/universe/retarget_warp_replays.py` renumbers the debug menu's warps
  in the test replays when numbers move.


## 2026-12-04: The same numbers in every region

Before this, each region had its own block of numbers: Kanto's flags from 0x6000, Johto's from
0x7000, and so on. A 16-bit flag number runs out at the fifth region (0xA000 is past the special
flags' room), and trainer ids at 0x1000 a region would reach 0x10000 at region 16. Asked
(scalability review, question 2), the owner chose **the same numbers in every region**:

- A region's story flags are 0x6000-0x6BFF, its trainers' "beaten" flags 0x6C00-0x6FFF, its vars
  0x4100-0x41FF and its trainer ids 0x1001-0x13FF, in every region. Which region's they are is the
  region of the map the player is on (`GetDataRegion`, `src/regions.c`). Kanto kept its numbers;
  Johto's moved down (flags 0x7xxx to 0x6xxx, vars 0x42xx to 0x41xx, trainer ids 0x2xxx to
  0x1xxx). Hoenn keeps Emerald's own numbers; the region numbers read 0 there.
- **The universe**: flags 0x7000-0x7FFF and vars 0x4200-0x42FF, the same everywhere, for things
  of the whole journey (the Union Room's players, the trainer card, "opened the start menu"),
  numbered in one place, `include/constants/universe.h`.
- **Another region's data** is reached by naming it: `useregion REGION_KANTO` in a script (it
  ends with the script or when the map changes, so a new map's people are shown by its own
  region's flags), `FlagGetIn`/`FlagSetIn`/`FlagClearIn`/`VarGetIn`/`VarSetIn` in C,
  `region_flag:R:ID`/`region_var:R:ID` in a replay. This does not stop a later world-map Fly to
  every region, or anything else that reads every region: C code can read any region's data
  (`docs/FIXES.md`). Shared code that runs anywhere now names its region: whiteout and Fly reset
  Kanto's Safari Zone var; the Bug-Catching Contest's flag and var are Johto's, read on any
  whiteout; the region map and the Fly map read Kanto's "visited" flags for Kanto's places;
  the debug menu's Kanto flags; the new game's Kanto and Johto flags (`new_game.inc`).
- **The region table** `gRegionInfo` (`include/region_info.h`, `src/regions.c`): one row a region
  (its name, whether it keeps its own data, its trainer table and battle lines), which the
  trainer lookups (`data.h`, `battle_setup.c`, `battle_util.c`, `trainer_slide.c`) read instead
  of naming Kanto and Johto.
- **The save**: one sector a region, every one laid out the same (`struct RegionSave`: flags 512
  bytes, vars 512, the region's own data 2,880, the common part 64), for the universe and regions
  1-16: 17 sectors, 41-57 (before: 2 sectors for each of 10 regions, each with its own layout).
  Kanto's story uses about a third of a sector. The save file's layout id is 3; a layout 2 save
  is refused (no real saves existed).
- **A check**: `tools/universe/check_region_names.py` refuses a region's map that names another
  region's flag, var or trainer (run by the merge test and GitHub). The Gen 2 port's maps named
  seven of FRLG's flags (`FLAG_HIDE_MEWTWO` and the other legendaries, `FLAG_GOT_EEVEE`, ...),
  which were Kanto's; they are Johto's own now (`FLAG_GS_...`).
- Found on the way, broken before: Continue on a save made in a map with no people (171 maps,
  Johto's bedroom, Sky Pillar 4F, Route 5 among them) crashed the PC build
  (`LoadSaveblockObjEventScripts`, `docs/UPSTREAM_MODIFICATIONS.md`).

## 2026-12-04: Emerald Legacy's features

The owner listed Emerald Legacy's features to build, for every region unless marked Hoenn-only
(`docs/plans/emerald-legacy.md`, with what expansion already has). Built from Legacy's
documentation, not its code (no license is stated). Decided:
- **Moves**: Legacy's power, accuracy and PP exactly, also where that is below our modern value
  (26 values); its type and effect changes. Not its Ghost-special/Dark-physical split.
- **Learnsets**: expansion's stay as they are; no Legacy learnset changes (first answered "Legacy's
  as they are", changed the same day).
- No battle tests for these changes (owner).
- **Fast Save** (no overwrite question, no waits); **no Fast Surf** for now.
- **Smashed rocks and cut trees stay cleared** everywhere, every region.
- **Trade evolutions** never by level (Legacy uses levels for four): the Linking Cord, a trade-back
  NPC, or both, still open. Open too: whether sandstorm boosts Steel and Ground as well.
- **Our battle changes stay out of expansion's tests** (2026-12-05): expansion's test suite
  (`make check`) checks expansion's battle engine with expansion's own moves and rules, and many
  of its tests use a move or rule we change only as an example. So our changes are off when
  `TESTING` is set: rule switches are `(!TESTING)` (`B_HAIL_ICE_DEF_BOOST`,
  `B_STOCKPILE_KEEPS_DEFS`), and move changes sit in `src/data/moves_info_universe.h`, which the
  test build leaves out. Our changes themselves are checked by playing (no battle tests, owner).
- **Trade evolutions: an NPC, one per region** (2026-12-05, owner): an NPC "trades" a
  Pokémon away and back so it evolves; the Pokémon keeps its trainer and ID (it obeys and gets no
  traded EXP bonus). Not by level, no Linking Cord. Plan: `docs/plans/emerald-legacy.md`.
- **Sandstorm boosts Rock types only** (2026-12-05, owner): not Legacy's Steel and Ground too.
- **Post-game content waits until Sinnoh is fully in** (2026-12-05, owner): Legacy's post-game wild
  Pokémon, Juan's stronger post-game teams and Wallace's Champion challenge.
- **Next phase: the trade-evolution NPC and Legacy's abilities together** (2026-12-05, owner).

## 2026-12-05: Kanto's second pass (owner)
The 226 build-time FRLG/Emerald choices (`docs/plans/kanto-second-pass.md`): each place follows
"the map is in Kanto", "the player began in Kanto", or stays Emerald's, as recommended there.
- **Each region has its own Pokédex** while the player is there (Kanto's numbers and counts in
  Kanto, and so on). Its own job, after the bugs.
- **No credits mid-game**: a region's Hall of Fame goes back to the game; only the last region's
  shows credits (the game's own, decided with the title screen later).
- **FireRed's map name pictures in Kanto** (entering Mt. Moon, Rock Tunnel, ...); Hoenn and Johto
  keep the plain name popup.

## 2026-12-05: Story jumps for play-testing (owner)
- **Johto's catch-up next; Sinnoh waits** until the owner has play-tested.
- **A better play-test: jump to just before any scripted scene** (cutscenes, rivals, leaders,
  gifts, legendaries) from the debug menu, in all three regions, with a fitting team.
  Plan: `docs/plans/story-jumps.md`.
