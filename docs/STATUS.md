# Project status: where we left off

The shared "memory" between the two computers (which documents are ours: `docs/INDEX.md`): Claude Code reads it at the start of a session
and updates it whenever work is committed or a decision is made. Keep it to one screen; the
history is in `docs/JOURNAL.md` and the commits. **Pull before you start, push before you
switch computers.**

Last updated: 2026-12-05: Emerald Legacy's first batch, its moves and Hoenn's wild Pokémon are
merged, Mom's Champion check, and Steven as Hoenn's Champion: nothing on a branch (plan: `docs/plans/emerald-legacy.md`).

## In the game

| Region | Maps | State |
|---|---|---|
| Hoenn (Emerald) | Emerald's | expansion's game |
| Kanto, Gen 1 (expansion's FRLG maps, Sevii Islands) | expansion's | New Game starts in Red's bedroom; own trainers, badges, starter; FRLG's choices (second pass, 2026-12-05) |
| Johto + Gen 2 Kanto (from smithk200's port of Heart & Soul) | 397, every one loads and draws | events NOT played through past the opening |

Journey: Kanto → Johto → Hoenn, by Mom, once the region's Champion is beaten. Every region follows
`docs/REGION_TEMPLATE.md`. Builds: the PC (x86-64 Linux, in WSL) and the handheld (RG35XXSP,
`make handheld-package`, docs/BUILDING.md); both pass `tools/test-merge.sh`.

## In progress

- **Emerald Legacy's features** (`docs/plans/emerald-legacy.md`; decisions in
  `docs/UNIVERSE_DECISIONS.md`, 2026-12-04 and -05). Merged into main 2026-12-05
  (`feature/legacy`, all 80 merge checks passed): IVs/EVs on the summary screen, hail boosts Ice
  Defense, a bigger bag (save layout 4), items go to the PC when the bag is full, Fast Heal at
  Pokémon Centers, move tutors teach again once their region is cleared (the Hall of Fame sets
  `FLAG_REGION_CLEARED_*`). Our battle changes are off in expansion's tests. Then
  (`feature/legacy-moves`, all 80 passed): Legacy's move changes (overrides in
  `src/data/moves_info_universe.h`) and Hoenn's wild Pokémon (51 maps; Zangoose, Lunatone,
  Beldum…). The trade-evolution NPC's plan is decided (one per region).
- Merged 2026-12-05 (`feature/mom-region-gate`, all 80 passed): Mom offers the move to the next
  region only after the region's Champion is beaten (its Hall of Fame); the transition replays
  mark the region cleared through the debug menu (`tests/smoke/steps/`).
- Merged 2026-12-05 (`feature/legacy-hoenn-league`, all 80 passed): Steven is Hoenn's Champion
  (Legacy's team), Wallace the Sootopolis Gym Leader, Juan back in the Gym after the Hall of Fame.
- Merged 2026-12-05 (merge test 80/80): the trade-evolution NPC (Rustboro, Cerulean, Goldenrod)
  and Legacy's abilities; also a fix for a crash when choosing a move to forget after an
  evolution or level-up (natively).
- Merged 2026-12-05 (merge test 82/82, both tested together): Fast Save; every rock and tree
  keeps a flag of its own (stays cleared); learnsets and TMs by unlocked region (HMs exempt).
  Not yet played by hand: the save, a smashed rock after leaving the map, a starter's Gen 3
  moves, a TM refused in a Kanto-only game.
- Merged 2026-12-05 (merge test 82/82): GitHub's build had failed since the learnsets merge (a
  clean build's `teachable_learnsets.h` had an unmatched `#endif`); fixed, and the Makefile now
  remakes that file when `species_info.h` changes. `gh` reads `gouldbryce18/pokemon-infinite`.
- **Kanto's second pass** merged 2026-12-05 (merge test 82/82): FRLG's choices in Gen 1
  Kanto, Emerald's elsewhere (`docs/plans/kanto-second-pass.md`): FRLG's first battle (the rival
  had Birch's Zigzagoon), HM badges, doors, Safari Zone, Bill's PC, Route 5 Day-Care, Kanto's dex,
  map pictures; a region's Hall of Fame returns to the game, credits only after Hoenn. To play
  by hand: FIXES K4.

- **Story jumps** (`feature/story-jumps`, `docs/plans/story-jumps.md`): the debug menu's
  Story jump… > region > chapter > scene. Johto has 37 scenes in 4 chapters: New Bark and
  Cherrygrove, Violet City (Sprout Tower, Falkner, the Togepi Egg), Azalea and Ilex Forest
  (Slowpoke Well, Bugsy, the rival, HM Cut), Goldenrod City (the bike, the radio, Whitney, the
  Squirtbottle). Every scene was jumped to and its landing checked; `story_jumps.replay` plays
  Elm, Whitney's Gym and Falkner. Next: Johto from Route 35 (the Bug-Catching Contest, Ecruteak,
  the Burned Tower) on, then Kanto's list, then Hoenn's; then Johto's fixes as the play-tests
  find them. Sinnoh waits (owner).

## Next (in order)

1. On the device: FIXES H1 (buttons, help text, Select + Start, then a 15-30 minute play).
2. **Scalability** (`docs/reviews/2026-12-04-scalability.md`): done but the data-file split,
   which waits until the owner starts on their own art (Porymap; FIXES G3). Heal locations
   counted: 67, room for every region.
3. Architecture review, what is left: D2 (story play-through tests: review phase 2), A5 (move
   region code into our own files as it is touched). B1 is gone: Johto is frozen (2026-12-04).
   The review: `docs/reviews/2026-12-04-architecture.md`.
4. Sinnoh, to test the template (Kanto's second pass is done; FIXES K4 to play by hand).

Everything known to be broken or untested: `docs/FIXES.md` (the one list).

## Open questions for the owner

- None open. Waiting until Sinnoh is fully in (owner, 2026-12-05): Hoenn's post-game from Legacy
  (its post-game wild Pokémon, Juan's stronger teams, Wallace challenging the Champion).

## Sources and setup

- Johto and Gen 2 Kanto: **smithk200/Gold-And-Silver-Gen-3-Decomp** to copy from, **Pokémon
  Heart & Soul** as the reference; the owner has permission for both (credit in
  `docs/UNIVERSE_DECISIONS.md` and commits). Local copy: `~/personal/johto-source/` on the first
  computer only (clone again on another). Other references with permission: **Super Emerald**
  (combining regions), **Crossroads** (keeping full stories).
- The handheld's SD card in the PC is Windows drive F:; WSL does not see it (copy through
  `C:\temp`). Quit the game, then shut the handheld down from its menu, or the card needs a
  repair (`chkdsk F: /f` as administrator).

## How the owner likes to work

- To play: `./pokemoninfinite` in the project folder (builds what changed, then starts the game).
- Tests at merge time: after each change, build it, commit it (noting it is untested) and let
  the owner try it. Before a merge into main: `tools/test-merge.sh` (about 15 minutes; longer after a clean build). Re-record
  replays that are out of date.
- Explain in plain language; the owner is new to C.
