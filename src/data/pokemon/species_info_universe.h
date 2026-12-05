// Pokémon Universe: our changes to expansion's species, included at the end of gSpeciesInfo
// (src/data/pokemon/species_info.h) in the game, not in expansion's tests. Each line sets one field
// of an entry above again and leaves the rest as expansion has it. docs/GAME_CHANGES.md lists them.
#if !TESTING // expansion's tests check its engine with its own species data

// ---- Emerald Legacy's abilities (docs/plans/emerald-legacy.md) -------------------------------
// Legacy (Gen 3) has two slots: its two become our slots 1 and 2, and the hidden ability (slot 3)
// stays expansion's (owner, 2026-12-05). expansion's abilities in each comment.
[SPECIES_MEOWTH].abilities = { ABILITY_PICKUP, ABILITY_HUSTLE, ABILITY_UNNERVE },          // Pickup, Technician, Unnerve
[SPECIES_MEOWTH_GMAX].abilities = { ABILITY_PICKUP, ABILITY_HUSTLE, ABILITY_UNNERVE },     // the same
[SPECIES_PERSIAN].abilities = { ABILITY_LIMBER, ABILITY_HUSTLE, ABILITY_UNNERVE },         // Limber, Technician, Unnerve
[SPECIES_WAILORD].abilities = { ABILITY_WATER_VEIL, ABILITY_RAIN_DISH, ABILITY_PRESSURE }, // Water Veil, Oblivious, Pressure
[SPECIES_CAMERUPT].abilities = { ABILITY_FLAME_BODY, ABILITY_SOLID_ROCK, ABILITY_ANGER_POINT }, // Magma Armor, Solid Rock, Anger Point
[SPECIES_GLALIE].abilities = { ABILITY_LEVITATE, ABILITY_INTIMIDATE, ABILITY_MOODY },      // Inner Focus, Ice Body, Moody
[SPECIES_TROPIUS].abilities = { ABILITY_THICK_FAT, ABILITY_CHLOROPHYLL, ABILITY_HARVEST },  // Chlorophyll, Solar Power, Harvest
[SPECIES_SEVIPER].abilities = { ABILITY_SHED_SKIN, ABILITY_HUSTLE, ABILITY_INFILTRATOR },   // Shed Skin, none, Infiltrator
#endif // !TESTING
