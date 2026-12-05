#ifndef GUARD_REGION_INFO_H
#define GUARD_REGION_INFO_H

// Pokémon Universe: the region table (docs/UNIVERSE_DECISIONS.md, "The same numbers in every
// region"): one row a region, which the shared code reads instead of naming regions. Adding a
// region adds its row in src/regions.c (and its generated constants; docs/REGION_TEMPLATE.md).

#include "global.h"
#include "constants/regions.h"

struct Trainer;

struct RegionInfo
{
    const u8 *name;
    // Whether its story flags, trainers' "beaten" flags and vars are its own, in its save
    // space (REGION_FLAGS_START.., REGION_VARS_START..). Hoenn's are Emerald's: FALSE.
    bool8 keepsOwnData;
    // Its trainers, ids REGION_TRAINERS_START + 1 .. + trainersCount - 1 (0 is no trainer):
    // [DIFFICULTY_COUNT][trainersCount], flattened.
    const struct Trainer *trainers;
    u16 trainersCount;
    // Their battle lines, laid out as trainers (the [TRAINER_SLIDE_COUNT] arrays), or NULL.
    const u8 *const *trainerSlides;
};

extern const struct RegionInfo gRegionInfo[MAX_REGIONS + 1];

// The region whose flags, vars and trainers REGION_FLAGS_START.. and the like mean now: the one a
// script or the code named (FlagGetIn, `setflag_in`), else the one of the map the player is on.
u32 GetDataRegion(void);
bool32 IsRegionCleared(enum Region region);
bool8 IsCurrentRegionCleared(void);
bool8 IsCurrentMapKanto(void);
bool32 ReturnToGameAfterHallOfFame(void);
const u8 *GetPCTransferText(const u8 *text);
// Names the region for what follows (REGION_NONE: none named, the map's again). Returns the one
// named before, to put back.
u32 SetDataRegion(u32 region);

static inline const struct RegionInfo *GetDataRegionInfo(void)
{
    return &gRegionInfo[GetDataRegion()];
}

// A trainer id of the data region's own table (not Emerald's gTrainers).
static inline bool32 IsRegionTrainerId(u32 trainerId)
{
    u32 index = trainerId - REGION_TRAINERS_START; // wraps below REGION_TRAINERS_START
    return index > 0 && index < GetDataRegionInfo()->trainersCount;
}

#endif // GUARD_REGION_INFO_H
