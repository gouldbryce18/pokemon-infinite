/*
 * inspect_args.c: see inspect_args.h. Compiled with the game's defines for its
 * constants (platform/Makefile).
 */
#include "inspect_args.h"

#include <string.h>

#include "gba_memmap.h"
#include "inspect_decode.h"

#include "global.h"
#include "constants/flags.h"
#include "constants/global.h"
#include "constants/regions.h"
#include "constants/items.h"
#include "constants/vars.h"
#include "pokemon_storage_system.h"

#define LIMITS(a, b)                \
    {                               \
        (a), (b), false, 0, 0, 0, 0 \
    }
#define NO_LIMITS               \
    {                           \
        0, 0, false, 0, 0, 0, 0 \
    }

/* Slots of a party; moves of a Pokemon; PC boxes; items; flags (GetFlagPointer indexes
 * gSaveBlock1Ptr->flags below SPECIAL_FLAGS_START, and FLAGS_COUNT bits are stored; from
 * SPECIAL_FLAGS_START it indexes sSpecialFlags, which holds the flags up to SPECIAL_FLAGS_END). */
/* Pokémon Universe: an Emerald build also has the region's flags (the region the player is on;
 * the same numbers in every region) from REGION_FLAGS_START, then the universe's, and the
 * region's and the universe's vars right after Emerald's (constants/regions.h). */
#if IS_FRLG
#define LAST_SAVED_FLAG (FLAGS_COUNT - 1)
#define LAST_SAVED_VAR VARS_END
#define FIRST_REGION_FLAG 0
#define LAST_REGION_FLAG 0
#else
_Static_assert(REGION_VARS_START == VARS_END + 1 && UNIVERSE_VARS_START == REGION_VARS_START + REGION_VARS_SIZE,
               "the region's and the universe's vars follow Emerald's");
#define LAST_SAVED_FLAG (FLAGS_COUNT - 1)
#define FIRST_REGION_FLAG REGION_FLAGS_START
#define LAST_REGION_FLAG (UNIVERSE_FLAGS_START + UNIVERSE_FLAGS_SIZE - 1)
#define LAST_SAVED_VAR (UNIVERSE_VARS_START + UNIVERSE_VARS_SIZE - 1)
#endif

static const struct inspect_arg_spec specs[INSPECT_ARG_FACT_COUNT] = {
    [INSPECT_ARG_PARTY_SPECIES] = {"party_species", 1, {LIMITS(0, PARTY_SIZE - 1), NO_LIMITS}},
    [INSPECT_ARG_PARTY_NAME] = {"party_name", 1, {LIMITS(0, PARTY_SIZE - 1), NO_LIMITS}},
    [INSPECT_ARG_PARTY_LEVEL] = {"party_level", 1, {LIMITS(0, PARTY_SIZE - 1), NO_LIMITS}},
    [INSPECT_ARG_PARTY_EXTRAS] = {"party_extras", 1, {LIMITS(0, PARTY_SIZE - 1), NO_LIMITS}},
    [INSPECT_ARG_PARTY_MOVE] = {"party_move", 2, {LIMITS(0, PARTY_SIZE - 1), LIMITS(0, MAX_MON_MOVES - 1)}},
    [INSPECT_ARG_BAG_ITEM_COUNT] = {"bag_item_count", 1, {LIMITS(0, ITEMS_COUNT - 1), NO_LIMITS}},
    [INSPECT_ARG_PC_BOX_COUNT] = {"pc_box_count", 1, {LIMITS(0, TOTAL_BOXES_COUNT - 1), NO_LIMITS}},
    [INSPECT_ARG_PC_BOX_SPECIES] = {"pc_box_species", 1, {LIMITS(0, TOTAL_BOXES_COUNT - 1), NO_LIMITS}},
    [INSPECT_ARG_ENEMY_SPECIES] = {"enemy_species", 1, {LIMITS(0, PARTY_SIZE - 1), NO_LIMITS}},
    [INSPECT_ARG_FLAG] = {"flag",
                          1,
                          {{0, LAST_SAVED_FLAG, true, SPECIAL_FLAGS_START, SPECIAL_FLAGS_END, FIRST_REGION_FLAG,
                            LAST_REGION_FLAG},
                           NO_LIMITS}},
    /* VarGet: ids below VARS_START return the id, so they are not variables; between
     * the last saved var and SPECIAL_VARS_START and above SPECIAL_VARS_END there is no storage. */
    [INSPECT_ARG_VAR] = {"var",
                         1,
                         {{VARS_START, LAST_SAVED_VAR, true, SPECIAL_VARS_START, SPECIAL_VARS_END, 0, 0}, NO_LIMITS}},
#if !IS_FRLG
    /* Pokémon Universe: a region's own flag or var, wherever the player is (constants/regions.h). */
    [INSPECT_ARG_REGION_FLAG] = {"region_flag",
                                 2,
                                 {LIMITS(1, MAX_REGIONS),
                                  LIMITS(REGION_FLAGS_START, REGION_FLAGS_START + REGION_FLAGS_SIZE - 1)}},
    [INSPECT_ARG_REGION_VAR] = {"region_var",
                                2,
                                {LIMITS(1, MAX_REGIONS),
                                 LIMITS(REGION_VARS_START, REGION_VARS_START + REGION_VARS_SIZE - 1)}},
#endif
    /* An I/O register by its number: the halfword at GBA_IO_BASE + 2 * N, so none is misaligned. */
    [INSPECT_ARG_IO] = {"io", 1, {LIMITS(0, GBA_IO_SIZE / 2 - 1), NO_LIMITS}},
};

const struct inspect_arg_spec *inspect_arg_find(const char *name, size_t name_length)
{
    for (size_t i = 0; i < INSPECT_ARG_FACT_COUNT; i++) {
        if (strlen(specs[i].name) == name_length && strncmp(specs[i].name, name, name_length) == 0)
            return &specs[i];
    }
    return NULL;
}

enum inspect_arg_fact inspect_arg_id(const struct inspect_arg_spec *spec)
{
    return (enum inspect_arg_fact)(spec - specs);
}

bool inspect_arg_in_range(const struct inspect_arg_spec *spec, size_t index, uint32_t value)
{
    if (index >= spec->argument_count)
        return false;
    const struct inspect_arg_limits *limits = &spec->limits[index];
    if (value >= limits->first && value <= limits->last)
        return true;
    if (limits->has_second_range && value >= limits->second_first && value <= limits->second_last)
        return true;
    return limits->third_last != 0 && value >= limits->third_first && value <= limits->third_last;
}

int inspect_arg_parse(const struct inspect_arg_spec *spec, const char *text, uint32_t values[INSPECT_MAX_ARGUMENTS])
{
    for (size_t i = 0; i < spec->argument_count; i++) {
        const char *separator = strchr(text, INSPECT_ARGUMENT_SEPARATOR);
        char number[INSPECT_ARGUMENT_MAX_DIGITS + 2u];
        size_t length = separator != NULL ? (size_t)(separator - text) : strlen(text);
        const bool last = i + 1u == spec->argument_count;
        if ((separator != NULL) == last || length >= sizeof number)
            return -1; /* too few or too many arguments, or too long to be a number */
        memcpy(number, text, length);
        number[length] = '\0';
        if (inspect_parse_argument(number, UINT32_MAX, &values[i]) != 0 || !inspect_arg_in_range(spec, i, values[i]))
            return -1;
        text = separator != NULL ? separator + 1 : text + length;
    }
    return 0;
}
