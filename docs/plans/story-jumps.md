# Story jumps: play-test any scripted scene (owner, 2026-12-05)

The owner wants to play-test the story without playing to it: jump to just before any scripted
scene (an NPC's cutscene, a rival, a Gym Leader, a gift, a legendary), with a fitting team, in
all three regions. Johto first (its story is the least tested: FIXES J6-J13), then Kanto, then
Hoenn. Sinnoh waits until the owner has play-tested.

## How a jump works

The debug menu (Start with R held): **Story jump… > region > scene**. A jump:

1. starts a **fresh game** (the same reset as New Game; the current game is dropped, the player's
   name and gender kept), as a journey begun in Kanto; the regions before the jump's region
   (Kanto → Johto → Hoenn) are started and cleared;
2. applies, in order, the **"after" of every earlier scene** of that region: the flags, vars and
   badges its script leaves set (through `SetDataRegion`, so it works from any map);
3. gives the scene's **team** (the region's starter line and catchable Pokémon at a fitting
   level, knowing the HMs the story has reached) and its key items and money;
4. **warps** to the spot just before the scene.

## The scene lists

One file a region, `tools/universe/story_jumps/<region>.txt`, in story order:

```
scene Elm's lab: the starter
  at MAP_NEW_BARK_TOWN_LAB 4 3
  team 1
  after
    setvar VAR_NEWBARKTOWN_LABSTATE, 2
    setflag FLAG_SYS_POKEMON_GET
```

`at` is where the player stands before the scene; `after` is what the scene leaves set (script
commands); `team N` picks one of the region's team stages (`teamstage N: SPECIES LEVEL ...`).
An optional `before` block is what the way to the scene leaves set (the Gym's trainers, beaten:
otherwise a trainer who sees the landing spot starts a battle before the scene can); it applies to
that scene's jump and every later one.

A debug menu list holds at most 20 lines (`DEBUG_MAX_MENU_ITEMS`), so a region's scenes are cut
into **chapters** (`chapter Violet City` before its scenes): Story jump… > region > chapter >
scene. The tool refuses a list longer than 20.
`tools/universe/story_jumps.py` makes from them `data/scripts/story_jumps.inc` (one script a
scene) and `src/data/story_jumps.h` (the debug menu's lists), and `--check` says whether they are
up to date (the merge test runs it).

Writing a scene's `after`: a scene's script branches (the starter choice, yes/no) and moves its
story var step by step, so a tool cannot know which branch is "the story". The tool lists every
flag and var a scene's script (and what it calls) can set, as help; the list says what the
normal play-through leaves. `python3 tools/universe/story_jumps.py --after LABEL [MAPDIR]` prints
it as a draft `after` block (trainer battles become `settrainerflag`, given items `additem`;
scratch vars are left out). Every landing is checked: on its map, a tile the player can stand on,
not water (`at MAP warp N` lands on a warp instead; a warp's x and y stop at 127).

## The lists (2026-12-05)

| Region | Scenes | Chapters | The play-through |
|---|---|---|---|
| Kanto (FireRed) | 62 | Pallet to Pewter, Mt. Moon and Cerulean, Vermilion and the S.S. Anne, Lavender and Celadon, Fuchsia and Saffron, Cinnabar and One Island, Giovanni and the League, the Sevii Islands after the League | Bulbasaur; the rival has Charmander |
| Johto (+ Gen 2 Kanto) | 126 | New Bark to Ho-Oh and the League (9), then the S.S. Aqua and the Power Plant, then Kanto's Gyms, Oak and Red | Cyndaquil; the rival has Totodile; Ho-Oh |
| Hoenn (Emerald, Legacy's League) | 58 | Littleroot to Petalburg, Rustboro and Dewford, Slateport and Mauville, Mt. Chimney and Lavaridge, Fortree and Lilycove, Mossdeep and Sootopolis, Victory Road and the League | a boy (May is the rival), Mudkip; May has Treecko |

Every scene was jumped to in a fresh game (one game per scene) and its landing checked: the map
and the spot, or the scene playing by itself (the League's walk-ins, Birch calling, a boat
ride); no sanitizer reports. A girl's jumps to Hoenn's houses go to Brendan's house all the same.

## Tests

A replay (`tests/smoke/story_jumps.replay`) jumps to scenes in each region and checks that the
scene starts there: the script runs, its story var moves on. Each region's list gets checked
this way as it is written. It plays Johto's Elm, Whitney's Gym and Falkner's battle, and lands in
front of Brock (Kanto) and Roxanne (Hoenn).
