#ifndef GUARD_REGION_SAVE_H
#define GUARD_REGION_SAVE_H

// Pokémon Universe: each region's own saved data, and the universe's (docs/UNIVERSE_DECISIONS.md,
// "The same numbers in every region"), in sectors of their own in every save slot
// (SECTOR_ID_REGIONS_START..END, include/save.h).
//
// Space 0 is the universe's (its flags UNIVERSE_FLAGS_START.., vars UNIVERSE_VARS_START..);
// space r is region r's, for every region number 1..MAX_REGIONS whether or not it is in the
// game yet, so adding a region moves nothing and a save stays valid. Every space has the same
// layout: the flag block (story flags, then trainers' "beaten" flags), the vars, the region's
// own extra data, and the common part at the end. Hoenn's story is still Emerald's, in
// SaveBlock1; its space is kept for later use.

#include "global.h"
#include "save.h"
#include "pokemon.h"
#include "constants/regions.h"
#include "constants/opponents.h"

#define REGION_SAVE_SIZE    SECTOR_DATA_SIZE // one sector a region
#define NUM_SAVE_REGIONS    (MAX_REGIONS + 1) // the universe, then regions 1..MAX_REGIONS
#define REGION_COMMON_SIZE  64
#define REGION_OWN_SIZE     (REGION_SAVE_SIZE - REGION_FLAGS_SIZE / 8 - REGION_VARS_SIZE * 2 - REGION_COMMON_SIZE)

// Every region's common part (docs/REGION_TEMPLATE.md): the same things, in the same place at the
// end of its space. Hoenn's are Emerald's, in SaveBlock1.
struct RegionCommonSave
{
    // The region's own copy of system flags SYSTEM_FLAGS + 0x00..0x0F: of those, its
    // FLAG_SYS_POKEMON_GET ("got a Pokémon") and FLAG_BADGE01_GET..FLAG_BADGE08_GET.
    u8 systemFlags[2];
    u16 starter; // its VAR_STARTER_MON
};

#if !IS_FRLG
// Kanto's own extra data
struct KantoOwnSave
{
    // The Route 5 Day-Care's one Pokémon (FRLG keeps it in SaveBlock1, src/daycare.c)
    struct DaycareMon route5DayCareMon;
};

// Johto's own extra data
struct JohtoOwnSave
{
    u8 rivalName[PLAYER_NAME_LENGTH + 1];
    // The Bug-Catching Contest (src/bug_contest.c): the Pokémon left with the attendant, and the
    // lead's identity.
    struct Pokemon bugContestHeldMons[PARTY_SIZE - 1];
    u32 bugContestLeadPersonality;
    u32 bugContestLeadOtId;
};
#endif

struct RegionSave
{
    u8 flags[REGION_FLAGS_SIZE / 8]; // REGION_FLAGS_START.. (the universe's: UNIVERSE_FLAGS_START..)
    u16 vars[REGION_VARS_SIZE];      // REGION_VARS_START.. (the universe's: UNIVERSE_VARS_START..)
    union
    {
#if !IS_FRLG
        struct KantoOwnSave kanto;
        struct JohtoOwnSave johto;
#endif
        u8 space[REGION_OWN_SIZE];
    } own;
    union
    {
        struct RegionCommonSave common;
        u8 space[REGION_COMMON_SIZE];
    } common;
};

struct SaveRegions
{
    struct RegionSave region[NUM_SAVE_REGIONS]; // [0] the universe, [r] region r
};

// Not in EWRAM, which has no room for it: an ordinary variable, which the native build
// keeps below 4 GiB like the rest of the game's memory (CLAUDE.md H12).
extern struct SaveRegions gSaveRegions;

#if !IS_FRLG
#define gKantoSave (gSaveRegions.region[REGION_KANTO].own.kanto)
#define gJohtoSave (gSaveRegions.region[REGION_JOHTO].own.johto)
#endif
#define GetRegionSave(r) (&gSaveRegions.region[r])
#define GetUniverseSave() (&gSaveRegions.region[0])
#define GetRegionCommonSave(r) (&gSaveRegions.region[r].common.common)

// Pokémon Universe: whether a region keeps its own badges, "got a Pokémon" and starter in its
// common part: every region but Hoenn, which keeps Emerald's.
static inline bool32 RegionKeepsOwnStory(u32 region)
{
#if IS_FRLG
    return FALSE;
#else
    return region != REGION_NONE && region != REGION_HOENN && region <= MAX_REGIONS;
#endif
}

// New game: every region's space is zero.
void ClearSaveRegions(void);

#endif // GUARD_REGION_SAVE_H
