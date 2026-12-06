/*
 * inspect.c: the game-state facts (inspect.h), read from expansion's variables, the
 * dispatch of all facts, and the flag and var facts. The facts of the menus are
 * inspect_menu.c, the ranges of the arguments inspect_args.c.
 *
 * Followed: expansion's own headers for every layout (global.h, main.h,
 * task.h, pokemon.h, save.h); built with the game's defines (see
 * platform/Makefile) so the structures are the ones the game compiled.
 */
#include "inspect.h"

#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "flash.h"
#include "frame.h"
#include "gba_memmap.h"
#include "inspect_decode.h"
#include "inspect_internal.h"
#include "symbols.h"

#include "global.h"
#include "battle.h"
#include "constants/battle.h"
#include "constants/map_groups.h"
#include "constants/species.h"
#include "intro.h"
#include "item.h"
#include "load_save.h"
#include "regions.h"
#include "region_save.h"
#include "item_menu.h"
#include "event_data.h"
#include "constants/vars.h"
#include "main.h"
#include "main_menu.h"
#include "option_menu.h"
#include "overworld.h"
#include "party_menu.h"
#include "pokemon_summary_screen.h"
#include "palette.h"
#include "pokemon.h"
#include "save.h"
#include "script.h"
#include "battle_main.h"
#include "task.h"
#include "title_screen.h"
#include "wallclock.h"

const char inspect_none_text[] = "none";

/* 64-bit flag: the (uintptr_t) casts of function pointers in this file (this
 * table and name_function's callers) compare code addresses as integers with
 * the symbol table's values; uintptr_t is wide enough on both widths, the cast
 * is the one place a function pointer becomes a number. */

/* Every callback the game declares in a header, by its own name. The rest
 * (most are static) come from the symbol table. */
static const struct inspect_known_callback known_callbacks[] = {
    {(uintptr_t)CB2_InitCopyrightScreenAfterBootup, "CB2_InitCopyrightScreenAfterBootup"},
    {(uintptr_t)CB2_InitCopyrightScreenAfterTitleScreen, "CB2_InitCopyrightScreenAfterTitleScreen"},
    {(uintptr_t)MainCB2_Intro, "MainCB2_Intro"},
    {(uintptr_t)CB2_InitTitleScreen, "CB2_InitTitleScreen"},
    {(uintptr_t)CB2_InitMainMenu, "CB2_InitMainMenu"},
    {(uintptr_t)CB2_InitOptionMenu, "CB2_InitOptionMenu"},
    {(uintptr_t)CB2_NewGame, "CB2_NewGame"},
    {(uintptr_t)CB2_ContinueSavedGame, "CB2_ContinueSavedGame"},
    {(uintptr_t)CB2_LoadMap, "CB2_LoadMap"},
    {(uintptr_t)CB2_Overworld, "CB2_Overworld"},
    {(uintptr_t)CB2_ReturnToField, "CB2_ReturnToField"},
    {(uintptr_t)CB2_ReturnToFieldContinueScript, "CB2_ReturnToFieldContinueScript"},
    {(uintptr_t)CB2_ReturnToFieldWithOpenMenu, "CB2_ReturnToFieldWithOpenMenu"},
    {(uintptr_t)CB2_WhiteOut, "CB2_WhiteOut"},
    {(uintptr_t)CB2_InitBattle, "CB2_InitBattle"},
    {(uintptr_t)BattleMainCB2, "BattleMainCB2"},
    {(uintptr_t)CB2_BagMenuFromStartMenu, "CB2_BagMenuFromStartMenu"},
    {(uintptr_t)CB2_StartWallClock, "CB2_StartWallClock"},
};

/* A function pointer's name: known table, then symbol table, else unknown. */
static void name_function(uintptr_t address, char *out, size_t size)
{
    if (address == 0) {
        (void)snprintf(out, size, "%s", inspect_none_text);
        return;
    }
    const char *name = inspect_find_known_callback(known_callbacks, sizeof known_callbacks / sizeof known_callbacks[0],
                                                   address);
    if (name == NULL)
        name = symbols_name_at(address);
    if (name != NULL)
        (void)snprintf(out, size, "%s", name);
    else
        inspect_format_unknown_callback(address, out, size);
}

static void fact_frame(char *out, size_t size)
{
    (void)snprintf(out, size, "%u", (unsigned)frame_count());
}

static void fact_callback2(char *out, size_t size)
{
    name_function((uintptr_t)gMain.callback2, out, size);
}

static void fact_task_count(char *out, size_t size)
{
    unsigned count = 0;
    for (size_t i = 0; i < NUM_TASKS; i++)
        count += gTasks[i].isActive ? 1u : 0u;
    (void)snprintf(out, size, "%u", count);
}

static void fact_task_first(char *out, size_t size)
{
    for (size_t i = 0; i < NUM_TASKS; i++) {
        if (gTasks[i].isActive) {
            name_function((uintptr_t)gTasks[i].func, out, size);
            return;
        }
    }
    (void)snprintf(out, size, "%s", inspect_none_text);
}

static void fact_task_last(char *out, size_t size)
{
    for (size_t i = NUM_TASKS; i > 0; i--) {
        if (gTasks[i - 1].isActive) {
            name_function((uintptr_t)gTasks[i - 1].func, out, size);
            return;
        }
    }
    (void)snprintf(out, size, "%s", inspect_none_text);
}

/* Every active task's function, by task id, comma separated; cut at the end
 * of the value (cut_mark marks a cut). */
static void fact_tasks(char *out, size_t size)
{
    static const char cut_mark[] = "...";
    size_t used = 0;
    out[0] = '\0';
    for (size_t i = 0; i < NUM_TASKS; i++) {
        char name[INSPECT_VALUE_SIZE];
        if (!gTasks[i].isActive)
            continue;
        name_function((uintptr_t)gTasks[i].func, name, sizeof name);
        int written = snprintf(out + used, size - used, "%s%s", used > 0 ? "," : "", name);
        if (written < 0 || (size_t)written >= size - used) {
            (void)snprintf(out + (size > sizeof cut_mark ? size - sizeof cut_mark : 0),
                           size > sizeof cut_mark ? sizeof cut_mark : size, "%s", cut_mark);
            return;
        }
        used += (size_t)written;
    }
    if (used == 0)
        (void)snprintf(out, size, "%s", inspect_none_text);
}

/* The save blocks do not exist before the game's boot has set them up (a script's first
 * frames). The facts that read them carry the value they give until then (struct inspect_fact),
 * and inspect_get does not call their reader before the blocks exist. */
bool inspect_save_blocks_ready(void)
{
    return gSaveBlock1Ptr != NULL && gSaveBlock2Ptr != NULL;
}

/* A flag or variable stored in the save block reads 0 until the block exists; the special
 * variables (SPECIAL_VARS_START and up) are not stored there. */
static unsigned var_value(uint32_t var)
{
    if (var < SPECIAL_VARS_START && !inspect_save_blocks_ready())
        return 0;
    return (unsigned)VarGet((u16)var);
}

/* The story variables of the opening (data/maps/LittlerootTown/scripts.inc
 * describes their states). var_value gives 0 until the save blocks exist. */
static void fact_intro_state(char *out, size_t size)
{
    (void)snprintf(out, size, "%u", var_value(VAR_LITTLEROOT_INTRO_STATE));
}

static void fact_town_state(char *out, size_t size)
{
    (void)snprintf(out, size, "%u", var_value(VAR_LITTLEROOT_TOWN_STATE));
}

static void fact_rival_state(char *out, size_t size)
{
    (void)snprintf(out, size, "%u", var_value(VAR_LITTLEROOT_RIVAL_STATE));
}

static void fact_keys_held(char *out, size_t size)
{
    (void)snprintf(out, size, "0x%04X", (unsigned)gMain.heldKeysRaw);
}

static void fact_keys_new(char *out, size_t size)
{
    (void)snprintf(out, size, "0x%04X", (unsigned)gMain.newKeysRaw);
}

static void fact_fade_active(char *out, size_t size)
{
    (void)snprintf(out, size, "%u", gPaletteFade.active ? 1u : 0u);
}

static void fact_player_name(char *out, size_t size)
{
    size_t length = inspect_decode_text(gSaveBlock2Ptr->playerName, sizeof gSaveBlock2Ptr->playerName, out, size);
    while (length > 0 && out[length - 1] == ' ')
        out[--length] = '\0'; /* a name is padded with spaces (byte 0) on a new game */
}

static void fact_player_gender(char *out, size_t size)
{
    (void)snprintf(out, size, "%s", gSaveBlock2Ptr->playerGender == MALE ? "MALE" : "FEMALE");
}

static void fact_map(char *out, size_t size)
{
    (void)snprintf(out, size, "%d.%d", gSaveBlock1Ptr->location.mapGroup, gSaveBlock1Ptr->location.mapNum);
}

/* The maps the replay passes through, by their constants (the game has no
 * table of names); other maps read "unknown". */
struct known_map {
    uint16_t id; /* MAP_*: number | group << 8 */
    const char *name;
};

static const struct known_map known_maps[] = {
    {MAP_START_ROOM, "MAP_START_ROOM"},
    {MAP_INSIDE_OF_TRUCK, "MAP_INSIDE_OF_TRUCK"},
    {MAP_LITTLEROOT_TOWN, "MAP_LITTLEROOT_TOWN"},
    {MAP_LITTLEROOT_TOWN_BRENDANS_HOUSE_1F, "MAP_LITTLEROOT_TOWN_BRENDANS_HOUSE_1F"},
    {MAP_LITTLEROOT_TOWN_BRENDANS_HOUSE_2F, "MAP_LITTLEROOT_TOWN_BRENDANS_HOUSE_2F"},
    {MAP_LITTLEROOT_TOWN_MAYS_HOUSE_1F, "MAP_LITTLEROOT_TOWN_MAYS_HOUSE_1F"},
    {MAP_LITTLEROOT_TOWN_MAYS_HOUSE_2F, "MAP_LITTLEROOT_TOWN_MAYS_HOUSE_2F"},
    {MAP_ROUTE101, "MAP_ROUTE101"},
    {MAP_ROUTE102, "MAP_ROUTE102"},
    {MAP_ROUTE103, "MAP_ROUTE103"},
    {MAP_OLDALE_TOWN, "MAP_OLDALE_TOWN"},
    {MAP_LITTLEROOT_TOWN_PROFESSOR_BIRCHS_LAB, "MAP_LITTLEROOT_TOWN_PROFESSOR_BIRCHS_LAB"},
    /* Kanto, in the Emerald build since Pokémon Universe's M1 */
    {MAP_PALLET_TOWN, "MAP_PALLET_TOWN"},
    {MAP_PALLET_TOWN_PLAYERS_HOUSE_1F, "MAP_PALLET_TOWN_PLAYERS_HOUSE_1F"},
    {MAP_PALLET_TOWN_PLAYERS_HOUSE_2F, "MAP_PALLET_TOWN_PLAYERS_HOUSE_2F"},
    {MAP_PALLET_TOWN_RIVALS_HOUSE, "MAP_PALLET_TOWN_RIVALS_HOUSE"},
    {MAP_PALLET_TOWN_PROFESSOR_OAKS_LAB, "MAP_PALLET_TOWN_PROFESSOR_OAKS_LAB"},
    /* Johto, in the Emerald build since Pokémon Universe's J1 */
    {MAP_GS_NEW_BARK_TOWN, "MAP_GS_NEW_BARK_TOWN"},
    {MAP_GS_ROUTE29, "MAP_GS_ROUTE29"},
    {MAP_GS_CHERRYGROVE_CITY, "MAP_GS_CHERRYGROVE_CITY"},
    {MAP_GS_NEW_BARK_TOWN_LAB, "MAP_GS_NEW_BARK_TOWN_LAB"},
    {MAP_GS_NEW_BARK_TOWN_HOUSE1, "MAP_GS_NEW_BARK_TOWN_HOUSE1"},
    {MAP_GS_NEW_BARK_TOWN_HOUSE2, "MAP_GS_NEW_BARK_TOWN_HOUSE2"},
    {MAP_GS_NEW_BARK_TOWN_PLAYERS_HOUSE_1F, "MAP_GS_NEW_BARK_TOWN_PLAYERS_HOUSE_1F"},
    {MAP_GS_NEW_BARK_TOWN_PLAYERS_HOUSE_2F, "MAP_GS_NEW_BARK_TOWN_PLAYERS_HOUSE_2F"},
    {MAP_GS_GATE_ROUTE29_ROUTE46, "MAP_GS_GATE_ROUTE29_ROUTE46"},
    {MAP_GS_CHERRYGROVE_CITY_POKEMON_CENTER, "MAP_GS_CHERRYGROVE_CITY_POKEMON_CENTER"},
    {MAP_GS_CHERRYGROVE_CITY_MART, "MAP_GS_CHERRYGROVE_CITY_MART"},
    {MAP_GS_CHERRYGROVE_CITY_HOUSE1, "MAP_GS_CHERRYGROVE_CITY_HOUSE1"},
    {MAP_GS_CHERRYGROVE_CITY_HOUSE2, "MAP_GS_CHERRYGROVE_CITY_HOUSE2"},
    {MAP_GS_CHERRYGROVE_CITY_HOUSE3, "MAP_GS_CHERRYGROVE_CITY_HOUSE3"},
    /* Johto J2 */
    {MAP_GS_ROUTE30, "MAP_GS_ROUTE30"},
    {MAP_GS_ROUTE31, "MAP_GS_ROUTE31"},
    {MAP_GS_VIOLET_CITY, "MAP_GS_VIOLET_CITY"},
    {MAP_GS_GATE_ROUTE31_VIOLET_CITY, "MAP_GS_GATE_ROUTE31_VIOLET_CITY"},
    {MAP_GS_ROUTE30_HOUSE, "MAP_GS_ROUTE30_HOUSE"},
    {MAP_GS_ROUTE30_MR_POKEMONS_HOUSE, "MAP_GS_ROUTE30_MR_POKEMONS_HOUSE"},
    {MAP_GS_VIOLET_CITY_POKEMON_CENTER, "MAP_GS_VIOLET_CITY_POKEMON_CENTER"},
    {MAP_GS_VIOLET_CITY_MART, "MAP_GS_VIOLET_CITY_MART"},
    {MAP_GS_VIOLET_CITY_TRAINER_SCHOOL, "MAP_GS_VIOLET_CITY_TRAINER_SCHOOL"},
    {MAP_GS_VIOLET_CITY_HOUSE1, "MAP_GS_VIOLET_CITY_HOUSE1"},
    {MAP_GS_VIOLET_CITY_HOUSE2, "MAP_GS_VIOLET_CITY_HOUSE2"},
    {MAP_GS_VIOLET_CITY_GYM, "MAP_GS_VIOLET_CITY_GYM"},
    {MAP_GS_SPROUT_TOWER_1F, "MAP_GS_SPROUT_TOWER_1F"},
    {MAP_GS_SPROUT_TOWER_2F, "MAP_GS_SPROUT_TOWER_2F"},
    {MAP_GS_SPROUT_TOWER_3F, "MAP_GS_SPROUT_TOWER_3F"},
    {MAP_GS_ROUTE32, "MAP_GS_ROUTE32"},
    {MAP_GS_ROUTE46, "MAP_GS_ROUTE46"},
    {MAP_GS_ROUTE32_POKEMON_CENTER, "MAP_GS_ROUTE32_POKEMON_CENTER"},
    {MAP_GS_GATE_RUINS_OF_ALPH_ROUTE32, "MAP_GS_GATE_RUINS_OF_ALPH_ROUTE32"},
    {MAP_GS_GATE_RUINS_OF_ALPH_ROUTE36, "MAP_GS_GATE_RUINS_OF_ALPH_ROUTE36"},
    {MAP_GS_RUINS_OF_ALPH_LAB, "MAP_GS_RUINS_OF_ALPH_LAB"},
    {MAP_GS_RUINS_OF_ALPH_OUTSIDE, "MAP_GS_RUINS_OF_ALPH_OUTSIDE"},
    {MAP_GS_RUINS_OF_ALPH_B1F, "MAP_GS_RUINS_OF_ALPH_B1F"},
    {MAP_GS_RUINS_OF_ALPH_PUZZLE_AND_REWARD_CHAMBERS, "MAP_GS_RUINS_OF_ALPH_PUZZLE_AND_REWARD_CHAMBERS"},
    {MAP_GS_RUINS_OF_ALPH_WORDS_ROOM1, "MAP_GS_RUINS_OF_ALPH_WORDS_ROOM1"},
    {MAP_GS_RUINS_OF_ALPH_WORDS_ROOM2, "MAP_GS_RUINS_OF_ALPH_WORDS_ROOM2"},
    {MAP_GS_RUINS_OF_ALPH_WORDS_ROOM3, "MAP_GS_RUINS_OF_ALPH_WORDS_ROOM3"},
    {MAP_GS_RUINS_OF_ALPH_WORDS_ROOM4, "MAP_GS_RUINS_OF_ALPH_WORDS_ROOM4"},
    {MAP_GS_UNION_CAVE_1F, "MAP_GS_UNION_CAVE_1F"},
    {MAP_GS_UNION_CAVE_B1F, "MAP_GS_UNION_CAVE_B1F"},
    {MAP_GS_UNION_CAVE_B2F, "MAP_GS_UNION_CAVE_B2F"},
    {MAP_GS_DARK_CAVE_SOUTH_SIDE, "MAP_GS_DARK_CAVE_SOUTH_SIDE"},
    {MAP_GS_DARK_CAVE_NORTH_SIDE, "MAP_GS_DARK_CAVE_NORTH_SIDE"},
    {MAP_GS_ROUTE33, "MAP_GS_ROUTE33"},
    {MAP_GS_AZALEA_TOWN, "MAP_GS_AZALEA_TOWN"},
    {MAP_GS_ROUTE34, "MAP_GS_ROUTE34"},
    {MAP_GS_GOLDENROD_CITY, "MAP_GS_GOLDENROD_CITY"},
    {MAP_GS_GATE_AZALEA_TOWN_ILEX_FOREST, "MAP_GS_GATE_AZALEA_TOWN_ILEX_FOREST"},
    {MAP_GS_GATE_ILEX_FOREST_ROUTE34, "MAP_GS_GATE_ILEX_FOREST_ROUTE34"},
    {MAP_GS_ROUTE34_DAY_CARE, "MAP_GS_ROUTE34_DAY_CARE"},
    {MAP_GS_SLOWPOKE_WELL_B1F, "MAP_GS_SLOWPOKE_WELL_B1F"},
    {MAP_GS_SLOWPOKE_WELL_B2F, "MAP_GS_SLOWPOKE_WELL_B2F"},
    {MAP_GS_ILEX_FOREST, "MAP_GS_ILEX_FOREST"},
    {MAP_GS_AZALEA_TOWN_POKEMON_CENTER, "MAP_GS_AZALEA_TOWN_POKEMON_CENTER"},
    {MAP_GS_AZALEA_TOWN_MART, "MAP_GS_AZALEA_TOWN_MART"},
    {MAP_GS_AZALEA_TOWN_KURTS_HOUSE, "MAP_GS_AZALEA_TOWN_KURTS_HOUSE"},
    {MAP_GS_AZALEA_TOWN_HOUSE1, "MAP_GS_AZALEA_TOWN_HOUSE1"},
    {MAP_GS_AZALEA_TOWN_GYM, "MAP_GS_AZALEA_TOWN_GYM"},
    {MAP_GS_GOLDENROD_CITY_POKEMON_CENTER, "MAP_GS_GOLDENROD_CITY_POKEMON_CENTER"},
    {MAP_GS_GOLDENROD_CITY_UNDERGROUND_ENTRANCE, "MAP_GS_GOLDENROD_CITY_UNDERGROUND_ENTRANCE"},
    {MAP_GS_GOLDENROD_CITY_UNDERGROUND_TUNNEL, "MAP_GS_GOLDENROD_CITY_UNDERGROUND_TUNNEL"},
    {MAP_GS_GOLDENROD_CITY_UNDERGROUND_SWITCHES, "MAP_GS_GOLDENROD_CITY_UNDERGROUND_SWITCHES"},
    {MAP_GS_GOLDENROD_CITY_UNDERGROUND_STORAGE, "MAP_GS_GOLDENROD_CITY_UNDERGROUND_STORAGE"},
    {MAP_GS_GOLDENROD_CITY_DEPARTMENT_STORE_BASEMENT, "MAP_GS_GOLDENROD_CITY_DEPARTMENT_STORE_BASEMENT"},
    {MAP_GS_GOLDENROD_CITY_GYM, "MAP_GS_GOLDENROD_CITY_GYM"},
    {MAP_GS_GOLDENROD_CITY_FLOWER_SHOP, "MAP_GS_GOLDENROD_CITY_FLOWER_SHOP"},
    {MAP_GS_GOLDENROD_CITY_HOUSE1, "MAP_GS_GOLDENROD_CITY_HOUSE1"},
    {MAP_GS_GOLDENROD_CITY_HOUSE2, "MAP_GS_GOLDENROD_CITY_HOUSE2"},
    {MAP_GS_GOLDENROD_CITY_HOUSE3, "MAP_GS_GOLDENROD_CITY_HOUSE3"},
    {MAP_GS_GOLDENROD_CITY_BILLS_HOUSE, "MAP_GS_GOLDENROD_CITY_BILLS_HOUSE"},
    {MAP_GS_GOLDENROD_CITY_BIKE_SHOP, "MAP_GS_GOLDENROD_CITY_BIKE_SHOP"},
    {MAP_GS_GOLDENROD_CITY_GAME_CORNER, "MAP_GS_GOLDENROD_CITY_GAME_CORNER"},
    {MAP_GS_GOLDENROD_CITY_TRAIN_STATION, "MAP_GS_GOLDENROD_CITY_TRAIN_STATION"},
    {MAP_GS_GOLDENROD_CITY_RADIO_TOWER_1F, "MAP_GS_GOLDENROD_CITY_RADIO_TOWER_1F"},
    {MAP_GS_GOLDENROD_CITY_RADIO_TOWER_2F, "MAP_GS_GOLDENROD_CITY_RADIO_TOWER_2F"},
    {MAP_GS_GOLDENROD_CITY_RADIO_TOWER_3F, "MAP_GS_GOLDENROD_CITY_RADIO_TOWER_3F"},
    {MAP_GS_GOLDENROD_CITY_RADIO_TOWER_4F, "MAP_GS_GOLDENROD_CITY_RADIO_TOWER_4F"},
    {MAP_GS_GOLDENROD_CITY_RADIO_TOWER_5F, "MAP_GS_GOLDENROD_CITY_RADIO_TOWER_5F"},
    {MAP_GS_GOLDENROD_CITY_DEPARTMENT_STORE_1F, "MAP_GS_GOLDENROD_CITY_DEPARTMENT_STORE_1F"},
    {MAP_GS_GOLDENROD_CITY_DEPARTMENT_STORE_2F, "MAP_GS_GOLDENROD_CITY_DEPARTMENT_STORE_2F"},
    {MAP_GS_GOLDENROD_CITY_DEPARTMENT_STORE_3F, "MAP_GS_GOLDENROD_CITY_DEPARTMENT_STORE_3F"},
    {MAP_GS_GOLDENROD_CITY_DEPARTMENT_STORE_4F, "MAP_GS_GOLDENROD_CITY_DEPARTMENT_STORE_4F"},
    {MAP_GS_GOLDENROD_CITY_DEPARTMENT_STORE_5F, "MAP_GS_GOLDENROD_CITY_DEPARTMENT_STORE_5F"},
    {MAP_GS_GOLDENROD_CITY_DEPARTMENT_STORE_6F, "MAP_GS_GOLDENROD_CITY_DEPARTMENT_STORE_6F"},
    {MAP_GS_GOLDENROD_CITY_DEPARTMENT_STORE_7F, "MAP_GS_GOLDENROD_CITY_DEPARTMENT_STORE_7F"},
    {MAP_GS_GOLDENROD_CITY_DEPARTMENT_STORE_7FNIGHT, "MAP_GS_GOLDENROD_CITY_DEPARTMENT_STORE_7FNIGHT"},
    {MAP_GS_GOLDENROD_CITY_DEPARTMENT_STORE_ELEVATOR, "MAP_GS_GOLDENROD_CITY_DEPARTMENT_STORE_ELEVATOR"},
    {MAP_GS_ROUTE35, "MAP_GS_ROUTE35"},
    {MAP_GS_ROUTE36, "MAP_GS_ROUTE36"},
    {MAP_GS_ROUTE37, "MAP_GS_ROUTE37"},
    {MAP_GS_ECRUTEAK_CITY, "MAP_GS_ECRUTEAK_CITY"},
    {MAP_GS_ROUTE38, "MAP_GS_ROUTE38"},
    {MAP_GS_ROUTE39, "MAP_GS_ROUTE39"},
    {MAP_GS_OLIVINE_CITY, "MAP_GS_OLIVINE_CITY"},
    {MAP_GS_ROUTE40, "MAP_GS_ROUTE40"},
    {MAP_GS_ROUTE41, "MAP_GS_ROUTE41"},
    {MAP_GS_CIANWOOD_CITY, "MAP_GS_CIANWOOD_CITY"},
    {MAP_GS_ROUTE42, "MAP_GS_ROUTE42"},
    {MAP_GS_MAHOGANYTOWN, "MAP_GS_MAHOGANYTOWN"},
    {MAP_GS_ROUTE43, "MAP_GS_ROUTE43"},
    {MAP_GS_LAKE_OF_RAGE, "MAP_GS_LAKE_OF_RAGE"},
    {MAP_GS_LAKE_OF_RAGE_LOW_TIDE, "MAP_GS_LAKE_OF_RAGE_LOW_TIDE"},
    {MAP_GS_ROUTE44, "MAP_GS_ROUTE44"},
    {MAP_GS_BLACKTHORN_CITY, "MAP_GS_BLACKTHORN_CITY"},
    {MAP_GS_ROUTE45, "MAP_GS_ROUTE45"},
    {MAP_GS_GATE_GOLDENROD_CITY_ROUTE35, "MAP_GS_GATE_GOLDENROD_CITY_ROUTE35"},
    {MAP_GS_GATE_NATIONAL_PARK, "MAP_GS_GATE_NATIONAL_PARK"},
    {MAP_GS_GATE_ECRUTEAK_CITY_ROUTE38, "MAP_GS_GATE_ECRUTEAK_CITY_ROUTE38"},
    {MAP_GS_GATE_ECRUTEAK_CITY_ROUTE42, "MAP_GS_GATE_ECRUTEAK_CITY_ROUTE42"},
    {MAP_GS_ROUTE39_BARN, "MAP_GS_ROUTE39_BARN"},
    {MAP_GS_ROUTE39_FARM_HOUSE, "MAP_GS_ROUTE39_FARM_HOUSE"},
    {MAP_GS_GATE_MAHOGANY_TOWN_ROUTE43, "MAP_GS_GATE_MAHOGANY_TOWN_ROUTE43"},
    {MAP_GS_GATE_ROUTE43, "MAP_GS_GATE_ROUTE43"},
    {MAP_GS_LAKE_OF_RAGE_HOUSE1, "MAP_GS_LAKE_OF_RAGE_HOUSE1"},
    {MAP_GS_LAKE_OF_RAGE_HOUSE2, "MAP_GS_LAKE_OF_RAGE_HOUSE2"},
    {MAP_GS_NATIONAL_PARK_NORMAL, "MAP_GS_NATIONAL_PARK_NORMAL"},
    {MAP_GS_NATIONAL_PARK_BUG_CONTEST, "MAP_GS_NATIONAL_PARK_BUG_CONTEST"},
    {MAP_GS_BURNED_TOWER_1F, "MAP_GS_BURNED_TOWER_1F"},
    {MAP_GS_BURNED_TOWER_B1F, "MAP_GS_BURNED_TOWER_B1F"},
    {MAP_GS_WHIRL_ISLANDS_1F, "MAP_GS_WHIRL_ISLANDS_1F"},
    {MAP_GS_WHIRL_ISLANDS_B1F, "MAP_GS_WHIRL_ISLANDS_B1F"},
    {MAP_GS_WHIRL_ISLANDS_B1F_INNER, "MAP_GS_WHIRL_ISLANDS_B1F_INNER"},
    {MAP_GS_WHIRL_ISLANDS_B2F, "MAP_GS_WHIRL_ISLANDS_B2F"},
    {MAP_GS_WHIRL_ISLANDS_B3F, "MAP_GS_WHIRL_ISLANDS_B3F"},
    {MAP_GS_WHIRL_ISLANDS_DESCENT, "MAP_GS_WHIRL_ISLANDS_DESCENT"},
    {MAP_GS_WHIRL_ISLANDS_LUGIA_CHAMBER, "MAP_GS_WHIRL_ISLANDS_LUGIA_CHAMBER"},
    {MAP_GS_MT_MORTAR_1F_SOUTH, "MAP_GS_MT_MORTAR_1F_SOUTH"},
    {MAP_GS_MT_MORTAR_1F_NORTH, "MAP_GS_MT_MORTAR_1F_NORTH"},
    {MAP_GS_MT_MORTAR_2F, "MAP_GS_MT_MORTAR_2F"},
    {MAP_GS_MT_MORTAR_B1F, "MAP_GS_MT_MORTAR_B1F"},
    {MAP_GS_ROCKET_HIDEOUT_B1F, "MAP_GS_ROCKET_HIDEOUT_B1F"},
    {MAP_GS_ROCKET_HIDEOUT_B2F, "MAP_GS_ROCKET_HIDEOUT_B2F"},
    {MAP_GS_ROCKET_HIDEOUT_B3F, "MAP_GS_ROCKET_HIDEOUT_B3F"},
    {MAP_GS_ICE_PATH_1F, "MAP_GS_ICE_PATH_1F"},
    {MAP_GS_ICE_PATH_B1F, "MAP_GS_ICE_PATH_B1F"},
    {MAP_GS_ICE_PATH_B2F, "MAP_GS_ICE_PATH_B2F"},
    {MAP_GS_ICE_PATH_B3F, "MAP_GS_ICE_PATH_B3F"},
    {MAP_GS_ICE_PATH_B4F, "MAP_GS_ICE_PATH_B4F"},
    {MAP_GS_DRAGONS_DEN_ENTRANCE, "MAP_GS_DRAGONS_DEN_ENTRANCE"},
    {MAP_GS_DRAGONS_DEN_CAVERN, "MAP_GS_DRAGONS_DEN_CAVERN"},
    {MAP_GS_DRAGONS_DEN_SHRINE, "MAP_GS_DRAGONS_DEN_SHRINE"},
    {MAP_GS_ECRUTEAK_CITY_POKEMON_CENTER, "MAP_GS_ECRUTEAK_CITY_POKEMON_CENTER"},
    {MAP_GS_ECRUTEAK_CITY_MART, "MAP_GS_ECRUTEAK_CITY_MART"},
    {MAP_GS_ECRUTEAK_CITY_HOUSE1, "MAP_GS_ECRUTEAK_CITY_HOUSE1"},
    {MAP_GS_ECRUTEAK_CITY_HOUSE2, "MAP_GS_ECRUTEAK_CITY_HOUSE2"},
    {MAP_GS_ECRUTEAK_CITY_SAGE_OFFICE1, "MAP_GS_ECRUTEAK_CITY_SAGE_OFFICE1"},
    {MAP_GS_ECRUTEAK_CITY_SAGE_OFFICE2, "MAP_GS_ECRUTEAK_CITY_SAGE_OFFICE2"},
    {MAP_GS_ECRUTEAK_CITY_THEATER, "MAP_GS_ECRUTEAK_CITY_THEATER"},
    {MAP_GS_ECRUTEAK_CITY_GYM, "MAP_GS_ECRUTEAK_CITY_GYM"},
    {MAP_GS_OLIVINE_CITY_POKEMON_CENTER, "MAP_GS_OLIVINE_CITY_POKEMON_CENTER"},
    {MAP_GS_OLIVINE_CITY_MART, "MAP_GS_OLIVINE_CITY_MART"},
    {MAP_GS_OLIVINE_CITY_CAFE, "MAP_GS_OLIVINE_CITY_CAFE"},
    {MAP_GS_OLIVINE_CITY_HOUSE1, "MAP_GS_OLIVINE_CITY_HOUSE1"},
    {MAP_GS_OLIVINE_CITY_HOUSE2, "MAP_GS_OLIVINE_CITY_HOUSE2"},
    {MAP_GS_OLIVINE_CITY_HOUSE3, "MAP_GS_OLIVINE_CITY_HOUSE3"},
    {MAP_GS_OLIVINE_CITY_GYM, "MAP_GS_OLIVINE_CITY_GYM"},
    {MAP_GS_OLIVINE_CITY_LIGHTHOUSE, "MAP_GS_OLIVINE_CITY_LIGHTHOUSE"},
    {MAP_GS_OLIVINE_CITY_PORT_INSIDE, "MAP_GS_OLIVINE_CITY_PORT_INSIDE"},
    {MAP_GS_OLIVINE_CITY_PORT_OUTSIDE, "MAP_GS_OLIVINE_CITY_PORT_OUTSIDE"},
    {MAP_GS_CIANWOOD_POKECENTER, "MAP_GS_CIANWOOD_POKECENTER"},
    {MAP_GS_CIANWOOD_SHOP, "MAP_GS_CIANWOOD_SHOP"},
    {MAP_GS_CIANWOOD_HOUSE1, "MAP_GS_CIANWOOD_HOUSE1"},
    {MAP_GS_CIANWOOD_HOUSE2, "MAP_GS_CIANWOOD_HOUSE2"},
    {MAP_GS_CIANWOOD_HOUSE3, "MAP_GS_CIANWOOD_HOUSE3"},
    {MAP_GS_CIANWOOD_GYM, "MAP_GS_CIANWOOD_GYM"},
    {MAP_GS_MAHOGANY_TOWN_POKEMON_CENTER, "MAP_GS_MAHOGANY_TOWN_POKEMON_CENTER"},
    {MAP_GS_MAHOGANY_TOWN_SHOP, "MAP_GS_MAHOGANY_TOWN_SHOP"},
    {MAP_GS_MAHOGANY_TOWN_HOUSE1, "MAP_GS_MAHOGANY_TOWN_HOUSE1"},
    {MAP_GS_MAHOGANY_TOWN_GYM, "MAP_GS_MAHOGANY_TOWN_GYM"},
    {MAP_GS_BLACKTHORN_CITY_POKEMON_CENTER, "MAP_GS_BLACKTHORN_CITY_POKEMON_CENTER"},
    {MAP_GS_BLACKTHORN_CITY_MART, "MAP_GS_BLACKTHORN_CITY_MART"},
    {MAP_GS_BLACKTHORN_CITY_HOUSE1, "MAP_GS_BLACKTHORN_CITY_HOUSE1"},
    {MAP_GS_BLACKTHORN_CITY_HOUSE2, "MAP_GS_BLACKTHORN_CITY_HOUSE2"},
    {MAP_GS_BLACKTHORN_CITY_HOUSE3, "MAP_GS_BLACKTHORN_CITY_HOUSE3"},
    {MAP_GS_BLACKTHORN_CITY_GYM, "MAP_GS_BLACKTHORN_CITY_GYM"},
    {MAP_GS_ROUTE27, "MAP_GS_ROUTE27"},
    {MAP_GS_ROUTE26, "MAP_GS_ROUTE26"},
    {MAP_GS_ROUTE26NORTH, "MAP_GS_ROUTE26NORTH"},
    {MAP_GS_ROUTE23, "MAP_GS_ROUTE23"},
    {MAP_GS_INDIGO_PLATEAU, "MAP_GS_INDIGO_PLATEAU"},
    {MAP_GS_ROUTE27_HOUSE, "MAP_GS_ROUTE27_HOUSE"},
    {MAP_GS_ROUTE26_HOUSE1, "MAP_GS_ROUTE26_HOUSE1"},
    {MAP_GS_ROUTE26_HOUSE2, "MAP_GS_ROUTE26_HOUSE2"},
    {MAP_GS_RECEPTION_GATE, "MAP_GS_RECEPTION_GATE"},
    {MAP_GS_TOHJO_FALLS_CAVERN, "MAP_GS_TOHJO_FALLS_CAVERN"},
    {MAP_GS_TOHJO_FALLS_GIOVANNI_ROOM, "MAP_GS_TOHJO_FALLS_GIOVANNI_ROOM"},
    {MAP_GS_VICTORY_ROAD_KANTO_1F, "MAP_GS_VICTORY_ROAD_KANTO_1F"},
    {MAP_GS_VICTORY_ROAD_KANTO_B1F, "MAP_GS_VICTORY_ROAD_KANTO_B1F"},
    {MAP_GS_VICTORY_ROAD_KANTO_B2F, "MAP_GS_VICTORY_ROAD_KANTO_B2F"},
    {MAP_GS_INDIGO_PLATEAU_POKEMON_CENTER, "MAP_GS_INDIGO_PLATEAU_POKEMON_CENTER"},
    {MAP_GS_POKEMON_LEAGUE_WILLS_ROOM, "MAP_GS_POKEMON_LEAGUE_WILLS_ROOM"},
    {MAP_GS_POKEMON_LEAGUE_KOGAS_ROOM, "MAP_GS_POKEMON_LEAGUE_KOGAS_ROOM"},
    {MAP_GS_POKEMON_LEAGUE_BRUNOS_ROOM, "MAP_GS_POKEMON_LEAGUE_BRUNOS_ROOM"},
    {MAP_GS_POKEMON_LEAGUE_KARENS_ROOM, "MAP_GS_POKEMON_LEAGUE_KARENS_ROOM"},
    {MAP_GS_POKEMON_LEAGUE_CHAMPIONS_ROOM, "MAP_GS_POKEMON_LEAGUE_CHAMPIONS_ROOM"},
    {MAP_GS_POKEMON_LEAGUE_HALL_OF_FAME, "MAP_GS_POKEMON_LEAGUE_HALL_OF_FAME"},
    {MAP_GS_ROUTE13, "MAP_GS_ROUTE13"},
    {MAP_GS_ROUTE14, "MAP_GS_ROUTE14"},
    {MAP_GS_ROUTE15, "MAP_GS_ROUTE15"},
    {MAP_GS_FUCHSIA_CITY, "MAP_GS_FUCHSIA_CITY"},
    {MAP_GS_ROUTE17, "MAP_GS_ROUTE17"},
    {MAP_GS_ROUTE18, "MAP_GS_ROUTE18"},
    {MAP_GS_ROUTE19, "MAP_GS_ROUTE19"},
    {MAP_GS_ROUTE20, "MAP_GS_ROUTE20"},
    {MAP_GS_CINNABAR_ISLAND, "MAP_GS_CINNABAR_ISLAND"},
    {MAP_GS_ROUTE21, "MAP_GS_ROUTE21"},
    {MAP_GS_FUCHSIA_CITY_ROUTE15_GATE, "MAP_GS_FUCHSIA_CITY_ROUTE15_GATE"},
    {MAP_GS_FUCHSIA_ROUTE19GATE, "MAP_GS_FUCHSIA_ROUTE19GATE"},
    {MAP_GS_GATE_FUCHSIA_CITY_ROUTE18, "MAP_GS_GATE_FUCHSIA_CITY_ROUTE18"},
    {MAP_GS_CINNABAR_ISLAND_POKEMON_CENTER, "MAP_GS_CINNABAR_ISLAND_POKEMON_CENTER"},
    {MAP_GS_SEAFOAM_ISLANDS_1F, "MAP_GS_SEAFOAM_ISLANDS_1F"},
    {MAP_GS_SEAFOAM_ISLANDS_B1F, "MAP_GS_SEAFOAM_ISLANDS_B1F"},
    {MAP_GS_SEAFOAM_ISLANDS_GYM, "MAP_GS_SEAFOAM_ISLANDS_GYM"},
    {MAP_GS_FUCHSIA_CITY_POKEMON_CENTER, "MAP_GS_FUCHSIA_CITY_POKEMON_CENTER"},
    {MAP_GS_FUCHSIA_CITY_MART, "MAP_GS_FUCHSIA_CITY_MART"},
    {MAP_GS_FUCHSIA_CITY_GYM, "MAP_GS_FUCHSIA_CITY_GYM"},
    {MAP_GS_FUCHSIA_CITY_HOUSE1, "MAP_GS_FUCHSIA_CITY_HOUSE1"},
    {MAP_GS_FUCHSIA_CITY_HOUSE2, "MAP_GS_FUCHSIA_CITY_HOUSE2"},
    {MAP_GS_ROUTE5, "MAP_GS_ROUTE5"},
    {MAP_GS_ROUTE6, "MAP_GS_ROUTE6"},
    {MAP_GS_ROUTE7, "MAP_GS_ROUTE7"},
    {MAP_GS_ROUTE8, "MAP_GS_ROUTE8"},
    {MAP_GS_SAFFRON_CITY, "MAP_GS_SAFFRON_CITY"},
    {MAP_GS_VERMILION_CITY, "MAP_GS_VERMILION_CITY"},
    {MAP_GS_CELADON_CITY, "MAP_GS_CELADON_CITY"},
    {MAP_GS_ROUTE11, "MAP_GS_ROUTE11"},
    {MAP_GS_ROUTE12, "MAP_GS_ROUTE12"},
    {MAP_GS_ROUTE16, "MAP_GS_ROUTE16"},
    {MAP_GS_ROUTE5_HOUSE, "MAP_GS_ROUTE5_HOUSE"},
    {MAP_GS_ROUTE5_TUNNEL_ENTRANCE, "MAP_GS_ROUTE5_TUNNEL_ENTRANCE"},
    {MAP_GS_ROUTE6_TUNNEL_ENTRANCE, "MAP_GS_ROUTE6_TUNNEL_ENTRANCE"},
    {MAP_GS_ROUTE7_TUNNEL_ENTRANCE, "MAP_GS_ROUTE7_TUNNEL_ENTRANCE"},
    {MAP_GS_ROUTE8_TUNNEL_ENTRANCE, "MAP_GS_ROUTE8_TUNNEL_ENTRANCE"},
    {MAP_GS_GATE_SAFFRON_CITY_ROUTE5, "MAP_GS_GATE_SAFFRON_CITY_ROUTE5"},
    {MAP_GS_GATE_SAFFRON_CITY_ROUTE6, "MAP_GS_GATE_SAFFRON_CITY_ROUTE6"},
    {MAP_GS_GATE_SAFFRON_CITY_ROUTE7, "MAP_GS_GATE_SAFFRON_CITY_ROUTE7"},
    {MAP_GS_GATE_SAFFRON_CITY_ROUTE8, "MAP_GS_GATE_SAFFRON_CITY_ROUTE8"},
    {MAP_GS_ROUTE12_HOUSE, "MAP_GS_ROUTE12_HOUSE"},
    {MAP_GS_ROUTE16_HOUSE, "MAP_GS_ROUTE16_HOUSE"},
    {MAP_GS_GATE_CELADON_CITY_ROUTE16, "MAP_GS_GATE_CELADON_CITY_ROUTE16"},
    {MAP_GS_SAFFRON_CITY_TUNNEL_NS, "MAP_GS_SAFFRON_CITY_TUNNEL_NS"},
    {MAP_GS_SAFFRON_CITY_TUNNEL_SW, "MAP_GS_SAFFRON_CITY_TUNNEL_SW"},
    {MAP_GS_SAFFRON_CITY_POKEMON_CENTER, "MAP_GS_SAFFRON_CITY_POKEMON_CENTER"},
    {MAP_GS_SAFFRON_CITY_MART, "MAP_GS_SAFFRON_CITY_MART"},
    {MAP_GS_SAFFRON_CITY_GYM, "MAP_GS_SAFFRON_CITY_GYM"},
    {MAP_GS_SAFFRON_CITY_FIGHTING_DOJO, "MAP_GS_SAFFRON_CITY_FIGHTING_DOJO"},
    {MAP_GS_SAFFRON_CITY_SILPH_CO, "MAP_GS_SAFFRON_CITY_SILPH_CO"},
    {MAP_GS_SAFFRON_CITY_TRAIN_STATION, "MAP_GS_SAFFRON_CITY_TRAIN_STATION"},
    {MAP_GS_SAFFRON_CITY_COPY_CATS_HOUSE_1F, "MAP_GS_SAFFRON_CITY_COPY_CATS_HOUSE_1F"},
    {MAP_GS_SAFFRON_CITY_COPY_CATS_HOUSE_2F, "MAP_GS_SAFFRON_CITY_COPY_CATS_HOUSE_2F"},
    {MAP_GS_SAFFRON_CITY_HOUSE1, "MAP_GS_SAFFRON_CITY_HOUSE1"},
    {MAP_GS_VERMILION_CITY_POKEMON_CENTER, "MAP_GS_VERMILION_CITY_POKEMON_CENTER"},
    {MAP_GS_VERMILION_CITY_MART, "MAP_GS_VERMILION_CITY_MART"},
    {MAP_GS_VERMILION_CITY_GYM, "MAP_GS_VERMILION_CITY_GYM"},
    {MAP_GS_VERMILION_CITY_FAN_CLUB, "MAP_GS_VERMILION_CITY_FAN_CLUB"},
    {MAP_GS_VERMILION_CITY_PORT_INSIDE, "MAP_GS_VERMILION_CITY_PORT_INSIDE"},
    {MAP_GS_VERMILION_CITY_PORT_OUTSIDE, "MAP_GS_VERMILION_CITY_PORT_OUTSIDE"},
    {MAP_GS_VERMILION_CITY_HOUSE1, "MAP_GS_VERMILION_CITY_HOUSE1"},
    {MAP_GS_VERMILION_CITY_HOUSE2, "MAP_GS_VERMILION_CITY_HOUSE2"},
    {MAP_GS_VERMILION_CITY_HOUSE3, "MAP_GS_VERMILION_CITY_HOUSE3"},
    {MAP_GS_CELADON_CITY_POKEMON_CENTER, "MAP_GS_CELADON_CITY_POKEMON_CENTER"},
    {MAP_GS_CELADON_CITY_GYM, "MAP_GS_CELADON_CITY_GYM"},
    {MAP_GS_CELADON_CITY_GAME_CORNER, "MAP_GS_CELADON_CITY_GAME_CORNER"},
    {MAP_GS_CELADON_CITY_DEPARTMENT_STORE_1F, "MAP_GS_CELADON_CITY_DEPARTMENT_STORE_1F"},
    {MAP_GS_CELADON_CITY_DEPARTMENT_STORE_2F, "MAP_GS_CELADON_CITY_DEPARTMENT_STORE_2F"},
    {MAP_GS_CELADON_CITY_DEPARTMENT_STORE_3F, "MAP_GS_CELADON_CITY_DEPARTMENT_STORE_3F"},
    {MAP_GS_CELADON_CITY_DEPARTMENT_STORE_4F, "MAP_GS_CELADON_CITY_DEPARTMENT_STORE_4F"},
    {MAP_GS_CELADON_CITY_DEPARTMENT_STORE_5F, "MAP_GS_CELADON_CITY_DEPARTMENT_STORE_5F"},
    {MAP_GS_CELADON_CITY_DEPARTMENT_STORE_ROOF_DAY, "MAP_GS_CELADON_CITY_DEPARTMENT_STORE_ROOF_DAY"},
    {MAP_GS_CELADON_CITY_DEPARTMENT_STORE_ROOF_NIGHT, "MAP_GS_CELADON_CITY_DEPARTMENT_STORE_ROOF_NIGHT"},
    {MAP_GS_CELADON_CITY_APARTMENTS_1F, "MAP_GS_CELADON_CITY_APARTMENTS_1F"},
    {MAP_GS_CELADON_CITY_APARTMENTS_2F, "MAP_GS_CELADON_CITY_APARTMENTS_2F"},
    {MAP_GS_CELADON_CITY_APARTMENTS_3F, "MAP_GS_CELADON_CITY_APARTMENTS_3F"},
    {MAP_GS_CELADON_CITY_APARTMENTS_ROOF_DAY, "MAP_GS_CELADON_CITY_APARTMENTS_ROOF_DAY"},
    {MAP_GS_CELADON_CITY_APARTMENTS_ROOF_NIGHT, "MAP_GS_CELADON_CITY_APARTMENTS_ROOF_NIGHT"},
    {MAP_GS_CELADON_CITY_APARTMENTS_ROOF_HOUSE, "MAP_GS_CELADON_CITY_APARTMENTS_ROOF_HOUSE"},
    {MAP_GS_CELADON_CITY_HOUSE1, "MAP_GS_CELADON_CITY_HOUSE1"},
    {MAP_GS_CELADON_CITY_HOUSE2, "MAP_GS_CELADON_CITY_HOUSE2"},
    {MAP_GS_SSAQUA_1F, "MAP_GS_SSAQUA_1F"},
    {MAP_GS_SSAQUA_B1F, "MAP_GS_SSAQUA_B1F"},
    {MAP_GS_SSAQUA_CAPTAINS_ROOM, "MAP_GS_SSAQUA_CAPTAINS_ROOM"},
    {MAP_GS_SSAQUA_PLAYERS_ROOM, "MAP_GS_SSAQUA_PLAYERS_ROOM"},
    {MAP_GS_SSAQUA_ROOM_NE, "MAP_GS_SSAQUA_ROOM_NE"},
    {MAP_GS_SSAQUA_ROOM_NNE, "MAP_GS_SSAQUA_ROOM_NNE"},
    {MAP_GS_SSAQUA_ROOM_NW, "MAP_GS_SSAQUA_ROOM_NW"},
    {MAP_GS_SSAQUA_ROOM_SE, "MAP_GS_SSAQUA_ROOM_SE"},
    {MAP_GS_SSAQUA_ROOM_SSE, "MAP_GS_SSAQUA_ROOM_SSE"},
    {MAP_GS_SSAQUA_ROOM_SSW, "MAP_GS_SSAQUA_ROOM_SSW"},
    {MAP_GS_SSAQUA_ROOM_SW, "MAP_GS_SSAQUA_ROOM_SW"},
    {MAP_GS_ROUTE2, "MAP_GS_ROUTE2"},
    {MAP_GS_PEWTER_CITY, "MAP_GS_PEWTER_CITY"},
    {MAP_GS_ROUTE3, "MAP_GS_ROUTE3"},
    {MAP_GS_MT_MOON_OUTSIDE, "MAP_GS_MT_MOON_OUTSIDE"},
    {MAP_GS_ROUTE4, "MAP_GS_ROUTE4"},
    {MAP_GS_CERULEAN_CITY, "MAP_GS_CERULEAN_CITY"},
    {MAP_GS_ROUTE24, "MAP_GS_ROUTE24"},
    {MAP_GS_ROUTE25, "MAP_GS_ROUTE25"},
    {MAP_GS_ROUTE9, "MAP_GS_ROUTE9"},
    {MAP_GS_ROUTE10, "MAP_GS_ROUTE10"},
    {MAP_GS_LAVENDER_TOWN, "MAP_GS_LAVENDER_TOWN"},
    {MAP_GS_ROUTE2_HOUSE, "MAP_GS_ROUTE2_HOUSE"},
    {MAP_GS_GATE_ROUTE2, "MAP_GS_GATE_ROUTE2"},
    {MAP_GS_GATE_ROUTE2_VIRIDIAN_FOREST, "MAP_GS_GATE_ROUTE2_VIRIDIAN_FOREST"},
    {MAP_GS_GATE_VIRIDIAN_FOREST_ROUTE2, "MAP_GS_GATE_VIRIDIAN_FOREST_ROUTE2"},
    {MAP_GS_ROUTE25_BILLS_HOUSE, "MAP_GS_ROUTE25_BILLS_HOUSE"},
    {MAP_GS_ROUTE9_POKEMON_CENTER, "MAP_GS_ROUTE9_POKEMON_CENTER"},
    {MAP_GS_ROUTE10_POWER_PLANT_ENTRANCE, "MAP_GS_ROUTE10_POWER_PLANT_ENTRANCE"},
    {MAP_GS_ROUTE10_POWER_PLANT_BACK_ROOM, "MAP_GS_ROUTE10_POWER_PLANT_BACK_ROOM"},
    {MAP_GS_MT_MOON_SHOP, "MAP_GS_MT_MOON_SHOP"},
    {MAP_GS_VIRIDIAN_FOREST, "MAP_GS_VIRIDIAN_FOREST"},
    {MAP_GS_DIGLETTS_CAVE_ENTRANCE_NORTH, "MAP_GS_DIGLETTS_CAVE_ENTRANCE_NORTH"},
    {MAP_GS_DIGLETTS_CAVE_TUNNEL, "MAP_GS_DIGLETTS_CAVE_TUNNEL"},
    {MAP_GS_DIGLETTS_CAVE_ENTRANCE_SOUTH, "MAP_GS_DIGLETTS_CAVE_ENTRANCE_SOUTH"},
    {MAP_GS_MT_MOON_CAVE, "MAP_GS_MT_MOON_CAVE"},
    {MAP_GS_CERULEAN_CAVE_1F, "MAP_GS_CERULEAN_CAVE_1F"},
    {MAP_GS_CERULEAN_CAVE_B1F, "MAP_GS_CERULEAN_CAVE_B1F"},
    {MAP_GS_CERULEAN_CAVE_B2F, "MAP_GS_CERULEAN_CAVE_B2F"},
    {MAP_GS_ROCK_TUNNEL_1F, "MAP_GS_ROCK_TUNNEL_1F"},
    {MAP_GS_ROCK_TUNNEL_B1F, "MAP_GS_ROCK_TUNNEL_B1F"},
    {MAP_GS_PEWTER_CITY_POKEMON_CENTER, "MAP_GS_PEWTER_CITY_POKEMON_CENTER"},
    {MAP_GS_PEWTER_CITY_MART, "MAP_GS_PEWTER_CITY_MART"},
    {MAP_GS_PEWTER_CITY_GYM, "MAP_GS_PEWTER_CITY_GYM"},
    {MAP_GS_PEWTER_CITY_MUSEUM_1F, "MAP_GS_PEWTER_CITY_MUSEUM_1F"},
    {MAP_GS_PEWTER_CITY_MUSEUM_2F, "MAP_GS_PEWTER_CITY_MUSEUM_2F"},
    {MAP_GS_PEWTER_CITY_HOUSE1, "MAP_GS_PEWTER_CITY_HOUSE1"},
    {MAP_GS_PEWTER_CITY_HOUSE2, "MAP_GS_PEWTER_CITY_HOUSE2"},
    {MAP_GS_CERULEAN_CITY_POKEMON_CENTER, "MAP_GS_CERULEAN_CITY_POKEMON_CENTER"},
    {MAP_GS_CERULEAN_CITY_MART, "MAP_GS_CERULEAN_CITY_MART"},
    {MAP_GS_CERULEAN_CITY_GYM, "MAP_GS_CERULEAN_CITY_GYM"},
    {MAP_GS_CERULEAN_CITY_BIKE_SHOP, "MAP_GS_CERULEAN_CITY_BIKE_SHOP"},
    {MAP_GS_CERULEAN_CITY_HOUSE1, "MAP_GS_CERULEAN_CITY_HOUSE1"},
    {MAP_GS_CERULEAN_CITY_HOUSE2, "MAP_GS_CERULEAN_CITY_HOUSE2"},
    {MAP_GS_CERULEAN_CITY_HOUSE3, "MAP_GS_CERULEAN_CITY_HOUSE3"},
    {MAP_GS_LAVENDER_TOWN_POKEMON_CENTER, "MAP_GS_LAVENDER_TOWN_POKEMON_CENTER"},
    {MAP_GS_LAVENDER_TOWN_MART, "MAP_GS_LAVENDER_TOWN_MART"},
    {MAP_GS_LAVENDER_TOWN_RADIO_STATION, "MAP_GS_LAVENDER_TOWN_RADIO_STATION"},
    {MAP_GS_LAVENDER_TOWN_SOUL_HOUSE, "MAP_GS_LAVENDER_TOWN_SOUL_HOUSE"},
    {MAP_GS_LAVENDER_TOWN_HOUSE1, "MAP_GS_LAVENDER_TOWN_HOUSE1"},
    {MAP_GS_LAVENDER_TOWN_HOUSE2, "MAP_GS_LAVENDER_TOWN_HOUSE2"},
    {MAP_GS_LAVENDER_TOWN_HOUSE3, "MAP_GS_LAVENDER_TOWN_HOUSE3"},
    {MAP_GS_PALLET_TOWN, "MAP_GS_PALLET_TOWN"},
    {MAP_GS_ROUTE1, "MAP_GS_ROUTE1"},
    {MAP_GS_VIRIDIAN_CITY, "MAP_GS_VIRIDIAN_CITY"},
    {MAP_GS_ROUTE22, "MAP_GS_ROUTE22"},
    {MAP_GS_PALLET_TOWN_REDS_HOUSE_1F, "MAP_GS_PALLET_TOWN_REDS_HOUSE_1F"},
    {MAP_GS_PALLET_TOWN_REDS_HOUSE_2F, "MAP_GS_PALLET_TOWN_REDS_HOUSE_2F"},
    {MAP_GS_PALLET_TOWN_LAB, "MAP_GS_PALLET_TOWN_LAB"},
    {MAP_GS_PALLET_TOWN_HOUSE2, "MAP_GS_PALLET_TOWN_HOUSE2"},
    {MAP_GS_VIRIDIAN_CITY_POKEMON_CENTER, "MAP_GS_VIRIDIAN_CITY_POKEMON_CENTER"},
    {MAP_GS_VIRIDIAN_CITY_MART, "MAP_GS_VIRIDIAN_CITY_MART"},
    {MAP_GS_VIRIDIAN_CITY_GYM, "MAP_GS_VIRIDIAN_CITY_GYM"},
    {MAP_GS_VIRIDIAN_CITY_HOUSE1, "MAP_GS_VIRIDIAN_CITY_HOUSE1"},
    {MAP_GS_VIRIDIAN_CITY_HOUSE2, "MAP_GS_VIRIDIAN_CITY_HOUSE2"},
    {MAP_VIRIDIAN_CITY_MART, "MAP_VIRIDIAN_CITY_MART"},
    {MAP_VIRIDIAN_CITY_POKEMON_CENTER_1F, "MAP_VIRIDIAN_CITY_POKEMON_CENTER_1F"},
    {MAP_VIRIDIAN_CITY, "MAP_VIRIDIAN_CITY"},
    {MAP_GS_BELLCHIME_TRAIL, "MAP_GS_BELLCHIME_TRAIL"},
    {MAP_GS_ROUTE47, "MAP_GS_ROUTE47"},
    {MAP_GS_ROUTE48, "MAP_GS_ROUTE48"},
    {MAP_GS_ROUTE28, "MAP_GS_ROUTE28"},
    {MAP_GS_MT_SILVER_OUTSIDE, "MAP_GS_MT_SILVER_OUTSIDE"},
    {MAP_GS_CLIFF_EDGE_GATE, "MAP_GS_CLIFF_EDGE_GATE"},
    {MAP_GS_ROUTE28_HOUSE, "MAP_GS_ROUTE28_HOUSE"},
    {MAP_GS_MT_SILVER_POKEMON_CENTER, "MAP_GS_MT_SILVER_POKEMON_CENTER"},
    {MAP_GS_TIN_TOWER_1F, "MAP_GS_TIN_TOWER_1F"},
    {MAP_GS_TIN_TOWER_2F, "MAP_GS_TIN_TOWER_2F"},
    {MAP_GS_TIN_TOWER_3F, "MAP_GS_TIN_TOWER_3F"},
    {MAP_GS_TIN_TOWER_4F, "MAP_GS_TIN_TOWER_4F"},
    {MAP_GS_TIN_TOWER_5F, "MAP_GS_TIN_TOWER_5F"},
    {MAP_GS_TIN_TOWER_6F, "MAP_GS_TIN_TOWER_6F"},
    {MAP_GS_TIN_TOWER_7F, "MAP_GS_TIN_TOWER_7F"},
    {MAP_GS_TIN_TOWER_8F, "MAP_GS_TIN_TOWER_8F"},
    {MAP_GS_TIN_TOWER_9F, "MAP_GS_TIN_TOWER_9F"},
    {MAP_GS_TIN_TOWER_ROOF_DAY, "MAP_GS_TIN_TOWER_ROOF_DAY"},
    {MAP_GS_TIN_TOWER_ROOF_NIGHT, "MAP_GS_TIN_TOWER_ROOF_NIGHT"},
    {MAP_GS_CLIFF_EDGE_CAVE, "MAP_GS_CLIFF_EDGE_CAVE"},
    {MAP_GS_EMBEDDED_TOWER, "MAP_GS_EMBEDDED_TOWER"},
    {MAP_GS_MT_SILVER_1F_WATERFALL_ROOM, "MAP_GS_MT_SILVER_1F_WATERFALL_ROOM"},
    {MAP_GS_MT_SILVER_1F_ITEM_ROOM, "MAP_GS_MT_SILVER_1F_ITEM_ROOM"},
    {MAP_GS_MT_SILVER_1F_MOLTRES_ROOM, "MAP_GS_MT_SILVER_1F_MOLTRES_ROOM"},
    {MAP_GS_MT_SILVER_MOUNTAIN_SIDE, "MAP_GS_MT_SILVER_MOUNTAIN_SIDE"},
    {MAP_GS_MT_SILVER_2F, "MAP_GS_MT_SILVER_2F"},
    {MAP_GS_MT_SILVER_SNOW, "MAP_GS_MT_SILVER_SNOW"},
    {MAP_GS_MT_SILVER_3F, "MAP_GS_MT_SILVER_3F"},
    {MAP_GS_MT_SILVER_SUMMIT_DAY, "MAP_GS_MT_SILVER_SUMMIT_DAY"},
    {MAP_GS_MT_SILVER_SUMMIT_NIGHT, "MAP_GS_MT_SILVER_SUMMIT_NIGHT"},
    {MAP_GS_SAFARI_ZONE_GATE, "MAP_GS_SAFARI_ZONE_GATE"},
    {MAP_GS_SAFARI_ZONE_GATE_POKEMON_CENTER, "MAP_GS_SAFARI_ZONE_GATE_POKEMON_CENTER"},
    {MAP_GS_SAFARI_ZONE_GATE_SAFARI_ZONE_ENTRANCE, "MAP_GS_SAFARI_ZONE_GATE_SAFARI_ZONE_ENTRANCE"},
    {MAP_GS_SAFARI_ZONE_ENTERANCE, "MAP_GS_SAFARI_ZONE_ENTERANCE"},
    {MAP_GS_SAFARI_ZONE_LOW_LEFT, "MAP_GS_SAFARI_ZONE_LOW_LEFT"},
    {MAP_GS_SAFARI_ZONE_LOW_MID, "MAP_GS_SAFARI_ZONE_LOW_MID"},
    {MAP_GS_SAFARI_ZONE_LOW_RIGHT, "MAP_GS_SAFARI_ZONE_LOW_RIGHT"},
    {MAP_GS_SAFARI_ZONE_TOP_LEFT, "MAP_GS_SAFARI_ZONE_TOP_LEFT"},
    {MAP_GS_SAFARI_ZONE_TOP_MID, "MAP_GS_SAFARI_ZONE_TOP_MID"},
    {MAP_GS_SAFARI_ZONE_TOP_RIGHT, "MAP_GS_SAFARI_ZONE_TOP_RIGHT"},
    {MAP_ROUTE1, "MAP_ROUTE1"},
    {MAP_PEWTER_CITY_GYM, "MAP_PEWTER_CITY_GYM"},
    {MAP_RUSTBORO_CITY_GYM, "MAP_RUSTBORO_CITY_GYM"},
};

static void fact_map_name(char *out, size_t size)
{
    const unsigned id = ((unsigned)gSaveBlock1Ptr->location.mapGroup << 8) | (unsigned)gSaveBlock1Ptr->location.mapNum;
    for (size_t i = 0; i < sizeof known_maps / sizeof known_maps[0]; i++) {
        if (known_maps[i].id == id) {
            (void)snprintf(out, size, "%s", known_maps[i].name);
            return;
        }
    }
    (void)snprintf(out, size, "unknown");
}

/* Pokémon Universe: the region of the map the player is in (GetCurrentRegion, from the map
 * header: docs/REGION_TEMPLATE.md), as its enum Region number. */
static void fact_region(char *out, size_t size)
{
    (void)snprintf(out, size, "%u", (unsigned)GetCurrentRegion());
}

/* Pokémon Universe: its sub-region within that region (GetCurrentSubregion: Johto's 1 is Gen 2 Kanto). */
static void fact_subregion(char *out, size_t size)
{
    (void)snprintf(out, size, "%u", (unsigned)GetCurrentSubregion());
}

/* Pokémon Universe: one of a region's own system flags (docs/REGION_TEMPLATE.md), read from its
 * save memory, not by the region the player is in: Hoenn's in SaveBlock1, the others' in their
 * common part. */
static bool region_system_flag(u32 region, u16 flag)
{
    const u8 *flags = RegionKeepsOwnStory(region) ? GetRegionCommonSave(region)->systemFlags + (flag - SYSTEM_FLAGS) / 8
                                                  : &gSaveBlock1Ptr->flags[flag / 8];
    return (*flags >> (flag % 8u)) & 1;
}

/* Each region's "got a Pokémon", as region:0/1, e.g. "1:1,2:0,3:0,...". */
static void fact_got_pokemon(char *out, size_t size)
{
    size_t n = 0;
    out[0] = '\0';
    for (u32 r = REGION_NONE + 1; r < REGIONS_COUNT && n < size; r++)
        n += (size_t)snprintf(out + n, size - n, "%s%u:%d", r > 1 ? "," : "", (unsigned)r,
                              region_system_flag(r, FLAG_SYS_POKEMON_GET));
}

/* Each region's badges, as region:count, e.g. "1:2,2:0,3:8,...". */
static void fact_badges(char *out, size_t size)
{
    size_t n = 0;
    out[0] = '\0';
    for (u32 r = REGION_NONE + 1; r < REGIONS_COUNT && n < size; r++) {
        int count = 0;
        for (u32 f = FLAG_BADGE01_GET; f <= FLAG_BADGE08_GET; f++)
            count += region_system_flag(r, (u16)f);
        n += (size_t)snprintf(out + n, size - n, "%s%u:%d", r > 1 ? "," : "", (unsigned)r, count);
    }
}

static void fact_pos(char *out, size_t size)
{
    (void)snprintf(out, size, "%d,%d", gSaveBlock1Ptr->pos.x, gSaveBlock1Ptr->pos.y);
}

unsigned inspect_party_count(void)
{
    return gPartiesCount[B_TRAINER_PLAYER];
}

static void fact_party_count(char *out, size_t size)
{
    (void)snprintf(out, size, "%u", inspect_party_count());
}

/* The first party Pokemon's species, 0 without one. */
static unsigned party0_species(void)
{
    if (inspect_party_count() == 0)
        return 0;
    return GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES);
}

static void fact_party0_species(char *out, size_t size)
{
    (void)snprintf(out, size, "%u", party0_species());
}

static void fact_party0_name(char *out, size_t size)
{
    unsigned species = party0_species();
    if (species == SPECIES_NONE || species >= NUM_SPECIES) {
        (void)snprintf(out, size, "%s", inspect_none_text);
        return;
    }
    (void)inspect_decode_text(gSpeciesInfo[species].speciesName, sizeof gSpeciesInfo[species].speciesName, out, size);
}

static void fact_in_battle(char *out, size_t size)
{
    (void)snprintf(out, size, "%u", gMain.inBattle ? 1u : 0u);
}

/* gBattleMainFunc by name: the battle's own state machine (DoBattleIntro, ...,
 * HandleTurnActionSelectionState while it waits for the player's choice, ...). */
static void fact_battle_main(char *out, size_t size)
{
    name_function((uintptr_t)gBattleMainFunc, out, size);
}

static void fact_script_running(char *out, size_t size)
{
    (void)snprintf(out, size, "%u", ScriptContext_IsEnabled() ? 1u : 0u);
}

static void fact_controls_locked(char *out, size_t size)
{
    (void)snprintf(out, size, "%u", ArePlayerFieldControlsLocked() ? 1u : 0u);
}

static void fact_save_counter(char *out, size_t size)
{
    (void)snprintf(out, size, "%u", (unsigned)gSaveCounter);
}

static void fact_save_status(char *out, size_t size)
{
    (void)snprintf(out, size, "%u", (unsigned)gSaveFileStatus);
}

static void fact_flash_dirty_writes(char *out, size_t size)
{
    (void)snprintf(out, size, "%u", (unsigned)flash_write_count());
}

/* Every flag reads 0 until the save blocks exist: the special flags are not stored in them,
 * but the game sets none before its boot has set the blocks up. */
static void arg_flag(const uint32_t arguments[INSPECT_MAX_ARGUMENTS], char *out, size_t size)
{
    (void)snprintf(out, size, "%u", (inspect_save_blocks_ready() && FlagGet((u16)arguments[0])) ? 1u : 0u);
}

static void arg_var(const uint32_t arguments[INSPECT_MAX_ARGUMENTS], char *out, size_t size)
{
    (void)snprintf(out, size, "%u", var_value(arguments[0]));
}

/* The I/O register as the game last wrote it: what the hardware shows, whatever the game's own
 * variables say (expansion's assertion screen takes DISPCNT over and tells no variable). */
static void arg_io(const uint32_t arguments[INSPECT_MAX_ARGUMENTS], char *out, size_t size)
{
    (void)snprintf(out, size, "0x%04X", (unsigned)*gba_io_u16(arguments[0] * 2u));
}

#if !IS_FRLG
/* Pokémon Universe: a region's own flag or var, wherever the player is (FlagGetIn, VarGetIn). */
static void arg_region_flag(const uint32_t arguments[INSPECT_MAX_ARGUMENTS], char *out, size_t size)
{
    (void)snprintf(out, size, "%u",
                   (inspect_save_blocks_ready() && FlagGetIn(arguments[0], (u16)arguments[1])) ? 1u : 0u);
}

static void arg_region_var(const uint32_t arguments[INSPECT_MAX_ARGUMENTS], char *out, size_t size)
{
    (void)snprintf(out, size, "%u",
                   inspect_save_blocks_ready() ? (unsigned)VarGetIn(arguments[0], (u16)arguments[1]) : 0u);
}
#endif

static const struct inspect_arg_reader state_arg_readers[] = {
    {INSPECT_ARG_FLAG, arg_flag},
    {INSPECT_ARG_VAR, arg_var},
#if !IS_FRLG
    {INSPECT_ARG_REGION_FLAG, arg_region_flag},
    {INSPECT_ARG_REGION_VAR, arg_region_var},
#endif
    {INSPECT_ARG_IO, arg_io},
};

static const struct inspect_fact facts[] = {
    {"frame", fact_frame, NULL},
    {"callback2", fact_callback2, NULL},
    {"task_count", fact_task_count, NULL},
    {"task_first", fact_task_first, NULL},
    {"task_last", fact_task_last, NULL},
    {"tasks", fact_tasks, NULL},
    {"fade_active", fact_fade_active, NULL},
    {"intro_state", fact_intro_state, NULL},
    {"town_state", fact_town_state, NULL},
    {"rival_state", fact_rival_state, NULL},
    {"keys_held", fact_keys_held, NULL},
    {"keys_new", fact_keys_new, NULL},
    {"player_name", fact_player_name, inspect_none_text},
    {"player_gender", fact_player_gender, inspect_none_text},
    {"map", fact_map, inspect_none_text},
    {"map_name", fact_map_name, inspect_none_text},
    {"region", fact_region, NULL},
    {"subregion", fact_subregion, NULL},
    {"got_pokemon", fact_got_pokemon, NULL},
    {"badges", fact_badges, NULL},
    {"pos", fact_pos, inspect_none_text},
    {"party_count", fact_party_count, NULL},
    {"party0_species", fact_party0_species, NULL},
    {"party0_name", fact_party0_name, NULL},
    {"in_battle", fact_in_battle, NULL},
    {"battle_main", fact_battle_main, NULL},
    {"script_running", fact_script_running, NULL},
    {"controls_locked", fact_controls_locked, NULL},
    {"save_counter", fact_save_counter, NULL},
    {"save_status", fact_save_status, NULL},
    {"flash_dirty_writes", fact_flash_dirty_writes, NULL},
};
#define STATE_FACT_COUNT (sizeof facts / sizeof facts[0])

int inspect_init(void)
{
    return symbols_load_own();
}

void inspect_shutdown(void)
{
    symbols_unload();
}

static const struct inspect_arg_reader *find_reader(const struct inspect_arg_reader *readers, size_t count,
                                                    enum inspect_arg_fact fact)
{
    for (size_t i = 0; i < count; i++) {
        if (readers[i].fact == fact)
            return &readers[i];
    }
    return NULL;
}

/* "name:argument[:argument]": 0 and the value, or -1 (unknown fact, malformed or out-of-range argument). */
static int read_argument_fact(const char *name, size_t name_length, const char *argument, char *out, size_t size)
{
    const struct inspect_arg_spec *spec = inspect_arg_find(name, name_length);
    uint32_t values[INSPECT_MAX_ARGUMENTS] = {0};
    if (spec == NULL || inspect_arg_parse(spec, argument, values) != 0)
        return -1;
    const enum inspect_arg_fact fact = inspect_arg_id(spec);
    const struct inspect_arg_reader *reader = find_reader(state_arg_readers,
                                                          sizeof state_arg_readers / sizeof state_arg_readers[0], fact);
    if (reader == NULL)
        reader = find_reader(inspect_menu_arg_readers, inspect_menu_arg_reader_count, fact);
    if (reader == NULL)
        return -1;
    reader->read(values, out, size);
    return 0;
}

/* The fact's value, or its pre-boot value while the save blocks do not exist. */
static void read_fact(const struct inspect_fact *fact, char *out, size_t size)
{
    if (fact->value_without_save_blocks != NULL && !inspect_save_blocks_ready())
        (void)snprintf(out, size, "%s", fact->value_without_save_blocks);
    else
        fact->read(out, size);
}

int inspect_get(const char *name, char *out, size_t size)
{
    const char *argument;
    const size_t name_length = inspect_split_name(name, &argument);
    if (argument != NULL)
        return read_argument_fact(name, name_length, argument, out, size);
    for (size_t i = 0; i < STATE_FACT_COUNT; i++) {
        if (strcmp(facts[i].name, name) == 0) {
            read_fact(&facts[i], out, size);
            return 0;
        }
    }
    for (size_t i = 0; i < inspect_menu_fact_count; i++) {
        if (strcmp(inspect_menu_facts[i].name, name) == 0) {
            read_fact(&inspect_menu_facts[i], out, size);
            return 0;
        }
    }
    return -1;
}

const char *inspect_fact_name(size_t index)
{
    if (index < STATE_FACT_COUNT)
        return facts[index].name;
    index -= STATE_FACT_COUNT;
    return index < inspect_menu_fact_count ? inspect_menu_facts[index].name : NULL;
}
