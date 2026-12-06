#include "global.h"
#include "event_data.h"
#include "region_save.h"
#include "regions.h"
#include "region_info.h"
#include "constants/trainers.h"
#include "pokedex.h"

#define SPECIAL_FLAGS_SIZE  (NUM_SPECIAL_FLAGS / 8)  // 8 flags per byte
#define TEMP_FLAGS_SIZE     (NUM_TEMP_FLAGS / 8)
#define DAILY_FLAGS_SIZE    (NUM_DAILY_FLAGS / 8)
#define TEMP_VARS_SIZE      (NUM_TEMP_VARS * 2)      // 1/2 var per byte

EWRAM_DATA u16 gSpecialVar_0x8000 = 0;
EWRAM_DATA u16 gSpecialVar_0x8001 = 0;
EWRAM_DATA u16 gSpecialVar_0x8002 = 0;
EWRAM_DATA u16 gSpecialVar_0x8003 = 0;
EWRAM_DATA u16 gSpecialVar_0x8004 = 0;
EWRAM_DATA u16 gSpecialVar_0x8005 = 0;
EWRAM_DATA u16 gSpecialVar_0x8006 = 0;
EWRAM_DATA u16 gSpecialVar_0x8007 = 0;
EWRAM_DATA u16 gSpecialVar_0x8008 = 0;
EWRAM_DATA u16 gSpecialVar_0x8009 = 0;
EWRAM_DATA u16 gSpecialVar_0x800A = 0;
EWRAM_DATA u16 gSpecialVar_0x800B = 0;
EWRAM_DATA u16 gSpecialVar_Result = 0;
EWRAM_DATA u16 gSpecialVar_LastTalked = 0;
EWRAM_DATA u16 gSpecialVar_Facing = 0;
EWRAM_DATA u16 gSpecialVar_MonBoxId = 0;
EWRAM_DATA u16 gSpecialVar_MonBoxPos = 0;
EWRAM_DATA u16 gSpecialVar_Unused_0x8014 = 0;
EWRAM_DATA static u8 sSpecialFlags[SPECIAL_FLAGS_SIZE] = {0};

#if TESTING
#define TEST_FLAGS_SIZE     1
#define TEST_VARS_SIZE      8
EWRAM_DATA static u8 sTestFlags[TEST_FLAGS_SIZE] = {0};
EWRAM_DATA static u16 sTestVars[TEST_VARS_SIZE] = {0};
#endif // TESTING

extern u16 *const gSpecialVars[];

const u16 gBadgeFlags[NUM_BADGES] =
{
    FLAG_BADGE01_GET,
    FLAG_BADGE02_GET,
    FLAG_BADGE03_GET,
    FLAG_BADGE04_GET,
    FLAG_BADGE05_GET,
    FLAG_BADGE06_GET,
    FLAG_BADGE07_GET,
    FLAG_BADGE08_GET,
};

#if !IS_FRLG
// Pokémon Universe: the same numbers in every region (constants/regions.h; docs/UNIVERSE_DECISIONS.md).
STATIC_ASSERT(REGION_FLAGS_START > SPECIAL_FLAGS_END && REGION_FLAGS_START % 8 == 0
           && UNIVERSE_FLAGS_START == REGION_FLAGS_START + REGION_FLAGS_SIZE
           && UNIVERSE_FLAGS_SIZE == REGION_FLAGS_SIZE, RegionAndUniverseFlagsInTheirRanges);
STATIC_ASSERT(REGION_VARS_START > VARS_END && UNIVERSE_VARS_START == REGION_VARS_START + REGION_VARS_SIZE
           && UNIVERSE_VARS_SIZE == REGION_VARS_SIZE
           && UNIVERSE_VARS_START + UNIVERSE_VARS_SIZE <= SPECIAL_VARS_START, RegionAndUniverseVarsInTheirRanges);
STATIC_ASSERT(KANTO_FLAGS_START == REGION_FLAGS_START && KANTO_FLAGS_END < REGION_FLAGS_START + REGION_STORY_FLAGS_COUNT
           && JOHTO_FLAGS_START == REGION_FLAGS_START && JOHTO_FLAGS_END < REGION_FLAGS_START + REGION_STORY_FLAGS_COUNT,
              RegionStoryFlagsInTheRange);
STATIC_ASSERT(KANTO_VARS_START == REGION_VARS_START && KANTO_VARS_END < REGION_VARS_START + REGION_VARS_SIZE
           && JOHTO_VARS_START == REGION_VARS_START && JOHTO_VARS_END < REGION_VARS_START + REGION_VARS_SIZE,
              RegionVarsInTheRange);
STATIC_ASSERT(KANTO_TRAINER_FLAGS_START == REGION_TRAINER_FLAGS_START && KANTO_TRAINERS_COUNT <= REGION_TRAINERS_MAX
           && JOHTO_TRAINER_FLAGS_START == REGION_TRAINER_FLAGS_START && JOHTO_TRAINERS_COUNT <= REGION_TRAINERS_MAX,
              RegionTrainerFlagsInTheRange);
STATIC_ASSERT(KANTO_TRAINERS_START == REGION_TRAINERS_START && JOHTO_TRAINERS_START == REGION_TRAINERS_START
           && REGION_TRAINERS_START > TRAINER_PARTNER(PARTNER_COUNT)
           && REGION_TRAINERS_START + REGION_TRAINERS_MAX <= TRAINER_SECRET_BASE, RegionTrainerIdsClashWithNoOthers);
// The common part's systemFlags are SYSTEM_FLAGS + 0x00..0x0F, on a byte so FlagSet's id & 7 holds.
STATIC_ASSERT(SYSTEM_FLAGS % 8 == 0 && FLAG_SYS_POKEMON_GET - SYSTEM_FLAGS < 16
           && FLAG_BADGE08_GET - SYSTEM_FLAGS < 16 && sizeof(struct RegionCommonSave) <= REGION_COMMON_SIZE,
              RegionSystemFlagsFit);
#if TESTING
STATIC_ASSERT(REGION_FLAGS_START > TESTING_FLAGS_START + 8, RegionFlagsAboveTestingFlags);
#endif
#endif

void InitEventData(void)
{
    memset(gSaveBlock1Ptr->flags, 0, sizeof(gSaveBlock1Ptr->flags));
    memset(gSaveBlock1Ptr->vars, 0, sizeof(gSaveBlock1Ptr->vars));
    memset(sSpecialFlags, 0, sizeof(sSpecialFlags));
#if !IS_FRLG
    // Pokémon Universe: the universe's and every region's flags and vars
    for (u32 region = 0; region < NUM_SAVE_REGIONS; region++)
    {
        memset(GetRegionSave(region)->flags, 0, sizeof(GetRegionSave(region)->flags));
        memset(GetRegionSave(region)->vars, 0, sizeof(GetRegionSave(region)->vars));
    }
#endif
}

void ClearTempFieldEventData(void)
{
    memset(&gSaveBlock1Ptr->flags[TEMP_FLAGS_START / 8], 0, TEMP_FLAGS_SIZE);
    memset(&gSaveBlock1Ptr->vars[TEMP_VARS_START - VARS_START], 0, TEMP_VARS_SIZE);
    FlagClear(FLAG_SYS_ENC_UP_ITEM);
    FlagClear(FLAG_SYS_ENC_DOWN_ITEM);
    FlagClear(FLAG_SYS_USE_STRENGTH);
    FlagClear(FLAG_SYS_CTRL_OBJ_DELETE);
    FlagClear(FLAG_NURSE_UNION_ROOM_REMINDER);
}

void ClearDailyFlags(void)
{
    memset(&gSaveBlock1Ptr->flags[DAILY_FLAGS_START / 8], 0, DAILY_FLAGS_SIZE);
}

void DisableNationalPokedex(void)
{
    u16 *nationalDexVar = GetVarPointer(VAR_NATIONAL_DEX);
    gSaveBlock2Ptr->pokedex.nationalMagic = 0;
    *nationalDexVar = 0;
    FlagClear(FLAG_SYS_NATIONAL_DEX);
}

void EnableNationalPokedex(void)
{
    u16 *nationalDexVar = GetVarPointer(VAR_NATIONAL_DEX);
    gSaveBlock2Ptr->pokedex.nationalMagic = 0xDA;
    *nationalDexVar = 0x302;
    FlagSet(FLAG_SYS_NATIONAL_DEX);
    gSaveBlock2Ptr->pokedex.mode = DEX_MODE_NATIONAL;
    gSaveBlock2Ptr->pokedex.order = 0;
    ResetPokedexScrollPositions();
}

bool32 IsNationalPokedexEnabled(void)
{
    if (gSaveBlock2Ptr->pokedex.nationalMagic == 0xDA && VarGet(VAR_NATIONAL_DEX) == 0x302 && FlagGet(FLAG_SYS_NATIONAL_DEX))
        return TRUE;
    else
        return FALSE;
}

bool32 IsMysteryEventEnabled(void)
{
    return FlagGet(FLAG_SYS_MYSTERY_EVENT_ENABLE);
}

bool32 IsMysteryGiftEnabled(void)
{
    return FlagGet(FLAG_SYS_MYSTERY_GIFT_ENABLE);
}

void ClearMysteryGiftFlags(void)
{
    FlagClear(FLAG_MYSTERY_GIFT_DONE);
    FlagClear(FLAG_MYSTERY_GIFT_1);
    FlagClear(FLAG_MYSTERY_GIFT_2);
    FlagClear(FLAG_MYSTERY_GIFT_3);
    FlagClear(FLAG_MYSTERY_GIFT_4);
    FlagClear(FLAG_MYSTERY_GIFT_5);
    FlagClear(FLAG_MYSTERY_GIFT_6);
    FlagClear(FLAG_MYSTERY_GIFT_7);
    FlagClear(FLAG_MYSTERY_GIFT_8);
    FlagClear(FLAG_MYSTERY_GIFT_9);
    FlagClear(FLAG_MYSTERY_GIFT_10);
    FlagClear(FLAG_MYSTERY_GIFT_11);
    FlagClear(FLAG_MYSTERY_GIFT_12);
    FlagClear(FLAG_MYSTERY_GIFT_13);
    FlagClear(FLAG_MYSTERY_GIFT_14);
    FlagClear(FLAG_MYSTERY_GIFT_15);
}

void ClearMysteryGiftVars(void)
{
    VarSet(VAR_GIFT_PICHU_SLOT, 0);
    VarSet(VAR_GIFT_UNUSED_1, 0);
    VarSet(VAR_GIFT_UNUSED_2, 0);
    VarSet(VAR_GIFT_UNUSED_3, 0);
    VarSet(VAR_GIFT_UNUSED_4, 0);
    VarSet(VAR_GIFT_UNUSED_5, 0);
    VarSet(VAR_GIFT_UNUSED_6, 0);
    VarSet(VAR_GIFT_UNUSED_7, 0);
}

void DisableResetRTC(void)
{
    VarSet(VAR_RESET_RTC_ENABLE, 0);
    FlagClear(FLAG_SYS_RESET_RTC_ENABLE);
}

void EnableResetRTC(void)
{
    VarSet(VAR_RESET_RTC_ENABLE, 0x920);
    FlagSet(FLAG_SYS_RESET_RTC_ENABLE);
}

bool32 CanResetRTC(void)
{
    if (FlagGet(FLAG_SYS_RESET_RTC_ENABLE) && VarGet(VAR_RESET_RTC_ENABLE) == 0x920)
        return TRUE;
    else
        return FALSE;
}

u16 *GetVarPointer(u16 id)
{
    if (id < VARS_START)
        return NULL;
#if !IS_FRLG
    // Pokémon Universe: the starter of the data region (docs/REGION_TEMPLATE.md)
    else if (id == VAR_STARTER_MON && RegionKeepsOwnStory(GetDataRegion()))
        return &GetRegionCommonSave(GetDataRegion())->starter;
    // The data region's vars, the same numbers in every region. A region whose vars are
    // Emerald's (Hoenn) has none: they read 0 and a write is dropped (as its region flags do).
    else if (id >= REGION_VARS_START && id < REGION_VARS_START + REGION_VARS_SIZE)
    {
        static u16 sNoRegionVar;

        if (GetDataRegionInfo()->keepsOwnData)
            return &GetRegionSave(GetDataRegion())->vars[id - REGION_VARS_START];
        sNoRegionVar = 0;
        return &sNoRegionVar;
    }
    else if (id >= UNIVERSE_VARS_START && id < UNIVERSE_VARS_START + UNIVERSE_VARS_SIZE)
        return &GetUniverseSave()->vars[id - UNIVERSE_VARS_START];
    else if (id > VARS_END && id < SPECIAL_VARS_START)
        return NULL;
#endif
    else if (id < SPECIAL_VARS_START)
        return &gSaveBlock1Ptr->vars[id - VARS_START];
#if TESTING
    else if (id >= TESTING_VARS_START)
        return &sTestVars[id - TESTING_VARS_START];
#endif // TESTING
#if PLATFORM_NATIVE
    // Past the special vars is no var: a warp to a warp id writes its unused x and y as 0xFFFF,
    // which ScrCmd_warp reads through VarGet; gSpecialVars[0x7FFF] read past the array.
    else if (id > SPECIAL_VARS_END)
        return NULL;
#endif
#line 173
    else
        return gSpecialVars[id - SPECIAL_VARS_START];
}

u16 VarGet(u16 id)
{
    u16 *ptr = GetVarPointer(id);
    if (!ptr)
        return id;
    return *ptr;
}

u16 VarGetIfExist(u16 id)
{
    u16 *ptr = GetVarPointer(id);
    if (!ptr)
        return 65535;
    return *ptr;
}

bool8 VarSet(u16 id, u16 value)
{
    u16 *ptr = GetVarPointer(id);
    if (!ptr)
        return FALSE;
    *ptr = value;
    return TRUE;
}

u16 VarGetObjectEventGraphicsId(u8 id)
{
    return VarGet(VAR_OBJ_GFX_ID_0 + id);
}

#if !IS_FRLG
// Pokémon Universe: the storage of a flag of the data region's block (its story flags, then its
// trainers' "beaten" flags) or of the universe's (constants/regions.h). The blocks start on a
// byte (asserted above), so FlagSet's id & 7 picks the right bit.
static u8 *GetRegionFlagPointer(u16 id)
{
    if (id < REGION_FLAGS_START + REGION_FLAGS_SIZE)
    {
        if (!GetDataRegionInfo()->keepsOwnData)
            return NULL;
        return &GetRegionSave(GetDataRegion())->flags[(id - REGION_FLAGS_START) / 8];
    }
    if (id < UNIVERSE_FLAGS_START + UNIVERSE_FLAGS_SIZE)
        return &GetUniverseSave()->flags[(id - UNIVERSE_FLAGS_START) / 8];
    return NULL;
}

// Pokémon Universe: the flags every region keeps its own of (docs/REGION_TEMPLATE.md): its
// 8 badges and "got a Pokémon", so a gym, obedience, HM use and the trainer card go by the
// region the player is in, and Elm gives a starter to a player who already has Pokémon.
static inline bool32 IsRegionCommonFlag(u16 id)
{
    return id == FLAG_SYS_POKEMON_GET || (id >= FLAG_BADGE01_GET && id <= FLAG_BADGE08_GET);
}
#endif

// Pokémon Universe: a flag or var of the region named (include/event_data.h)
bool8 FlagGetIn(u32 region, u16 id)
{
    u32 named = SetDataRegion(region);
    bool8 set = FlagGet(id);
    SetDataRegion(named);
    return set;
}

void FlagSetIn(u32 region, u16 id)
{
    u32 named = SetDataRegion(region);
    FlagSet(id);
    SetDataRegion(named);
}

void FlagClearIn(u32 region, u16 id)
{
    u32 named = SetDataRegion(region);
    FlagClear(id);
    SetDataRegion(named);
}

u16 VarGetIn(u32 region, u16 id)
{
    u32 named = SetDataRegion(region);
    u16 value = VarGet(id);
    SetDataRegion(named);
    return value;
}

void VarSetIn(u32 region, u16 id, u16 value)
{
    u32 named = SetDataRegion(region);
    VarSet(id, value);
    SetDataRegion(named);
}

// Pokémon Universe: `useregion` (asm/macros/event.inc): the region gSpecialVar_0x8004 names, for
// the script's commands after it, until the script ends or names REGION_NONE.
void UseDataRegion(void)
{
    SetDataRegion(gSpecialVar_0x8004);
}

// Pokémon Universe: whether the player has got a Pokémon in any region (the start menu's
// POKéMON entry: the party goes with the player from region to region).
bool32 PlayerHasGotAPokemon(void)
{
    if (gSaveBlock1Ptr->flags[FLAG_SYS_POKEMON_GET / 8] & (1 << (FLAG_SYS_POKEMON_GET & 7)))
        return TRUE;
#if !IS_FRLG
    for (u32 region = REGION_NONE + 1; region <= MAX_REGIONS; region++)
    {
        if (RegionKeepsOwnStory(region)
         && GetRegionCommonSave(region)->systemFlags[(FLAG_SYS_POKEMON_GET - SYSTEM_FLAGS) / 8] & (1 << (FLAG_SYS_POKEMON_GET & 7)))
            return TRUE;
    }
#endif
    return FALSE;
}

u8 *GetFlagPointer(u16 id)
{
    if (id == 0)
        return NULL;
#if !IS_FRLG
    // Pokémon Universe: the data region's block, or the universe's (docs/UNIVERSE_DECISIONS.md)
    else if (id >= REGION_FLAGS_START)
        return GetRegionFlagPointer(id);
    else if (IsRegionCommonFlag(id) && RegionKeepsOwnStory(GetDataRegion()))
        return &GetRegionCommonSave(GetDataRegion())->systemFlags[(id - SYSTEM_FLAGS) / 8];
#endif
    else if (id < SPECIAL_FLAGS_START)
        return id < FLAGS_COUNT ? &gSaveBlock1Ptr->flags[id / 8] : NULL; // Pokémon Universe: NULL past Emerald's
#if TESTING
    else if (id >= TESTING_FLAGS_START)
        return &sTestFlags[(id - TESTING_FLAGS_START) / 8];
#endif // TESTING
    else if (id <= SPECIAL_FLAGS_END) // Pokémon Universe: NULL past the special flags
        return &sSpecialFlags[(id - SPECIAL_FLAGS_START) / 8];
    else
        return NULL;
}

u8 FlagSet(u16 id)
{
    u8 *ptr = GetFlagPointer(id);
    if (ptr)
        *ptr |= 1 << (id & 7);
    return 0;
}

u8 FlagToggle(u16 id)
{
    u8 *ptr = GetFlagPointer(id);
    if (ptr)
        *ptr ^= 1 << (id & 7);
    return 0;
}

u8 FlagClear(u16 id)
{
    u8 *ptr = GetFlagPointer(id);
    if (ptr)
        *ptr &= ~(1 << (id & 7));
    return 0;
}

bool8 FlagGet(u16 id)
{
    u8 *ptr = GetFlagPointer(id);

    if (!ptr)
        return FALSE;

    if (!(((*ptr) >> (id & 7)) & 1))
        return FALSE;

    return TRUE;
}
